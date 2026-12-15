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

#include "common/textconsole.h"

#include "ngi/ngi.h"
#include "ngi/adv/dobrynya/framework.h"

namespace NGI {

namespace Dobrynya {

bool load(int boot) {
	warning("STUB/untested: Dobrynya::load");

	return false;
}

// rand_range (4128D0): rand() * f * (a1 - a2 + 1) + a2 as int, f is the float 0x38000100
int rand_range(int a1, int a2) {
	const uint32 kFactorBits = 0x38000100;
	float factor;

	memcpy(&factor, &kFactorBits, sizeof(factor));

	const int r = g_ngi->_rnd.getRandomNumber(32767);

	return static_cast<int>(static_cast<double>(r) * factor * (a1 - a2 + 1) + a2);
}

// round_float (4504C0): the integer part plus 1 when the fraction is above 0.5
int round_float(float value) {
	int result = static_cast<int>(value);

	if (value - static_cast<double>(result) > 0.5)
		result++;

	return result;
}

} // End of namespace Dobrynya

} // End of namespace NGI
