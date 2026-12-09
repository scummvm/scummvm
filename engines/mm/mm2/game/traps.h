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

#ifndef MM_MM2_GAME_TRAPS_H
#define MM_MM2_GAME_TRAPS_H

#include "common/scummsys.h"
#include "mm/mm2/game/treasure.h"

namespace MM {
namespace MM2 {
namespace Game {

class TrapServices : public RewardServices {
public:
	virtual bool selectTrapMember(uint16 &member) = 0;
	virtual void redrawTrapStatus() = 0;
	virtual void drawTrapMessage(uint16 offset) = 0;
	virtual bool waitTrapKey(uint16 count) = 0;
	virtual bool waitTrapTicks(uint16 ticks) = 0;
	virtual bool drawTrapFrame(uint16 frame, uint16 x, uint16 y) = 0;
};

bool applyTrapDamage(byte *resident, uint residentSize, uint16 member, byte resistance);

bool applyPartyTrapDamage(byte *resident, uint residentSize, byte variant, uint16 triggeringMember);
bool applyPartyTrap(byte *resident, uint residentSize, byte variant, uint16 triggeringMember, TrapServices &services);

} // namespace Game
} // namespace MM2
} // namespace MM

#endif
