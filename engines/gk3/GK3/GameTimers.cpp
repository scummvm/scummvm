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

#include "gk3/GK3/GameTimers.h"

#include "common/array.h"

#include "gk3/GK3/Actions/ActionManager.h"
#include "gk3/Engine/Persistence/PersistState.h"

namespace GK3 {

namespace {
// Timers that tick down and execute a specific noun/verb combo action when done.
struct GameTimer {
	float secondsRemaining = 0.0f;
	Common::String noun;
	Common::String verb;

	void OnPersist(PersistState &ps) {
		ps.Xfer(secondsRemaining);
		ps.Xfer(noun);
		ps.Xfer(verb);
	}
};

// Timers that are active.
// Function-local static avoids a global constructor.
Common::Array<GameTimer> &GameTimerList() {
	static Common::Array<GameTimer> gameTimers;
	return gameTimers;
}
} // namespace

void GameTimers::Update(float deltaTime) {
	// Decrement any game timers.
	for (int i = GameTimerList().size() - 1; i >= 0; --i) {
		GameTimerList()[i].secondsRemaining -= deltaTime;

		// If another action is already playing, we wait until it is finished before executing this one (and removing it from the list).
		if (GameTimerList()[i].secondsRemaining <= 0.0f && !gActionManager->IsActionPlaying()) {
			gActionManager->ExecuteBackgroundAction(GameTimerList()[i].noun, GameTimerList()[i].verb);
			GameTimerList().erase(GameTimerList().begin() + i);
		}
	}
}

void GameTimers::Reset() {
	GameTimerList().clear();
}

void GameTimers::Set(const Common::String &noun, const Common::String &verb, float seconds) {
	// If seconds are zero or less (this does happen from time to time), just execute action immediately and return.
	if (seconds <= 0.0f && !gActionManager->IsActionPlaying()) {
		gActionManager->ExecuteBackgroundAction(noun, verb);
		return;
	}

	// Otherwise, add to tracked timers.
	GameTimerList().emplace_back();
	GameTimerList().back().secondsRemaining = seconds;
	GameTimerList().back().noun = noun;
	GameTimerList().back().verb = verb;
}

void GameTimers::OnPersist(PersistState &ps) {
	Common::Array<GameTimer> &mGameTimers = GameTimerList();
	ps.Xfer(mGameTimers);
}

} // namespace GK3
