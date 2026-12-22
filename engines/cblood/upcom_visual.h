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

#include "common/scummsys.h"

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

bool initializeCommands(byte *chunk, uint32 size, const Transfer &transfer);

bool prepareCarried(byte *chunk, uint32 size, const Transfer &transfer, uint16 *cockpitPalette);

bool drawSprite(const byte *source, uint32 sourceSize, uint32 sourceOffset, byte *screen, uint32 screenSize,
		uint32 screenOffset, uint16 rowsMinusOne, uint16 shift);

typedef uint32 (*RandomSource)(void *context);

bool runCommands(byte *chunk, uint32 chunkSize, byte *screen, uint32 screenSize, RandomSource randomSource,
		void *randomContext);

bool select(const byte *resource, uint32 size, int16 alienOffset, byte *destination, uint32 capacity,
		Transfer &result);

bool selectEnding(const byte *resource, uint32 size, const byte *tail, uint32 tailSize, byte *destination,
		uint32 capacity, Transfer &result);

bool selectEnding(const byte *resource, uint32 size, byte *destination, uint32 capacity, Transfer &result);

} // namespace UpcomVisual
} // namespace CBlood

#endif
