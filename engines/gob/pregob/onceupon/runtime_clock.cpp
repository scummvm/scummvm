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
 *
 * This file is dual-licensed.
 * In addition to the GPLv3 license mentioned above, this code is also
 * licensed under LGPL 2.1. See LICENSES/COPYING.LGPL file for the
 * full text of the license.
 *
 */

#include "common/system.h"
#include "common/util.h"

#include "gob/global.h"
#include "gob/gob.h"

#include "gob/pregob/onceupon/runtime_clock.h"

namespace Gob {

namespace OnceUpon {

RuntimeClock::RuntimeClock(GobEngine *vm) : _vm(vm), _time(0),
	_lastWall(g_system->getMillis()), _speed(MAX<int16>(1, vm->_global->_speedFactor)),
	_pauseDepth(0) {
}

uint32 RuntimeClock::now() const {
	const uint32 wall = g_system->getMillis();
	// Integrate the interval at its previous speed before observing a change.
	// Unsigned subtraction is deliberate: both epochs may wrap naturally.
	if (!_pauseDepth)
		_time += (wall - _lastWall) * _speed;
	_lastWall = wall;
	_speed = MAX<int16>(1, _vm->_global->_speedFactor);
	return _time;
}

void RuntimeClock::pause() {
	now();
	++_pauseDepth;
}

void RuntimeClock::resume() {
	now();
	if (_pauseDepth)
		--_pauseDepth;
}

void RuntimeClock::restart() {
	_time = 0;
	_lastWall = g_system->getMillis();
	_speed = MAX<int16>(1, _vm->_global->_speedFactor);
}

} // End of namespace OnceUpon

} // End of namespace Gob
