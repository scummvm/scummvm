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

#ifndef NGI_ANIGAMES_TIMER_H
#define NGI_ANIGAMES_TIMER_H

#include "common/scummsys.h"

namespace NGI {

namespace AniGames {

// The high resolution timer of Leo.exe (45B340): ticks that stop while it is paused
class HiResTimer {
public:
	HiResTimer() {}

	// HiResTimer_now (45B3A0)
	uint64 now() const;
	// HiResTimer_pause (45B400), HiResTimer_resume (45B420), HiResTimer_setPaused (45B460)
	void pause();
	void resume();
	void setPaused(bool paused) {
		if (paused)
			pause();
		else
			resume();
	}
	// HiResTimer_isPaused (45B480)
	bool isPaused() const { return _pauseCount > 0; }

	// FrameList_updateClock (4105D0): the ticks of the frame
	void update() { _ticks = now(); }
	uint64 ticks() const { return _ticks; }
	// the seconds of one tick
	float scale() const { return _scale; }
	// the seconds from a tick of an earlier frame to this one (Clock_secondsSince 411FD0)
	double secondsSince(uint64 stamp) const { return (double)(int64)(_ticks - stamp) * _scale; }

	// the ticks come from a counter set by the caller instead of the system clock
	void setManual(bool manual) { _manual = manual; }
	void advanceManual(uint64 ticks) { _manualTicks += ticks; }

private:
	uint64 raw() const;

	uint64 _offset = 0;
	uint64 _pausedAt = 0;
	int _pauseCount = 0;
	float _scale = 0.001f;
	uint64 _ticks = 0;
	bool _manual = false;
	uint64 _manualTicks = 0;
};

// An element of the frame list that works once per frame (slot 0, FrameList_run 411A90)
class Ticker {
public:
	virtual ~Ticker() {}

	virtual void tick() = 0;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
