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

static const uint kTextCellWidth = 8;

static const uint kTextCellHeight = 8;

inline void drawFrame(byte color) {
	g_engine->drawWindowRecordFrame(0, 0, 0x27, 0x17, color);
}

static const uint kHirelingAvailabilityOffset = 1998;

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
