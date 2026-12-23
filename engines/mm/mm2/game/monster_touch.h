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

enum MonsterTouchEffect {
	kTouchNone, kTouchStealGold, kTouchStealGems, kTouchPoison,
	kTouchDisease, kTouchSleep, kTouchCurse, kTouchSilence,
	kTouchParalyze, kTouchKnockUnconscious, kTouchKill, kTouchPetrify,
	kTouchEradicate, kTouchDestroyItem, kTouchDestroyBackpack, kTouchStealFood,
	kTouchStealAllFood, kTouchStealAllGold, kTouchStealAllGems, kTouchStealValuables,
	kTouchAgeOneYear, kTouchAgeFiveYears, kTouchDrainTwoStatPoints, kTouchHalveStats,
	kTouchDrainRandomStat, kTouchDrainTwoLevels, kTouchHalveLevel, kTouchDrainExperience,
	kTouchScrambleItems, kTouchDrainSpellPoints, kTouchAssassinate, kTouchRandom
};

bool checkCombatMonsterTouch(byte *resident, uint residentSize, uint16 character, bool &touch);

bool resolveStatusTouch(byte *resident, uint residentSize, uint16 character, bool &applied);

bool resolveTheftTouch(byte *resident, uint residentSize, uint16 character, bool &applied);

bool resolveDrainTouch(byte *resident, uint residentSize, uint16 character, bool &applied);

bool resolveItemTouch(byte *resident, uint residentSize, uint16 character, bool &applied);

} // namespace Game
} // namespace MM2
} // namespace MM

#endif
