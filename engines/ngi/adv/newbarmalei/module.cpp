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
#include "ngi/detection.h"
#include "ngi/adv/newbarmalei/module.h"
#include "ngi/adv/newbarmalei/newbarmalei.h"
#include "ngi/adv/newbarmalei/scene.h"

namespace NGI {

namespace Newbarmalei {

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
	return new Loader();
}

NGI::Scene *Module::createScene(int sceneId) {
	return new Scene();
}

// project_load (47C380) and Game_start (45B3A0)
bool Module::loadGameData(int scene) {
	_vm->_gameLoader.reset(createGameLoader());

	if (!_vm->_gameLoader->loadFile(_vm->getGameFile()))
		return false;

	_state.reset(new Game());

	if (!_state->init())
		return false;

	return _state->start(1);
}

void Module::freeGameLoader() {
	_state.reset();
	_vm->_gameLoader.reset();
}

// MessageQueue_next (46DAE0): the command goes to ExCommand_handle
void Module::executeQueueCommand(MessageQueue *queue, Command *cmd) {
	if (_state)
		_state->handleCommand(cmd, queue);
}

bool Module::updateEvents() {
	if (_state)
		_state->pumpEvents();

	return false;
}

// App_onIdle (464690)
bool Module::updateScreen(uint32 elapsed) {
	if (_state)
		_state->onIdle(g_system->getMillis());

	return true;
}

// the files of the game are NL libraries: the scenes, their sounds and the fade tables
bool Module::isArchiveName(const Common::String &lowerName) {
	return lowerName.hasSuffix(".nl");
}

GameModule *createModule(NGIEngine *vm) {
	return new Module(vm);
}

Game *activeGame() {
	if (!g_ngi || g_ngi->getGameGID() != GID_NEWBARMALEI)
		return nullptr;

	return static_cast<Module *>(g_ngi->_game.get())->game();
}

} // End of namespace Newbarmalei

} // End of namespace NGI
