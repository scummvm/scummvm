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

#ifndef CBLOOD_FLIGHT_CURVE_H
#define CBLOOD_FLIGHT_CURVE_H

#include "common/scummsys.h"

namespace CBlood {
namespace FlightCurve {

enum Variation {
	kRandom,
	kRandomByte,
	kRandomWord,
	kRandomPositive,
	kMinusFour,
	kThree,
	kIncrement,
	kDecrement,
	kMirror,
	kZero
};

struct Endpoints {
	uint16 right, midpoint;
};

inline uint16 nextCurveRandom(uint16 &seed) {
	seed = (uint16)((uint32)seed * 0x3171 - 1);
	return seed;
}

Endpoints subdivide(
		byte *heights, Variation kind, uint16 &seed, uint16 phase, uint16 count, uint16 stride, Endpoints state);

Endpoints seedCurve(byte *heights, Variation kind, uint16 &seed, Endpoints state);

} // namespace FlightCurve
} // namespace CBlood

#endif
