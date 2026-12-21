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

#include "ultima/ultima5/gfx/pixel_order.h"

namespace Ultima {
namespace Ultima5 {
namespace Gfx {

// The shift registers that give the order of the pixels, by how many bits they have
static const uint16 MASKS[15] = {
	3, 6, 0xC, 0x14, 0x30, 0x60, 0xB8, 0x110, 0x240, 0x500, 0xCA0, 0x1B00, 0x3500, 0x6000, 0xB400
};

void shuffledPixelOrder(Common::Array<uint32> &order, int total) {
	int bits = 2;
	uint32 maxState = 3;

	while ((int)maxState < total) {
		++bits;
		maxState = (1 << bits) - 1;
	}

	const uint16 mask = MASKS[bits - 2];
	uint16 state = 1;

	order.clear();
	for (uint32 guard = 0; (int)order.size() < total && guard <= maxState; ++guard) {
		const int index = state - 1;
		const bool carry = (state & 1) != 0;

		state >>= 1;
		if (carry)
			state ^= mask;

		if (index < total)
			order.push_back(index);
	}
}

} // namespace Gfx
} // namespace Ultima5
} // namespace Ultima
