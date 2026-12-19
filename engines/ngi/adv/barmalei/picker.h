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

#ifndef NGI_BARMALEI_PICKER_H
#define NGI_BARMALEI_PICKER_H

#include "common/array.h"

namespace NGI {

namespace Barmalei {

/** RandomPicker (44AF20): the numbers 0 to count - 1 in random order, each once, then again */
class RandomPicker {
public:
	explicit RandomPicker(int count);

	/** RandomPicker_pick (44B010) */
	int pick();
	/** FlagSet_getSize (44AFF0): the count of numbers */
	int size() const { return _count; }
	/** FlagSet_mark (44B0A0): the number is taken now and in every later round */
	void mark(int number);
	/** FlagSet_reset (44B120): nothing is taken, nothing stays out */
	void reset();
	/** FlagSet_refill (44B160): a new round when none is left, without the numbers that stay out */
	void refill();

private:
	int _count;
	int _left;
	/** +8: taken in this round; +12: out of every round */
	Common::Array<int> _taken;
	Common::Array<int> _out;
};

/** array_hasDuplicateAt (464760): another of the first elements equals the one at index */
bool hasDuplicateAt(const int *array, int index, int count);
/** rand() of the exe: 0 to 32767 */
int randomNumber();

} // End of namespace Barmalei

} // End of namespace NGI

#endif
