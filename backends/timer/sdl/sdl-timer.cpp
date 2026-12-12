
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

#include "common/scummsys.h"

#if defined(SDL_BACKEND)

#include "backends/timer/sdl/sdl-timer.h"

#include "common/textconsole.h"

#if SDL_VERSION_ATLEAST(2, 0, 0)

// The timer runs on a thread of its own, not on SDL_AddTimer: sdl2-compat keeps the callback and its
// parameter in a property set that can be gone when the timer thread reads it (the callback then gets
// a null parameter, or the thread locks a freed property set), at the start and at the end of a run.
static int SDLCALL timer_thread(void *data) {
	((SdlTimerManager *)data)->timerThread();
	return 0;
}

static const Uint32 kTimerInterval = 10;

SdlTimerManager::SdlTimerManager() : _thread(nullptr), _stopRequested(false) {
#if !SDL_VERSION_ATLEAST(3, 0, 0)
	// Initializes the SDL timer subsystem
	if (SDL_InitSubSystem(SDL_INIT_TIMER) == -1) {
		error("Could not initialize SDL: %s", SDL_GetError());
	}
#endif

	_thread = SDL_CreateThread(timer_thread, "ScummVMTimer", this);
	if (!_thread)
		error("Could not create the timer thread: %s", SDL_GetError());
}

SdlTimerManager::~SdlTimerManager() {
	{
		Common::StackLock lock(_stopMutex);
		_stopRequested = true;
	}
	SDL_WaitThread(_thread, nullptr);

#if !SDL_VERSION_ATLEAST(3, 0, 0)
	SDL_QuitSubSystem(SDL_INIT_TIMER);
#endif
}

void SdlTimerManager::timerThread() {
	Uint32 next = SDL_GetTicks() + kTimerInterval;
	for (;;) {
		{
			Common::StackLock lock(_stopMutex);
			if (_stopRequested)
				return;
		}
		const Uint32 now = SDL_GetTicks();
		if ((int32)(next - now) > 0) {
			SDL_Delay(MIN<Uint32>(next - now, kTimerInterval));
			continue;
		}
		handler();
		next += kTimerInterval;
		// a long handler: do not run the missed ticks one after the other
		if ((int32)(next - SDL_GetTicks()) < 0)
			next = SDL_GetTicks() + kTimerInterval;
	}
}

#else

static Uint32 timer_handler(Uint32 interval, void *param) {
	((DefaultTimerManager *)param)->handler();
	return interval;
}

static DefaultTimerManager *s_singleTimerManager = nullptr;

static Uint32 single_timer_handler(Uint32 interval) {
	s_singleTimerManager->handler();
	return interval;
}

SdlTimerManager::SdlTimerManager() {
	// Initializes the SDL timer subsystem
	if (SDL_InitSubSystem(SDL_INIT_TIMER) == -1) {
		error("Could not initialize SDL: %s", SDL_GetError());
	}

	// Creates the timer callback
	_timerID = SDL_AddTimer(10, &timer_handler, this);

	// SDL 1.2 built without thread support cannot create multiple
	// timers but still provides the single legacy timer.
	if (!_timerID) {
		s_singleTimerManager = this;
		if (SDL_SetTimer(10, &single_timer_handler) == -1)
			error("Could not create SDL timer: %s", SDL_GetError());
	}
}

SdlTimerManager::~SdlTimerManager() {
	// Removes the timer callback
	if (!_timerID) {
		SDL_SetTimer(0, nullptr);
		s_singleTimerManager = nullptr;
	} else {
		SDL_RemoveTimer(_timerID);
	}

	SDL_QuitSubSystem(SDL_INIT_TIMER);
}

#endif

#endif
