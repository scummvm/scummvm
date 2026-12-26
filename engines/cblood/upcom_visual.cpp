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

#include "cblood/atari_layout.h"
#include "cblood/planar.h"
#include "cblood/upcom_visual.h"
#include "common/endian.h"

namespace CBlood {
namespace UpcomVisual {

namespace {

enum Command {
	kUseIdle = 0,
	kDrawSprite = 1,
	kRestoreRect = 2,
	kSaveRect = 3,
	kReverseBits = 4,
	kDrawRandom = 5,
	kStepSequence = 6,
	kRepeat = 7,
	kNoOp = 8,
	kUseReply = 9
};

enum {
	kCommandMask = 0x3fff,
	kContinueFrame = 0x8000,
	kWordSize = sizeof(uint16),
	kSequenceStep = 3 * kWordSize,
	kSpriteTable = kCommands + 32
};

struct Sprite {
	enum {
		kSize = 8,
		kPlacement = 4
	};

	int16 source;
	uint16 rowsMinusOne;
	int16 destination;
	uint16 shift;

	explicit Sprite(const byte *record)
		: source(READ_BE_INT16(record)),
		  rowsMinusOne(READ_BE_UINT16(record + 2)),
		  destination(READ_BE_INT16(record + kPlacement)),
		  shift(READ_BE_UINT16(record + 6)) {}
};

struct SavedRect {
	enum {
		kSize = 10
	};

	uint32 address;
	uint32 rows;
	uint32 width;
	int32 stride;

	explicit SavedRect(const byte *record) {
		address = READ_BE_UINT32(record);
		rows = READ_BE_UINT16(record + 4) + 1;
		width = (READ_BE_UINT16(record + 6) + 1) * Planar::kGroupBytes;
		stride = (int32)width + READ_BE_INT16(record + 8);
	}

	static void initialize(byte *record, const byte *args) {
		WRITE_BE_UINT32(record, Atari::kScreenBase + READ_BE_INT16(args));
		WRITE_BE_UINT16(record + 4, READ_BE_UINT16(args + 4));
		WRITE_BE_UINT16(record + 6, READ_BE_UINT16(args + 6));
		const int width = (READ_BE_UINT16(args + 6) + 1) * Planar::kGroupBytes;
		WRITE_BE_UINT16(record + 8, (uint16)(Planar::kPitch - width));
	}
};

class Animation {
public:
	Animation(byte *chunk, uint32 chunkSize, byte *screen, uint32 screenSize, RandomSource random, void *context)
		: _chunk(chunk),
		  _chunkSize(chunkSize),
		  _screen(screen),
		  _screenSize(screenSize),
		  _random(random),
		  _context(context),
		  _pc(READ_BE_UINT32(chunk + kCommands)) {}

	bool runFrame();

private:
	byte *recordAt(uint32 address, uint32 size) const;
	byte *operands(uint size);
	bool execute(uint16 command);
	bool draw(int16 offset);
	bool stepSequence(int16 offset);
	bool copyRect(bool save);
	bool reverseBits();
	bool repeat();

	byte *_chunk;
	uint32 _chunkSize;
	byte *_screen;
	uint32 _screenSize;
	RandomSource _random;
	void *_context;
	uint32 _pc;
};

byte *Animation::recordAt(uint32 address, uint32 size) const {
	const uint32 offset = address - Atari::kVisualBase;
	if (offset > _chunkSize || size > _chunkSize - offset)
		return nullptr;

	return _chunk + offset;
}

byte *Animation::operands(uint size) {
	byte *args = recordAt(_pc, size);
	_pc += size;
	return args;
}

bool Animation::runFrame() {
	byte *word = recordAt(_pc, kWordSize);
	if (!word)
		return false;

	do {
		_pc += kWordSize;
		if (!execute(READ_BE_UINT16(word) & kCommandMask))
			return false;

		WRITE_BE_UINT32(_chunk + kCommands, _pc);
		word = recordAt(_pc, kWordSize);
		if (!word)
			return false;
	} while (READ_BE_UINT16(word) & kContinueFrame);

	return true;
}

bool Animation::execute(uint16 command) {
	switch (command) {
	case kUseIdle:
		_pc = READ_BE_UINT32(_chunk + kIdle);
		return true;
	case kDrawSprite: {
		const byte *args = operands(kWordSize);
		return args && draw(READ_BE_INT16(args));
	}
	case kRestoreRect:
	case kSaveRect:
		return copyRect(command == kSaveRect);
	case kReverseBits:
		return reverseBits();
	case kDrawRandom: {
		const byte *args = operands(2 * kWordSize);
		if (!args)
			return false;

		const uint16 mask = READ_BE_UINT16(args);
		const uint16 base = READ_BE_UINT16(args + kWordSize);
		return draw((int16)(base + (mask & _random(_context))));
	}
	case kStepSequence: {
		const byte *args = operands(kWordSize);
		return args && stepSequence(READ_BE_INT16(args));
	}
	case kRepeat:
		return repeat();
	case kNoOp:
		return true;
	case kUseReply:
		_pc = READ_BE_UINT32(_chunk + kReply);
		return true;
	default:
		return false;
	}
}

bool Animation::draw(int16 offset) {
	const byte *record = recordAt(Atari::kVisualBase + kSpriteTable + offset, Sprite::kSize);
	if (!record)
		return false;

	const Sprite sprite(record);
	const uint32 source = READ_BE_UINT32(_chunk + kVisualData) + sprite.source - Atari::kVisualBase;
	const uint32 destination = (uint32)sprite.destination;
	return drawSprite(_chunk, _chunkSize, source, _screen, _screenSize, destination, sprite.rowsMinusOne, sprite.shift);
}

bool Animation::stepSequence(int16 offset) {
	const uint32 address = Atari::kVisualBase + kCommands + offset;
	byte *cursor = recordAt(address, kWordSize);
	if (!cursor)
		return false;

	const uint32 step = address + kWordSize + READ_BE_INT16(cursor);
	const byte *placement = recordAt(step, kWordSize);
	if (!placement)
		return false;

	const int16 sprite = READ_BE_INT16(placement);
	if (sprite < 0) {
		WRITE_BE_UINT16(cursor, 0);
		return true;
	}

	byte *record = recordAt(Atari::kVisualBase + kSpriteTable + sprite, Sprite::kSize);
	if (!record || !recordAt(step, kSequenceStep))
		return false;

	WRITE_BE_UINT16(record + Sprite::kPlacement, READ_BE_UINT16(placement + 2));
	WRITE_BE_UINT16(record + Sprite::kPlacement + 2, READ_BE_UINT16(placement + 4));
	WRITE_BE_UINT16(cursor, READ_BE_UINT16(cursor) + kSequenceStep);
	_pc -= 2 * kWordSize;
	return draw(sprite);
}

bool Animation::copyRect(bool save) {
	const byte *args = operands(save ? 4 * kWordSize : kWordSize);
	if (!args)
		return false;

	const int16 offset = READ_BE_INT16(args + (save ? kWordSize : 0));
	byte *record = recordAt(READ_BE_UINT32(_chunk + kVisualData) + offset, SavedRect::kSize);
	if (!record)
		return false;

	if (save)
		SavedRect::initialize(record, args);

	const SavedRect rect(record);
	byte *pixels = record + SavedRect::kSize;
	const uint32 available = _chunkSize - (uint32)(pixels - _chunk);
	uint32 dest = rect.address - Atari::kScreenBase;
	if (rect.rows > available / rect.width || dest > _screenSize || rect.width > _screenSize - dest)
		return false;

	const int64 last = (int64)dest + (int64)(rect.rows - 1) * rect.stride;
	if (last < 0 || last + rect.width > _screenSize)
		return false;

	for (uint32 row = 0; row < rect.rows; ++row) {
		if (save)
			memcpy(pixels, _screen + dest, rect.width);
		else
			memcpy(_screen + dest, pixels, rect.width);

		pixels += rect.width;
		dest += rect.stride;
	}

	return true;
}

bool Animation::reverseBits() {
	const byte *args = operands(2 * kWordSize);
	if (!args)
		return false;

	const uint32 address = READ_BE_UINT32(_chunk + kVisualData) + READ_BE_INT16(args);
	const uint32 count = (uint16)((READ_BE_UINT16(args + 2) << 2) + 3) + 1;
	byte *pixels = recordAt(address, count * sizeof(uint32));
	if (!pixels)
		return false;

	for (uint32 i = 0; i < count; ++i, pixels += sizeof(uint32)) {
		uint32 bits = READ_BE_UINT32(pixels);
		uint32 reversed = 0;
		for (uint n = 0; n < 32; ++n) {
			reversed = (reversed << 1) | (bits & 1);
			bits >>= 1;
		}

		WRITE_BE_UINT32(pixels, reversed);
	}

	return true;
}

bool Animation::repeat() {
	const uint32 start = _pc;
	byte *args = operands(3 * kWordSize);
	if (!args)
		return false;

	const uint16 counter = READ_BE_UINT16(args + 2) - 1;
	if ((int16)counter >= 0) {
		WRITE_BE_UINT16(args + 2, counter);
		_pc = start + READ_BE_INT16(args);
	} else {
		WRITE_BE_UINT16(args + 2, READ_BE_UINT16(args + 4));
	}

	return true;
}

} // namespace

bool initializeCommands(byte *chunk, uint32 size, const Transfer &transfer) {
	if (size < kTableEnd || transfer.negative)
		return false;

	for (uint i = 0; i < kStreamCount; ++i)
		WRITE_BE_UINT32(chunk + kIdle + i * sizeof(uint32), Atari::kVisualBase + transfer.offsets[i]);

	WRITE_BE_UINT32(chunk + kCommands, READ_BE_UINT32(chunk + kEntry));
	return true;
}

bool prepareCarried(byte *chunk, uint32 size, const Transfer &transfer, uint16 *cockpitPalette) {
	if (!initializeCommands(chunk, size, transfer))
		return false;

	for (uint i = 0; i < kPaletteColors; ++i)
		cockpitPalette[i] = READ_BE_UINT16(chunk + i * 2);

	WRITE_BE_UINT32(chunk + kCommands, READ_BE_UINT32(chunk + kAboard));
	return true;
}

bool drawSprite(const byte *source, uint32 sourceSize, uint32 sourceOffset, byte *screen, uint32 screenSize,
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

bool runCommands(byte *chunk, uint32 chunkSize, byte *screen, uint32 screenSize, RandomSource randomSource,
		void *randomContext) {
	if (chunkSize < kTableEnd || !randomSource)
		return false;

	Animation animation(chunk, chunkSize, screen, screenSize, randomSource, randomContext);
	return animation.runFrame();
}

static bool transferWithTail(const byte *resource, uint32 size, const byte *tail, uint32 tailSize, uint32 source,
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

static bool transfer(const byte *resource, uint32 size, uint32 source, uint32 length, byte *destination,
		uint32 capacity, Transfer &result) {
	return transferWithTail(resource, size, nullptr, 0, source, length, destination, capacity, result);
}

bool select(const byte *resource, uint32 size, int16 alienOffset, byte *destination, uint32 capacity,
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

bool selectEnding(const byte *resource, uint32 size, const byte *tail, uint32 tailSize, byte *destination,
		uint32 capacity, Transfer &result) {
	if (size < 8)
		return false;

	return transferWithTail(resource, size, tail, tailSize, READ_BE_UINT32(resource), READ_BE_UINT32(resource + 4),
			destination, capacity, result);
}

bool selectEnding(const byte *resource, uint32 size, byte *destination, uint32 capacity, Transfer &result) {
	if (size < 8)
		return false;

	return transfer(
			resource, size, READ_BE_UINT32(resource), READ_BE_UINT32(resource + 4), destination, capacity, result);
}

} // namespace UpcomVisual
} // namespace CBlood
