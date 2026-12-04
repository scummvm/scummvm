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
// Also helpers for tracking the passage of time.
//
#ifndef GK3_ENGINE_UTIL_TIMERS_H
#define GK3_ENGINE_UTIL_TIMERS_H

#include <cstdint>
#include <functional>

namespace GK3 {

namespace Timers
{
    void Update(float deltaTime);

    void AddTimerSeconds(float seconds, const std::function<void()>& finishCallback);
    void AddTimerMilliseconds(uint32_t milliseconds, const std::function<void()>& finishCallback);

    //TODO: Could be useful to have a way to cancel/remove a timer, perhaps using a handle system.
};

// A Stopwatch allows you to track how much time has passed since it was created or reset.
class Stopwatch
{
public:
    Stopwatch();
    void Reset();
    float GetMilliseconds() const;
    float GetSeconds() const;

private:
    // The frequency of the high resolution counter; cached to avoid retrieving it every call.
    // Per docs, this value doesn't change during program execution.
    float mCounterFrequency = 0.0f;

    // The high resolution counter value when the stopwatch was created/reset.
    uint64_t mStartCounter = 0L;
};

// The DeltaTimer can be used to calculate how much time has passed since time was last queried.
class DeltaTimer
{
public:
    DeltaTimer();
    float GetDeltaTime();
    float GetDeltaTimeWithFpsThrottle(uint32_t maxFps, float maxDeltaTime);

private:
    // The frequency of the high resolution counter; cached to avoid retrieving it every call.
    // Per docs, this value doesn't change during program execution.
    float mCounterFrequency = 0.0f;

    // The high resolution counter value when delta time was last calculated.
    uint64_t mLastCounter = 0L;
};

} // namespace GK3

#endif
