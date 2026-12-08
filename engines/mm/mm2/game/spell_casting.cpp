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

#include "mm/mm2/game/spell_casting.h"
#include "common/endian.h"

namespace MM {
namespace MM2 {
namespace Game {

bool getKnownSpellId(const byte *character, uint size, byte level, byte number, uint16 &spellId) {
	static const byte bases[] = {0, 7, 14, 20, 26, 31, 36, 40, 44};
	static const byte counts[] = {7, 7, 6, 6, 5, 5, 4, 4, 4};
	if (!character || size < 0x73 || level == 0 || level > 9 || number == 0 || number > counts[level - 1])
		return false;
	const byte index = bases[level - 1] + number - 1;
	if (!(character[0x51 + index / 8] & (1 << (index % 8))))
		return false;
	spellId = index + ((character[0x0f] == 2 || character[0x0f] == 4) ? 0 : 48);
	return true;
}

uint16 computeSpellPointCost(byte encoding, byte currentLevel, byte effectiveLevel, uint16 spellId) {
	const uint16 fixedCost = encoding & 0x0f;
	if (fixedCost)
		return fixedCost;
	const uint16 multiplier = (encoding & 0x30) >> 4;
	if (multiplier)
		return currentLevel * multiplier;
	if (effectiveLevel > 10 && spellId != 42 && spellId != 46)
		effectiveLevel = 10;
	return ((encoding & 0x40) ? 10 : 8) + effectiveLevel;
}

bool checkSpellRequirements(byte *resident, uint residentSize, const byte *character, uint characterSize,
		const byte *metadata, uint16 spellId, bool ceiling, byte &error) {
	if (!resident || residentSize < 0x10000 || !character || characterSize < 0x73 || !metadata)
		return false;
	error = 0;
	const uint16 pointCost = computeSpellPointCost(metadata[1], character[0x71], resident[0x508], spellId);
	WRITE_LE_UINT16(resident + 0x9e0c, pointCost);
	const byte restriction = metadata[0] >> 6;
	if (restriction == 3)
		return false;
	if (restriction == 1 && resident[0x3ce] != 2) {
		error = 3;
		return false;
	}
	if (restriction == 2 && resident[0x3ce] == 2) {
		error = 2;
		return false;
	}
	if ((metadata[1] & 0x80) && resident[0x39d] != 1 && ceiling) {
		error = 4;
		return false;
	}
	uint16 gemCost = metadata[0] & 0x3f;
	if (gemCost > 50)
		gemCost = 100;
	WRITE_LE_UINT16(resident + 0x9e46, gemCost);
	if (gemCost > READ_LE_UINT16(character + 0x5c)) {
		error = 5;
		return false;
	}
	if (pointCost > READ_LE_UINT16(character + 0x58)) {
		error = 6;
		return false;
	}
	return true;
}

bool applySpellCosts(byte *resident, uint residentSize, byte *character, uint characterSize) {
	if (!resident || residentSize < 0x10000 || !character || characterSize < 0x5e)
		return false;
	const uint16 gems = READ_LE_UINT16(character + 0x5c);
	const uint16 points = READ_LE_UINT16(character + 0x58);
	const uint16 gemCost = READ_LE_UINT16(resident + 0x9e46);
	const uint16 pointCost = READ_LE_UINT16(resident + 0x9e0c);
	WRITE_LE_UINT16(character + 0x5c, uint16(gems - gemCost));
	if (pointCost <= points)
		WRITE_LE_UINT16(character + 0x58, points - pointCost);
	WRITE_LE_UINT16(resident + 0x9e0c, 0);
	WRITE_LE_UINT16(resident + 0x9e46, 0);
	if (!resident[0x395])
		resident[0x397] = 1;
	return true;
}

} // namespace Game
} // namespace MM2
} // namespace MM
