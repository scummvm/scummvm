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

#include "mm/mm2/gfx/text.h"

namespace MM {
namespace MM2 {
namespace Gfx {

static const uint32 kDecimalPowers[] = {
	1, 10, 100, 1000, 10000, 100000, 1000000, 10000000, 100000000, 1000000000, 0x540be400
};

Common::String formatNativeDecimal(uint32 value, int minimumWidth, char padding) {
	if (minimumWidth > 24)
		minimumWidth = 24;
	int digits = 1;
	for (uint i = 1; i < ARRAYSIZE(kDecimalPowers); ++i) {
		if (value >= kDecimalPowers[i])
			++digits;
	}
	Common::String text;
	for (int i = digits; i < minimumWidth; ++i)
		text += padding;
	for (int i = digits; i > 0; --i) {
		const uint32 divisor = kDecimalPowers[i - 1];
		const uint32 digit = value / divisor;
		text += (char)('0' + (byte)digit);
		value -= divisor * digit;
	}
	return text;
}

Common::String glyphString(byte glyph) {
	Common::String text;
	text += (char)glyph;
	return text;
}

} // namespace Gfx
} // namespace MM2
} // namespace MM
