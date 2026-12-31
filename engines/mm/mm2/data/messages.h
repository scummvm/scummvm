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

#ifndef MM_MM2_DATA_MESSAGES_H
#define MM_MM2_DATA_MESSAGES_H

namespace MM {
namespace MM2 {
namespace Data {

extern const char kEscapePrompt[];                 ///< Hint for returning to the previous screen with Escape.
extern const char kContinuePrompt[];               ///< Hint for acknowledging a message with Space.
extern const char kSearchPrompt[];                 ///< Heading shown while searching a tile.
extern const char *const kTrainingGreetings[5][4]; ///< Training hall welcome text by town and line.
extern const char *const kChestNames[5][8];        ///< Chest descriptions by map reward group and zero-based quality.
extern const char *const kTrapMessages[5][4][2];   ///< Trap text by map reward group, variant and line.

extern const char *const kInnGreetings[5][4];       ///< Inn welcome text by town and line.
extern const char *const kQuestGreetings[2][4];     ///< Opening lines for each quest lord.
extern const char *const kFinalQuests[2][4];        ///< Final assignment text by quest lord and line.
extern const char *const kQuestFarewells[2][2];     ///< Closing lines for each quest lord.
extern const char *const kQuestDifficultyPrompt[3]; ///< Lines introducing the quest difficulty choices.
extern const char *const kQuestRanks[4];            ///< Rank labels in difficulty selection order.
extern const char *const kQuestReminder[2];         ///< Lines shown when the previous assignment is still outstanding.
extern const char *const kQuestReward[4];           ///< Lines shown when a quest lord grants a reward.
extern const char *const kDetoxGreeting[4];         ///< Opening lines for the detox service.

} // namespace Data
} // namespace MM2
} // namespace MM

#endif
