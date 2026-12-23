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

#include "mm/mm2/views/text_entry.h"

namespace MM {
namespace MM2 {
namespace Views {

static const uint16 kDecimalMultipliers[] = {1, 10, 100, 1000, 10000};

bool drawInputCursorFrame(uint16 &frameIndex, AnimatedKeyServices &services) {
	byte frame;
	const uint16 currentFrame = frameIndex++;
	if (!services.readFrame(currentFrame, frame) || !services.writeCharacter(frame))
		return false;
	if (frameIndex == 8)
		frameIndex = 0;
	return true;
}

bool readAnimatedKey(uint16 &outputFlags, uint16 &frameIndex,
		uint16 &key, BlockingKeyServices &services) {
	const uint16 savedFlags = outputFlags;
	outputFlags = 0;
	do {
		if (!services.pollKey(key)) {
			outputFlags = savedFlags;
			return false;
		}
		if (!key) {
			if (!drawInputCursorFrame(frameIndex, services) || !services.waitTicks(50)) {
				outputFlags = savedFlags;
				return false;
			}
		}
	} while (!key);
	const bool written = services.writeCharacter(' ');
	outputFlags = savedFlags;
	return written && (key != 0x1b || services.mixEscapeTime());
}

TextInputAction processTextInputKey(byte key, byte *buffer, uint maxLength, uint &length) {
	if ((key == 8 || key == 0xf0) && length) {
		--length;
		return kTextErase;
	}
	if (key >= 0x20 && key <= 0x7f && length < maxLength) {
		buffer[length++] = key;
		return kTextAppend;
	}
	if (key == 0x1b) {
		length = 0;
		buffer[0] = 0;
		return kTextCancel;
	}
	if (key == 0x0d) {
		buffer[length] = 0;
		return kTextComplete;
	}
	return kTextIgnore;
}

TextInputAction processNumericInput(uint16 key, byte *digits, int16 maxDigits,
		uint &length, uint16 &value) {
	if (maxDigits > 5)
		maxDigits = 5;
	const bool accepted = length == 0 && maxDigits == 5 ? key >= '1' && key <= '5' :
		key >= '0' && key <= '9';
	if (accepted) {
		if ((int)length < maxDigits) {
			digits[length++] = (byte)key;
			return kTextAppend;
		}
	} else if ((key == 8 || key == 0xf0) && length) {
		--length;
		return kTextErase;
	} else if (key == 0x1b) {
		length = 0;
		value = 0;
		return kTextCancel;
	}
	if (key != 0x0d)
		return kTextIgnore;
	value = 0;
	for (uint place = 0; place < length; ++place)
		value = (uint16)(value + (digits[length - place - 1] - '0') * kDecimalMultipliers[place]);
	return kTextComplete;
}

} // namespace Views
} // namespace MM2
} // namespace MM
