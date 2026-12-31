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

/**
 * How a key affects the current line of text, including cancellation and submission.
 */
enum TextInputAction {
	kTextIgnore,  ///< Leave the buffer unchanged.
	kTextAppend,  ///< Add the character to the answer.
	kTextErase,   ///< Remove the last character.
	kTextCancel,  ///< Abandon the line.
	kTextComplete ///< Submit the current answer.
};

/**
 * Supplies cursor frames and character output for a key wait.
 */
class AnimatedKeyServices {
public:
	/**
	 * Allow cursor output providers to be destroyed through the animation interface.
	 */
	virtual ~AnimatedKeyServices() {}

	/**
	 * Look up the glyph for a zero-based cursor frame and report whether it is available.
	 */
	virtual bool readFrame(uint16 index, byte &frame) = 0;

	/**
	 * Write a cursor glyph or erasing space and report whether output succeeded.
	 */
	virtual bool writeCharacter(byte character) = 0;
};

/**
 * Provides keyboard polling and timed waits to the text input routines.
 */
class BlockingKeyServices : public AnimatedKeyServices {
public:
	/**
	 * Mix the clock into the random seed on Escape and report success.
	 */
	virtual bool mixEscapeTime() = 0;

	/**
	 * Poll without blocking. A zero key means no input; false indicates a service failure.
	 */
	virtual bool pollKey(uint16 &key) = 0;

	/**
	 * Wait the requested game ticks between cursor frames and report whether the wait completed.
	 */
	virtual bool waitTicks(uint16 ticks) = 0;
};

/**
 * Emit the indexed glyph and cycle the frame index through eight positions. Return false on
 * lookup or output failure.
 */
bool drawInputCursorFrame(uint16 &frameIndex, AnimatedKeyServices &services);

/**
 * Poll with cursor advance disabled, animating every 50 ticks. Erase the cursor on input,
 * restore the output flags and mix the clock on Escape.
 */
bool readAnimatedKey(uint16 &outputFlags, uint16 &frameIndex,
		uint16 &key, BlockingKeyServices &services);

/**
 * Edit a byte string in place and return the echo or completion action. Reserve maxLength plus
 * one bytes for the terminator written on Enter.
 */
TextInputAction processTextInputKey(byte key, byte *buffer, uint maxLength, uint &length);

/**
 * Edit up to five decimal digits and return the value on Enter or zero on Escape. Five-digit
 * fields accept only 1 through 5 as the initial digit.
 */
TextInputAction processNumericInput(uint16 key, byte *digits, int16 maxDigits,
		uint &length, uint16 &value);

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
