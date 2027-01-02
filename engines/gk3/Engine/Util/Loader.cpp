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

#include "gk3/Engine/Util/Loader.h"

#include "gk3/Engine/Util/Log.h"

namespace GK3 {

int Loader::sLoadingCount = 0;
Function<void()> &Loader::LoadingFinishedCallback() {
	static Function<void()> callback;
	return callback;
}

Stopwatch &Loader::LoadingStopwatch() {
	static Stopwatch stopwatch;
	return stopwatch;
}

/*static*/ void Loader::Reset() {
	sLoadingCount = 0;
	LoadingFinishedCallback() = nullptr;
}

void Loader::Load(const Function<void()> &loadFunc) {
	if (loadFunc != nullptr) {
		AddLoadingTask();
		loadFunc();
		RemoveLoadingTask();
	}
}

void Loader::DoAfterLoading(const Function<void()> &callback) {
	// Save callback.
	if (callback != nullptr) {
		LoadingFinishedCallback() = callback;
	}

	// If nothing is loading right now, loading must already be done.
	// So, do the callback right away!
	if (sLoadingCount == 0) {
		OnLoadingFinished();
	}
}

void Loader::AddLoadingTask() {
	// If this is the first loading task added, reset the stopwatch.
	// We are now timing a new "batch" of loading tasks.
	if (sLoadingCount == 0) {
		LoadingStopwatch().Reset();
	}

	++sLoadingCount;
}

void Loader::RemoveLoadingTask() {
	--sLoadingCount;

	// If no more active loading tasks, consider the current loading "batch" to be done.
	if (sLoadingCount == 0) {
		Logf("Loading completed in %f seconds.", LoadingStopwatch().GetSeconds());
		OnLoadingFinished();
	}
}

void Loader::OnLoadingFinished() {
	auto callback = LoadingFinishedCallback();
	LoadingFinishedCallback() = nullptr;
	if (callback != nullptr) {
		callback();
	}
}

} // namespace GK3
