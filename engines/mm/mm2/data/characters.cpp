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
 */

#include "common/endian.h"
#include "mm/mm2/data/characters.h"

namespace MM {
namespace MM2 {
namespace Data {

const char *const kClassNames[] = {
	"Knight", "Paladin", "Archer", "Cleric", "Sorcerer", "Robber", "Ninja", "Barbarian"
};

const char *const kRaceNames[] = {
	"Human", "Elf", "Dwarf", "Gnome", "H-Orc"
};

const char *const kAlignmentNames[] = {
	"Good", "Neutral", "Evil"
};

bool removeBrainSkill(byte *resident, uint residentSize, uint16 record, byte skill) {
	if (!resident || residentSize < 0x10000 || uint(record) + 0x81 >= residentSize) return false;
	auto subtract = [&](byte offset, byte amount) {
		byte &value = resident[record + offset];
		value = value < amount ? 0 : byte(value - amount);
	};
	switch (skill) {
	case 1: subtract(0x14, 5); subtract(0x6f, 5); break;
	case 2: subtract(0x13, 5); subtract(0x6e, 5); break;
	case 5: subtract(0x12, 5); subtract(0x6d, 5); break;
	case 6: subtract(0x15, 5); subtract(0x70, 5); break;
	case 7: subtract(0x10, 5); subtract(0x6b, 5); break;
	case 8: {
		static const byte offsets[] = {0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x1e, 0x27,
			0x6b, 0x6e, 0x6f, 0x73, 0x6c, 0x6d, 0x70};
		for (byte offset : offsets) subtract(offset, 1);
		break;
	}
	case 9: subtract(0x11, 5); subtract(0x6c, 5); break;
	case 14: subtract(0x1e, 15); break;
	case 15: subtract(0x27, 5); subtract(0x73, 5); break;
	}
	return true;
}

bool getAttributeModifier(const byte *resident, byte attribute, byte &modifier) {
	modifier = 0xfd;
	uint16 index = 0;
	do {
		if (resident[uint16(0x4d84 + index)] >= attribute)
			return true;
		++index;
		++modifier;
	} while (index);
	return false;
}

bool removeBackpackSlot(byte *record, uint recordSize, uint slot) {
	if (!record || recordSize < 0x4c || slot >= 6)
		return false;
	for (uint i = slot; i < 5; ++i) {
		record[0x3a + i] = record[0x3b + i];
		record[0x40 + i] = record[0x41 + i];
		record[0x46 + i] = record[0x47 + i];
	}
	record[0x3f] = 0;
	record[0x45] = 0;
	record[0x4b] = 0;
	return true;
}

} // namespace Data
} // namespace MM2
} // namespace MM
