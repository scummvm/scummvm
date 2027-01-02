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

// Loader tracks outstanding background tasks and performs them on background threads.
// Ideally, any loading work the game does that can go through the loader probably should!
//
// Keep in mind: when the loader is running, the game is not playable. A spinning loading cursor is displayed.
// So, only use it when some work needs to be done before the game can continue playing.
//
#ifndef GK3_ENGINE_UTIL_LOADER_H
#define GK3_ENGINE_UTIL_LOADER_H

#include "gk3/Engine/Util/Function.h"

#include "gk3/Engine/Util/Timers.h"

namespace GK3 {

class Loader {
public:
	// NOTE: under ScummVM, loading runs synchronously on the main thread.
	static void Load(const Function<void()> &loadFunc);
	static void DoAfterLoading(const Function<void()> &callback);

	static void AddLoadingTask();
	static void RemoveLoadingTask();
	static bool IsLoading() { return sLoadingCount > 0; }

	// Forgets any in-progress loading (e.g. if the engine quit mid-load) and any pending callback.
	static void Reset();

private:
	// Number of loading tasks.
	static int sLoadingCount;

	// Callback for when loading finishes.
	static Function<void()> &LoadingFinishedCallback();

	// Tracks how long loading takes and outputs some timing data to the log.
	static Stopwatch &LoadingStopwatch();

	static void OnLoadingFinished();
};

} // namespace GK3

#endif
