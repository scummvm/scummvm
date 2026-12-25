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

#include "gk3/Engine/Math/Random.h"

#include "common/random.h"
#include "common/str.h"

namespace GK3 {

namespace {
// Created on first use, since a RandomSource registers itself with the event recorder when constructed.
Common::RandomSource &GetSource() {
	static Common::RandomSource source(Common::String("gk3"));
	return source;
}
} // namespace

namespace Random {
float Range(float minInclusive, float maxInclusive) {
	const uint32 kResolution = 0xFFFFFF;
	float t = static_cast<float>(GetSource().getRandomNumber(kResolution)) / static_cast<float>(kResolution);
	return minInclusive + (maxInclusive - minInclusive) * t;
}

int Range(int minInclusive, int maxExclusive) {
	if (maxExclusive <= minInclusive) {
		return minInclusive;
	}
	return GetSource().getRandomNumberRngSigned(minInclusive, maxExclusive - 1);
}

size_t RangeSize(size_t minInclusive, size_t maxExclusive) {
	if (maxExclusive <= minInclusive) {
		return minInclusive;
	}
	return minInclusive + GetSource().getRandomNumber(static_cast<uint>(maxExclusive - minInclusive - 1));
}
} // namespace Random

} // namespace GK3
