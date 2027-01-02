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

#include "common/endian.h"
#include "common/util.h"
#include "mm/mm2/data/characters.h"
#include "mm/mm2/data/messages.h"
#include "mm/mm2/data/party.h"
#include "mm/mm2/data/resident.h"
#include "mm/mm2/metaengine.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/views/menu/character_sheet.h"
#include "mm/mm2/views/menu/inn.h"
#include "mm/mm2/views/play/panels.h"

namespace MM {
namespace MM2 {
namespace Views {

static const char *const kTownNames[] = {
	"Middlegate", "Atlantium", "Tundara", "Vulcania", "Sansobar"
};

uint32 Inn::keymaps() const {
	switch (_state) {
	case kList:
		return KBMODE_INN;
	case kExitPrompt:
		return KBMODE_CONFIRM;
	case kDetail:
		return KBMODE_BOOK;
	default:
		return KBMODE_NONE;
	}
}

bool Inn::msgKeypress(const Graphics::Views::KeypressMessage &msg) {
	if (_changingParty && _state == kList && msg.keycode >= Common::KEYCODE_a && msg.keycode <= Common::KEYCODE_x) {
		Common::KeyState key = msg;
		key.flags |= Common::KBD_CTRL;
		return RosterMenu::msgKeypress(Graphics::Views::KeypressMessage(key));
	}
	return RosterMenu::msgKeypress(msg);
}

void Inn::setup(bool inGame, byte initialTown) {
	_inGame = inGame;
	_town = initialTown < 5 ? initialTown : 0;
	_finished = false;
	_selectedParty = false;
}

uint Inn::countBank(uint firstSlot, uint lastSlot) const {
	if (_inGame)
		return Data::countPartyBank(g_engine->playResidentState().data(), firstSlot != 0);
	return g_engine->roster().countMembers(firstSlot, lastSlot);
}

void Inn::drawRoster() {
	const byte color = textColor();
	const Roster &roster = g_engine->roster();
	const Common::String title = _bank == 0 ? "Characters" : "Hirelings ";
	Common::String underline;
	for (uint i = 0; i < title.size(); ++i)
		underline += i == title.size() - 1 && title.lastChar() == ' ' ? ' ' : '\x05';
	g_engine->getScreen()->drawCenteredText(2, title, color, false);
	g_engine->getScreen()->drawCenteredText(3, underline, color, false);
	for (uint i = 0; i < 24; ++i) {
		const uint slot = _bank + i;
		const uint col = i > 11 ? 0x15 : 1;
		const uint row = i % 12 + 5;
		Common::String line;
		line += isSelected(slot) && roster.location(slot) == _town + 1 ? (char)0x17 : ' ';
		line += (char)('A' + i);
		line += (int)i == _cursor ? "> " : "- ";
		if (roster.isVisibleAtTown(slot, _town + 1)) {
			const byte classId = roster.record(slot)[Data::kClass];
			const Common::String className = Data::kClassNames[MIN<uint>(classId, ARRAYSIZE(Data::kClassNames) - 1)];
			line += roster.nameField(slot);
			line += ' ';
			line += className[0];
			line += className.substr(1, 2);
		} else {
			line += "              ";
		}
		g_engine->getScreen()->drawText(col, row, line, color, false);
	}
}

void Inn::drawScreen() {
	const byte color = textColor();
	const byte red = g_engine->renderMode() == Common::kRenderCGA ? 2 : 4;
	g_engine->getScreen()->clear(0);
	g_engine->getScreen()->drawCharacterFrame(red);
	g_engine->getScreen()->drawCenteredText(18, _partyMode ? "'A' - 'X' to Add/Remove" : "'A' - 'X' to View", color, false);
	const Common::String modifier = MetaEngine::partyModifierLabel();
	if (_cursor >= 0)
		g_engine->getScreen()->drawCenteredText(19, "Arrows to move, '.' to select", color, false);
	else if (!_partyMode)
		g_engine->getScreen()->drawCenteredText(19, Common::String::format("(%s) 'A' - 'X' to Add/Remove", modifier.c_str()), color, false);
	g_engine->getScreen()->drawCenteredText(20, _partyMode ? "Enter to switch to View" : "Enter to switch to Add/Remove", color, false);
	g_engine->getScreen()->drawText(2, 1, "Other Towns", color, false);
	g_engine->getScreen()->drawText(2, 2, " '1' - '5'", color, false);
	g_engine->getScreen()->drawText(31, 1, "PARTY", color, false);
	g_engine->getScreen()->drawText(29, 2, "C=  / H=", color, false);
}

bool Inn::isSelected(uint slot) const {
	if (_inGame)
		return Data::partyHasSlot(g_engine->playResidentState().data(), slot);
	return g_engine->roster().hasMember(slot);
}

void Inn::refresh() {
	const byte color = textColor();
	const uint characterCount = countBank(0, 0x17);
	const uint hirelingCount = countBank(0x18, 0x2f);
	const Common::String townName = kTownNames[_town];
	const uint titleCol = 18 - townName.size() / 2;
	g_engine->getScreen()->drawText(titleCol, 0, Common::String::format("(%u-%s)", _town + 1, townName.c_str()), color, false);
	drawRoster();
	g_engine->getScreen()->drawText(_inGame ? 9 : 11, 23, _inGame ? "('ESC' to exit to DOS)" : Data::kEscapePrompt, color, false);
	g_engine->getScreen()->drawText(2, 21, "'Space' for ", color, false);
	g_engine->getScreen()->drawText(14, 21, _bank == 0 ? "Hirelings " : "Characters", color, false);
	g_engine->getScreen()->drawText(31, 2, Common::String::format("%u", characterCount), color, false);
	g_engine->getScreen()->drawText(37, 2, Common::String::format("%u", hirelingCount), color, false);
	if (characterCount)
		g_engine->getScreen()->drawText(27, 21, "'Z' to exit", color, false);
	else
		g_engine->getScreen()->clearMenu2Cells(27, 21, 38, 21);
	if (characterCount + hirelingCount == 8)
		g_engine->getScreen()->drawText(10, 4, "*** Party is Full ***", color, false);
	else
		g_engine->getScreen()->clearMenu2Cells(10, 4, 30, 4);
}

bool Inn::msgFocus(const Graphics::Views::FocusMessage &msg) {
	_changingParty = false;
	_partyMode = false;
	_cursor = -1;
	clearInput();
	_bank = 0;
	_state = kList;
	redraw();
	return true;
}

void Inn::cancelSelection() {
	_selectedParty = false;
	_finished = true;
	close();
}

void Inn::finish(bool selected) {
	g_engine->setTownEntry(_town);
	_selectedParty = selected;
	_finished = true;
	close();
}

void Inn::draw() {
	if (_state == kSpellBook) {
		g_engine->characterSheet().drawSpellGrid(g_engine->roster().record(_slot));
		return;
	}
	if (_state == kDetail) {
		g_engine->characterSheet().drawDetail('A' + _slot - _bank, _slot, g_engine->roster().record(_slot));
		g_engine->getScreen()->clearMenu2Cells(10, 21, 31, 21);
		g_engine->getScreen()->drawText(10, 21, "'V' View spell book", textColor(), false);
		return;
	}
	drawScreen();
	refresh();
	if (_state == kExitPrompt) {
		const Common::Array<byte> &state = g_engine->playResidentState();
		g_engine->panelsView().drawPlayStatusSeparator();
		g_engine->getScreen()->drawText(9, 23, "[", state[Data::kFrameColor], false);
		g_engine->getScreen()->drawText(10, 23, " Exit to DOS (Y/N)?  ", state[Data::kNormalTextColor], false);
		g_engine->getScreen()->drawText(31, 23, "]", state[Data::kFrameColor], false);
		g_engine->getScreen()->drawText(29, 23, Common::String(_exitCursor), state[Data::kNormalTextColor], true);
	}
}

void Inn::detailKey(int key) {
	if (key == 27) {
		_state = kList;
		redraw();
		return;
	}
	if (key == 'V') {
		draw();
		g_engine->getScreen()->clearMenu2Cells(10, 21, 31, 21);
		g_engine->characterSheet().openSpellBook(g_engine->roster().record(_slot));
		_state = kSpellBook;
	}
}

void Inn::listKey(int key) {
	switch (key) {
	case 'Y':
		_partyMode = !_partyMode;
		redraw();
		return;
	case Common::KEYCODE_UP:
	case Common::KEYCODE_DOWN:
	case Common::KEYCODE_LEFT:
	case Common::KEYCODE_RIGHT:
		if (_cursor < 0)
			_cursor = 0;
		else if (key == Common::KEYCODE_UP)
			_cursor = (_cursor + 23) % 24;
		else if (key == Common::KEYCODE_DOWN)
			_cursor = (_cursor + 1) % 24;
		else
			_cursor = _cursor % 12 + (key == Common::KEYCODE_RIGHT ? 12 : 0);
		redraw();
		return;
	case '.':
		if (_cursor < 0)
			_cursor = 0;
		key = 'A' + _cursor;
		break;
	}

	if (_partyMode && key >= 'A' && key <= 'X')
		key = key - 'A' + 1;

	Roster &roster = g_engine->roster();
	const uint characterCount = countBank(0, 0x17);
	const uint totalCount = characterCount + countBank(0x18, 0x2f);
	if (key == 27) {
		if (!_inGame) {
			finish(false);
			return;
		}
		_exitCursor = ' ';
		redraw();
		_state = kExitPrompt;
		return;
	}
	if (key == ' ') {
		_bank = _bank == 0 ? 0x18 : 0;
	} else if (key >= '1' && key <= '5') {
		_town = key - '1';
		roster.resetParty(_inGame ? &g_engine->playResidentState() : nullptr);
		_bank = 0;
	} else if (key == 'Z') {
		if (totalCount != 0) {
			finish(true);
			return;
		}
	} else if (key >= 'A' && key <= 'X') {
		const uint slot = _bank + key - 'A';
		if (roster.isVisibleAtTown(slot, _town + 1) && roster.isAtInn(slot, _town + 1)) {
			_slot = slot;
			_state = kDetail;
			redraw();
			return;
		}
	} else if (key >= 1 && key <= 24) {
		const uint slot = _bank + key - 1;
		if (roster.isVisibleAtTown(slot, _town + 1) && roster.isAtInn(slot, _town + 1)) {
			const Roster::InnChange change = roster.toggleInnMember(slot, _town + 1, _inGame ? &g_engine->playResidentState() : nullptr);
			if (change == Roster::InnChange::invalid) {
				cancelSelection();
				return;
			}
		}
	}
	redraw();
}

void Inn::stepExitCursor() {
	Common::Array<byte> &state = g_engine->playResidentState();
	const uint16 frame = READ_LE_UINT16(&state[Data::kPromptFrameIndex]);
	WRITE_LE_UINT16(&state[Data::kPromptFrameIndex], (uint16)(frame + 1));
	_exitCursor = state[(uint16)(Data::kPromptFrames + frame)];
	redraw();
	if (READ_LE_UINT16(&state[Data::kPromptFrameIndex]) == 8)
		WRITE_LE_UINT16(&state[Data::kPromptFrameIndex], 0);
	startWait(0x32);
}

bool Inn::tick() {
	if (_state == kExitPrompt && isWaiting())
		return true;
	for (;;) {
		const int key = takeKey('Y');
		if (key < 0) {
			if (_state == kExitPrompt)
				stepExitCursor();
			return true;
		}
		switch (_state) {
		case kList:
			listKey(key);
			break;
		case kExitPrompt:
			if (key == 'Y') {
				g_engine->quitGame();
				finish(false);
			} else if (key == 'N') {
				_state = kList;
				redraw();
			}
			break;
		case kDetail:
			detailKey(key);
			break;
		case kSpellBook:
			if (key == 27) {
				g_engine->characterSheet().closeSpellBook(_inGame);
				redraw();
				_state = kDetail;
			}
			break;
		}
		if (_finished)
			return true;
	}
}

bool Inn::openParty(byte initialTown) {
	const Common::Array<byte> &resident = g_engine->playResidentState();
	if (resident.size() < Data::kPartyCount + sizeof(uint16) || Data::partyMemberCount(resident.data()) > 8)
		return false;
	_displayMode = resident[Data::kPanelMode];
	setup(true, initialTown);
	addView();
	return true;
}

} // namespace Views
} // namespace MM2
} // namespace MM
