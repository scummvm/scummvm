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
#include "common/util.h"
#include "mm/mm2/data/characters.h"
#include "mm/mm2/game/advancement.h"

namespace MM {
namespace MM2 {
namespace Game {

bool calculateTrainingCost(const byte *resident, uint residentSize, uint16 record,
		int16 partyIndex, uint32 &cost) {
	if (!resident || residentSize < 0x10000 || uint(record) + 0x81 >= residentSize)
		return false;
	const uint16 partyOffset = uint16(0x416 + int(partyIndex) * 2);
	if (partyOffset == 0xffff)
		return false;
	if (int16(READ_LE_UINT16(resident + partyOffset)) >= 24) {
		cost = 0;
		return true;
	}
	uint16 level = resident[record + 0x20];
	if (level != 255)
		++level;
	const uint16 multiplierOffset = uint16(0x2f04 + resident[0x392] * 2);
	if (multiplierOffset == 0xffff)
		return false;
	cost = uint16(uint32(READ_LE_UINT16(resident + multiplierOffset)) * level * 50);
	return true;
}

bool getTrainingExperience(const byte *resident, uint residentSize, uint16 record,
		uint32 &experience) {
	if (!resident || residentSize < 0x10000 || uint(record) + 0x81 >= residentSize)
		return false;
	byte level = resident[record + 0x20];
	if (level != 255)
		++level;
	const byte classId = resident[record + 0x0f];
	const bool group = classId == 1 || classId == 2 || classId == 4 || classId == 6;
	const uint16 tableLevel = level > 9 ? 10 : level;
	experience = READ_LE_UINT32(resident + 0x2e5c + (group ? 0x24 : 0) + tableLevel * 4);
	if (level > 10) experience += 0x2ee00;
	if (level > 11) experience += 0x2ee00;
	if (level > 12) experience += 0x2ee00;
	if (level > 13) experience += 0x5dc00;
	if (level > 14) experience += 0x5dc00;
	if (level > 15) experience += uint32(MIN<int>(level - 15, 5)) * 0x000bb800;
	if (level > 20) experience += uint32(MIN<int>(level - 20, 10)) * 0x00177000;
	if (level > 30) experience += uint32(MIN<int>(level - 30, 20)) * 0x002ee000;
	if (level > 50) experience += uint32(MIN<int>(level - 50, 25)) * 0x00190000;
	if (level > 75) experience += uint32(byte(level + 0xb5)) * 0x005dc000;
	return true;
}

bool applyTrainingSpellGain(byte *resident, uint residentSize, uint16 record,
		uint16 &gained) {
	if (!resident || residentSize < 0x10000 || uint(record) + 0x81 >= residentSize)
		return false;
	const byte classId = resident[record + 0x0f];
	const byte oldSpellLevel = resident[record + 0x23];
	byte adjustedLevel = resident[record + 0x20];
	const bool halfCaster = classId == 1 || classId == 2;
	gained = 1;
	if (halfCaster) {
		adjustedLevel = byte(adjustedLevel - 6);
		if (adjustedLevel > 0xef) adjustedLevel = 0;
		if (resident[record + 0x20] < 6) gained = 0;
	}
	byte factor = oldSpellLevel;
	if (gained) {
		factor = byte((uint16(adjustedLevel) + 1) >> 1);
		if (factor <= oldSpellLevel || factor > 9) { --gained; factor = oldSpellLevel; }
		if (gained && halfCaster && factor > 7) --gained;
	}
	if (!gained) {
		if ((halfCaster ? 8 : 9) <= resident[record + 0x23]) factor = resident[record + 0x20];
	} else {
		resident[record + 0x23] = factor;
		resident[record + 0x72] = factor;
		if (factor < 9) {
			const uint16 row = uint16((classId == 3 || classId == 1 ? 0x2f4c : 0x2f2c) + factor * 4);
			for (uint16 index = 0; index < 4; ++index) {
				byte spell = resident[row + index];
				if (spell == 0x80) continue;
				if (spell > 0x2f) spell -= 0x30;
				resident[uint16(record + 0x51 + (spell >> 3))] |= resident[0x2f28 + (spell & 7)];
			}
		}
	}
	const byte attribute = resident[record + (halfCaster ? 0x11 : 0x12)];
	byte modifier;
	if (!Data::getAttributeModifier(resident, attribute, modifier)) return false;
	if (modifier > 0xf1) modifier = 0;
	const uint16 points = uint16(factor * (uint16(modifier) + 3));
	WRITE_LE_UINT16(resident + record + 0x5a, points);
	WRITE_LE_UINT16(resident + record + 0x58, points);
	return true;
}

bool trainCharacter(byte *resident, uint residentSize, uint16 record, uint32 cost,
		TrainingServices &services) {
	if (!resident || residentSize < 0x10000 || uint(record) + 0x81 >= residentSize)
		return false;
	services.clearTrainingRegion(7);
	const uint32 oldGold = READ_LE_UINT32(resident + record + 0x66);
	const bool canAfford = cost <= oldGold;
	uint16 gainedSpellLevel = 0;
	if (!resident[record + 0x26]) {
		if (!cost) {
			uint32 gold = oldGold + (oldGold >> 1);
			if (gold > 50000) gold = 50000;
			WRITE_LE_UINT32(resident + record + 0x66, gold);
		} else if (!canAfford) {
			services.setTrainingCursor(18, 19); services.writeTrainingString(0x2f96);
			services.setTrainingCursor(18, 20); services.writeTrainingString(0x2fa7);
		}
		if (canAfford) {
			if (cost) WRITE_LE_UINT32(resident + record + 0x66, oldGold - cost);
			if (resident[record + 0x20] != 0xff) ++resident[record + 0x20];
			if (resident[record + 0x71] != 0xff) ++resident[record + 0x71];
			const byte classId = resident[record + 0x0f];
			if ((classId == 6 || classId == 5) && resident[record + 0x1e] && resident[record + 0x1e] != 0xff)
				++resident[record + 0x1e];
			const uint16 townOffset = resident[0x392] * 2;
			const uint16 numerator = uint16(uint32(READ_LE_UINT16(resident + 0x2f18 + classId * 2)) *
				READ_LE_UINT16(resident + 0x2f04 + townOffset));
			const uint16 divisor = READ_LE_UINT16(resident + 0x2f0e + townOffset);
			if (!divisor) return false;
			uint16 remainder = numerator % divisor;
			uint16 hitPoints = numerator / divisor;
			if (classId == 3 || classId == 6 || classId == 5) remainder = 0;
			if (remainder) ++hitPoints;
			byte modifier;
			if (!Data::getAttributeModifier(resident, resident[record + 0x27], modifier)) return false;
			if (modifier > 0xef) modifier = 0;
			hitPoints = uint16(hitPoints + modifier);
			WRITE_LE_UINT16(resident + record + 0x60, uint16(READ_LE_UINT16(resident + record + 0x60) + hitPoints));
			WRITE_LE_UINT16(resident + record + 0x74, uint16(READ_LE_UINT16(resident + record + 0x74) + hitPoints));
			WRITE_LE_UINT16(resident + record + 0x5e, uint16(READ_LE_UINT16(resident + record + 0x5e) + hitPoints));
			if ((classId == 1 || classId == 2 || classId == 3 || classId == 4) &&
				!applyTrainingSpellGain(resident, residentSize, record, gainedSpellLevel)) return false;
			services.setTrainingCursor(20, 19); services.writeTrainingString(0x2fb5); services.writeTrainingNumber(hitPoints);
			services.setTrainingCursor(20, 20); services.writeTrainingString(0x2fc1);
			if (gainedSpellLevel) { services.setTrainingCursor(20, 21); services.writeTrainingString(0x2fcd); }
			services.clearTrainingCells(7, 19, 15, 19); services.setTrainingCursor(7, 19);
			services.writeTrainingGold(READ_LE_UINT32(resident + record + 0x66));
		}
	} else {
		services.setTrainingCursor(18, 19); services.writeTrainingString(0x2f70);
		services.setTrainingCursor(18, 20); services.writeTrainingString(0x2f84);
	}
	return services.advanceTrainingAnimation();
}

} // namespace Game
} // namespace MM2
} // namespace MM
