/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3 of the License.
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

/*
 * Based on G-Engine (https://github.com/kromenak/gengine),
 * Copyright (C) Clark Kromenaker and the G-Engine contributors.
 */

// Wrapper for random number utilities.
// All functions draw from a single Common::RandomSource, so they honor ScummVM's random seed/event recorder.
//
#ifndef GK3_ENGINE_MATH_RANDOM_H
#define GK3_ENGINE_MATH_RANDOM_H

#include "common/scummsys.h"

namespace GK3 {

namespace Random {
float Range(float minInclusive, float maxInclusive);
int Range(int minInclusive, int maxExclusive);
size_t RangeSize(size_t minInclusive, size_t maxExclusive);
} // namespace Random

} // namespace GK3

#endif
