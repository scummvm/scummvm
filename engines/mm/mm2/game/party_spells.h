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

#ifndef MM_MM2_GAME_PARTY_SPELLS_H
#define MM_MM2_GAME_PARTY_SPELLS_H

#include "common/scummsys.h"

namespace MM {
namespace MM2 {
namespace Game {

bool awakenSpellParty(byte *resident, uint size);

bool setSpellProtection(byte *resident, uint size, const byte *character, uint characterSize, uint16 spellId);

bool applyCast1Status(byte *resident, uint size, byte *character, uint characterSize,
		uint16 spellId, bool &succeeded);

bool healSpellTarget(byte *resident, uint size, byte target, uint16 amount, bool &healed);

bool rollSpellHealing(byte *resident, uint size, byte levels, uint16 &amount);

bool raiseSpellTarget(byte *resident, uint size, byte target, bool &raised);

bool cureSpellTarget(byte *resident, uint size, byte target, uint16 spellId, bool &cured);

} // namespace Game
} // namespace MM2
} // namespace MM

#endif
