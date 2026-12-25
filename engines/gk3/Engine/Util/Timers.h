/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3 of the License.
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

/*
 * Based on G-Engine (https://github.com/kromenak/gengine),
 * Copyright (C) Clark Kromenaker and the G-Engine contributors.
 */

// Helper for setting timers that execute a callback when finished.
// Also a helper for tracking the passage of time.
//
#ifndef GK3_ENGINE_UTIL_TIMERS_H
#define GK3_ENGINE_UTIL_TIMERS_H

#include "common/scummsys.h"

#include "gk3/Engine/Util/Function.h"

namespace GK3 {

namespace Timers {
void Update(float deltaTime);

void AddTimerSeconds(float seconds, const Function<void()> &finishCallback);
void AddTimerMilliseconds(uint32_t milliseconds, const Function<void()> &finishCallback);

// Discards all pending timers without executing them (their callbacks may refer to objects that no longer exist).
void Reset();

// TODO: Could be useful to have a way to cancel/remove a timer, perhaps using a handle system.
}; // namespace Timers

// A Stopwatch allows you to track how much time has passed since it was created or reset.
class Stopwatch {
public:
	Stopwatch();
	void Reset();
	float GetMilliseconds() const;
	float GetSeconds() const;

private:
	// The counter value (milliseconds) when the stopwatch was created/reset.
	uint64_t mStartCounter = 0L;
};

} // namespace GK3

#endif
