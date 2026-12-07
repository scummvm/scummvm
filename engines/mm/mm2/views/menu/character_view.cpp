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

static const char *const kMenu2SkillNames[] = {
	"............", "Arms Master", "Athlete", "Cartographer",
	"Crusader", "Diplomat", "Gambler", "Gladiator",
	"Hero/Heroine", "Linguist", "Merchant", "Mountaineer",
	"Navigator", "Pathfinder", "PickPocket", "Soldier"
};

static const char *const kMenu2ConditionNames[] = {
	"Good", "Cursed", "Silenced", "Diseased", "Poisoned",
	"Asleep", "Paralyzed", "Unconscious", "Dead", "Stone",
	"Eradicated"
};

static const byte kMenu2ViewStatX[] = {
	1, 9, 17, 25, 1, 9, 17, 25, 1, 1, 9, 17,
	24, 1, 24, 1, 9, 24, 1, 1, 9, 9, 22, 1
};

static const byte kMenu2ViewStatY[] = {
	3, 3, 3, 3, 4, 4, 4, 4, 5, 6, 6, 6,
	6, 7, 7, 8, 8, 8, 9, 10, 9, 10, 10, 12
};

static const char *const kMenu2ViewStatLabels[] = {
	"Lvl=", "HP=", "/", "Age=", "Mgt=", "SP=", "/", "Exp=",
	"Int=", "Per=", "AC=", "SL=", "Gold=", "End=", "Gems=",
	"Spd=", "Thievery ", "Food=", "Acy=", "Lck=", "", "",
	"Cond= ", "-----(Equipped)-------(Backpack)-----"
};

static const byte kMenu2SpellRowStarts[] = {
	0, 7, 14, 20, 26, 31, 36, 40, 44
};

static const byte kMenu2SpellRowCounts[] = {
	7, 7, 6, 6, 5, 5, 4, 4, 4
};

static const byte kMenu2SpellFlagMasks[] = {
	1, 2, 4, 8, 0x10, 0x20, 0x40, 0x80
};

static uint16 menu2ReadWord(const Common::Array<byte> &data, uint offset) {
	return offset + 1 < data.size() ? READ_LE_UINT16(&data[offset]) : 0;
}

static uint32 menu2ReadDword(const Common::Array<byte> &data, uint offset) {
	return offset + 3 < data.size() ? READ_LE_UINT32(&data[offset]) : 0;
}

static const char *menu2ConditionName(byte value) {
	byte index = 0;

	if (value == 0) {
		index = 0;
	} else if (value < 0x80) {
		for (index = 1; value != 1; ++index)
			value >>= 1;
	} else if (value == 0x81) {
		index = 8;
	} else if (value == 0x82) {
		index = 9;
	} else {
		index = 10;
	}

	return kMenu2ConditionNames[MIN<uint>(index, ARRAYSIZE(kMenu2ConditionNames) - 1)];
}

void MM2Engine::drawMenu2RosterList(uint bank, uint filter) {
	const byte color = _renderMode == Common::kRenderCGA ? 3 : 15;
	Common::String underline;
	for (uint i = 0; i < 10; ++i)
		underline += '\x05';

	drawCenteredText(2, bank == 0 ? "Characters" : "Hirelings ", color, false);
	drawCenteredText(3, underline, color, false);

	for (uint i = 0; i < 24; ++i) {
		const uint slot = bank + i;
		const byte location = _roster.location(slot);
		const uint col = (i > 11 ? 0x15 : 1);
		const uint row = i % 12 + 5;
		bool visible = filter ? location == filter : location >= 1;

		if (bank == 0x18 && visible)
			visible = _roster._persistentState[kHirelingAvailabilityOffset + i] != 0;

		Common::String line;
		line += ' ';
		line += (char)('A' + i);
		line += "- ";

		if (visible) {
			const uint offset = Roster::recordOffset(slot);
			const byte classId = offset + 0x0f < _roster._data.size() ? _roster._data[offset + 0x0f] : 0;
			line += _roster.nameField(slot);
			line += ' ';
			line += kMenu2Classes[MIN<uint>(classId, ARRAYSIZE(kMenu2Classes) - 1)][0];
			if (!filter)
				line += Common::String::format("/%u", location);
			else
				line += Common::String(kMenu2Classes[MIN<uint>(classId, ARRAYSIZE(kMenu2Classes) - 1)]).substr(1, 2);
		}

		drawText(col, row, line, color, false);
	}
}

void MM2Engine::drawCharacterItemList(uint slot, uint firstItemOffset,
		uint firstChargeOffset, uint col) {
	const byte color = _renderMode == Common::kRenderCGA ? 3 : 15;
	const uint base = Roster::recordOffset(slot);

	_itemNames.load();
	for (uint i = 0; i < 6; ++i) {
		const byte itemId = base + firstItemOffset + i < _roster._data.size() ?
			_roster._data[base + firstItemOffset + i] : 0;
		const byte charge = base + firstChargeOffset + i < _roster._data.size() ?
			(_roster._data[base + firstChargeOffset + i] & 0x3f) : 0;
		Common::String itemText;

		if (itemId != 0) {
			itemText = itemId < _itemNames.size() ? _itemNames[itemId] :
				Common::String::format("Item %u", itemId);
			if (charge)
				itemText += Common::String::format("+%u", charge);
		}

		if (!itemText.empty())
			drawText(col, 0x0d + i, itemText, color, false);
	}
}

void MM2Engine::drawMenu2CharacterDetail(uint key, uint slot) {
	const byte color = _renderMode == Common::kRenderCGA ? 3 : 15;
	const byte red = _renderMode == Common::kRenderCGA ? 2 : 4;
	const uint base = Roster::recordOffset(slot);
	if (base + 0x81 >= _roster._data.size())
		return;

	g_engine->getScreen()->clear(0);
	drawCharacterFrame(red);

	Common::String header;
	header += (char)key;
	header += ") ";
	header += _roster.nameField(slot);
	header += _roster._data[base + 0x0c] == 0 ? ": M " : ": F ";
	header += kMenu2Alignments[MIN<uint>(_roster._data[base + 0x6a], ARRAYSIZE(kMenu2Alignments) - 1)];
	drawText(1, 1, header, color, false);

	Common::String raceClass = " ";
	raceClass += kMenu2Races[MIN<uint>(_roster._data[base + 0x0e], ARRAYSIZE(kMenu2Races) - 1)];
	raceClass += ' ';
	raceClass += kMenu2Classes[MIN<uint>(_roster._data[base + 0x0f], ARRAYSIZE(kMenu2Classes) - 1)];
	if (_roster._data[base + 0x79] >= 0x80)
		raceClass += '+';
	drawText(0x16, 1, raceClass, color, false);

	auto drawStat = [&](uint field, uint32 value, const Common::String &suffix) {
		Common::String text = kMenu2ViewStatLabels[field];
		if (field < 20)
			text += formatNativeDecimal(value);
		else if (field == 20)
			text += kMenu2SkillNames[value & 0x0f];
		else if (field == 21)
			text += kMenu2SkillNames[(value >> 4) & 0x0f];
		else if (field == 22)
			text += menu2ConditionName(value & 0xff);
		text += suffix;
		drawText(kMenu2ViewStatX[field], kMenu2ViewStatY[field], text, color, false);
	};

	drawStat(0, _roster._data[base + 0x71], "");
	drawStat(1, menu2ReadWord(_roster._data, base + 0x5e), "");
	drawStat(2, menu2ReadWord(_roster._data, base + 0x74), "");
	drawStat(3, _roster._data[base + 0x21], "");
	drawStat(4, _roster._data[base + 0x6b], "");
	drawStat(5, menu2ReadWord(_roster._data, base + 0x58), "");
	drawStat(6, menu2ReadWord(_roster._data, base + 0x5a), "");
	drawStat(7, menu2ReadDword(_roster._data, base + 0x62), "");
	drawStat(8, _roster._data[base + 0x6c], "");
	drawStat(9, _roster._data[base + 0x6d], "");
	drawStat(10, _roster._data[base + 0x24], "");
	drawStat(11, _roster._data[base + 0x72], "");
	drawStat(12, menu2ReadDword(_roster._data, base + 0x66), "");
	if (slot > 0x17) {
		drawText(0x18, 6, "Cost=", color, false);
		drawText(0x22, 6, "/Day", color, false);
	}
	drawStat(13, _roster._data[base + 0x73], "");
	drawStat(14, menu2ReadWord(_roster._data, base + 0x5c), "");
	drawStat(15, _roster._data[base + 0x6e], "");
	drawStat(16, _roster._data[base + 0x1e], "%");
	drawStat(17, _roster._data[base + 0x25], "");
	drawStat(18, _roster._data[base + 0x6f], "");
	drawStat(19, _roster._data[base + 0x70], "");
	drawStat(20, _roster._data[base + 0x50], "");
	drawStat(21, _roster._data[base + 0x50], "");
	drawStat(22, _roster._data[base + 0x26], "");
	drawStat(23, 0, "");

	for (uint i = 0; i < 6; ++i) {
		drawText(1, 0x0d + i, Common::String::format("%u)", i + 1), color, false);
		drawText(0x14, 0x0d + i, Common::String::format("%c)", 'A' + i), color, false);
	}
	drawCharacterItemList(slot, 0x28, 0x34, 4);
	drawCharacterItemList(slot, 0x3a, 0x46, 0x17);
	drawText(0x0b, 0x17, "('ESC' to go back)", color, false);
	g_engine->updateScreen();
}

void MM2Engine::drawMenu2SpellGrid(const byte *record) {
	const byte color = _renderMode == Common::kRenderCGA ? 3 : 14;
	const byte background = _renderMode == Common::kRenderCGA ? 0 : 1;

	byte spellFlags[48];
	byte *dst = spellFlags;
	for (uint packedIndex = 0; packedIndex < 6; ++packedIndex) {
		const byte packedFlags = record[0x51 + packedIndex];
		for (uint maskIndex = 0; maskIndex < 8; ++maskIndex)
			*dst++ = (packedFlags & kMenu2SpellFlagMasks[maskIndex]) ? 1 : 0;
	}

	fillPixelRectInclusive(10 * kTextCellWidth, 7 * kTextCellHeight,
		(0x1d + 1) * kTextCellWidth - 1, (0x13 + 1) * kTextCellHeight - 1,
		background);
	drawText(10, 7, Common::String((char)0x10), color, background, false);
	for (uint col = 11; col < 0x1d; ++col)
		drawText(col, 7, Common::String((char)0x0e), color, background, false);
	drawText(0x1d, 7, Common::String((char)0x11), color, background, false);
	for (uint row = 8; row < 0x13; ++row) {
		drawText(10, row, Common::String((char)0x14), color, background, false);
		drawText(0x1d, row, Common::String((char)0x15), color, background, false);
	}
	drawText(10, 0x13, Common::String((char)0x12), color, background, false);
	for (uint col = 11; col < 0x1d; ++col)
		drawText(col, 0x13, Common::String((char)0x0f), color, background, false);
	drawText(0x1d, 0x13, Common::String((char)0x13), color, background, false);
	drawText(15, 8, "Spell Book", color, background, false);
	drawText(11, 9, "Lvl 1 2 3 4 5 6 7", color, background, false);

	for (uint row = 1; row < 10; ++row)
		drawText(12, row + 9, Common::String::format("%u", row), color,
			background, false);

	for (uint row = 0; row < ARRAYSIZE(kMenu2SpellRowStarts); ++row) {
		const uint rowStart = kMenu2SpellRowStarts[row];
		const uint rowCount = kMenu2SpellRowCounts[row];
		for (uint col = 0; col < rowCount; ++col) {
			if (spellFlags[rowStart + col])
				drawText(15 + col * 2, 10 + row, Common::String((char)0x17),
					color, background, false);
		}
	}
}

void MM2Engine::showMenu2SpellGrid(const byte *record, bool inPlay) {
	Gfx::Windows &w = windows();
	_spellWindow = w.createTextWindow(10, 7, 0x1d, 0x13);
	w.textWindow(_spellWindow).restoreMode = 1;
	w.textWindow(_spellWindow).background = _renderMode == Common::kRenderCGA ? 0 : 1;
	w.activateTextWindow(_spellWindow);
	w.setTextWindowCachedFile(0);
	drawMenu2SpellGrid(record);
	g_engine->updateScreen();

	int keyPressed = 0;
	while (keyPressed != 27 && !shouldQuit())
		keyPressed = waitMenuKey();
	if (inPlay) {
		_residentSeed = READ_LE_UINT16(&_playResidentState[0x4a14]);
		mixResidentSeedWithClock();
		WRITE_LE_UINT16(&_playResidentState[0x4a14], _residentSeed);
	} else {
		mixResidentSeedWithClock();
	}

	windows().deactivateTextWindow(_spellWindow);
	g_engine->updateScreen();
}

void MM2Engine::showMenu2RenameCharacter(uint slot) {
	const byte color = _renderMode == Common::kRenderCGA ? 3 : 15;

	clearMenu2Cells(5, 0x14, 0x24, 0x15);
	drawText(10, 0x14, "Name:", color, true);
	Common::String name = readMenuText(15, 0x14, 10);
	if (name.empty())
		return;

	const uint base = Roster::recordOffset(slot);
	if (base + 10 >= _roster._data.size())
		return;
	for (uint i = 0; i < 10; ++i)
		_roster._data[base + i] = i < name.size() ? name[i] : ' ';
	_roster._data[base + 10] = 0;
	_roster.save(rosterSaveName());
	drawText(4, 1, _roster.nameField(slot), color, true);
}

void MM2Engine::showMenu2DeleteCharacter(uint slot) {
	const byte color = _renderMode == Common::kRenderCGA ? 3 : 15;
	const byte red = _renderMode == Common::kRenderCGA ? 2 : 4;
	const uint base = Roster::recordOffset(slot);
	if (base + 0x0b >= _roster._data.size())
		return;

	clearMenu2Cells(5, 0x14, 0x24, 0x15);
	drawCharacterFrame(red);
	drawText(0x0b, 0x14, "Are You Sure (Y/N)?", color, true);
	int key = 0;
	while (key != 'Y' && key != 'N' && !shouldQuit())
		key = waitMenuKey();
	if (key != 'Y') {
		drawText(0x0b, 0x17, "('ESC' to go back)", color, false);
		return;
	}

	_roster._data[base + 0x0b] = 0;
	_roster.resetParty();
	_roster.save(rosterSaveName());
}

void MM2Engine::showMenu2ViewCharacters() {
	const byte color = _renderMode == Common::kRenderCGA ? 3 : 15;
	const byte red = _renderMode == Common::kRenderCGA ? 2 : 4;
	uint bank = 0;

	auto drawViewList = [&]() {
		g_engine->getScreen()->clear(0);
		drawCharacterFrame(red);
		drawText(0x0f, 0, "(View All)", color, false);
		drawMenu2RosterList(bank, 0);
		drawText(0x0c, 0x13, "'A' - 'X' to View", color, false);
		drawText(9, 0x15, "'Space' for ", color, false);
		drawText(0x15, 0x15, bank == 0 ? "Hirelings " : "Characters", color, false);
		drawText(0x0b, 0x17, "('ESC' to go back)", color, false);
		g_engine->updateScreen();
	};

	drawViewList();
	while (!shouldQuit()) {
		const int key = waitMenuKey();
		if (key == 27)
			return;
		if (key == ' ') {
			bank += 0x18;
			if (bank > 0x18)
				bank = 0;
			drawViewList();
			continue;
		}
		if (key < 'A' || key > 'X')
			continue;

		const uint index = key - 'A';
		const uint slot = bank + index;
		if (_roster.location(slot) == 0)
			continue;
		if (bank == 0x18 && !_roster._persistentState[kHirelingAvailabilityOffset + index])
			continue;

		drawMenu2CharacterDetail(key, slot);
		while (!shouldQuit()) {
			if (bank == 0) {
				drawText(5, 0x14, "(Ctrl)-'N' Re-Name Character", color, false);
				drawText(5, 0x15, "(Ctrl)-'D' Delete Character", color, true);
			}
			const int detailKey = waitMenuKey();
			if (detailKey == 27)
				break;
			if (bank == 0 && detailKey == kMenuKeyCtrlN) {
				showMenu2RenameCharacter(slot);
				continue;
			}
			if (bank == 0 && detailKey == kMenuKeyCtrlD) {
				showMenu2DeleteCharacter(slot);
				if (_roster._data[Roster::recordOffset(slot) + 0x0b] == 0)
					break;
				continue;
			}
		}
		drawViewList();
	}
}

} // namespace MM2
} // namespace MM
