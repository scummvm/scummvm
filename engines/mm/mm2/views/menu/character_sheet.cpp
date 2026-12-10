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
#include "mm/mm2/gfx/text.h"
#include "mm/mm2/data/characters.h"
#include "common/config-manager.h"
#include "common/events.h"
#include "common/rendermode.h"
#include "common/str.h"
#include "common/system.h"
#include "engines/util.h"
#include "graphics/fonts/dosfont.h"
#include "graphics/managed_surface.h"
#include "graphics/framelimiter.h"
#include "mm/mm2/console.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/views/menu/character_sheet.h"
#include "mm/mm2/sound.h"
#include "mm/mm2/views/dialogs.h"
#include "mm/mm2/views/menu/inn.h"
#include <functional>
#include "common/endian.h"
#include "common/random.h"
#include "common/savefile.h"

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

void Views::CharacterSheet::drawRoster(uint bank, uint filter) {
	const byte color = g_engine->renderMode() == Common::kRenderCGA ? 3 : 15;
	Common::String underline;
	for (uint i = 0; i < 10; ++i)
		underline += '\x05';

	g_engine->drawCenteredText(2, bank == 0 ? "Characters" : "Hirelings ", color, false);
	g_engine->drawCenteredText(3, underline, color, false);

	for (uint i = 0; i < 24; ++i) {
		const uint slot = bank + i;
		const byte location = g_engine->_roster.location(slot);
		const uint col = (i > 11 ? 0x15 : 1);
		const uint row = i % 12 + 5;
		bool visible = filter ? location == filter : location >= 1;

		if (bank == 0x18 && visible)
			visible = g_engine->_roster.isHirelingAvailable(i);

		Common::String line;
		line += ' ';
		line += (char)('A' + i);
		line += "- ";

		if (visible) {
			const uint offset = Roster::recordOffset(slot);
			const byte classId = offset + 0x0f < g_engine->_roster._data.size() ? g_engine->_roster._data[offset + 0x0f] : 0;
			line += g_engine->_roster.nameField(slot);
			line += ' ';
			line += Data::kClassNames[MIN<uint>(classId, ARRAYSIZE(Data::kClassNames) - 1)][0];
			if (!filter)
				line += Common::String::format("/%u", location);
			else
				line += Common::String(Data::kClassNames[MIN<uint>(classId, ARRAYSIZE(Data::kClassNames) - 1)]).substr(1, 2);
		}

		g_engine->drawText(col, row, line, color, false);
	}
}

void Views::CharacterSheet::drawItems(uint slot, uint firstItemOffset,
		uint firstChargeOffset, uint col) {
	const byte color = g_engine->renderMode() == Common::kRenderCGA ? 3 : 15;
	const uint base = Roster::recordOffset(slot);

	for (uint i = 0; i < 6; ++i) {
		const byte itemId = base + firstItemOffset + i < g_engine->_roster._data.size() ?
			g_engine->_roster._data[base + firstItemOffset + i] : 0;
		const byte charge = base + firstChargeOffset + i < g_engine->_roster._data.size() ?
			(g_engine->_roster._data[base + firstChargeOffset + i] & 0x3f) : 0;
		Common::String itemText;

		if (itemId != 0) {
			itemText = g_engine->_resources.itemName(itemId);
			if (charge)
				itemText += Common::String::format("+%u", charge);
		}

		if (!itemText.empty())
			g_engine->drawText(col, 0x0d + i, itemText, color, false);
	}
}

void Views::CharacterSheet::drawDetail(uint key, uint slot) {
	const byte color = g_engine->renderMode() == Common::kRenderCGA ? 3 : 15;
	const byte red = g_engine->renderMode() == Common::kRenderCGA ? 2 : 4;
	const uint base = Roster::recordOffset(slot);
	if (base + 0x81 >= g_engine->_roster._data.size())
		return;

	g_engine->getScreen()->clear(0);
	g_engine->drawCharacterFrame(red);

	Common::String header;
	header += (char)key;
	header += ") ";
	header += g_engine->_roster.nameField(slot);
	header += g_engine->_roster._data[base + 0x0c] == 0 ? ": M " : ": F ";
	header += Data::kAlignmentNames[MIN<uint>(g_engine->_roster._data[base + 0x6a], ARRAYSIZE(Data::kAlignmentNames) - 1)];
	g_engine->drawText(1, 1, header, color, false);

	Common::String raceClass = " ";
	raceClass += Data::kRaceNames[MIN<uint>(g_engine->_roster._data[base + 0x0e], ARRAYSIZE(Data::kRaceNames) - 1)];
	raceClass += ' ';
	raceClass += Data::kClassNames[MIN<uint>(g_engine->_roster._data[base + 0x0f], ARRAYSIZE(Data::kClassNames) - 1)];
	if (g_engine->_roster._data[base + 0x79] >= 0x80)
		raceClass += '+';
	g_engine->drawText(0x16, 1, raceClass, color, false);

	auto drawStat = [&](uint field, uint32 value, const Common::String &suffix) {
		Common::String text = kMenu2ViewStatLabels[field];
		if (field < 20)
			text += Gfx::formatNativeDecimal(value);
		else if (field == 20)
			text += kMenu2SkillNames[value & 0x0f];
		else if (field == 21)
			text += kMenu2SkillNames[(value >> 4) & 0x0f];
		else if (field == 22)
			text += menu2ConditionName(value & 0xff);
		text += suffix;
		g_engine->drawText(kMenu2ViewStatX[field], kMenu2ViewStatY[field], text, color, false);
	};

	drawStat(0, g_engine->_roster._data[base + 0x71], "");
	drawStat(1, menu2ReadWord(g_engine->_roster._data, base + 0x5e), "");
	drawStat(2, menu2ReadWord(g_engine->_roster._data, base + 0x74), "");
	drawStat(3, g_engine->_roster._data[base + 0x21], "");
	drawStat(4, g_engine->_roster._data[base + 0x6b], "");
	drawStat(5, menu2ReadWord(g_engine->_roster._data, base + 0x58), "");
	drawStat(6, menu2ReadWord(g_engine->_roster._data, base + 0x5a), "");
	drawStat(7, menu2ReadDword(g_engine->_roster._data, base + 0x62), "");
	drawStat(8, g_engine->_roster._data[base + 0x6c], "");
	drawStat(9, g_engine->_roster._data[base + 0x6d], "");
	drawStat(10, g_engine->_roster._data[base + 0x24], "");
	drawStat(11, g_engine->_roster._data[base + 0x72], "");
	drawStat(12, menu2ReadDword(g_engine->_roster._data, base + 0x66), "");
	if (slot > 0x17) {
		g_engine->drawText(0x18, 6, "Cost=", color, false);
		g_engine->drawText(0x22, 6, "/Day", color, false);
	}
	drawStat(13, g_engine->_roster._data[base + 0x73], "");
	drawStat(14, menu2ReadWord(g_engine->_roster._data, base + 0x5c), "");
	drawStat(15, g_engine->_roster._data[base + 0x6e], "");
	drawStat(16, g_engine->_roster._data[base + 0x1e], "%");
	drawStat(17, g_engine->_roster._data[base + 0x25], "");
	drawStat(18, g_engine->_roster._data[base + 0x6f], "");
	drawStat(19, g_engine->_roster._data[base + 0x70], "");
	drawStat(20, g_engine->_roster._data[base + 0x50], "");
	drawStat(21, g_engine->_roster._data[base + 0x50], "");
	drawStat(22, g_engine->_roster._data[base + 0x26], "");
	drawStat(23, 0, "");

	for (uint i = 0; i < 6; ++i) {
		g_engine->drawText(1, 0x0d + i, Common::String::format("%u)", i + 1), color, false);
		g_engine->drawText(0x14, 0x0d + i, Common::String::format("%c)", 'A' + i), color, false);
	}
	drawItems(slot, 0x28, 0x34, 4);
	drawItems(slot, 0x3a, 0x46, 0x17);
	g_engine->drawText(0x0b, 0x17, "('ESC' to go back)", color, false);
	g_engine->updateScreen();
}

void Views::CharacterSheet::drawSpellGrid(const byte *record) {
	const byte color = g_engine->renderMode() == Common::kRenderCGA ? 3 : 14;
	const byte background = g_engine->renderMode() == Common::kRenderCGA ? 0 : 1;

	byte spellFlags[48];
	byte *dst = spellFlags;
	for (uint packedIndex = 0; packedIndex < 6; ++packedIndex) {
		const byte packedFlags = record[0x51 + packedIndex];
		for (uint maskIndex = 0; maskIndex < 8; ++maskIndex)
			*dst++ = (packedFlags & kMenu2SpellFlagMasks[maskIndex]) ? 1 : 0;
	}

	g_engine->fillPixelRectInclusive(10 * Gfx::kTextCellWidth, 7 * Gfx::kTextCellHeight,
		(0x1d + 1) * Gfx::kTextCellWidth - 1, (0x13 + 1) * Gfx::kTextCellHeight - 1,
		background);
	g_engine->drawText(10, 7, Common::String((char)0x10), color, background, false);
	for (uint col = 11; col < 0x1d; ++col)
		g_engine->drawText(col, 7, Common::String((char)0x0e), color, background, false);
	g_engine->drawText(0x1d, 7, Common::String((char)0x11), color, background, false);
	for (uint row = 8; row < 0x13; ++row) {
		g_engine->drawText(10, row, Common::String((char)0x14), color, background, false);
		g_engine->drawText(0x1d, row, Common::String((char)0x15), color, background, false);
	}
	g_engine->drawText(10, 0x13, Common::String((char)0x12), color, background, false);
	for (uint col = 11; col < 0x1d; ++col)
		g_engine->drawText(col, 0x13, Common::String((char)0x0f), color, background, false);
	g_engine->drawText(0x1d, 0x13, Common::String((char)0x13), color, background, false);
	g_engine->drawText(15, 8, "Spell Book", color, background, false);
	g_engine->drawText(11, 9, "Lvl 1 2 3 4 5 6 7", color, background, false);

	for (uint row = 1; row < 10; ++row)
		g_engine->drawText(12, row + 9, Common::String::format("%u", row), color,
			background, false);

	for (uint row = 0; row < ARRAYSIZE(kMenu2SpellRowStarts); ++row) {
		const uint rowStart = kMenu2SpellRowStarts[row];
		const uint rowCount = kMenu2SpellRowCounts[row];
		for (uint col = 0; col < rowCount; ++col) {
			if (spellFlags[rowStart + col])
				g_engine->drawText(15 + col * 2, 10 + row, Common::String((char)0x17),
					color, background, false);
		}
	}
}

void Views::CharacterSheet::openSpellTextWindow(const byte *record) {
	Gfx::Windows &w = g_engine->windows();
	_spellWindow = w.createTextWindow(10, 7, 0x1d, 0x13);
	w.textWindow(_spellWindow).restoreMode = 1;
	w.textWindow(_spellWindow).background = g_engine->_playState.resident[0x342];
	w.activateTextWindow(_spellWindow);
	w.setTextWindowCachedFile(0);
	drawSpellGrid(record);
	w.setActiveTextWindow(g_engine->_mainTextWindow);
}

void Views::CharacterSheet::restoreSpellTextWindow() {
	if (!_spellWindow)
		return;
	Gfx::Windows &w = g_engine->windows();
	w.setActiveTextWindow(_spellWindow);
	w.deactivateTextWindow(_spellWindow);
	_spellWindow = 0;
	w.setActiveTextWindow(g_engine->_mainTextWindow);
	w.setActiveGraphicsWindow(g_engine->_mainGraphicsWindow);
	g_engine->clearMenu2Cells(1, 0x13, 0x26, 0x16);
}

void Views::CharacterSheet::openSpellBook(const byte *record) {
	Gfx::Windows &w = g_engine->windows();
	_spellWindow = w.createTextWindow(10, 7, 0x1d, 0x13);
	w.textWindow(_spellWindow).restoreMode = 1;
	w.textWindow(_spellWindow).background = g_engine->renderMode() == Common::kRenderCGA ? 0 : 1;
	w.activateTextWindow(_spellWindow);
	w.setTextWindowCachedFile(0);
	drawSpellGrid(record);
	g_engine->updateScreen();
}

void Views::CharacterSheet::closeSpellBook(bool inPlay) {
	if (inPlay) {
		g_engine->_residentSeed = READ_LE_UINT16(&g_engine->_playState.resident[0x4a14]);
		g_engine->mixResidentSeedWithClock();
		WRITE_LE_UINT16(&g_engine->_playState.resident[0x4a14], g_engine->_residentSeed);
	} else {
		g_engine->mixResidentSeedWithClock();
	}
	g_engine->windows().deactivateTextWindow(_spellWindow);
	g_engine->updateScreen();
}

} // namespace MM2
} // namespace MM
