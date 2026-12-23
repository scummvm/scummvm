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

#ifndef MM_MM2_GAME_CONTROL_PUZZLE_H
#define MM_MM2_GAME_CONTROL_PUZZLE_H

#include "common/scummsys.h"

namespace MM {
namespace MM2 {
namespace Game {

enum { kCipherTimeRemaining = 0x436 };

void enterControlRoom(byte *state);

void setupControlGuards(byte *state);
enum class GuardReply { accepted, rejected, invalid };

GuardReply checkGuardPassword(const byte *state, const byte *answer, uint length);

void ejectControlParty(byte *state);

byte encodeCipherLetter(const byte *state, byte character);

bool shuffleCipher(byte *state);

void stopCipherClock(byte *state);
enum class ControlReturn { play, inn, death };

ControlReturn resumeControlRoom(byte *state);

enum ControlExit { kGuardDefeat = 1, kGameCompleted, kCipherTimeout };

bool awardEndingScore(byte *state, uint32 &score);

void leaveControlRoom(byte *state, ControlExit reason);

bool matchesCipher(const byte *state, const byte *answer, uint length);

void startCipherClock(byte *state);

bool tickCipherClock(byte *state);

} // namespace Game
} // namespace MM2
} // namespace MM

#endif
