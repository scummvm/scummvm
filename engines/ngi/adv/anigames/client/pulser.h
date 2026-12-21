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


#ifndef NGI_ANIGAMES_CLIENT_PULSER_H
#define NGI_ANIGAMES_CLIENT_PULSER_H

#include "common/scummsys.h"

namespace NGI {

namespace AniGames {

/** Pulser (0x18 bytes, ctor 10009770): true once in a period of milliseconds */
class Pulser {
public:
	explicit Pulser(int period);

	/** Pulser_restart (10009B60) */
	void restart(int period);
	/** Pulser_pulse (10009C40) */
	bool pulse();
	/** The milliseconds that are read instead of the system clock (tests), null for the clock */
	void useClock(const uint32 *clock);

private:
	uint32 now() const;

	/** +0 */
	uint32 _period;
	/** +8: the time of the last pulse, from the start */
	uint32 _last = 0;
	/** +16 */
	uint32 _start = 0;
	const uint32 *_clock = nullptr;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
