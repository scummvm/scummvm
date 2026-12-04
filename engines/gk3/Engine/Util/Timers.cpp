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

#include "gk3/Engine/Util/Timers.h"

#include "common/array.h"

#include "common/system.h"

#include "gk3/Engine/Math/MathUtil.h"

namespace GK3 {

namespace {
// Counter values are milliseconds from OSystem.
// NOTE: some Stopwatches are global, so they are constructed before OSystem exists.
const float kCounterFrequency = 1000.0f;

uint64_t GetCounter() {
	return g_system != nullptr ? g_system->getMillis(true) : 0;
}

struct Timer {
	float secondsRemaining = 0.0f;
	Function<void()> callback = nullptr;
};
// Function-local static avoids a global constructor.
Common::Array<Timer> &TimerList() {
	static Common::Array<Timer> timers;
	return timers;
}
} // namespace

void Timers::Reset() {
	TimerList().clear();
}

void Timers::Update(float deltaTime) {
	// A callback can add timers, which may reallocate the list, so index into it each time and only visit the timers that existed at the start.
	// A callback can also discard all timers.
	const size_t timerCount = TimerList().size();
	for (size_t i = 0; i < timerCount && i < TimerList().size(); ++i) {
		Timer &timer = TimerList()[i];

		// Decrement timers with time remaining.
		if (timer.secondsRemaining > 0.0f) {
			timer.secondsRemaining -= deltaTime;

			// Timer is complete! Execute callbacks.
			if (timer.secondsRemaining <= 0.0f) {
				if (timer.callback != nullptr) {
					auto callback = timer.callback;
					timer.callback = nullptr;
					callback();
				}
			}
		}
	}
}

void Timers::AddTimerSeconds(float seconds, const Function<void()> &finishCallback) {
	// If seconds is zero or less, assume the callback should just be called immediately
	// (Yes, the game does set a zero second timer on at least one occasion.)
	if (seconds <= 0.0f) {
		if (finishCallback != nullptr) {
			finishCallback();
		}
		return;
	}

	// See if we can reuse a previously created timer.
	for (Timer &timer : TimerList()) {
		// Any timer with no callback is effectively useless...
		if (timer.callback == nullptr) {
			timer.secondsRemaining = seconds;
			timer.callback = finishCallback;
			return;
		}
	}

	// Add a new timer to the list.
	Timer timer;
	timer.secondsRemaining = seconds;
	timer.callback = finishCallback;
	TimerList().push_back(timer);
}

void Timers::AddTimerMilliseconds(uint32_t milliseconds, const Function<void()> &finishCallback) {
	return AddTimerSeconds(static_cast<float>(milliseconds) * 0.001f, finishCallback);
}

Stopwatch::Stopwatch() {
	// Reset stopwatch to start tracking time from...RIGHT NOW!
	Reset();
}

void Stopwatch::Reset() {
	// Record starting high resolution counter value.
	mStartCounter = GetCounter();
}

float Stopwatch::GetMilliseconds() const {
	// Convert to milliseconds.
	return GetSeconds() * 1000.0f;
}

float Stopwatch::GetSeconds() const {
	// Get counter delta since stopwatch started.
	uint64_t counter = GetCounter();
	uint64_t counterDelta = counter - mStartCounter;

	// Convert to seconds.
	return static_cast<float>(counterDelta) / kCounterFrequency;
}

} // namespace GK3
