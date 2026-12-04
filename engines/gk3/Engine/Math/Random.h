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
//
#ifndef GK3_ENGINE_MATH_RANDOM_H
#define GK3_ENGINE_MATH_RANDOM_H

#include <chrono>
#include <functional>
#include <random>

namespace GK3 {

namespace Random
{
    // A default random generator.
    // Seeded by the current time to ensure different results on different runs of the program.
    static std::default_random_engine generator { (unsigned int)std::chrono::system_clock::now().time_since_epoch().count() };

    inline float Range(float minInclusive, float maxInclusive)
    {
        std::uniform_real_distribution<float> distribution(minInclusive, maxInclusive);
        return distribution(generator);
    }

    inline int Range(int minInclusive, int maxExclusive)
    {
        std::uniform_int_distribution<int> distribution(minInclusive, maxExclusive - 1);
        return distribution(generator);
    }

    inline size_t RangeSize(size_t minInclusive, size_t maxExclusive)
    {
        std::uniform_int_distribution<size_t> distribution(minInclusive, maxExclusive - 1);
        return distribution(generator);
    }
}

} // namespace GK3

#endif
