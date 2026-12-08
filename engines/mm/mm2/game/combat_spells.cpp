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

#include "mm/mm2/game/combat_spells.h"
#include "common/endian.h"

namespace MM {
namespace MM2 {
namespace Game {

bool getCombatSpellEffect(uint16 spellId, CombatSpellEffect &effect) {
	effect = CombatSpellEffect();
	switch (spellId) {
	case 2: effect.sides = 5; effect.bonus = 1; break;
	case 3: effect.randomLow = 1; effect.randomHigh = 5; effect.randomBonus = 3; effect.kind = 1; break;
	case 6: effect.status = 4; effect.kind = 5; effect.count = 0; break;
	case 8: effect.randomLow = 1; effect.randomHigh = 9; effect.randomBonus = 7; effect.kind = 2; break;
	case 9: break;
	case 14: effect.sides = 5; effect.bonus = 3; effect.kind = 4; break;
	case 17: effect.sides = 5; effect.bonus = 1; effect.kind = 2; effect.count = 4; break;
	case 18: effect.status = 5; effect.kind = 6; effect.count = 0; effect.rearOnly = true; break;
	case 20: effect.bonus = 6; effect.kind = 3; break;
	case 21: effect.status = 6; effect.count = 5; break;
	case 22: effect.sides = 5; effect.bonus = 1; effect.kind = 1; effect.count = 6; effect.rearOnly = true; break;
	case 26: effect.fixedDamage = 100; effect.rearOnly = true; break;
	case 27: effect.status = 8; effect.count = 3; effect.kind = 6; break;
	case 28: effect.sides = 7; effect.bonus = 1; effect.count = 10; break;
	case 31: effect.status = 9; effect.count = 3; break;
	case 33: effect.bonus = 10; effect.kind = 3; effect.count = 3; effect.rearOnly = true; break;
	case 35: effect.bonus = 20; effect.kind = 2; break;
	case 36: effect.sides = 11; effect.bonus = 1; effect.count = 10; effect.selectMonster = false; break;
	case 39: effect.status = 0xff; effect.count = 10; effect.selectMonster = false; break;
	case 40: effect.sides = 21; effect.bonus = 19; effect.kind = 1; break;
	case 41: effect.sides = 9; effect.bonus = 7; effect.count = 10; effect.kind = 2; effect.selectMonster = false; break;
	case 42: effect.randomLow = 1; effect.randomHigh = 21; effect.randomBonus = 24; effect.selectMonster = false; effect.areaReserve = true; break;
	case 44: effect.fixedDamage = 1000; break;
	case 45: effect.sides = 16; effect.bonus = 4; effect.count = 10; effect.kind = 1; effect.selectMonster = false; break;
	case 46: effect.randomLow = 1; effect.randomHigh = 161; effect.randomBonus = 39; effect.selectMonster = false; effect.areaReserve = true; break;
	case 48: effect.status = 3; effect.kind = 6; effect.count = 10; effect.selectMonster = false; break;
	case 58: effect.randomLow = 1; effect.randomHigh = 12; effect.randomBonus = 3; break;
	case 60: effect.status = 1; effect.kind = 6; effect.count = 0; break;
	case 61: effect.status = 2; effect.count = 10; effect.selectMonster = false; break;
	case 62: effect.fixedDamage = 25; effect.count = 5; effect.kind = 3; effect.rearOnly = true; break;
	case 65: effect.status = 5; effect.count = 5; effect.kind = 6; break;
	case 68: effect.randomLow = 1; effect.randomHigh = 49; effect.randomBonus = 11; effect.count = 3; effect.kind = 4; effect.rearOnly = true; break;
	case 74: effect.status = 7; break;
	case 75: effect.randomLow = 1; effect.randomHigh = 33; effect.randomBonus = 7; effect.count = 10; effect.selectMonster = false; break;
	case 77: effect.status = 5; effect.count = 10; effect.kind = 6; effect.selectMonster = false; break;
	case 82: effect.status = 7; effect.kind = 3; break;
	case 84: effect.status = 7; effect.kind = 4; break;
	case 85: effect.randomLow = 255; effect.randomHigh = 400; effect.kind = 1; break;
	case 86: effect.randomLow = 1; effect.randomHigh = 91; effect.randomBonus = 9; effect.count = 10; effect.selectMonster = false; break;
	case 88: effect.status = 7; effect.kind = 1; break;
	case 90: effect.count = 2; break;
	default: return false;
	}
	return true;
}

bool applyCombatSpell(byte *resident, uint size, const byte *character, uint characterSize,
		uint16 spellId, bool &succeeded) {
	if (!resident || size < 0x10000 || !character || characterSize < 0x72)
		return false;
	succeeded = true;
	uint16 counter = 0;
	switch (spellId) {
	case 16: counter = 0x3e4; break;
	case 24: counter = 0x3e5; break;
	case 43: counter = 0x3e6; break;
	case 50: counter = 0x3e3; break;
	case 25:
		if (resident[0x59a0] & 8) succeeded = false;
		else ++resident[0x9fc8];
		return true;
	case 32:
		if (resident[0x59a0] & 1) succeeded = false;
		else ++resident[0x9fc4];
		return true;
	case 73:
		resident[0x3e7] = byte(resident[0x3e7] + (character[0x71] >> 1));
		return true;
	default:
		return false;
	}
	if (resident[counter] != 0xff) ++resident[counter];
	return true;
}

} // namespace Game
} // namespace MM2
} // namespace MM
