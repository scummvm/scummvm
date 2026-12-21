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

#include "ngi/gamemodule.h"
#include "ngi/ngi.h"
#include "ngi/detection.h"
#include "ngi/behavior.h"
#include "ngi/gameloader.h"
#include "ngi/input.h"
#include "ngi/ngiarchive.h"
#include "ngi/interaction.h"
#include "ngi/motion.h"
#include "ngi/scene.h"
#include "ngi/utils.h"
#include "ngi/adv/fullpipe/module.h"
#include "ngi/aw/pilot7/module.h"
#include "ngi/adv/popovich/module.h"
#include "ngi/adv/dobrynya/module.h"
#include "ngi/luntik/luntik1/module.h"
#include "ngi/aw/lostpilots/module.h"
#include "ngi/aw/vladimir/module.h"
#include "ngi/adv/anigames/module.h"
#include "ngi/adv/barmalei2000/module.h"
#include "ngi/adv/halge/module.h"
#include "ngi/adv/mdream/module.h"
#include "ngi/adv/newbarmalei/module.h"
#include "ngi/adv/newrobinson/module.h"

namespace NGI {

bool GameModule::updateDue(uint32 elapsed) {
	return elapsed >= 33;
}

uint32 GameModule::frameMs() {
	return 42;
}

uint32 GameModule::passDelay(uint32 sinceUpdate, bool fastUpdates, bool timedUpdates) {
	return fastUpdates ? 1 : timedUpdates ? 10 : 5;
}

uint32 GameModule::readProjectVersion(MfcArchive &file) {
	return file.readUint32LE();
}

Common::Archive *GameModule::createLibrary(const Common::Path &name) {
	return makeNGIArchive(name);
}

Common::String GameModule::memberName(const Common::String &name) {
	Common::String result(name);

	while (result.contains('\\'))
		result.deleteChar(0);

	return result;
}

bool GameModule::canLoadGameState() {
	return !_vm->usesXMLProject() || _vm->_gameVersion >= 201501;
}

void GameModule::executeQueueCommand(MessageQueue *queue, Command *cmd) {
	warning("GameModule::executeQueueCommand: the game has no queue executor");
}

BehaviorController *GameModule::createBehaviorController() {
	return new BehaviorController();
}

GameLoader *GameModule::createGameLoader() {
	return new GameLoader();
}

CursorController *GameModule::createInputController() {
	return new CursorController();
}

int (*GameModule::messageHandler3())(Command *cmd) {
	return global_messageHandler3;
}

Scene *GameModule::findScene(int sceneId) {
	return _vm->_gameProject->findScene(sceneId);
}

Graphics::PixelFormat GameModule::screenFormat(const Graphics::PixelFormat &host) {
	return host;
}

bool GameModule::presentArea(const Common::Rect &area, const Graphics::PixelFormat &host) {
	return false;
}

int GameModule::stateOfObject(const Common::String &name) {
	return _vm->getStateId(name);
}

InteractionController *GameModule::createInteractionController() {
	return new InteractionController();
}

MctlCompound *GameModule::createMctlCompound() {
	return new MctlCompound();
}

Common::String GameModule::soundDirName(int sceneId) {
	return _vm->_gameProject->_objectIds.findName(sceneId);
}

bool GameModule::isInventoryDrawn() {
	return _vm->_inventoryScene != nullptr;
}

bool GameModule::usesSoundLibs() {
	return !_vm->usesEngine2006();
}

bool GameModule::isArchiveName(const Common::String &lowerName) {
	return lowerName.hasSuffix(".nl") || lowerName.hasSuffix(".nls");
}

Scene *GameModule::runningScene() {
	return _vm->_currentScene;
}

Scene *GameModule::createScene(int sceneId) {
	return new Scene();
}

GameModule *createGameModule(NGIEngine *vm) {
	switch (vm->getGameGID()) {
	case GID_PILOT7:
		return Pilot7::createModule(vm);

	case GID_POPOVICH:
		return Popovich::createModule(vm);

	case GID_LOSTPILOTS:
		return Lostpilots::createModule(vm);

	case GID_DOBRYNYA:
		return Dobrynya::createModule(vm);

	case GID_VLADIMIR:
		return Vladimir::createModule(vm);

	case GID_LUNTIK:
		return Luntik::Luntik1::createModule(vm);

	case GID_MDREAM:
		return Mdream::createModule(vm);

	case GID_NEWROBINSON:
		return Newrobinson::createModule(vm);

	case GID_NEWBARMALEI:
		return Newbarmalei::createModule(vm);

	case GID_BARMALEI2000:
		return Barmalei2000::createModule(vm);

	case GID_HALGE:
		return Halge::createModule(vm);

	case GID_ANIGAMES:
		return AniGames::createModule(vm);

	default:
		return Fullpipe::createModule(vm);
	}
}

} // End of namespace NGI
