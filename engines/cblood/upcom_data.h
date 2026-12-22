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

#ifndef CBLOOD_UPCOM_DATA_H
#define CBLOOD_UPCOM_DATA_H

#include "cblood/atari_layout.h"
#include "common/endian.h"

namespace CBlood {

namespace Alien {

enum {
	kRaces = 16,
	kPerRace = 4,
	kCount = kRaces * kPerRace,
	kTarget = sizeof(uint16),
	kRecordSize = 2 * sizeof(uint16),
	kTableSize = kCount * kRecordSize,
	kLastOffset = kTableSize - kRecordSize,
	kNone = 0xffff,
	kDestroyed = 0x8000,
	kCoordinate = 0x7fff
};

enum Field {
	kAlive,
	kNotLostWithPlanet,
	kAtTarget,
	kPresent,
	kDynamicTerrain,
	kFlagCount
};

inline bool validOffset(uint16 offset) {
	return offset <= kLastOffset && offset % kRecordSize == 0;
}

inline uint index(uint16 offset) {
	return offset / kRecordSize;
}

inline uint race(uint16 offset) {
	return index(offset) / kPerRace;
}

inline uint16 flagBit(uint16 offset, Field field) {
	const uint kFirstAlienBit = 100;
	return (uint16)(kFirstAlienBit + index(offset) * kFlagCount + field);
}

constexpr uint mask(Field field) {
	return 1u << field;
}

} // namespace Alien

struct PlanetLocation {
	explicit PlanetLocation(uint16 value) : packed(value) {}

	byte x() const { return (byte)packed; }
	byte y() const { return (packed >> 8) & 0x7f; }
	bool destroyed() const { return (packed & Alien::kDestroyed) != 0; }
	uint16 coordinates() const { return packed & Alien::kCoordinate; }

	uint16 packed;
};

class AlienTable {
public:
	explicit AlienTable(byte *records) : _records(records) {}

	PlanetLocation location(uint16 offset) const {
		return PlanetLocation(READ_BE_UINT16(_records + offset));
	}

	uint16 target(uint16 offset) const {
		return READ_BE_UINT16(_records + offset + Alien::kTarget);
	}

	void moveTo(uint16 offset, uint16 planet) {
		WRITE_BE_UINT16(_records + offset, planet);
	}

	void setHome(uint16 offset, uint16 planet) {
		moveTo(offset, planet);
		WRITE_BE_UINT16(_records + offset + Alien::kTarget, planet);
	}

	void markDestroyed(uint16 offset) {
		moveTo(offset, location(offset).packed | Alien::kDestroyed);
	}

private:
	byte *_records;
};

namespace Dialogue {

enum {
	kBaseAddress = Atari::kDialogueBase,
	kGermanWords = 0,
	kFrenchWords = 0x790,
	kActiveWords = 0xf30,
	kWordStride = 16,
	kWordLength = 13,
	kLanguageBytes = 1920,
	kWordTableEnd = kActiveWords + kLanguageBytes + kWordStride,
	kFlags = 0x1730,
	kAlienStateBytes = 64,
	kTransferBytes = 128,
	kPackedBytes = 256,
	kTargetOffset = kPackedBytes - sizeof(uint16),
	kRaceTable = kFlags + kPackedBytes,
	kRaceStride = 32,
	kScripts = kRaceTable + Alien::kRaces * kRaceStride
};

static const uint32 kWordTerminator = 0xc02f0000;

enum RecordKind {
	kSentence = 0,
	kAssignment = 0x40,
	kCondition = 0x80,
	kTimeAtLeast = 0xa0,
	kEnd = 0xff
};

enum {
	kRecordHeader = 2,
	kLengthMask = 0x1f,
	kKindMask = 0xe0,
	kVisited = 0x80,
	kFirstWord = 4,
	kOperandSize = 2
};

struct Record {
	byte kind;
	byte length;

	explicit Record(byte header) : kind(header & kKindMask), length(header & kLengthMask) {}

	bool fits(uint offset, uint size) const {
		return offset < size && (uint)(kRecordHeader + length) <= size - offset;
	}

	uint next(uint offset) const { return offset + kRecordHeader + length; }
};

inline uint tokenLength(byte token) {
	return token < kFirstWord ? 1 + kOperandSize : 1;
}

enum Flag {
	kFirstSpeaker = 1,
	kGrantsExtraHour = 5,
	kAllowTeleport = 6,
	kOptionalBranch = 7,
	kRandomBranch = 9,
	kNoPlanetsLost = 40,
	kEndingTransfer = 999
};

class Flags {
public:
	Flags(byte *bits, uint size) : _bits(bits), _size(size) {}

	template<class Buffer>
	static Flags fromResource(Buffer &data) {
		return fromResource(data.data(), data.size());
	}

	static Flags fromResource(byte *data, uint size) {
		if (size <= kFlags)
			return Flags(nullptr, 0);

		return Flags(data + kFlags, size - kFlags);
	}

	bool hasBytes(uint count) const { return count <= _size; }
	bool contains(uint bit) const { return bit / 8 < _size; }
	byte *data() const { return _bits; }
	uint size() const { return _size; }

	bool test(uint bit) const {
		return contains(bit) && (_bits[bit / 8] & bitMask(bit));
	}

	bool assign(uint bit, bool set) {
		if (!contains(bit))
			return false;

		if (set)
			_bits[bit / 8] |= bitMask(bit);
		else
			_bits[bit / 8] &= ~bitMask(bit);

		return true;
	}

	bool toggle(uint bit) {
		if (!contains(bit))
			return false;

		_bits[bit / 8] ^= bitMask(bit);
		return true;
	}

	bool readAlien(uint16 offset, uint16 &state) const {
		return Alien::validOffset(offset) && readContact(offset, state);
	}

	bool readContact(uint16 offset, uint16 &state) const {
		const uint bit = Alien::flagBit(offset, Alien::kAlive);
		if (!hasBytes(bit / 8 + sizeof(uint16)))
			return false;

		const uint mask = (1u << Alien::kFlagCount) - 1;
		state = (READ_LE_UINT16(_bits + bit / 8) >> (bit & 7)) & mask;
		return true;
	}

	bool resetSession() {
		if (!contains(kEndingTransfer))
			return false;

		const uint kSessionBits = 30;
		memset(_bits, 0, kSessionBits / 8);
		_bits[kSessionBits / 8] &= (byte)(0xff << (kSessionBits % 8));
		return assign(kEndingTransfer, false);
	}

	uint16 target() const {
		return hasBytes(kPackedBytes) ? READ_BE_UINT16(_bits + kTargetOffset) : (uint16)Alien::kNone;
	}

	bool markEnding() {
		if (!hasBytes(kPackedBytes))
			return false;

		WRITE_BE_UINT16(_bits + kTargetOffset, Alien::kNone);
		return true;
	}

private:
	static byte bitMask(uint bit) { return (byte)(1u << (bit & 7)); }

	byte *_bits;
	uint _size;
};

} // namespace Dialogue

} // namespace CBlood

#endif
