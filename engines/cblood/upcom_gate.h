/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */
#ifndef CBLOOD_UPCOM_GATE_H
#define CBLOOD_UPCOM_GATE_H

#include "common/endian.h"

namespace CBlood {
namespace UpcomGate {

enum Result { kRestore, kLanding, kRejected, kCommunicate };
enum AboardResult { kAboardNoClick, kAboardRejected, kAboardAccepted, kAboardInvalid };

inline uint16 alienBit(uint16 offset) {
	return uint16(100 + (offset / 4) * 5);
}

inline uint16 readAlienFlags(const byte *bits, uint16 firstBit) {
	return (READ_LE_UINT16(bits + firstBit / 8) >> (firstBit & 7)) & 0x1f;
}

inline AboardResult teleportAboard(byte &latch, uint16 current, uint16 target, uint16 &carried,
		byte *bits, uint bitsSize, uint16 &credit) {
	const bool clicked = (latch & 2) != 0;
	latch &= ~2;
	if (!clicked) return kAboardNoClick;
	if (int16(target) < 0 || int16(current) < 0 || int16(carried) >= 0) return kAboardRejected;
	const uint bit = alienBit(current) + 2;
	if (!bitsSize || bit / 8 >= bitsSize) return kAboardInvalid;
	carried = current;
	bits[bit / 8] &= ~byte(1u << (bit & 7));
	credit = (bits[0] & 0x20) ? 6000 : 0;
	return kAboardAccepted;
}

inline bool teleportDown(uint16 planet, uint16 &alienOffset, uint16 &carriedOffset,
		byte *planets, uint planetsSize, byte *bits, uint bitsSize, bool &transferred) {
	transferred = false;
	if (int16(carriedOffset) < 0 || int16(alienOffset) >= 0) return true;
	if ((carriedOffset & 3) || uint(carriedOffset) + 4 > planetsSize) return false;
	const uint bit = alienBit(carriedOffset) + 2;
	if (bit / 8 >= bitsSize) return false;
	const bool atTarget = READ_BE_UINT16(planets + carriedOffset + 2) == planet;
	WRITE_BE_UINT16(planets + carriedOffset, planet);
	const byte mask = byte(1U << (bit & 7));
	if (atTarget) bits[bit / 8] |= mask;
	else bits[bit / 8] &= ~mask;
	alienOffset = carriedOffset;
	carriedOffset = 0xffff;
	transferred = true;
	return true;
}

inline bool recordVisit(byte *visits, uint size, uint16 coordinate, uint16 progress,
		uint16 &scan, uint16 &offset) {
	if (int16(progress) < 0 || int16(scan) >= 0) return true;
	if (int16(offset) < 0 || uint(offset) + 1 >= size) return false;
	WRITE_BE_UINT16(visits + int16(offset), coordinate);
	const uint16 next = (offset & 0xff00) | byte(offset + 2);
	scan = offset = next;
	return true;
}

inline Result evaluate(uint16 progress, uint16 &alienOffset, uint16 carriedOffset,
		byte *bits, uint16 &alienState, uint16 &race) {
	if (int16(progress) < 0) return kRestore;
	if (int16(alienOffset) < 0) return kLanding;
	if (alienOffset == carriedOffset) {
		alienOffset = 0xffff;
		return kLanding;
	}
	bits[0] = bits[1] = bits[2] = 0;
	bits[3] &= 0xc0;
	bits[0x7c] &= 0x7f;
	const uint index = alienOffset >> 2;
	alienState = readAlienFlags(bits, alienBit(alienOffset));
	if ((alienState & 9) != 9) return kRejected;
	bits[0] |= 1 << ((index & 3) + 1);
	race = index >> 2;
	return kCommunicate;
}

} // namespace UpcomGate
} // namespace CBlood
#endif
