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

#include "common/config-manager.h"
#include "common/events.h"
#include "common/system.h"

#include "engines/util.h"

#include "graphics/framelimiter.h"

#include "magicturn/detection.h"
#include "magicturn/input.h"
#include "magicturn/magicturn.h"

namespace MagicTurn {

MagicTurnEngine::MagicTurnEngine(OSystem *syst, const ADGameDescription *gameDesc) : Engine(syst),
		_gameDescription(gameDesc) {
	ConfMan.registerDefault("invert_y", false);
}

MagicTurnEngine::~MagicTurnEngine() {
	_system->lockMouse(false);
}

Common::String MagicTurnEngine::getGameId() const {
	return _gameDescription->gameId;
}

bool MagicTurnEngine::hasFeature(EngineFeature f) const {
	return (f == kSupportsReturnToLauncher) ||
		(f == kSupportsChangingOptionsDuringRuntime);
}

Common::Error MagicTurnEngine::run() {
	initGraphics(640, 480);
	_system->lockMouse(true);

	mainLoop();
	return Common::kNoError;
}

void MagicTurnEngine::mainLoop() {
	Graphics::FrameLimiter limiter(_system, ConfMan.getInt("engine_speed"));
	while (!shouldQuit()) {
		limiter.startFrame();
		processEvents();
		limiter.delayBeforeSwap();
		_system->updateScreen();
	}
}

void MagicTurnEngine::processEvents() {
	Common::Event event;
	while (_eventMan->pollEvent(event)) {
		switch (event.type) {
		case Common::EVENT_CUSTOM_ENGINE_ACTION_START:
			processAction(event.customType, true);
			break;
		case Common::EVENT_CUSTOM_ENGINE_ACTION_END:
			processAction(event.customType, false);
			break;
		default:
			break;
		}
	}
}

void MagicTurnEngine::processAction(uint action, bool pressed) {
	if (action == kActionMenu && pressed)
		openMainMenuDialog();
}

void MagicTurnEngine::pauseEngineIntern(bool pause) {
	Engine::pauseEngineIntern(pause);
	_system->lockMouse(!pause);
}

} // End of namespace MagicTurn
