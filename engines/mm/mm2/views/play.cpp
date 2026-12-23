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

#include "common/system.h"
#include "mm/mm2/data/resident.h"
#include "mm/mm2/metaengine.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/timing.h"
#include "mm/mm2/views/play.h"
#include "mm/mm2/views/play/runtime_services.h"
#include "mm/mm2/views/views.h"

namespace MM {
namespace MM2 {
namespace Views {

void PlayView::draw() {
	if (!_framePending)
		return;
	_framePending = false;
	_panels.draw();
	_mapView.draw();
	_panels.redrawSidePanel();
}

void PlayView::rebuildScreen(PlayPanelsView::Frame frame) {
	_panels.prepareFrame(frame);
	_mapView.prepareScene();
	_framePending = true;
	if (g_engine->focusedView() == this) {
		redraw();
		g_engine->drawElements();
	} else {
		draw();
	}
}

void PlayView::inputReady() {
	if (!_stepping && _phase == kWaitForKey)
		tick();
}

bool PlayView::nextInputPoll(uint32 &deadline) const {
	if (_phase != kWaitForKey || g_engine->_playState.resident[Data::kOutdoors])
		return false;
	const uint32 elapsed = g_system->getMillis() - g_engine->_timerOrigin;
	const int32 remaining = (int32)(_nextPollTick - (uint32)(millisToTimerTicks(elapsed)));
	deadline = g_engine->_timerOrigin + (remaining > 0 ? timerWaitEnd(elapsed, remaining) : elapsed);
	return true;
}

bool PlayView::advance() {
	MM2Engine &engine = *g_engine;
	if (_phase == kStartSession) {
		startPlaySession();
		_phase = kBeginTurn;
	}
	RuntimeServices &services = *_playServices;
	Common::Array<byte> &resident = engine._playState.resident;
	while (!engine.shouldQuit()) {
		if (effectPending()) {
			if (!advanceEffect(g_system->getMillis()))
				return false;
			if (effectPending())
				return true;
		}
		const bool resume = engine.hasPendingRestore();
		if (resume) {
			_phase = kBeginTurn;
			_input.clear();
			if (!restorePendingSave())
				error("MM2: Could not restore saved game resources");
		}
		bool noInputTurn = false;
		if (_phase == kAfterCommand) {
			if (!Game::finishPlayCommand(_commandKey, resident.data(), services))
				return false;
			_phase = kFinishTurn;
		}
		if (_phase != kFinishTurn) {
			const bool firstPoll = _phase == kBeginTurn || _phase == kAfterDeath || _phase == kAfterTileEvent || _phase == kAfterSearch;
			if (firstPoll) {
				bool needsInput;
				const bool ok = _phase == kAfterDeath ? Game::beginLivingTurn(resident.data(), resident.size(), services, services, needsInput) :
					_phase == kAfterSearch ? Game::endTileEvents(resident.data(), resident.size(), needsInput) :
					_phase == kAfterTileEvent ?
					Game::continueTileEvents(resident.data(), resident.size(), services, needsInput) :
					Game::beginPlayTurn(resident.data(), resident.size(), services, services, resume, needsInput);
				if (!ok)
					return false;
				if (services.isTurnSuspended()) {
					if (engine.focusedView() == &engine._views->_partyRecovery && engine._views->_partyRecovery.isDeath())
						_phase = kAfterDeath;
					else
						_phase = engine.focusedView() == &engine._views->_search ? kAfterSearch : kAfterTileEvent;
					return true;
				}
				if (needsInput)
					_phase = kWaitForKey;
			}
			uint16 key = 0;
			if (_phase == kWaitForKey) {
				key = pollCommand(firstPoll);
				if (!key || engine.hasPendingRestore())
					return true;
			}
			_phase = kFinishTurn;
			if (!Game::runPlayCommand(resident.data(), resident.size(), services, services, key))
				return false;
			if (engine.shouldQuit() || engine.focusedView() != this) {
				_commandKey = key == 'r' ? 'R' : key;
				_phase = kAfterCommand;
				return true;
			}
			if (effectPending())
				return true;
			noInputTurn = !key;
		}
		if (!Game::finishPlayTurn(resident.data(), resident.size(), services))
			return false;
		_phase = kBeginTurn;
		if (noInputTurn)
			return true;
	}
	return true;
}

uint16 PlayView::pollCommand(bool firstPoll) {
	MM2Engine &engine = *g_engine;
	if (engine._playState.resident[Data::kOutdoors]) {
		engine.handleAutoSave();
		return pollKey();
	}

	const uint32 now = (uint32)(engine.timerTicks());
	if (firstPoll) {
		_nextPollTick = now;
		_pollsLeft = 0;
	}
	if ((int32)(now - _nextPollTick) < 0)
		return 0;
	const uint32 pollTicks = 5, framePolls = 2 * 8 + 1;
	if (now - _nextPollTick >= framePolls * pollTicks)
		_nextPollTick = now;
	while ((int32)(now - _nextPollTick) >= 0) {
		if (!_pollsLeft) {
			engine.getScreen()->selectPage(0);
			engine.handleAutoSave();
			_mapView.advanceSprites();
			_pollsLeft = framePolls;
		}
		_nextPollTick += pollTicks;
		--_pollsLeft;
		if ((int32)(now - _nextPollTick) < 0)
			return pollKey();
	}
	return 0;
}

bool PlayView::tick() {
	if (_stepping)
		return false;
	_stepping = true;
	const bool ok = advance();
	_stepping = false;
	if (!ok && !g_engine->shouldQuit()) {
		const char *missing = g_engine->playView()._playServices->missing;
		error("MM2: %s is not implemented", missing ? missing : "play loop operation");
	}
	return true;
}

} // namespace Views
} // namespace MM2
} // namespace MM
