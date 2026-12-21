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

#include "ngi/adv/anigames/client/pulser.h"

namespace NGI {

namespace AniGames {

Pulser::Pulser(int period) {
	restart(period);
}

uint32 Pulser::now() const {
	return _clock ? *_clock : g_system->getMillis();
}

void Pulser::useClock(const uint32 *clock) {
	_clock = clock;
	_start = now();
	_last = 0;
}

// Pulser_restart (10009B60)
void Pulser::restart(int period) {
	_start = now();
	_last = 0;
	_period = period;
}

// Pulser_pulse (10009C40)
bool Pulser::pulse() {
	const uint32 time = now() - _start;

	if (static_cast<int32>(time - _last) < static_cast<int32>(_period))
		return false;

	_last = time;

	return true;
}

} // End of namespace AniGames

} // End of namespace NGI
