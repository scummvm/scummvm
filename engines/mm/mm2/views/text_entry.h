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

#ifndef MM_MM2_VIEWS_TEXT_ENTRY_H
#define MM_MM2_VIEWS_TEXT_ENTRY_H

#include "common/scummsys.h"

namespace MM {
namespace MM2 {
namespace Views {

enum TextInputAction { kTextIgnore, kTextAppend, kTextErase, kTextCancel, kTextComplete };

class AnimatedKeyServices {
public:
	virtual ~AnimatedKeyServices() {}

	virtual bool readFrame(uint16 index, byte &frame) = 0;

	virtual bool writeCharacter(byte character) = 0;
};

class BlockingKeyServices : public AnimatedKeyServices {
public:
	virtual bool mixEscapeTime() = 0;

	virtual bool pollKey(uint16 &key) = 0;

	virtual bool waitTicks(uint16 ticks) = 0;
};

bool drawInputCursorFrame(uint16 &frameIndex, AnimatedKeyServices &services);

bool readAnimatedKey(uint16 &outputFlags, uint16 &frameIndex,
		uint16 &key, BlockingKeyServices &services);

TextInputAction processTextInputKey(byte key, byte *buffer, uint maxLength, uint &length);

TextInputAction processNumericInput(uint16 key, byte *digits, int16 maxDigits,
		uint &length, uint16 &value);

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
