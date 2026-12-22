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

#include "cblood/planar.h"
#include "cblood/upcom_visual.h"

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

bool runCommands(byte *chunk, uint32 chunkSize, byte *screen, uint32 screenSize, RandomSource randomSource,
		void *randomContext) {
	if (chunkSize < kTableEnd || !randomSource)
		return false;

	Animation animation(chunk, chunkSize, screen, screenSize, randomSource, randomContext);
	return animation.runFrame();
}

} // namespace UpcomVisual
} // namespace CBlood
