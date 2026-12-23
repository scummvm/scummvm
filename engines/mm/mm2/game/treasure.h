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

#ifndef MM_MM2_GAME_TREASURE_H
#define MM_MM2_GAME_TREASURE_H

#include "common/scummsys.h"
#include "mm/mm2/game/advancement.h"

namespace MM {
namespace MM2 {
namespace Game {

enum class DoorAction { invalid, move, wall, tooStrong, trap };
enum class LockState { noDoor, unlocked, locked };

DoorAction bashDoor(byte *resident);

LockState inspectDoor(const byte *resident);
enum class SearchReward { none, chest, treasure };

bool canHandleTrap(const byte *member);

bool rollTrapVariant(byte *resident, uint16 &variant);

SearchReward searchReward(const byte *resident);

enum LockResult { kLockOpened, kLockFailed, kTriggeredTrap };

void claimPendingItem(byte *resident);

bool rollChestTrap(byte *resident, byte &quality, byte &trap);

bool tryChestTrap(byte *resident, uint16 record, byte trap, bool &safe);

bool tryDoorLock(byte *resident, uint16 selected, LockResult &result);

uint16 getMapRewardIndex(const byte *resident);

bool giveRewardItem(byte *resident, uint16 pending, TrainingServices &services);

bool shareRewardMoney(byte *resident, uint residentSize, TrainingServices &services);

bool clearPendingTreasure(byte *resident, uint residentSize);

} // namespace Game
} // namespace MM2
} // namespace MM

#endif
