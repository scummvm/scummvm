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

#include "graphics/framelimiter.h"

#include "magicturn/detection.h"
#include "magicturn/gfx.h"
#include "magicturn/input.h"
#include "magicturn/magicturn.h"
#include "magicturn/materialmanager.h"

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
	// The TinyGL renderer does not support arbitrary resolutions for now
	const bool softRenderer = determineRendererType() == Graphics::kRendererTypeTinyGL;

	return (f == kSupportsReturnToLauncher) ||
		(f == kSupportsChangingOptionsDuringRuntime) ||
		(f == kSupportsArbitraryResolutions && !softRenderer);
}

void MagicTurnEngine::createGame() {
	_materialManager.reset(new MaterialManager(*_gfx));
}

Common::Error MagicTurnEngine::run() {
	_gfx.reset(createRenderer(_system));
	_gfx->init();
	_gfx->clear();
	createGame();

	_system->lockMouse(true);

	mainLoop();
	return Common::kNoError;
}

void MagicTurnEngine::mainLoop() {
	Graphics::FrameLimiter limiter(_system, ConfMan.getInt("engine_speed"));
	while (!shouldQuit()) {
		limiter.startFrame();
		processEvents();
		drawFrame();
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
		case Common::EVENT_SCREEN_CHANGED:
			_gfx->computeScreenViewport();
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

void MagicTurnEngine::drawFrame() {
	_gfx->clear();
	_gfx->flipBuffer();
}

void MagicTurnEngine::pauseEngineIntern(bool pause) {
	Engine::pauseEngineIntern(pause);
	if (!_gfx) {
		// This method may be called before the engine is fully initialized
		return;
	}

	_system->lockMouse(!pause);
	if (!pause) {
		// The user may have resized the window while the engine was paused
		_gfx->computeScreenViewport();
	}
}

} // End of namespace MagicTurn
