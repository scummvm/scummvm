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

#include "common/system.h"

#include "ngi/adv/anigames/timer.h"

namespace NGI {

namespace AniGames {

uint64 HiResTimer::raw() const {
	return _manual ? _manualTicks : g_system->getMillis();
}

// HiResTimer_now (45B3A0)
uint64 HiResTimer::now() const {
	if (_pauseCount > 0)
		return _pausedAt;

	return raw() - _offset;
}

// HiResTimer_pause (45B400)
void HiResTimer::pause() {
	if (_pauseCount == 0)
		_pausedAt = now();

	_pauseCount++;
}

// HiResTimer_resume (45B420)
void HiResTimer::resume() {
	if (_pauseCount > 0)
		_pauseCount--;

	if (_pauseCount == 0)
		_offset = now() - _pausedAt + _offset;
}

} // End of namespace AniGames

} // End of namespace NGI
