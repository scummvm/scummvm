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
 */

#include "common/algorithm.h"
#include "mm/mm2/gfx/map_sprites.h"

namespace MM {
namespace MM2 {
namespace Gfx {

bool calculateVisibleSprites(byte facing, const byte lookahead[3][4], byte selectors[20]) {
	byte mask, shift;
	switch (facing) {
	case 'N': mask = 0xc0; shift = 6; break;
	case 'E': mask = 0x30; shift = 4; break;
	case 'S': mask = 0x0c; shift = 2; break;
	case 'W': mask = 0x03; shift = 0; break;
	default: return false;
	}
	if (!lookahead || !selectors)
		return false;
	Common::fill(selectors, selectors + 20, 0);
	const byte leftMask = mask == 0xc0 ? 3 : byte(mask << 2);
	const byte rightMask = mask == 3 ? 0xc0 : byte(mask >> 2);
	const byte leftShift = (shift + 2) & 7;
	const byte rightShift = shift ? shift - 2 : 6;
	static const byte leftInner[] = {17, 18, 19, 0};
	static const byte leftOuter[] = {13, 14, 15, 16};
	static const byte rightInner[] = {1, 2, 3, 4};
	static const byte rightOuter[] = {9, 10, 11, 12};
	static const byte center[] = {5, 6, 7, 8};
	for (uint depth = 0; depth < 4; ++depth) {
		const byte centerTile = lookahead[0][depth];
		const byte left = centerTile & leftMask;
		const byte right = centerTile & rightMask;
		if (left)
			selectors[leftInner[depth]] = left >> leftShift;
		else
			selectors[leftOuter[depth]] = (lookahead[1][depth] & mask) >> shift;
		if (right)
			selectors[rightInner[depth]] = right >> rightShift;
		else
			selectors[rightOuter[depth]] = (lookahead[2][depth] & mask) >> shift;
		if (centerTile & mask) {
			selectors[center[depth]] = (centerTile & mask) >> shift;
			if (depth < 2) {
				if (!selectors[leftInner[depth]] && !selectors[leftOuter[depth]])
					selectors[leftOuter[depth + 1]] = (lookahead[1][depth + 1] & mask) >> shift;
				if (!selectors[rightInner[depth]] && !selectors[rightOuter[depth]])
					selectors[rightOuter[depth + 1]] = (lookahead[2][depth + 1] & mask) >> shift;
			}
			break;
		}
	}
	for (uint depth = 0; depth < 2; ++depth) {
		if (selectors[leftInner[depth]] && selectors[leftOuter[depth + 1]] == 3)
			selectors[leftOuter[depth + 1]] = 1;
		if (selectors[rightInner[depth]] && selectors[rightOuter[depth + 1]] == 3)
			selectors[rightOuter[depth + 1]] = 1;
	}
	return true;
}

} // namespace Gfx
} // namespace MM2
} // namespace MM
