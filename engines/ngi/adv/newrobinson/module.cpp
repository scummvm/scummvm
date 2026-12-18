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

#include "ngi/ngi.h"
#include "ngi/detection.h"
#include "ngi/adv/newrobinson/module.h"
#include "ngi/debugger/dt-sounds-data.h"
#include "ngi/adv/newrobinson/newrobinson.h"

namespace NGI {

namespace Newrobinson {

Module::Module(NGIEngine *vm) : GameModule(vm) {
}

Module::~Module() {
}

bool Module::doSetScene(const Entrance &entrance) {
	return true;
}

bool Module::canSaveGameState() {
	return _state && _state->_idleEnabled && !_state->_menuActive && _state->_sceneIndex >= 0;
}

bool Module::canLoadGameState() {
	return _state && _state->_loaded && _state->_sceneIndex >= 0;
}

Common::Error Module::loadGameState(int slot) {
	if (!_state || !_state->loadSlot(slot))
		return Common::kReadingFailed;

	_state->_menuActive = 0;
	_state->_menuPending = 0;
	_state->_firstRun = 0;

	return Common::kNoError;
}

Common::Error Module::saveGameState(int slot, const Common::String &description, bool isAutosave) {
	Common::Array<byte> thumbnail;

	if (!_state)
		return Common::kWritingFailed;

	_state->makeThumbnail(thumbnail);

	return _state->saveSlot(slot, description, isAutosave, thumbnail) ? Common::kNoError : Common::kWritingFailed;
}

// app_init (409060): the game is loaded from STARTUP.INF of the data folder
bool Module::loadGameData(int scene) {
	_state.reset(new Game());

	return _state->init();
}

void Module::restartGame() {
}

void Module::restartFromLoop() {
}

void Module::freeGameLoader() {
	_state.reset();
}

bool Module::updateEvents() {
	if (_state)
		_state->handleEvents();

	return false;
}

void Module::updateCursorCommon() {
}

void Module::closeModalObject() {
}

void Module::messageQueueCallback1(MessageQueue *queue, int par) {
}

// App_OnIdle (421CA0)
bool Module::updateScreen(uint32 elapsed) {
	if (_state)
		_state->onIdle();

	return true;
}

// App_OnIdle (421CA0) spins: there is no frame limiter, the script delays set the pace
bool Module::updateDue(uint32 elapsed) {
	return true;
}

uint32 Module::frameMs() {
	return 1;
}

uint32 Module::passDelay(uint32 sinceUpdate, bool fastUpdates, bool timedUpdates) {
	return 1;
}

// 256 colour pictures are converted by the game when shown; the screen has the host format
Graphics::PixelFormat Module::screenFormat(const Graphics::PixelFormat &host) {
	return host;
}

// the files of the game are NL files: .dan, .dat, .mv in the folders, .wdt and .sdt of MiniGame.dll
bool Module::isArchiveName(const Common::String &lowerName) {
	return lowerName.hasSuffix(".dan") || lowerName.hasSuffix(".dat") || lowerName.hasSuffix(".mv") || lowerName.hasSuffix(".wdt") ||
		lowerName.hasSuffix(".sdt");
}

GameModule *createModule(NGIEngine *vm) {
	return new Module(vm);
}

// the sound variables of the scenes: the wave of a variable is a member of the wave library
bool Module::collectSceneSounds(Common::Array<DT::SceneSound> &rows) {
	if (!_state)
		return true;

	for (uint i = 0; i < _state->_scenes.size(); i++) {
		const Scene &place = _state->_scenes[i];

		for (uint j = 0; j < place._soundVars.size(); j++) {
			const SoundVariable &variable = place._soundVars[j];
			DT::SceneSound row;

			row._list = i;
			row._id = j;
			row._name = place._name + " " + variable._name;
			row._file = variable._wave.hasSuffixIgnoreCase(".wav") ? variable._wave : variable._wave + ".wav";
			row._inLibrary = true;
			row._type = "scene variable";
			row._playing = variable._sound && variable._sound->isPlaying();
			row._copies = row._playing ? 1 : 0;

			rows.push_back(row);
		}
	}

	return true;
}

Game *activeGame() {
	Module *module = g_ngi ? dynamic_cast<Module *>(g_ngi->_game.get()) : nullptr;

	return module ? module->game() : nullptr;
}

} // End of namespace Newrobinson

} // End of namespace NGI
