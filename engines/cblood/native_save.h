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
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 *
 */

#ifndef CBLOOD_NATIVE_SAVE_H
#define CBLOOD_NATIVE_SAVE_H

#include "cblood/native_clock.h"
#include "cblood/upcom_data.h"
#include <cstring>

namespace CBlood {
namespace NativeSave {

enum {
	kFileSize = 0x1000,
	kSelectedOffset = 0x18,
	kSelectedSize = 4,
	kPackedOffset = 0x1c,
	kPackedSize = Dialogue::kPackedBytes,
	kRuntimeOffset = 0x11c,
	kRuntimeSize = 0x3ac,
	kFlightOffset = kRuntimeOffset + kRuntimeSize,
	kClockOffset = 0x13,
	kClockSize = NativeClock::kPacketSize
};

enum RuntimeField {
	kCredit = 0,
	kClockReply = 4,
	kClockReady = kClockReply + NativeClock::kReplyReady,
	kElapsed = kClockReply + NativeClock::kElapsed,
	kDeadline = 0x0a,
	kTremor = 0x0c,
	kWordStatus = 0x1a,
	kDestroyedCount = 0x9a,
	kLocation = 0x9c,
	kAlien = 0x9e,
	kAlienState = 0xa0,
	kPassenger = 0xa2,
	kAlienPlanets = 0xa4,
	kDestroyedPlanets = 0x1a4,
	kDestroyCursor = 0x2a4,
	kVisitScan = 0x2a6,
	kVisitCursor = 0x2a8,
	kVisits = 0x2aa,
	kAlienRewrite = 0x3aa
};

class Runtime {
public:
	explicit Runtime(const byte *data) : _data(data) {}

	uint16 word(RuntimeField field) const { return READ_BE_UINT16(_data + field); }
	const byte *savedTime() const { return _data + kClockOffset + NativeClock::kTime; }
	const byte *wordStatus() const { return _data + kWordStatus; }

	bool valid() const {
		uint32 milliseconds;
		return NativeClock::decodeTime(savedTime(), milliseconds) &&
				validAlien(kAlien) && validAlien(kPassenger) && validAlien(kAlienRewrite) &&
				word(kDestroyCursor) <= kDestroyCursor - kDestroyedPlanets - sizeof(uint16) &&
				word(kVisitCursor) <= kAlienRewrite - kVisits - sizeof(uint16);
	}

private:
	bool validAlien(RuntimeField field) const {
		const uint16 offset = word(field);
		return (int16)offset < 0 || Alien::validOffset(offset);
	}

	const byte *_data;
};

enum Direction {
	kInitialize,
	kStore,
	kRestore
};

template<class State>
void syncRuntime(State &state, Direction direction) {
	byte *runtime = state.nativeSaveState;
	auto syncWord = [runtime, direction](RuntimeField field, uint16 &value) {
		if (direction == kStore)
			WRITE_BE_UINT16(runtime + field, value);
		else
			value = READ_BE_UINT16(runtime + field);
	};
	auto syncTable = [runtime, direction](RuntimeField field, byte *table, uint size) {
		if (direction == kStore)
			memcpy(runtime + field, table, size);
		else
			memcpy(table, runtime + field, size);
	};

	if (direction != kInitialize) {
		syncWord(kCredit, state.disintegrationCredit);
		syncWord(kDeadline, state.bloodDeadline);
		syncWord(kTremor, state.forceHandTremor);
		syncWord(kLocation, state.currentPlanet);
		syncWord(kAlien, state.alienOffset);
		syncWord(kAlienState, state.alienState);
		syncWord(kAlienRewrite, state.alienRewrite);
	}

	syncWord(kDestroyedCount, state.destroyedCount);
	syncWord(kPassenger, state.carriedAlienOffset);
	syncTable(kAlienPlanets, state.alienPlanets, sizeof(state.alienPlanets));
	syncTable(kDestroyedPlanets, state.destroyedCoords, sizeof(state.destroyedCoords));
	syncWord(kDestroyCursor, state.destroyWriteOffset);
	syncWord(kVisitScan, state.oorxxVisitScan);
	syncWord(kVisitCursor, state.oorxxVisitOffset);
	syncTable(kVisits, state.visitedPlanets, sizeof(state.visitedPlanets));
}

enum LoadResult {
	kInvalidRead,
	kLoaded
};

inline bool isSave(uint16 elapsed) {
	const uint16 kFirstSaveTick = 500;
	return elapsed >= kFirstSaveTick;
}

inline void prepare(byte *workspace, const byte *selected, const byte *packed, byte *runtime, const byte *clock) {
	memcpy(workspace + kSelectedOffset, selected, kSelectedSize);
	memcpy(workspace + kPackedOffset, packed, kPackedSize);
	memcpy(runtime + kClockOffset, clock, kClockSize);
	memcpy(workspace + kRuntimeOffset, runtime, kRuntimeSize);
}

inline LoadResult restore(
		const byte *workspace, uint32 readCount, bool readFailed, byte *selected, byte *packed, byte *runtime) {
	if (readFailed || readCount != kFileSize)
		return kInvalidRead;

	memcpy(selected, workspace + kSelectedOffset, kSelectedSize);
	memcpy(packed, workspace + kPackedOffset, kPackedSize);
	memcpy(runtime, workspace + kRuntimeOffset, kRuntimeSize);

	return kLoaded;
}

} // namespace NativeSave
} // namespace CBlood

#endif
