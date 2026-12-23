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

#include "common/algorithm.h"
#include "common/endian.h"
#include "mm/mm2/data/characters.h"
#include "mm/mm2/data/resident.h"
#include "mm/mm2/game/control_puzzle.h"
#include "mm/mm2/utils/random.h"

namespace MM {
namespace MM2 {
namespace Game {

enum { kCipherAlphabet = 0x584e, kEncodedAnswer = 0x58ae };
static const byte kGuardMonsterIds[] = {0xff, 0xe1, 0xc2, 0xc1, 0xe0};
static const char kCipherAnswer[] = "Preamble";

void enterControlRoom(byte *state) {
	Common::fill(state + Data::kEncounterMonsterIds, state + Data::kReserveMonsterId + 1, 0);
}

GuardReply checkGuardPassword(const byte *state, const byte *answer, uint length) {
	static const char password[] = "WAFE      ";
	bool correct = length <= 10;
	for (uint i = 0; i < 10; ++i) {
		byte ch = i < length ? answer[i] : ' ';
		if (ch >= 'a' && ch <= 'z')
			ch -= 'a' - 'A';
		if (ch != password[i])
			correct = false;
	}
	const int16 count = READ_LE_INT16(state + Data::kPartyCount);
	if (count > 8)
		return GuardReply::invalid;
	for (int i = 0; i < count; ++i) {
		const uint16 slot = READ_LE_UINT16(state + Data::kPartyRosterIndices + i * 2);
		if (slot >= 48)
			return GuardReply::invalid;
		if (state[Data::kRoster + slot * Data::kCharacterRecordSize + Data::kProgressFlags] & 0x20)
			return correct ? GuardReply::accepted : GuardReply::rejected;
	}
	return GuardReply::rejected;
}

void ejectControlParty(byte *state) {
	state[Data::kPlayX] = 0;
	state[Data::kPlayY] = 0;
}

void stopCipherClock(byte *state) {
	WRITE_LE_UINT32(state + kCipherTimeRemaining, 0);
}

void setupControlGuards(byte *state) {
	Common::copy(kGuardMonsterIds, kGuardMonsterIds + sizeof(kGuardMonsterIds), state + Data::kEncounterMonsterIds);
	state[Data::kEncounterMode] = Data::kFixedEncounter | Data::kMonstersSurprise;
	Common::fill(state + Data::kEncounterMonsterIds + ARRAYSIZE(kGuardMonsterIds), state + Data::kReserveMonsterId + 1, 0);
}

byte encodeCipherLetter(const byte *state, byte character) {
	if (state[Data::kCharacterClassification + character] & 1)
		return (byte)(state[kCipherAlphabet + character - 'A'] + 'A');
	if (state[Data::kCharacterClassification + character] & 2)
		return (byte)(state[kCipherAlphabet + character - 'a'] + 'a');
	return character;
}

bool shuffleCipher(byte *state) {
	bool used[26] = {};
	ResidentRandom rng(READ_LE_UINT16(state + Data::kRandomSeed));
	for (uint i = 0; i < 26; ++i) {
		uint16 roll;
		do {
			if (!rng.range(1, 26, roll))
				return false;
		} while (used[roll - 1]);
		used[roll - 1] = true;
		state[kCipherAlphabet + i] = (byte)(roll - 1);
	}
	WRITE_LE_UINT16(state + Data::kRandomSeed, rng.seed());
	return true;
}

bool tickCipherClock(byte *state) {
	const uint32 timer = READ_LE_UINT32(state + kCipherTimeRemaining);
	if (!timer)
		return false;
	WRITE_LE_UINT32(state + kCipherTimeRemaining, timer - 75);
	return true;
}

ControlReturn resumeControlRoom(byte *state) {
	switch (state[Data::kPlayExitState]) {
	case kGameCompleted:
		state[Data::kCurrentMapId] = state[Data::kReturnMapId];
		return ControlReturn::inn;
	case kCipherTimeout:
		return ControlReturn::death;
	default:
		return ControlReturn::play;
	}
}

bool awardEndingScore(byte *state, uint32 &score) {
	const int16 count = READ_LE_INT16(state + Data::kPartyCount);
	if (count > 8)
		return false;
	score = 0;
	for (int i = 0; i < count; ++i) {
		const uint16 slot = READ_LE_UINT16(state + Data::kPartyRosterIndices + i * 2);
		if (slot >= 48)
			return false;
		byte *member = state + Data::kRoster + slot * Data::kCharacterRecordSize;
		if (!(member[Data::kProgressFlags] & 8)) {
			member[Data::kProgressFlags] |= 8;
			WRITE_LE_UINT32(member + Data::kExperience, READ_LE_UINT32(member + Data::kExperience) + 50000000U);
		}
		score += READ_LE_UINT32(member + Data::kExperience);
	}
	return true;
}

void leaveControlRoom(byte *state, ControlExit reason) {
	state[Data::kPlayExitState] = reason;
	if (reason != kGuardDefeat)
		stopCipherClock(state);
}

bool matchesCipher(const byte *state, const byte *answer, uint length) {
	bool matched = length == 8;
	for (uint i = 0; matched && i < 8; ++i) {
		byte value = answer[i], expectedValue = state[kEncodedAnswer + i];
		if (value >= 'a' && value <= 'z')
			value -= 'a' - 'A';
		if (expectedValue >= 'a' && expectedValue <= 'z')
			expectedValue -= 'a' - 'A';
		if (value != expectedValue)
			matched = false;
	}
	return matched;
}

void startCipherClock(byte *state) {
	for (uint i = 0; i < 8; ++i)
		state[kEncodedAnswer + i] = encodeCipherLetter(state, (byte)kCipherAnswer[i]);
	state[kEncodedAnswer + 8] = 0;
	WRITE_LE_UINT32(state + kCipherTimeRemaining, 900000);
}

} // namespace Game
} // namespace MM2
} // namespace MM
