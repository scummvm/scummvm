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

#include "ngi/ngi.h"
#include "ngi/adv/anigames/module.h"
#include "ngi/adv/anigames/scene.h"
#include "ngi/adv/barmalei/data.h"

namespace NGI {

namespace AniGames {

Module::Module(NGIEngine *vm) : GameModule(vm) {
}

Module::~Module() {
}

Common::Error Module::loadGameState(int slot) {
	return Common::kReadingFailed;
}

Common::Error Module::saveGameState(int slot, const Common::String &description, bool isAutosave) {
	return Common::kWritingFailed;
}

GameLoader *Module::createGameLoader() {
	return new Barmalei::Loader();
}

NGI::Scene *Module::createScene(int sceneId) {
	return new Scene();
}

// ExCommand_handle (1002CAC0)
void Module::executeQueueCommand(MessageQueue *queue, Command *cmd) {
	if (_core)
		_core->handleCommand(cmd, queue);
}

// the scene that was started last
NGI::Scene *Module::runningScene() {
	return _core ? _core->_scene : nullptr;
}

// ngiTuneDirectDraw 0x2004 of Leo.exe: the virtual screen is RGB565 whatever the host has
Graphics::PixelFormat Module::screenFormat(const Graphics::PixelFormat &host) {
	return Graphics::PixelFormat(2, 5, 6, 5, 0, 11, 5, 0, 0);
}

bool Module::loadGameData(int scene) {
	_vm->_gameLoader.reset(createGameLoader());

	// view_reset (1002D900)
	_vm->_sceneRect = Common::Rect(0, 0, 1023, 767);
	_core.reset(new Core());

	return _vm->_gameLoader->loadFile(_vm->getGameFile());
}

void Module::freeGameLoader() {
	_core.reset();
	_vm->_gameLoader.reset();
}

// the events are read so that the window can be closed
bool Module::updateEvents() {
	Common::Event event;

	while (g_system->getEventManager()->pollEvent(event)) {
	}

	return false;
}

// the cleared screen of the first frame
bool Module::updateScreen(uint32 elapsed) {
	if (!_shown) {
		_shown = true;
		_vm->_backgroundSurface.clear();
		_vm->presentRect(0, 0, _vm->_backgroundSurface.w, _vm->_backgroundSurface.h);
		g_system->updateScreen();
	}

	return true;
}

GameModule *createModule(NGIEngine *vm) {
	return new Module(vm);
}

} // End of namespace AniGames

} // End of namespace NGI
