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

#ifndef MM_MM2_GAME_COMBAT_SPELLS_H
#define MM_MM2_GAME_COMBAT_SPELLS_H

#include "common/scummsys.h"

namespace MM {
namespace MM2 {
namespace Game {

struct CombatSpellEffect {
	bool selectMonster = true;
	bool rearOnly = false;
	bool areaReserve = false;
	byte count = 1;
	byte kind = 0;
	byte sides = 0;
	byte bonus = 0;
	byte status = 0;
	uint16 fixedDamage = 0;
	uint16 randomLow = 0;
	uint16 randomHigh = 0;
	uint16 randomBonus = 0;
};

bool getCombatSpellEffect(uint16 spellId, CombatSpellEffect &effect);

bool applyCombatSpell(byte *resident, uint size, const byte *character, uint characterSize,
		uint16 spellId, bool &succeeded);

} // namespace Game
} // namespace MM2
} // namespace MM

#endif
