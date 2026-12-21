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

#ifndef NGI_ANIGAMES_MODEL_RANDOM_H
#define NGI_ANIGAMES_MODEL_RANDOM_H

#include "common/scummsys.h"

namespace NGI {

namespace AniGames {

// The rand() of the C runtime that Leo.exe uses: 0 to 32767
class Random {
public:
	virtual ~Random() {}

	virtual int next() = 0;
};

// The linear congruential generator of the Visual C runtime, the models are tested with it
class LcgRandom : public Random {
public:
	explicit LcgRandom(uint32 seed = 1) : _seed(seed) {}

	int next() override {
		_seed = _seed * 214013u + 2531011u;

		return (_seed >> 16) & 0x7FFF;
	}

private:
	uint32 _seed;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
