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

#include "common/endian.h"
#include "mm/mm2/data/resident.h"
#include "mm/mm2/utils/random.h"

namespace MM {
namespace MM2 {

void ResidentRandom::mixDosTime(uint16 dx, uint16 cx) {
	_seed = (uint16)(_seed + dx + cx);
}

bool ResidentRandom::range(uint16 first, uint16 second, uint16 &result) {
	uint16 value = (uint16)(_seed + 0x9248);
	value = (uint16)((value >> 3) | (value << 13));
	_seed = (uint16)((value ^ 0x9248) + 0x11);
	if (!second)
		second = 1;
	if (second < first) {
		const uint16 swap = first;
		first = second;
		second = swap;
	}
	const uint16 span = (uint16)(second - first + 1);
	if (!span)
		return false;
	const int32 divisor = span < 0x8000 ? span : (int32)span - 0x10000;
	const uint32 magnitude = divisor < 0 ? -divisor : divisor;
	result = (uint16)(first + (_seed & 0x7fff) % magnitude);
	return true;
}

bool residentRandomRange(byte *resident, uint16 first, uint16 last, uint16 &result) {
	ResidentRandom rng(READ_LE_UINT16(resident + Data::kRandomSeed));
	const bool valid = rng.range(first, last, result);
	WRITE_LE_UINT16(resident + Data::kRandomSeed, rng.seed());
	return valid;
}

} // namespace MM2
} // namespace MM
