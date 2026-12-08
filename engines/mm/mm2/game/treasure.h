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

#ifndef MM_MM2_GAME_TREASURE_H
#define MM_MM2_GAME_TREASURE_H

#include "common/scummsys.h"
#include "mm/mm2/game/advancement.h"

namespace MM {
namespace MM2 {
namespace Game {

class RewardServices : public TrainingServices {
public:
	virtual void playRewardSound(uint16 effect) = 0;
};

uint16 getMapRewardIndex(const byte *resident);

bool givePendingRewards(byte *resident, uint residentSize, RewardServices &services);

bool clearPendingTreasure(byte *resident, uint residentSize);

} // namespace Game
} // namespace MM2
} // namespace MM

#endif
