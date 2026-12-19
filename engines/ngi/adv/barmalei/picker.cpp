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


#include "ngi/ngi.h"
#include "ngi/adv/barmalei/picker.h"

namespace NGI {

namespace Barmalei {

// RandomPicker_ctor (44AF20)
RandomPicker::RandomPicker(int count) : _count(count), _left(count), _taken(count), _out(count) {
	for (int i = 0; i < count; i++) {
		_taken[i] = 0;
		_out[i] = 0;
	}
}

// FlagSet_mark (44B0A0)
void RandomPicker::mark(int number) {
	if (number < 0 || number >= _count)
		return;

	if (!_taken[number])
		_left--;

	_out[number] = 1;
	_taken[number] = 1;

	if (!_left)
		refill();
}

// FlagSet_reset (44B120)
void RandomPicker::reset() {
	for (int i = 0; i < _count; i++) {
		_out[i] = 0;
		_taken[i] = 0;
	}

	_left = _count;
}

// FlagSet_refill (44B160)
void RandomPicker::refill() {
	if (_left)
		return;

	_left = _count;

	for (int i = 0; i < _count; i++) {
		_taken[i] = _out[i];

		if (_taken[i])
			_left--;
	}
}

// array_hasDuplicateAt (464760)
bool hasDuplicateAt(const int *array, int index, int count) {
	for (int i = 0; i < count; i++) {
		if (i != index && array[i] == array[index])
			return true;
	}

	return false;
}

int randomNumber() {
	return g_ngi->_rnd.getRandomNumber(32767);
}

// RandomPicker_pick (44B010): rand() of the exe is the random generator of the engine
int RandomPicker::pick() {
	if (_count <= 0 || _left <= 0)
		return 0;

	int skip = g_ngi->_rnd.getRandomNumber(32767) % _left;
	int number = skip;

	for (int i = 0; i < _count; i++) {
		if (_taken[i])
			continue;

		if (!skip) {
			number = i;
			_taken[i] = 1;
			_left--;
			break;
		}

		skip--;
	}

	if (!_left) {
		_left = _count;

		for (int i = 0; i < _count; i++) {
			_taken[i] = _out[i];

			if (_taken[i])
				_left--;
		}
	}

	return number;
}

} // End of namespace Barmalei

} // End of namespace NGI
