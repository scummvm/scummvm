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

#ifndef BACKENDS_TIMER_SDL_H
#define BACKENDS_TIMER_SDL_H

#include "backends/timer/default/default-timer.h"

#include "backends/platform/sdl/sdl-sys.h"

/**
 * SDL timer manager. Setups the timer callback for
 * DefaultTimerManager.
 */
class SdlTimerManager : public DefaultTimerManager {
public:
	SdlTimerManager();
	virtual ~SdlTimerManager();

	/** Called by the timer, returns false to end it. */
	bool tick();

protected:
	SDL_TimerID _timerID;
	volatile bool _isStopping;
	volatile bool _hasStopped;
};


#endif
