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

#include "common/scummsys.h"

namespace CBlood {
namespace Digits {

enum {
	kBlank = 10,
	kGlyphRows = 9,
	kTerminator = 0x80,
	kDigitStart = sizeof(uint16)
};

void formatClock(byte *descriptor, uint16 value);

void formatDigits(byte *descriptor, byte value);

void drawDigits(byte *screen, const byte *glyphs, const byte *descriptor);

} // namespace Digits
} // namespace CBlood

#endif
