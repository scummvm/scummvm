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

#ifndef NGI_ANIGAMES_MODEL_FPU_H
#define NGI_ANIGAMES_MODEL_FPU_H

#include "common/scummsys.h"

namespace NGI {

namespace AniGames {

// The fistp of Leo.exe: the nearest integer, a tie goes to the even one
inline int32 roundToInt(double value) {
	double whole = floor(value);
	const double part = value - whole;

	if (part > 0.5 || (part == 0.5 && fmod(whole, 2.0) != 0.0))
		whole += 1.0;

	return (int32)whole;
}

// The conversion of rand() to 0..1 (flt_4715B0)
const double kRandomScale = (double)0.000030518509f;

} // End of namespace AniGames

} // End of namespace NGI

#endif
