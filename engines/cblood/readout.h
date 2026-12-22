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

#ifndef CBLOOD_READOUT_H
#define CBLOOD_READOUT_H

#include "cblood/planar.h"

namespace CBlood {
namespace Digits {

enum {
	kBlank = 10,
	kGlyphRows = 9,
	kTerminator = 0x80,
	kDigitStart = sizeof(uint16)
};

inline void formatClock(byte *descriptor, uint16 value) {
	memset(descriptor + kDigitStart, kBlank, 4);
	byte *digit = descriptor + 8;

	do {
		*--digit = value % 10;
		value /= 10;
	} while (value);
}

inline void formatDigits(byte *descriptor, byte value) {
	descriptor[2] = value / 100;
	descriptor[3] = (value / 10) % 10;
	descriptor[4] = value % 10;
}

inline void drawDigits(byte *screen, const byte *glyphs, const byte *descriptor) {
	int offset = READ_BE_INT16(descriptor);
	int half = offset & 1, base = offset - half;

	for (const byte *digit = descriptor + kDigitStart; !(*digit & kTerminator); ++digit) {
		for (int row = 0; row < kGlyphRows; ++row) {
			byte *pixel = screen + base + row * Planar::kPitch + half;
			pixel[0] = pixel[2] = 0;
			pixel[4] = pixel[6] = glyphs[*digit * kGlyphRows + row];
		}

		half ^= 1;

		if (!half)
			base += Planar::kGroupBytes;
	}
}

} // namespace Digits
} // namespace CBlood

#endif
