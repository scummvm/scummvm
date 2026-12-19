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

#include "ngi/ngi.h"
#include "ngi/debugger/dt-sounds-data.h"
#include "ngi/adv/barmalei2000/module.h"
#include "ngi/adv/barmalei/data.h"
#include "ngi/adv/newbarmalei/module.h"
#include "ngi/adv/newbarmalei/scene.h"

namespace NGI {

namespace Barmalei2000 {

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

// the sound list of the scene is read before the scene
NGI::Scene *Module::createScene(int sceneId) {
	if (_sound)
		_sound->loadList(sceneId);

	return new Newbarmalei::Scene();
}

// project_load (46D4B0): the project names the scenes, their data is read when a scene is asked for
bool Module::loadGameData(int scene) {
	_vm->_gameLoader.reset(createGameLoader());

	if (!_vm->_gameLoader->loadFile(_vm->getGameFile()))
		return false;

	_sound.reset(new Newbarmalei::SoundSystem(nullptr));
	_sound->init(true);

	return true;
}

void Module::freeGameLoader() {
	_sound.reset();
	_vm->_gameLoader.reset();
}

// the files of the game are NL libraries: the scenes, their sounds, the fade tables and the movies
bool Module::isArchiveName(const Common::String &lowerName) {
	return lowerName.hasSuffix(".nl") || lowerName.hasSuffix(".mv");
}

// The sound lists of the scenes that are in memory
bool Module::collectSceneSounds(Common::Array<DT::SceneSound> &rows) {
	if (!_sound)
		return true;

	return Newbarmalei::collectSoundRows(*_sound, rows);
}

GameModule *createModule(NGIEngine *vm) {
	return new Module(vm);
}

} // End of namespace Barmalei2000

} // End of namespace NGI
