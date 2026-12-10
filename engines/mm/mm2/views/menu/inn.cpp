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

#include "common/util.h"
#include "mm/mm2/data/characters.h"
#include "common/endian.h"
#include "mm/mm2/data/party.h"
#include "mm/mm2/metaengine.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/views/menu/character_sheet.h"
#include "mm/mm2/views/menu/inn.h"
#include "mm/mm2/views/play/panels.h"

namespace MM {
namespace MM2 {
namespace Views {

static const uint kVisibleRosterSlots = 48;

static const char *const kTownNames[] = {
	"Middlegate", "Atlantium", "Tundara", "Vulcania", "Sansobar"
};

void Inn::setup(bool inGame, byte initialTown) {
	_inGame = inGame;
	_town = initialTown < 5 ? initialTown : 0;
	_finished = false;
	_selectedParty = false;
}

bool Inn::isSelected(uint slot) const {
	if (_inGame) {
		const Common::Array<byte> &state = g_engine->playResidentState();
		for (uint i = 0; i < 8; ++i)
			if (READ_LE_UINT16(&state[0x416 + i * 2]) == slot)
				return true;
		return false;
	}
	for (uint selectedSlot : g_engine->roster()._partySlots) {
		if (selectedSlot == slot)
			return true;
	}
	return false;
}

bool Inn::removeSlot(uint slot) {
	if (_inGame) {
		Common::Array<byte> &state = g_engine->playResidentState();
		return Data::removePartyRosterSlot(state.data(), state.size(), slot);
	}
	Common::Array<uint> &party = g_engine->roster()._partySlots;
	for (uint i = 0; i < party.size(); ++i) {
		if (party[i] == slot) {
			party.remove_at(i);
			return true;
		}
	}
	return true;
}

uint Inn::countBank(uint firstSlot, uint lastSlot) const {
	uint count = 0;
	if (_inGame) {
		const Common::Array<byte> &state = g_engine->playResidentState();
		const int16 partyCount = int16(READ_LE_UINT16(&state[0x426]));
		for (int i = 0; i < partyCount; ++i) {
			const int16 selected = int16(READ_LE_UINT16(&state[0x416 + i * 2]));
			if (selected != -1 && (firstSlot == 0 ? selected >= 0 && selected < 24 : selected < 0 || selected >= 24))
				++count;
		}
		return count;
	}
	for (uint selectedSlot : g_engine->roster()._partySlots) {
		if (selectedSlot >= firstSlot && selectedSlot <= lastSlot)
			++count;
	}
	return count;
}

bool Inn::isVisible(uint slot) const {
	const Roster &roster = g_engine->roster();
	if (slot >= kVisibleRosterSlots)
		return false;
	if (roster.location(slot) != _town + 1)
		return false;
	if (slot >= 0x18 && !roster.isHirelingAvailable(slot - 0x18))
		return false;
	return true;
}

void Inn::drawRoster() {
	const byte color = textColor();
	const Roster &roster = g_engine->roster();
	const Common::String title = _bank == 0 ? "Characters" : "Hirelings ";
	Common::String underline;
	for (uint i = 0; i < title.size(); ++i)
		underline += i == title.size() - 1 && title.lastChar() == ' ' ? ' ' : '\x05';
	g_engine->drawCenteredText(2, title, color, false);
	g_engine->drawCenteredText(3, underline, color, false);
	for (uint i = 0; i < 24; ++i) {
		const uint slot = _bank + i;
		const uint col = i > 11 ? 0x15 : 1;
		const uint row = i % 12 + 5;
		Common::String line;
		line += isSelected(slot) && roster.location(slot) == _town + 1 ? (char)0x17 : ' ';
		line += (char)('A' + i);
		line += "- ";
		if (isVisible(slot)) {
			const uint offset = Roster::recordOffset(slot);
			const byte classId = offset + 0x0f < roster._data.size() ? roster._data[offset + 0x0f] : 0;
			const Common::String className = Data::kClassNames[MIN<uint>(classId, ARRAYSIZE(Data::kClassNames) - 1)];
			line += roster.nameField(slot);
			line += ' ';
			line += className[0];
			line += className.substr(1, 2);
		} else {
			line += "              ";
		}
		g_engine->drawText(col, row, line, color, false);
	}
}

void Inn::drawScreen() {
	const byte color = textColor();
	const byte red = g_engine->renderMode() == Common::kRenderCGA ? 2 : 4;
	g_engine->getScreen()->clear(0);
	g_engine->drawCharacterFrame(red);
	g_engine->drawText(12, 18, "'A' - 'X' to View", color, false);
	g_engine->drawText(5, 19, "(Ctrl) 'A' - 'X' to Add/Remove", color, false);
	g_engine->drawText(2, 1, "Other Towns", color, false);
	g_engine->drawText(2, 2, " '1' - '5'", color, false);
	g_engine->drawText(31, 1, "PARTY", color, false);
	g_engine->drawText(29, 2, "C=  / H=", color, false);
	_redrawRoster = true;
}

void Inn::refresh() {
	const byte color = textColor();
	const uint characterCount = countBank(0, 0x17);
	const uint hirelingCount = countBank(0x18, 0x2f);
	if (_redrawRoster) {
		const Common::String townName = kTownNames[_town];
		const uint titleCol = 18 - townName.size() / 2;
		g_engine->drawText(titleCol, 0, Common::String::format("(%u-%s)", _town + 1, townName.c_str()), color, false);
		drawRoster();
		g_engine->drawText(_inGame ? 9 : 11, 23, _inGame ? "('ESC' to exit to DOS)" : "('ESC' to go back)", color, false);
		g_engine->drawText(2, 21, "'Space' for ", color, false);
		g_engine->drawText(14, 21, _bank == 0 ? "Hirelings " : "Characters", color, false);
		_redrawRoster = false;
	}
	g_engine->drawText(31, 2, Common::String::format("%u", characterCount), color, false);
	g_engine->drawText(37, 2, Common::String::format("%u", hirelingCount), color, false);
	if (characterCount)
		g_engine->drawText(27, 21, "'Z' to exit", color, false);
	else
		g_engine->clearMenu2Cells(27, 21, 38, 21);
	if (characterCount + hirelingCount == 8)
		g_engine->drawText(10, 4, "*** Party is Full ***", color, false);
	else
		g_engine->clearMenu2Cells(10, 4, 30, 4);
	g_engine->updateScreen();
}

bool Inn::msgFocus(const Graphics::Views::FocusMessage &msg) {
	clearInput();
	MetaEngine::setKeybindingMode(KBMODE_MENU2_RETINN);
	_bank = 0;
	_state = kList;
	drawScreen();
	refresh();
	return true;
}

void Inn::finish(bool selected) {
	MetaEngine::setKeybindingMode(KBMODE_MENU2);
	g_engine->setTownEntry(_town);
	_selectedParty = selected;
	_finished = true;
	close();
}

void Inn::cancelSelection() {
	_selectedParty = false;
	_finished = true;
	close();
}

void Inn::listKey(int key) {
	const byte color = textColor();
	Roster &roster = g_engine->roster();
	const uint characterCount = countBank(0, 0x17);
	const uint totalCount = characterCount + countBank(0x18, 0x2f);
	if (key == 27) {
		if (!_inGame) {
			finish(false);
			return;
		}
		const Common::Array<byte> &state = g_engine->playResidentState();
		g_engine->panels().drawPlayStatusSeparator();
		g_engine->drawText(9, 23, "[", state[0x33e], false);
		g_engine->drawText(10, 23, " Exit to DOS (Y/N)?  ", state[0x346], false);
		g_engine->drawText(31, 23, "]", state[0x33e], false);
		g_engine->updateScreen();
		_state = kExitPrompt;
		return;
	}
	if (key == ' ') {
		_bank = _bank == 0 ? 0x18 : 0;
		_redrawRoster = true;
	} else if (key >= '1' && key <= '5') {
		const byte red = g_engine->renderMode() == Common::kRenderCGA ? 2 : 4;
		_town = key - '1';
		roster.resetParty();
		if (_inGame) {
			Common::Array<byte> &state = g_engine->playResidentState();
			for (uint i = 0; i < 8; ++i)
				WRITE_LE_UINT16(&state[0x416 + i * 2], 0xffff);
			WRITE_LE_UINT16(&state[0x426], 0);
		}
		_bank = 0;
		for (uint col = 10; col < 30; ++col)
			g_engine->drawText(col, 0, Common::String((char)0x05), red, false);
		_redrawRoster = true;
	} else if (key == 'Z') {
		if (totalCount != 0) {
			finish(true);
			return;
		}
	} else if (key >= 'A' && key <= 'X') {
		const uint slot = _bank + key - 'A';
		if (isVisible(slot) && roster._data[Roster::recordOffset(slot) + 0x0b] == _town + 1) {
			_slot = slot;
			g_engine->characterSheet().drawDetail(key, slot);
			g_engine->clearMenu2Cells(10, 21, 31, 21);
			g_engine->drawText(10, 21, "'V' View spell book", color, false);
			g_engine->updateScreen();
			_state = kDetail;
			return;
		}
	} else if (key >= 1 && key <= 24) {
		const uint slot = _bank + key - 1;
		if (isVisible(slot) && roster._data[Roster::recordOffset(slot) + 0x0b] == _town + 1) {
			const uint displayedIndex = key - 1;
			bool changed = false;
			if (isSelected(slot)) {
				if (!removeSlot(slot)) {
					cancelSelection();
					return;
				}
				changed = true;
			} else if (totalCount < 8 && (_bank == 0x18 || characterCount < 6)) {
				if (_inGame) {
					Common::Array<byte> &state = g_engine->playResidentState();
					const int16 partyCount = int16(READ_LE_UINT16(&state[0x426]));
					if (partyCount < 0 || partyCount >= 8) {
						cancelSelection();
						return;
					}
					WRITE_LE_UINT16(&state[0x416 + partyCount * 2], slot);
					WRITE_LE_UINT16(&state[0x426], partyCount + 1);
				} else {
					roster._partySlots.push_back(slot);
				}
				changed = true;
			}
			if (changed) {
				const uint col = displayedIndex > 11 ? 0x15 : 1;
				const uint row = displayedIndex % 12 + 5;
				g_engine->drawText(col, row, isSelected(slot) ? Common::String((char)0x17) : " ", color, false);
			}
		}
	}
	refresh();
}

void Inn::detailKey(int key) {
	if (key == 27) {
		drawScreen();
		_state = kList;
		refresh();
		return;
	}
	if (key == 'V') {
		g_engine->clearMenu2Cells(10, 21, 31, 21);
		g_engine->characterSheet().openSpellBook(&g_engine->roster()._data[Roster::recordOffset(_slot)]);
		_state = kSpellBook;
	}
}

void Inn::stepExitCursor() {
	Common::Array<byte> &state = g_engine->playResidentState();
	const uint16 frame = READ_LE_UINT16(&state[0x512]);
	WRITE_LE_UINT16(&state[0x512], uint16(frame + 1));
	g_engine->drawText(29, 23, Common::String((char)state[uint16(0x50a + frame)]), state[0x346], true);
	if (READ_LE_UINT16(&state[0x512]) == 8)
		WRITE_LE_UINT16(&state[0x512], 0);
	startWait(0x32);
}

bool Inn::tick() {
	if (_state == kExitPrompt && isWaiting())
		return true;
	for (;;) {
		const int key = takeKey(false);
		if (key < 0) {
			if (_state == kExitPrompt)
				stepExitCursor();
			return true;
		}
		switch (_state) {
		case kList:
			listKey(key);
			break;
		case kExitPrompt: {
			const Common::Array<byte> &state = g_engine->playResidentState();
			g_engine->drawText(29, 23, " ", state[0x346], true);
			if (key == 'Y') {
				g_engine->quitGame();
				finish(false);
			} else if (key == 'N') {
				g_engine->panels().drawPlayStatusSeparator();
				g_engine->drawText(9, 23, "('ESC' to exit to DOS)", state[0x346], false);
				_state = kList;
				refresh();
			}
			break;
		}
		case kDetail:
			detailKey(key);
			break;
		case kSpellBook:
			if (key == 27) {
				g_engine->characterSheet().closeSpellBook(_inGame);
				g_engine->drawText(10, 21, "'V' View spell book", textColor(), false);
				g_engine->updateScreen();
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
	if (resident.size() < 0x428 || int16(READ_LE_UINT16(&resident[0x426])) > 8)
		return false;
	_displayMode = resident[0x3ce];
	setup(true, initialTown);
	addView();
	return true;
}

} // namespace Views
} // namespace MM2
} // namespace MM
