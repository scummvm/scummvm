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
#include "ngi/aw/pilot7/framework.h"
#include "ngi/aw/pilot7/module.h"
#include "ngi/aw/pilot7/overrides.h"

namespace NGI {

namespace Pilot7 {

bool Module::doSetScene(const Entrance &entrance) {
	return Pilot7::doSetScene(entrance);
}

bool Module::canSaveGameState() {
	return canSaveGame();
}

Common::Error Module::loadGameState(int slot) {
	while (_vm->_modalObject)
		_vm->deleteModalObject();

	if (Pilot7::loadGame(slot))
		return Common::kNoError;

	return Common::kReadingFailed;
}

Common::Error Module::saveGameState(int slot, const Common::String &description, bool isAutosave) {
	if (Pilot7::saveGame(slot, description))
		return Common::kNoError;

	return Common::kWritingFailed;
}

bool Module::loadGameData(int scene) {
	return Pilot7::load(scene);
}

void Module::restartGame() {
	Pilot7::restartGame();
}

void Module::restartFromLoop() {
	Pilot7::restartGame();
}

void Module::freeGameLoader() {
	Pilot7::GameLoader_freeMem();
}

void Module::storeSettings() {
	Pilot7::storeVolumeToRegistry();
}

bool Module::updateEvents() {
	return Pilot7::updateEvents();
}

void Module::updateCursorCommon() {
	Pilot7::updateCursorCommon();
}

void Module::closeModalObject() {
	Pilot7::modalClosed();
}

BehaviorController *Module::createBehaviorController() {
	return new Behavior();
}

// pilot7 sets the callback to scene_noSettings (42C3B0)
void Module::messageQueueCallback1(MessageQueue *queue, int par) {
}

Scene *Module::createScene(int sceneId) {
	return Pilot7::createSceneObjectByClass(sceneId);
}

bool Module::updateDue(uint32 elapsed) {
	return Pilot7::updateDue(elapsed);
}

uint32 Module::frameMs() {
	return g_frameMs;
}

uint32 Module::passDelay(uint32 sinceUpdate, bool fastUpdates, bool timedUpdates) {
	if (fastUpdates)
		return 1;

	return Pilot7::passDelay(sinceUpdate);
}

// updateScreen (401660): without a scene the screen is black
void Module::renderWithoutScene() {
	_vm->_backgroundSurface.fillRect(Common::Rect(0, 0, 800, 600), _vm->_backgroundSurface.format.RGBToColor(0, 0, 0));
}

GameModule *createModule(NGIEngine *vm) {
	return new Module(vm);
}

} // End of namespace Pilot7

} // End of namespace NGI
