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

#include "common/config-manager.h"
#include "common/events.h"
#include "common/file.h"
#include "common/rendermode.h"
#include "common/str.h"
#include "common/system.h"
#include "engines/util.h"
#include "graphics/fonts/dosfont.h"
#include "graphics/managed_surface.h"
#include "graphics/framelimiter.h"
#include "mm/mm2/console.h"
#include "mm/mm2/formats/event_script.h"
#include "mm/mm2/formats/images.h"
#include "mm/mm2/formats/monster_record.h"
#include "mm/mm2/formats/sound_effect.h"
#include "mm/mm2/formats/spellcasting.h"
#include "mm/mm2/formats/text_input.h"
#include "mm/mm2/formats/wrapped_text.h"
#include "mm/mm2/formats/text_window.h"
#include "mm/mm2/gfx/gfx.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/sound.h"
#include "mm/mm2/timing.h"
#include "mm/mm2/views/views.h"
#include <functional>
#include "common/endian.h"
#include "common/random.h"
#include "common/savefile.h"
#include "mm/mm2/formats/resident_random.h"
#include "mm/mm2/internal.h"

namespace MM {
namespace MM2 {

static const uint kMenu2VisibleRosterSlots = 48;

// Resident strings copied by the original loader from MM2.EXE file offset 0x8630 to DS:0000.
static const char *const kMenu2TownNames[] = {
	"Middlegate", "Atlantium", "Tundara", "Vulcania", "Sansobar"
};

static void drawRetInnFrame(byte color) {
	g_engine->drawWindowRecordFrame(0, 0, 0x27, 0x17, color);
}

bool MM2Engine::processMenu2TownHandoff(bool inGame, byte initialTown) {
	if (inGame && (_playResidentState.size() < 0x428 ||
			int16(READ_LE_UINT16(&_playResidentState[0x426])) > 8))
		return false;
	MetaEngine::setKeybindingMode(KBMODE_MENU2_RETINN);

	const byte color = _renderMode == Common::kRenderCGA ? 3 : 15;
	const byte red = _renderMode == Common::kRenderCGA ? 2 : 4;
	uint currentTown = initialTown < 5 ? initialTown : 0;
	uint bank = 0;
	bool redrawRoster = true;
	bool selectedParty = false;

	auto rosterSlotSelected = [&](uint slot) {
		if (inGame) {
			for (uint i = 0; i < 8; ++i)
				if (READ_LE_UINT16(&_playResidentState[0x416 + i * 2]) == slot)
					return true;
			return false;
		}
		for (uint selectedSlot : _menu2PartySlots) {
			if (selectedSlot == slot)
				return true;
		}
		return false;
	};

	auto removeRosterSlot = [&](uint slot) {
		if (inGame)
			return Formats::WorldData::removePartyRosterSlot(_playResidentState.data(), _playResidentState.size(), slot);
		for (uint i = 0; i < _menu2PartySlots.size(); ++i) {
			if (_menu2PartySlots[i] == slot) {
				_menu2PartySlots.remove_at(i);
				return true;
			}
		}
		return true;
	};

	auto countPartyBank = [&](uint firstSlot, uint lastSlot) {
		uint count = 0;
		if (inGame) {
			const int16 partyCount = int16(READ_LE_UINT16(&_playResidentState[0x426]));
			for (int i = 0; i < partyCount; ++i) {
				const int16 selected = int16(READ_LE_UINT16(&_playResidentState[0x416 + i * 2]));
				if (selected != -1 && (firstSlot == 0 ? selected >= 0 && selected < 24 : selected < 0 || selected >= 24))
					++count;
			}
			return count;
		}
		for (uint selectedSlot : _menu2PartySlots) {
			if (selectedSlot >= firstSlot && selectedSlot <= lastSlot)
				++count;
		}
		return count;
	};

	auto isInnRosterSlotVisible = [&](uint slot) {
		if (slot >= kMenu2VisibleRosterSlots)
			return false;
		if (menu2RosterLocation(slot) != currentTown + 1)
			return false;
		if (slot >= 0x18 && !_menu2PersistentState[kHirelingAvailabilityOffset + slot - 0x18])
			return false;
		return true;
	};

	auto drawRetInnRosterList = [&]() {
		const Common::String title = bank == 0 ? "Characters" : "Hirelings ";
		Common::String underline;
		for (uint i = 0; i < title.size(); ++i)
			underline += i == title.size() - 1 && title.lastChar() == ' ' ? ' ' : '\x05';

		drawCenteredText(2, title, color, false);
		drawCenteredText(3, underline, color, false);

		for (uint i = 0; i < 24; ++i) {
			const uint slot = bank + i;
			const uint col = i > 11 ? 0x15 : 1;
			const uint row = i % 12 + 5;
			Common::String line;
			line += rosterSlotSelected(slot) && menu2RosterLocation(slot) == currentTown + 1 ?
				(char)0x17 : ' ';
			line += (char)('A' + i);
			line += "- ";

			if (isInnRosterSlotVisible(slot)) {
				const uint offset = menu2RosterOffset(slot);
				const byte classId = offset + 0x0f < _menu2Roster.size() ? _menu2Roster[offset + 0x0f] : 0;
				const Common::String className = kMenu2Classes[MIN<uint>(classId, ARRAYSIZE(kMenu2Classes) - 1)];
				line += menu2RosterNameField(slot);
				line += ' ';
				line += className[0];
				line += className.substr(1, 2);
			} else {
				line += i > 11 ? "              " : "               ";
			}

			drawText(col, row, line, color, false);
		}
	};

	auto drawInnSelectionScreen = [&]() {
		g_engine->getScreen()->clear(0);
		drawRetInnFrame(red);
		drawText(12, 18, "'A' - 'X' to View", color, false);
		drawText(5, 19, "(Ctrl) 'A' - 'X' to Add/Remove", color, false);
		drawText(2, 1, "Other Towns", color, false);
		drawText(2, 2, " '1' - '5'", color, false);
		drawText(31, 1, "PARTY", color, false);
		drawText(29, 2, "C=  / H=", color, false);
		redrawRoster = true;
	};

	drawInnSelectionScreen();
	int key = 0;

	while (!shouldQuit()) {
		const uint characterCount = countPartyBank(0, 0x17);
		const uint hirelingCount = countPartyBank(0x18, 0x2f);
		const uint totalCount = characterCount + hirelingCount;

		if (redrawRoster) {
			const Common::String townName = kMenu2TownNames[currentTown];
			const uint titleCol = 18 - townName.size() / 2;
			drawText(titleCol, 0, Common::String::format("(%u-%s)", currentTown + 1,
				townName.c_str()), color, false);
			drawRetInnRosterList();
			drawText(inGame ? 9 : 11, 23, inGame ? "('ESC' to exit to DOS)" : "('ESC' to go back)", color, false);
			drawText(2, 21, "'Space' for ", color, false);
			drawText(14, 21, bank == 0 ? "Hirelings " : "Characters", color, false);
			redrawRoster = false;
		}

		drawText(31, 2, Common::String::format("%u", characterCount), color, false);
		drawText(37, 2, Common::String::format("%u", hirelingCount), color, false);
		if (characterCount)
			drawText(27, 21, "'Z' to exit", color, false);
		else
			clearMenu2Cells(27, 21, 38, 21);

		if (totalCount == 8)
			drawText(10, 4, "*** Party is Full ***", color, false);
		else
			clearMenu2Cells(10, 4, 30, 4);

		g_engine->updateScreen();
		key = waitMenuKey(false);

		if (key == 27) {
			if (!inGame) break;
			clearMenu2Cells(2, 23, 38, 23);
			drawText(9, 23, "[ Exit to DOS (Y/N)?  ]", color, false);
			g_engine->updateScreen();
			int answer;
			do { answer = waitMenuKey(false); } while (!shouldQuit() && answer != 'Y' && answer != 'N');
			if (answer == 'Y') { quitGame(); break; }
			drawText(9, 23, "('ESC' to exit to DOS)", color, false);
			continue;
		}

		if (key == ' ') {
			bank = bank == 0 ? 0x18 : 0;
			redrawRoster = true;
			continue;
		}

		if (key >= '1' && key <= '5') {
			currentTown = key - '1';
			resetMenu2Party();
			if (inGame) {
				for (uint i = 0; i < 8; ++i)
					WRITE_LE_UINT16(&_playResidentState[0x416 + i * 2], 0xffff);
				WRITE_LE_UINT16(&_playResidentState[0x426], 0);
			}
			bank = 0;
			for (uint col = 10; col < 30; ++col)
				drawText(col, 0, Common::String((char)0x05), red, false);
			redrawRoster = true;
			continue;
		}

		if (key == 'Z') {
			if (totalCount != 0) {
				selectedParty = true;
				break;
			}
			continue;
		}

		if (key >= 'A' && key <= 'X') {
			const uint slot = bank + key - 'A';
			if (!isInnRosterSlotVisible(slot) || _menu2Roster[menu2RosterOffset(slot) + 0x0b] != currentTown + 1)
				continue;

			drawMenu2CharacterDetail(key, slot);
			clearMenu2Cells(10, 21, 31, 21);
			drawText(10, 21, "'V' View spell book", color, false);
			g_engine->updateScreen();
			int viewKey = 0;
			while (viewKey != 27 && !shouldQuit()) {
				viewKey = waitMenuKey(false);
				if (viewKey == 'V') {
					clearMenu2Cells(10, 21, 31, 21);
					showMenu2SpellGrid(&_menu2Roster[menu2RosterOffset(slot)], inGame);
					drawText(10, 21, "'V' View spell book", color, false);
					g_engine->updateScreen();
				}
			}
			drawInnSelectionScreen();
			redrawRoster = true;
			continue;
		}

		if (key < 1 || key > 24)
			continue;

		const uint slot = bank + key - 1;
		if (!isInnRosterSlotVisible(slot) || _menu2Roster[menu2RosterOffset(slot) + 0x0b] != currentTown + 1)
			continue;

		const uint displayedIndex = key - 1;
		bool changedSelection = false;
		if (rosterSlotSelected(slot)) {
			if (!removeRosterSlot(slot)) return false;
			changedSelection = true;
		} else if (totalCount < 8 && (bank == 0x18 || characterCount < 6)) {
			if (inGame) {
				const int16 partyCount = int16(READ_LE_UINT16(&_playResidentState[0x426]));
				if (partyCount < 0 || partyCount >= 8) return false;
				WRITE_LE_UINT16(&_playResidentState[0x416 + partyCount * 2], slot);
				WRITE_LE_UINT16(&_playResidentState[0x426], partyCount + 1);
			} else {
				_menu2PartySlots.push_back(slot);
			}
			changedSelection = true;
		}
		if (changedSelection) {
			const uint col = displayedIndex > 11 ? 0x15 : 1;
			const uint row = displayedIndex % 12 + 5;
			drawText(col, row, rosterSlotSelected(slot) ? Common::String((char)0x17) : " ",
				color, false);
		}
	}
	MetaEngine::setKeybindingMode(KBMODE_MENU2);
	static const byte entryX[] = {7, 9, 7, 7, 3};
	static const byte entryY[] = {3, 13, 11, 0, 10};
	static const byte entryFacing[] = {'N', 'N', 'E', 'N', 'W'};
	_playMap = currentTown;
	_playX = entryX[currentTown];
	_playY = entryY[currentTown];
	_playFacing = entryFacing[currentTown];
	return selectedParty;
}

} // namespace MM2
} // namespace MM
