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

#ifndef CBLOOD_UPCOM_VISUAL_H
#define CBLOOD_UPCOM_VISUAL_H

#include "cblood/atari_layout.h"
#include "cblood/planar.h"
#include "common/endian.h"

namespace CBlood {
namespace UpcomVisual {

enum Field {
	kCommands = 0x10,
	kIdle = 0x14,
	kEntry = 0x18,
	kAboard = 0x1c,
	kVisualData = 0x20,
	kReply = 0x24,
	kTableEnd = 0x28,
	kVoiceRate = 0x2e
};

enum {
	kFirstRow = 18,
	kEndRow = 106,
	kPaletteColors = 8,
	kStreamCount = (kTableEnd - kIdle) / sizeof(uint32)
};

struct Transfer {
	uint32 copied, offsets[kStreamCount];
	uint16 primaryColor;
	byte palette[16];
	bool negative;
};

inline bool initializeCommands(byte *chunk, uint32 size, const Transfer &transfer) {
	if (size < kTableEnd || transfer.negative)
		return false;

	for (uint i = 0; i < kStreamCount; ++i)
		WRITE_BE_UINT32(chunk + kIdle + i * sizeof(uint32), Atari::kVisualBase + transfer.offsets[i]);

	WRITE_BE_UINT32(chunk + kCommands, READ_BE_UINT32(chunk + kEntry));
	return true;
}

inline bool prepareCarried(byte *chunk, uint32 size, const Transfer &transfer, uint16 *cockpitPalette) {
	if (!initializeCommands(chunk, size, transfer))
		return false;

	for (uint i = 0; i < kPaletteColors; ++i)
		cockpitPalette[i] = READ_BE_UINT16(chunk + i * 2);

	WRITE_BE_UINT32(chunk + kCommands, READ_BE_UINT32(chunk + kAboard));
	return true;
}

inline bool drawSprite(const byte *source, uint32 sourceSize, uint32 sourceOffset, byte *screen, uint32 screenSize,
		uint32 screenOffset, uint16 rowsMinusOne, uint16 shift) {
	const uint32 rows = (uint32)rowsMinusOne + 1;

	if ((uint64)sourceOffset + (uint64)rows * 16 > sourceSize ||
			(uint64)screenOffset + (uint64)(rows - 1) * Planar::kPitch + 24 > screenSize)
		return false;

	const uint rightShift = shift & 63;
	const uint leftShift = (16 - shift) & 63;

	for (uint32 row = 0; row < rows; ++row) {
		const byte *pixels = source + sourceOffset + row * 16;
		byte *target = screen + screenOffset + row * Planar::kPitch;
		const uint32 mask = READ_BE_UINT32(pixels);
		const uint32 shiftedMask = rightShift >= 32 ? 0 : mask >> rightShift;
		const uint16 lastMask = leftShift >= 16 ? 0 : (uint16)((uint16)mask << leftShift);
		const uint16 keep[] = {(uint16)(~(shiftedMask >> 16)), (uint16)(~shiftedMask), (uint16)(~lastMask)};

		for (uint plane = 0; plane < 4; ++plane) {
			const uint32 image = plane < 3 ? READ_BE_UINT32(pixels + 4 + plane * 4) : 0;
			const uint32 shifted = rightShift >= 32 ? 0 : image >> rightShift;
			const uint16 last = leftShift >= 16 ? 0 : (uint16)((uint16)image << leftShift);
			const uint16 value[] = {(uint16)(shifted >> 16), (uint16)shifted, last};

			for (uint group = 0; group < 3; ++group) {
				byte *word = target + group * Planar::kGroupBytes + plane * 2;
				WRITE_BE_UINT16(word, (READ_BE_UINT16(word) & keep[group]) | value[group]);
			}
		}
	}

	return true;
}

typedef uint32 (*RandomSource)(void *context);

bool runCommands(byte *chunk, uint32 chunkSize, byte *screen, uint32 screenSize, RandomSource randomSource,
		void *randomContext);

inline bool transferWithTail(const byte *resource, uint32 size, const byte *tail, uint32 tailSize, uint32 source,
		uint32 length, byte *destination, uint32 capacity, Transfer &result) {
	result.negative = true;
	result.copied = 0;
	const uint32 quotient = length >> 2;

	if (!quotient)
		return true;

	const uint32 copied = ((quotient & 0xffff) + 1) * 4;
	const uint64 start = (uint64)source + 0x88;

	if (start > size || start + copied > (uint64)size + tailSize || copied > capacity || capacity < kTableEnd)
		return false;

	const uint32 available = size - (uint32)start;
	const uint32 first = copied < available ? copied : available;

	if (first < copied && !tail)
		return false;

	memcpy(destination, resource + start, first);

	if (first < copied)
		memcpy(destination + first, tail, copied - first);

	result.copied = copied;
	result.primaryColor = READ_BE_UINT16(destination + 2);
	memcpy(result.palette, destination, sizeof(result.palette));

	for (int i = 0; i < kStreamCount; ++i)
		result.offsets[i] = READ_BE_UINT32(destination + kIdle + i * sizeof(uint32)) + kCommands;

	result.negative = (int32)(result.offsets[kStreamCount - 1] + Atari::kVisualBase) < 0;
	return true;
}

inline bool transfer(const byte *resource, uint32 size, uint32 source, uint32 length, byte *destination,
		uint32 capacity, Transfer &result) {
	return transferWithTail(resource, size, nullptr, 0, source, length, destination, capacity, result);
}

inline bool select(const byte *resource, uint32 size, int16 alienOffset, byte *destination, uint32 capacity,
		Transfer &result) {
	result.negative = true;
	result.copied = 0;

	if (alienOffset < 0)
		return true;

	const uint32 table = 8 + ((alienOffset >> 1) & 0x78);

	if (size < table + 8)
		return false;

	return transfer(resource, size, READ_BE_UINT32(resource + table), READ_BE_UINT32(resource + table + 4),
			destination, capacity, result);
}

inline bool selectEnding(const byte *resource, uint32 size, const byte *tail, uint32 tailSize, byte *destination,
		uint32 capacity, Transfer &result) {
	if (size < 8)
		return false;

	return transferWithTail(resource, size, tail, tailSize, READ_BE_UINT32(resource), READ_BE_UINT32(resource + 4),
			destination, capacity, result);
}

inline bool selectEnding(const byte *resource, uint32 size, byte *destination, uint32 capacity, Transfer &result) {
	if (size < 8)
		return false;

	return transfer(
			resource, size, READ_BE_UINT32(resource), READ_BE_UINT32(resource + 4), destination, capacity, result);
}

} // namespace UpcomVisual
} // namespace CBlood

#endif
