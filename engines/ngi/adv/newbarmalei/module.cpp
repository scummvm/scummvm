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
#include "common/system.h"
#include "common/tokenizer.h"

#include "ngi/ngi.h"
#include "ngi/detection.h"
#include "ngi/debugger/dt-sounds-data.h"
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

// Scene_ctorFromArchive (46A6E0): the sounds of the scene
NGI::Scene *Module::createScene(int sceneId) {
	if (_state)
		_state->_sound.loadList(sceneId);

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

	// the switches of the command line: switches=... in the start actions, stage sc N is boot_param
	Common::StringTokenizer actions(ConfMan.hasKey("start_movie") ? ConfMan.get("start_movie") : Common::String(), ";");

	while (!actions.empty()) {
		const Common::String action = actions.nextToken();

		if (action.hasPrefix("switches="))
			_state->parseSwitches(action.substr(9));
		else if (action.hasPrefix("dttest="))
			_state->_playIntro = false;
	}

	if (ConfMan.hasKey("boot_param") && ConfMan.getInt("boot_param"))
		_state->_startStage = ConfMan.getInt("boot_param");

	const int stage = _state->_startStage;

	return _state->start(stage) && _state->begin();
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

// the files of the game are NL libraries: the scenes, their sounds, the fade tables and the movies
bool Module::isArchiveName(const Common::String &lowerName) {
	return lowerName.hasSuffix(".nl") || lowerName.hasSuffix(".mv");
}

// the scene of the stage that plays (dword_4E9BAC)
NGI::Scene *Module::runningScene() {
	return _state ? _state->_scene : nullptr;
}

// The sound lists of the scenes that are in memory: a row per sound, the list is the scene
bool Module::collectSceneSounds(Common::Array<DT::SceneSound> &rows) {
	if (!_state)
		return true;

	return collectSoundRows(_state->_sound, rows);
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
