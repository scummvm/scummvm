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

#ifndef MM_MM2_GAME_MONSTER_TOUCH_H
#define MM_MM2_GAME_MONSTER_TOUCH_H

#include "common/scummsys.h"

namespace MM {
namespace MM2 {
namespace Game {

/**
 * Effect code supplied by the attacking monster. Several effects share a message but
 * change different fields.
 */
enum MonsterTouchEffect {
	kTouchNone,               ///< No additional touch effect.
	kTouchStealGold,          ///< Attempt to take some gold.
	kTouchStealGems,          ///< Attempt to take some gems.
	kTouchPoison,             ///< Test for poisoning.
	kTouchDisease,            ///< Test for disease.
	kTouchSleep,              ///< Test for sleep.
	kTouchCurse,              ///< Test for a curse.
	kTouchSilence,            ///< Test for silence.
	kTouchParalyze,           ///< Test for paralysis.
	kTouchKnockUnconscious,   ///< Test for unconsciousness.
	kTouchKill,               ///< Set the death code.
	kTouchPetrify,            ///< Replace the condition with petrification.
	kTouchEradicate,          ///< Replace the condition with eradication.
	kTouchDestroyItem,        ///< Remove the first occupied backpack entry and compact the slots.
	kTouchDestroyBackpack,    ///< Clear all six backpack entries and their attributes and charges.
	kTouchStealFood,          ///< Attempt to take some food.
	kTouchStealAllFood,       ///< Attempt to take all food.
	kTouchStealAllGold,       ///< Attempt to take all gold.
	kTouchStealAllGems,       ///< Attempt to take all gems.
	kTouchStealValuables,     ///< Attempt to take all food, gems and gold in that order.
	kTouchAgeOneYear,         ///< Add one year of age.
	kTouchAgeFiveYears,       ///< Add five years of age.
	kTouchDrainTwoStatPoints, ///< Deduct two points from each affected current attribute.
	kTouchHalveStats,         ///< Deduct half of each affected current attribute.
	kTouchDrainRandomStat,    ///< Reduce a randomly selected base attribute by one.
	kTouchDrainTwoLevels,     ///< Reduce current level by two.
	kTouchHalveLevel,         ///< Drain half the current level, at least one.
	kTouchDrainExperience,    ///< Subtract the rolled loss without going below zero experience.
	kTouchScrambleItems,      ///< Replace backpack IDs below 0xd0 with random items, leaving empty slots alone.
	kTouchDrainSpellPoints,   ///< Test energy resistance before draining all spell points.
	kTouchAssassinate,        ///< Test thievery before reducing hit points to zero and inflicting unconsciousness.
	kTouchRandom              ///< Roll a concrete touch effect before applying it.
};

/**
 * Check attack range, target condition, touch chance and saving throw. Resolve a random effect
 * in place and report whether to apply a touch.
 */
bool checkCombatMonsterTouch(byte *resident, uint residentSize, uint16 character, bool &touch);

/**
 * Resolve a condition, spell drain or assassination at the supplied character offset. A
 * successful assassination zeroes hit points and can cause unconsciousness.
 */
bool resolveStatusTouch(byte *resident, uint residentSize, uint16 character, bool &applied);

/**
 * Test theft resistance and remove the selected supplies or valuables, excluding hirelings'
 * gold. Report the touch result separately from processing success.
 */
bool resolveTheftTouch(byte *resident, uint residentSize, uint16 character, bool &applied);

/**
 * Apply the selected aging, attribute, level or experience drain and return its resident
 * result in applied.
 */
bool resolveDrainTouch(byte *resident, uint residentSize, uint16 character, bool &applied);

/**
 * Test thievery before destroying or scrambling backpack contents. Report a resisted touch
 * through applied rather than a processing failure.
 */
bool resolveItemTouch(byte *resident, uint residentSize, uint16 character, bool &applied);

} // namespace Game
} // namespace MM2
} // namespace MM

#endif
