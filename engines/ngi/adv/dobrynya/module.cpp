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
#include "ngi/adv/dobrynya/framework.h"
#include "ngi/adv/dobrynya/module.h"

namespace NGI {

namespace Dobrynya {

Scene *Module::createScene(int sceneId) {
	return Dobrynya::createSceneObject(sceneId);
}

bool Module::doSetScene(const Entrance &entrance) {
	return Dobrynya::doSetScene(entrance);
}

bool Module::loadGameData(int scene) {
	return Dobrynya::load(scene);
}

void Module::restartGame() {
	Dobrynya::restartGame();
}

void Module::restartFromLoop() {
	Dobrynya::restartGame();
}

void Module::freeGameLoader() {
	Dobrynya::GameLoader_freeMem();
}

void Module::updateCursorCommon() {
	Dobrynya::updateCursorCommon();
}

void Module::closeModalObject() {
	Dobrynya::modalClosed();
}

int (*Module::messageHandler3())(Command *cmd) {
	return Dobrynya::global_messageHandler3;
}

bool Module::handlePostQueueHead(Command *cmd) {
	Dobrynya::messageHandler4_postQueueHead(cmd);
	return true;
}

// 43A070: the movement -1 is a random one of the animation
void Module::onStartMovement(Command *cmd) {
	Dobrynya::messageHandler4_pickRandomMovement(cmd);
}

// 43A070: the picture of the id
void Module::onHideMissingAni(Command *cmd) {
	Dobrynya::messageHandler4_hidePicture(cmd);
}

void Module::onShowMissingAni(Command *cmd) {
	Dobrynya::messageHandler4_showPicture(cmd);
}

// the scroll step of the engine is the global 4915D8
void Module::updateScrollSpeed() {
	_vm->_scrollSpeed = g_scrollSpeed;
}

// updateScreen_draw (401850): the inventory is drawn when the scene has it (48FB48)
bool Module::isInventoryDrawn() {
	return _vm->_inventoryScene != nullptr && g_inventoryEnabled;
}

// Inventory_recalcItemPos (4461B0) and Inventory_render (4465B0)
InventoryLayout Module::inventoryLayout() {
	return InventoryLayout{ 10, -103, 8, 15, true };
}

GameModule *createModule(NGIEngine *vm) {
	return new Module(vm);
}

} // End of namespace Dobrynya

} // End of namespace NGI
