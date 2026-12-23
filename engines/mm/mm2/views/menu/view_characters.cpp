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
#include "mm/mm2/data/messages.h"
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
	redraw();
	return true;
}

void ViewCharacters::drawList() {
	const byte color = textColor();
	const byte red = g_engine->renderMode() == Common::kRenderCGA ? 2 : 4;
	g_engine->getScreen()->clear(0);
	g_engine->getScreen()->drawCharacterFrame(red);
	g_engine->getScreen()->drawText(0x0f, 0, "(View All)", color, false);
	g_engine->characterSheet().drawRoster(_bank);
	g_engine->getScreen()->drawText(0x0c, 0x13, "'A' - 'X' to View", color, false);
	g_engine->getScreen()->drawText(9, 0x15, "'Space' for ", color, false);
	g_engine->getScreen()->drawText(0x15, 0x15, _bank == 0 ? "Hirelings " : "Characters", color, false);
	g_engine->getScreen()->drawText(0x0b, 0x17, Data::kEscapePrompt, color, false);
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
		redraw();
		return;
	}
	if (key < 'A' || key > 'X')
		return;
	const uint index = key - 'A';
	const uint slot = _bank + index;
	if (!roster.isVisibleAtTown(slot, 0))
		return;
	_slot = slot;
	redraw();
	_state = kDetail;
}

void ViewCharacters::showDetailPrompts() {
	if (_bank != 0)
		return;
	const byte color = textColor();
	g_engine->getScreen()->drawText(5, 0x14, "(Ctrl)-'N' Re-Name Character", color, false);
	g_engine->getScreen()->drawText(5, 0x15, "(Ctrl)-'D' Delete Character", color, true);
}

void ViewCharacters::draw() {
	if (_state == kList) {
		drawList();
		return;
	}
	g_engine->characterSheet().drawDetail('A' + _slot - _bank, _slot, g_engine->roster().record(_slot));
	if (_state == kDetail) {
		showDetailPrompts();
		return;
	}
	g_engine->getScreen()->clearMenu2Cells(5, 0x14, 0x24, 0x15);
	if (_state == kRename) {
		g_engine->getScreen()->drawText(10, 0x14, "Name:", textColor(), true);
		drawTextLine();
	} else {
		g_engine->getScreen()->drawCharacterFrame(g_engine->renderMode() == Common::kRenderCGA ? 2 : 4);
		g_engine->getScreen()->drawText(0x0b, 0x14, "Are You Sure (Y/N)?", textColor(), true);
	}
}

void ViewCharacters::deleteKey(int key) {
	if (key != 'Y' && key != 'N')
		return;
	_state = kDetail;
	if (key == 'Y') {
		Roster candidate = g_engine->roster();
		if (candidate.deleteCharacter(_slot) && saveRoster(candidate))
			_state = kList;
	}
	redraw();
}

void ViewCharacters::detailKey(int key) {
	if (key == 27) {
		_state = kList;
	} else if (!_bank && key == kMenuKeyCtrlN) {
		startTextLine(15, 0x14, 10);
		_state = kRename;
	} else if (!_bank && key == kMenuKeyCtrlD) {
		_state = kDelete;
	}
	redraw();
}

void ViewCharacters::finishRename(const Common::String &name) {
	Roster candidate = g_engine->roster();
	if (candidate.renameCharacter(_slot, name))
		saveRoster(candidate);
	_state = kDetail;
	redraw();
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
