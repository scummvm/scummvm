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

#include <cstdio>

#include "gk3/Engine/Util/Log.h"
#include "ThreadPool.h"

namespace GK3 {

// Loader uses a single background thread, for now.
ThreadedTaskQueue Loader::sLoadingTasks(1);

int Loader::sLoadingCount = 0;
std::function<void()> Loader::sLoadingFinishedCallback;
Stopwatch Loader::sLoadingStopwatch;

void Loader::Shutdown()
{
    sLoadingTasks.Shutdown();
}

void Loader::Load(const std::function<void()>& loadFunc)
{
    if(loadFunc != nullptr)
    {
        AddLoadingTask();
        sLoadingTasks.AddTask(loadFunc, []() {
            RemoveLoadingTask();
        });
    }
}

void Loader::DoAfterLoading(const std::function<void()>& callback)
{
    // Save callback.
    if(callback != nullptr)
    {
        sLoadingFinishedCallback = callback;
    }

    // If nothing is loading right now, loading must already be done.
    // So, do the callback right away!
    if(sLoadingCount == 0)
    {
        OnLoadingFinished();
    }
}

void Loader::AddLoadingTask()
{
    // If this is the first loading task added, reset the stopwatch.
    // We are now timing a new "batch" of loading tasks.
    if(sLoadingCount == 0)
    {
        sLoadingStopwatch.Reset();
    }

    ++sLoadingCount;
}

void Loader::RemoveLoadingTask()
{
    --sLoadingCount;

    // If no more active loading tasks, consider the current loading "batch" to be done.
    if(sLoadingCount == 0)
    {
        Logf("Loading completed in %f seconds.", sLoadingStopwatch.GetSeconds());
        OnLoadingFinished();
    }
}

void Loader::OnLoadingFinished()
{
    auto callback = sLoadingFinishedCallback;
    sLoadingFinishedCallback = nullptr;
    if(callback != nullptr)
    {
        callback();
    }
}

} // namespace GK3
