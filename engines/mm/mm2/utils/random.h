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

#ifndef MM_MM2_UTILS_RANDOM_H
#define MM_MM2_UTILS_RANDOM_H

#include "common/scummsys.h"

namespace MM {
namespace MM2 {

/**
 * Draw from the resident generator and write its advanced seed back even if the requested span
 * wraps to zero.
 */
bool residentRandomRange(byte *resident, uint16 first, uint16 last, uint16 &result);

/**
 * Advances the 16-bit game seed. Callers store the resulting seed back in resident memory.
 */
class ResidentRandom {
public:
	/**
	 * Start an independent generator at the supplied 16-bit seed.
	 */
	explicit ResidentRandom(uint16 seed) : _seed(seed) {}

	/**
	 * Add the packed DOS seconds and hundredths (DX) and hours and minutes (CX) to the seed with
	 * 16-bit wraparound.
	 */
	void mixDosTime(uint16 dx, uint16 cx);

	/**
	 * Return the state to save for the next draw.
	 */
	uint16 seed() const { return _seed; }

	/**
	 * Replace the generator state without drawing a value.
	 */
	void setSeed(uint16 seed) { _seed = seed; }

	/**
	 * Advance the seed and reduce its low 15 bits by the magnitude of the signed inclusive span.
	 * Replace a zero second endpoint with one before sorting. A wrapped zero span returns false.
	 */
	bool range(uint16 first, uint16 second, uint16 &result);

private:
	uint16 _seed; ///< Current 16-bit generator state, updated on each draw.
};

} // namespace MM2
} // namespace MM

#endif
