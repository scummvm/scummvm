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

/**
 * Result of bashing the obstacle ahead, including movement and trap handling.
 */
enum class DoorAction {
	invalid,   ///< No valid bash operation.
	move,      ///< Proceed through the opening.
	wall,      ///< A wall blocks the attempt.
	tooStrong, ///< The party failed to force the door.
	trap       ///< Resolve the door trap.
};

/**
 * Whether a door is present and requires picking.
 */
enum class LockState {
	noDoor,   ///< No door in front of the party.
	unlocked, ///< The door does not need picking.
	locked    ///< A lock picking attempt is required.
};

/**
 * Test the facing barrier, party might and trap rolls. A successful forced opening updates
 * both copies of the tile flags and requests movement.
 */
DoorAction bashDoor(byte *resident);

/**
 * Inspect the facing wall and cell flags without attempting to open a lock.
 */
LockState inspectDoor(const byte *resident);

/**
 * Distinguishes treasure ready to collect from a chest that must first be opened.
 */
enum class SearchReward {
	none,    ///< Nothing to collect.
	chest,   ///< Present the chest choices before awarding treasure.
	treasure ///< Collect the reward without a chest prompt.
};

/**
 * Return whether the character is awake, mobile, conscious and free of terminal conditions.
 */
bool canHandleTrap(const byte *member);

/**
 * Advance the resident generator and reduce a roll from 1 to 100 to one of four trap variants.
 */
bool rollTrapVariant(byte *resident, uint16 &variant);

/**
 * Distinguish an empty search from loose treasure or a chest using the pending money, items
 * and treasure marker.
 */
SearchReward searchReward(const byte *resident);

/**
 * Whether picking the lock succeeded, failed harmlessly or set off a trap.
 */
enum LockResult {
	kLockOpened,   ///< The door was unlocked.
	kLockFailed,   ///< The lock held without triggering a trap.
	kTriggeredTrap ///< Resolve trap damage after the attempt.
};

/**
 * Turn a direct treasure ID into the first pending item. Marker 0xff preserves prepared loot.
 * Clear the marker in either case.
 */
void claimPendingItem(byte *resident);

/**
 * Derive chest quality from pending money and item bonuses. For quality below four, roll
 * separately for the trap; zero means untrapped.
 */
bool rollChestTrap(byte *resident, byte &quality, byte &trap);

/**
 * Test the character at the resident record offset against the trap. Return roll success and
 * report safe passage separately in safe.
 */
bool tryChestTrap(byte *resident, uint16 record, byte trap, bool &safe);

/**
 * Try the selected party member's thievery, updating both tile flag copies on success. Report
 * a failed pick or triggered trap in result.
 */
bool tryDoorLock(byte *resident, uint16 selected, LockResult &result);

/**
 * Map the current map type to one of five chest name and trap message groups.
 */
uint16 getMapRewardIndex(const byte *resident);

/**
 * Move one of three rewards to the first free backpack slot and print the find. Full packs
 * leave the item pending for a later search.
 */
bool giveRewardItem(byte *resident, uint16 pending, TrainingServices &services);

/**
 * Divide gold among regular adventurers and gems among all members, discarding remainders.
 * Clear the money counters and display each share.
 */
bool shareRewardMoney(byte *resident, uint residentSize, TrainingServices &services);

/**
 * Clear pending gold, gems and all three item, attribute and charge slots. Reject an
 * undersized resident buffer.
 */
bool clearPendingTreasure(byte *resident, uint residentSize);

} // namespace Game
} // namespace MM2
} // namespace MM

#endif
