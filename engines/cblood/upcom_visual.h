/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */
#ifndef CBLOOD_UPCOM_VISUAL_H
#define CBLOOD_UPCOM_VISUAL_H

#include "common/endian.h"

namespace CBlood {
namespace UpcomVisual {

struct Transfer {
	uint32 copied, offsets[5];
	uint16 primaryColor;
	byte palette[16];
	bool negative;
};

inline bool initializeCommands(byte *chunk, uint32 size, const Transfer &transfer) {
	if (size < 0x28 || transfer.negative) return false;
	for (uint i = 0; i < 5; ++i) WRITE_BE_UINT32(chunk + 0x14 + i * 4, 0x70000 + transfer.offsets[i]);
	WRITE_BE_UINT32(chunk + 0x10, READ_BE_UINT32(chunk + 0x18));
	return true;
}

inline bool prepareCarried(byte *chunk, uint32 size, const Transfer &transfer, uint16 *cockpitPalette) {
	if (!initializeCommands(chunk, size, transfer)) return false;
	for (uint i = 0; i < 8; ++i)
		cockpitPalette[i] = READ_BE_UINT16(chunk + i * 2);
	WRITE_BE_UINT32(chunk + 0x10, READ_BE_UINT32(chunk + 0x1c));
	return true;
}

inline bool drawSprite(const byte *source, uint32 sourceSize, uint32 sourceOffset,
		byte *screen, uint32 screenSize, uint32 screenOffset, uint16 rowsMinusOne, uint16 shift) {
	const uint32 rows = uint32(rowsMinusOne) + 1;
	if (uint64(sourceOffset) + uint64(rows) * 16 > sourceSize ||
		uint64(screenOffset) + uint64(rows - 1) * 160 + 24 > screenSize) return false;
	const uint rightShift = shift & 63;
	const uint leftShift = (16 - shift) & 63;
	for (uint32 row = 0; row < rows; ++row) {
		const byte *pixels = source + sourceOffset + row * 16;
		byte *target = screen + screenOffset + row * 160;
		const uint32 mask = READ_BE_UINT32(pixels);
		const uint32 shiftedMask = rightShift >= 32 ? 0 : mask >> rightShift;
		const uint16 lastMask = leftShift >= 16 ? 0 : uint16(uint16(mask) << leftShift);
		const uint16 keep[] = {uint16(~(shiftedMask >> 16)), uint16(~shiftedMask), uint16(~lastMask)};
		for (uint plane = 0; plane < 4; ++plane) {
			const uint32 image = plane < 3 ? READ_BE_UINT32(pixels + 4 + plane * 4) : 0;
			const uint32 shifted = rightShift >= 32 ? 0 : image >> rightShift;
			const uint16 last = leftShift >= 16 ? 0 : uint16(uint16(image) << leftShift);
			const uint16 value[] = {uint16(shifted >> 16), uint16(shifted), last};
			for (uint group = 0; group < 3; ++group) {
				byte *word = target + group * 8 + plane * 2;
				WRITE_BE_UINT16(word, (READ_BE_UINT16(word) & keep[group]) | value[group]);
			}
		}
	}
	return true;
}

typedef uint32 (*RandomSource)(void *context);

inline bool range(uint32 address, uint32 length, uint32 base, uint32 size, uint32 &offset) {
	if (address < base) return false;
	offset = address - base;
	return offset <= size && length <= size - offset;
}

inline bool runCommands(byte *chunk, uint32 chunkSize, byte *screen, uint32 screenSize,
		RandomSource randomSource, void *randomContext) {
	const uint32 chunkBase = 0x70000, screenBase = 0x78000, state = 0x10;
	if (chunkSize < 0x28 || !randomSource) return false;
	uint32 pc = READ_BE_UINT32(chunk + state);
	for (;;) {
		uint32 index = 0;
		if (!range(pc, 2, chunkBase, chunkSize, index)) return false;
		const uint16 command = READ_BE_UINT16(chunk + index);
		const uint16 handler = command & 0x3fff;
		pc += 2;
		if (handler > 9) return false;
		if (handler == 0 || handler == 9) {
			pc = READ_BE_UINT32(chunk + (handler == 0 ? 0x14 : 0x24));
		} else if (handler == 1 || handler == 5 || handler == 6) {
			const uint32 operandSize = handler == 5 ? 4 : 2;
			if (!range(pc, operandSize, chunkBase, chunkSize, index)) return false;
			int16 descriptorOffset = int16(READ_BE_UINT16(chunk + index));
			if (handler == 5) {
				descriptorOffset = int16(uint16(READ_BE_UINT16(chunk + index + 2) +
					(READ_BE_UINT16(chunk + index) & uint16(randomSource(randomContext)))));
				pc += 4;
			} else if (handler == 6) {
				const uint32 sequenceAddress = uint32(int64(chunkBase + state) + descriptorOffset);
				uint32 sequence = 0;
				if (!range(sequenceAddress, 2, chunkBase, chunkSize, sequence)) return false;
				const int16 cursor = int16(READ_BE_UINT16(chunk + sequence));
				const uint32 placeAddress = uint32(int64(sequenceAddress) + 2 + cursor);
				uint32 place = 0;
				if (!range(placeAddress, 2, chunkBase, chunkSize, place)) return false;
				descriptorOffset = int16(READ_BE_UINT16(chunk + place));
				if (descriptorOffset < 0) {
					WRITE_BE_UINT16(chunk + sequence, 0); pc += 2;
				} else {
					if (!range(placeAddress, 6, chunkBase, chunkSize, place)) return false;
					const uint32 descAddress = uint32(int64(chunkBase + state + 32) + descriptorOffset);
					uint32 desc = 0;
					if (!range(descAddress, 8, chunkBase, chunkSize, desc)) return false;
					WRITE_BE_UINT16(chunk + desc + 4, READ_BE_UINT16(chunk + place + 2));
					WRITE_BE_UINT16(chunk + desc + 6, READ_BE_UINT16(chunk + place + 4));
					WRITE_BE_UINT16(chunk + sequence, uint16(READ_BE_UINT16(chunk + sequence) + 6));
					pc -= 2;
				}
			} else pc += 2;
			if (handler != 6 || descriptorOffset >= 0) {
				const uint32 descAddress = uint32(int64(chunkBase + state + 32) + descriptorOffset);
				uint32 desc = 0, source = 0, destination = 0;
				if (!range(descAddress, 8, chunkBase, chunkSize, desc)) return false;
				const uint32 sourceAddress = uint32(int64(READ_BE_UINT32(chunk + 0x20)) + int16(READ_BE_UINT16(chunk + desc)));
				const uint32 destAddress = uint32(int64(screenBase) + int16(READ_BE_UINT16(chunk + desc + 4)));
				if (!range(sourceAddress, 0, chunkBase, chunkSize, source) || !range(destAddress, 0, screenBase, screenSize, destination) ||
					!drawSprite(chunk, chunkSize, source, screen, screenSize, destination,
						READ_BE_UINT16(chunk + desc + 2), READ_BE_UINT16(chunk + desc + 6))) return false;
			}
		} else if (handler == 2 || handler == 3) {
			if (!range(pc, handler == 2 ? 2 : 8, chunkBase, chunkSize, index)) return false;
			const uint32 visualData = READ_BE_UINT32(chunk + 0x20);
			const int16 dataDelta = int16(READ_BE_UINT16(chunk + index + (handler == 2 ? 0 : 2)));
			const uint32 dataAddress = uint32(int64(visualData) + dataDelta);
			uint32 data = 0;
			if (!range(dataAddress, 10, chunkBase, chunkSize, data)) return false;
			if (handler == 3) {
				WRITE_BE_UINT32(chunk + data, uint32(int64(screenBase) + int16(READ_BE_UINT16(chunk + index))));
				WRITE_BE_UINT16(chunk + data + 4, READ_BE_UINT16(chunk + index + 4));
				WRITE_BE_UINT16(chunk + data + 6, READ_BE_UINT16(chunk + index + 6));
				WRITE_BE_UINT16(chunk + data + 8, uint16(160 - (READ_BE_UINT16(chunk + index + 6) + 1) * 8));
			}
			const uint32 screenAddress = READ_BE_UINT32(chunk + data);
			const uint32 rows = uint32(READ_BE_UINT16(chunk + data + 4)) + 1;
			const uint32 width = (uint32(READ_BE_UINT16(chunk + data + 6)) + 1) * 8;
			const int32 stride = int32(width) + READ_BE_INT16(chunk + data + 8);
			uint32 dataPos = data + 10;
			uint32 dest;
			if (rows > (chunkSize - dataPos) / width ||
			    !range(screenAddress, width, screenBase, screenSize, dest)) return false;
			const int64 last = int64(dest) + int64(rows - 1) * stride;
			if (last < 0 || last + width > screenSize) return false;
			for (uint32 row = 0; row < rows; ++row) {
				if (handler == 2)
					memcpy(screen + dest, chunk + dataPos, width);
				else
					memcpy(chunk + dataPos, screen + dest, width);
				dataPos += width;
				dest += stride;
			}
			pc += handler == 2 ? 2 : 8;
		} else if (handler == 4) {
			if (!range(pc, 4, chunkBase, chunkSize, index)) return false;
			const uint32 address = uint32(int64(READ_BE_UINT32(chunk + 0x20)) + int16(READ_BE_UINT16(chunk + index)));
			const uint32 count = uint32(uint16((READ_BE_UINT16(chunk + index + 2) << 2) + 3)) + 1;
			uint32 pos = 0;
			if (!range(address, count * 4, chunkBase, chunkSize, pos)) return false;
			for (uint32 i = 0; i < count; ++i) {
				uint32 source = READ_BE_UINT32(chunk + pos + 4 * i), reversed = 0;
				for (uint n = 0; n < 32; ++n) { reversed = (reversed << 1) | (source & 1); source >>= 1; }
				WRITE_BE_UINT32(chunk + pos + 4 * i, reversed);
			}
			pc += 4;
		} else if (handler == 7) {
			if (!range(pc, 6, chunkBase, chunkSize, index)) return false;
			const uint16 counter = uint16(READ_BE_UINT16(chunk + index + 2) - 1);
			WRITE_BE_UINT16(chunk + index + 2, counter);
			if (int16(counter) >= 0) pc = uint32(int64(pc) + int16(READ_BE_UINT16(chunk + index)));
			else { WRITE_BE_UINT16(chunk + index + 2, READ_BE_UINT16(chunk + index + 4)); pc += 6; }
		}
		WRITE_BE_UINT32(chunk + state, pc);
		if (!range(pc, 2, chunkBase, chunkSize, index)) return false;
		if (!(READ_BE_UINT16(chunk + index) & 0x8000)) return true;
	}
}

inline bool transferWithTail(const byte *resource, uint32 size, const byte *tail, uint32 tailSize,
		uint32 source, uint32 length,
		byte *destination, uint32 capacity, Transfer &result) {
	result.negative = true;
	result.copied = 0;
	const uint32 quotient = length >> 2;
	if (!quotient) return true;
	const uint32 copied = ((quotient & 0xffff) + 1) * 4;
	const uint64 start = uint64(source) + 0x88;
	if (start > size || start + copied > uint64(size) + tailSize || copied > capacity || capacity < 0x28) return false;
	const uint32 available = size - uint32(start);
	const uint32 first = copied < available ? copied : available;
	if (first < copied && !tail) return false;
	memcpy(destination, resource + start, first);
	if (first < copied) memcpy(destination + first, tail, copied - first);
	result.copied = copied;
	result.primaryColor = READ_BE_UINT16(destination + 2);
	memcpy(result.palette, destination, sizeof(result.palette));
	for (int i = 0; i < 5; ++i)
		result.offsets[i] = READ_BE_UINT32(destination + 0x14 + i * 4) + 0x10;
	result.negative = int32(result.offsets[4] + 0x70000) < 0;
	return true;
}

inline bool transfer(const byte *resource, uint32 size, uint32 source, uint32 length,
		byte *destination, uint32 capacity, Transfer &result) {
	return transferWithTail(resource, size, nullptr, 0, source, length, destination, capacity, result);
}

inline bool select(const byte *resource, uint32 size, int16 alienOffset,
		byte *destination, uint32 capacity, Transfer &result) {
	result.negative = true;
	result.copied = 0;
	if (alienOffset < 0) return true;
	const uint32 table = 8 + ((alienOffset >> 1) & 0x78);
	if (size < table + 8) return false;
	return transfer(resource, size, READ_BE_UINT32(resource + table),
		READ_BE_UINT32(resource + table + 4), destination, capacity, result);
}

inline bool selectEnding(const byte *resource, uint32 size,
		const byte *tail, uint32 tailSize, byte *destination, uint32 capacity, Transfer &result) {
	if (size < 8) return false;
	return transferWithTail(resource, size, tail, tailSize, READ_BE_UINT32(resource), READ_BE_UINT32(resource + 4),
		destination, capacity, result);
}

inline bool selectEnding(const byte *resource, uint32 size,
		byte *destination, uint32 capacity, Transfer &result) {
	if (size < 8) return false;
	return transfer(resource, size, READ_BE_UINT32(resource), READ_BE_UINT32(resource + 4),
		destination, capacity, result);
}

} // namespace UpcomVisual
} // namespace CBlood
#endif
