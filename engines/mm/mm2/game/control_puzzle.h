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

/**
 * Resident offset of the little-endian 32-bit cipher countdown in milliseconds.
 */
enum {
	kCipherTimeRemaining = 0x436 ///< Milliseconds remaining, initially 900000 for a fifteen-minute challenge.
};

/**
 * Clear active and reserve monster IDs before checking admission to the Control Room.
 */
void enterControlRoom(byte *state);

/**
 * Prepare the five fixed guards with monster surprise and clear unused encounter slots.
 */
void setupControlGuards(byte *state);

/**
 * Result of checking the password at the entrance to the Control Room.
 */
enum class GuardReply {
	accepted, ///< The password matches.
	rejected, ///< The guards rejected the password.
	invalid   ///< The supplied data could not be checked.
};

/**
 * Compare a case-insensitive, space-padded answer and require a party member with the guard
 * progress flag. Distinguish rejection from invalid roster data.
 */
GuardReply checkGuardPassword(const byte *state, const byte *answer, uint length);

/**
 * Send the party to cell (0, 0) without changing the map.
 */
void ejectControlParty(byte *state);

/**
 * Substitute an alphabetic character using the current puzzle alphabet, retaining case and
 * leaving nonletters unchanged.
 */
byte encodeCipherLetter(const byte *state, byte character);

/**
 * Draw a random permutation of the 26 puzzle letters and store the updated resident seed on success.
 */
bool shuffleCipher(byte *state);

/**
 * Set the remaining puzzle time to zero.
 */
void stopCipherClock(byte *state);

/**
 * Where play resumes after leaving the Control Room.
 */
enum class ControlReturn {
	play, ///< Resume exploration.
	inn,  ///< Return to the inn.
	death ///< Run party death recovery.
};

/**
 * Route completion to the inn on the return map, timeout to death and other outcomes back to play.
 */
ControlReturn resumeControlRoom(byte *state);

/**
 * Reason recorded on leaving the Control Room, used when resolving the return to play.
 */
enum ControlExit {
	kGuardDefeat = 1, ///< The guards defeated the party.
	kGameCompleted,   ///< The cipher challenge was completed.
	kCipherTimeout    ///< The countdown expired before completion.
};

/**
 * Grant each uncredited member the one-time completion bonus and sum the resulting experience
 * totals into score. Reject invalid party records.
 */
bool awardEndingScore(byte *state, uint32 &score);

/**
 * Store the exit reason and stop the puzzle clock unless the guards defeated the party.
 */
void leaveControlRoom(byte *state, ControlExit reason);

/**
 * Check the eight-byte response against the stored puzzle answer without regard to letter case.
 */
bool matchesCipher(const byte *state, const byte *answer, uint length);

/**
 * Prepare the encoded answer using the current alphabet and initialize the countdown to 900000.
 */
void startCipherClock(byte *state);

/**
 * Subtract 75 from a running countdown. Return false only if the clock was already at zero.
 */
bool tickCipherClock(byte *state);

} // namespace Game
} // namespace MM2
} // namespace MM

#endif
