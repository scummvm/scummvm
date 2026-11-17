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

#ifndef MM_MM2_INTERNAL_H
#define MM_MM2_INTERNAL_H

#include "common/array.h"
#include "common/endian.h"
#include "common/str.h"
#include "mm/mm2/mm2.h"

namespace MM {
namespace MM2 {

inline Common::String glyphString(byte glyph) {
	Common::String text;
	text += (char)glyph;
	return text;
}

inline Common::String formatNativeDecimal(uint32 value, int minimumWidth = 1, char padding = ' ') {
	static const uint32 kPowers[] = {
		1, 10, 100, 1000, 10000, 100000, 1000000, 10000000, 100000000, 1000000000, 0x540be400
	};
	if (minimumWidth > 24)
		minimumWidth = 24;
	int digits = 1;
	for (uint i = 1; i < ARRAYSIZE(kPowers); ++i)
		if (value >= kPowers[i])
			++digits;
	Common::String text;
	for (int i = digits; i < minimumWidth; ++i)
		text += padding;
	for (int i = digits; i > 0; --i) {
		const uint32 divisor = kPowers[i - 1];
		const uint32 digit = value / divisor;
		text += char('0' + byte(digit));
		value -= divisor * digit;
	}
	return text;
}

static const uint kTextCellWidth = 8;

static const uint kTextCellHeight = 8;

inline void drawFrame(byte color) {
	g_engine->drawCharacterFrame(color);
}

static const uint kHirelingAvailabilityOffset = 1998;

static const uint kExploredMapOffset = 68;

static const uint kTownStateOffset = 2031;

static const int kMenuKeyCtrlD = 0x104;

static const int kMenuKeyCtrlN = 0x10e;

static const char *const kMenu2Classes[] = {
	"Knight", "Paladin", "Archer", "Cleric", "Sorcerer", "Robber", "Ninja", "Barbarian"
};

static const char *const kMenu2Races[] = {
	"Human", "Elf", "Dwarf", "Gnome", "H-Orc"
};

static const char *const kMenu2Alignments[] = {
	"Good", "Neutral", "Evil"
};

inline void writeMenu2Word(Common::Array<byte> &data, uint offset, uint16 value) {
	if (offset + 1 < data.size())
		WRITE_LE_UINT16(&data[offset], value);
}

} // namespace MM2
} // namespace MM

#endif
