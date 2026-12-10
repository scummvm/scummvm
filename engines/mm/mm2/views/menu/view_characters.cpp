/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "common/system.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/views/menu/character_sheet.h"
#include "mm/mm2/views/menu/view_characters.h"

namespace MM {
namespace MM2 {
namespace Views {

static const int kMenuKeyCtrlD = 4;
static const int kMenuKeyCtrlN = 14;

bool ViewCharacters::msgFocus(const Graphics::Views::FocusMessage &msg) {
	clearInput();
	_bank = 0;
	_state = kList;
	drawList();
	return true;
}

void ViewCharacters::drawList() {
	const byte color = textColor();
	const byte red = g_engine->renderMode() == Common::kRenderCGA ? 2 : 4;
	g_engine->getScreen()->clear(0);
	g_engine->drawCharacterFrame(red);
	g_engine->drawText(0x0f, 0, "(View All)", color, false);
	g_engine->characterSheet().drawRoster(_bank, 0);
	g_engine->drawText(0x0c, 0x13, "'A' - 'X' to View", color, false);
	g_engine->drawText(9, 0x15, "'Space' for ", color, false);
	g_engine->drawText(0x15, 0x15, _bank == 0 ? "Hirelings " : "Characters", color, false);
	g_engine->drawText(0x0b, 0x17, "('ESC' to go back)", color, false);
	g_engine->updateScreen();
}

void ViewCharacters::showDetailPrompts() {
	if (_bank != 0)
		return;
	const byte color = textColor();
	g_engine->drawText(5, 0x14, "(Ctrl)-'N' Re-Name Character", color, false);
	g_engine->drawText(5, 0x15, "(Ctrl)-'D' Delete Character", color, true);
}

void ViewCharacters::listKey(int key) {
	Roster &roster = g_engine->roster();
	if (key == 27) {
		close();
		return;
	}
	if (key == ' ') {
		_bank += 0x18;
		if (_bank > 0x18)
			_bank = 0;
		drawList();
		return;
	}
	if (key < 'A' || key > 'X')
		return;
	const uint index = key - 'A';
	const uint slot = _bank + index;
	if (roster.location(slot) == 0)
		return;
	if (_bank == 0x18 && !roster.isHirelingAvailable(index))
		return;
	_slot = slot;
	g_engine->characterSheet().drawDetail(key, slot);
	showDetailPrompts();
	_state = kDetail;
}

void ViewCharacters::detailKey(int key) {
	const byte color = textColor();
	if (key == 27) {
		drawList();
		_state = kList;
		return;
	}
	if (_bank == 0 && key == kMenuKeyCtrlN) {
		g_engine->clearMenu2Cells(5, 0x14, 0x24, 0x15);
		g_engine->drawText(10, 0x14, "Name:", color, true);
		startTextLine(15, 0x14, 10);
		_state = kRename;
		return;
	}
	if (_bank == 0 && key == kMenuKeyCtrlD) {
		const byte red = g_engine->renderMode() == Common::kRenderCGA ? 2 : 4;
		if (Roster::recordOffset(_slot) + 0x0b >= g_engine->roster()._data.size()) {
			showDetailPrompts();
			return;
		}
		g_engine->clearMenu2Cells(5, 0x14, 0x24, 0x15);
		g_engine->drawCharacterFrame(red);
		g_engine->drawText(0x0b, 0x14, "Are You Sure (Y/N)?", color, true);
		_state = kDelete;
		return;
	}
	showDetailPrompts();
}

void ViewCharacters::finishRename(const Common::String &name) {
	Roster &roster = g_engine->roster();
	const uint base = Roster::recordOffset(_slot);
	if (!name.empty() && base + 10 < roster._data.size()) {
		for (uint i = 0; i < 10; ++i)
			roster._data[base + i] = i < name.size() ? name[i] : ' ';
		roster._data[base + 10] = 0;
		roster.save(g_engine->rosterSaveName());
		g_engine->drawText(4, 1, roster.nameField(_slot), textColor(), true);
	}
	_state = kDetail;
	showDetailPrompts();
}

void ViewCharacters::deleteKey(int key) {
	Roster &roster = g_engine->roster();
	if (key != 'Y' && key != 'N')
		return;
	if (key == 'N') {
		g_engine->drawText(0x0b, 0x17, "('ESC' to go back)", textColor(), false);
		_state = kDetail;
		showDetailPrompts();
		return;
	}
	roster._data[Roster::recordOffset(_slot) + 0x0b] = 0;
	roster.resetParty();
	roster.save(g_engine->rosterSaveName());
	drawList();
	_state = kList;
}

bool ViewCharacters::tick() {
	if (_state == kRename) {
		Common::String name;
		if (stepTextLine(name))
			finishRename(name);
		return true;
	}
	for (;;) {
		const int key = takeKey();
		if (key < 0)
			return true;
		if (_state == kList)
			listKey(key);
		else if (_state == kDetail)
			detailKey(key);
		else if (_state == kDelete)
			deleteKey(key);
		if (_state == kRename || g_engine->focusedView() != this)
			return true;
	}
}

} // namespace Views
} // namespace MM2
} // namespace MM
