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
#include "ngi/adv/dobrynya/overrides.h"
#include "ngi/gfx.h"
#include "ngi/statics.h"

namespace NGI {

namespace Dobrynya {

GameLoader *Module::createGameLoader() {
	return new Loader();
}

InteractionController *Module::createInteractionController() {
	return new Interactions();
}

MctlCompound *Module::createMctlCompound() {
	return new Motion();
}

Scene *Module::createScene(int sceneId) {
	return Dobrynya::createSceneObject(sceneId);
}

void Module::messageQueueCallback1(MessageQueue *queue, int par) {
	Dobrynya::messageQueueCallback1(queue, par);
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

// AniObject_render (435010): the animations of the perspective grid are scaled by the grid
bool Module::renderAniObject(AniObject *ani) {
	if (!(ani->_flags & 0x400))
		return false;

	Phase *phase = ani->currMovement() ? ani->currMovement()->_curPhase : static_cast<Phase *>(ani->currStatics());
	const int x = ani->pivotX();
	const int y = ani->pivotY() + phase->getDimensions().y / 2;
	const double scale = perspectiveGrid_getScale(ani->_id, x, y);
	const Common::Point pos = perspectiveGrid_unprojectToInt(ani->_id, x, y);
	const float factor = scale;

	Bitmap *scaled = phase->getTexture()->getScaledBitmap(factor, 2, true);

	ani->_scale = factor;

	// guard: the original draws the bitmap that bitmap_scale made without a test
	if (scaled)
		scaled->putDib(pos.x - scaled->_width / 2, pos.y - scaled->_height, Palette(), 255);

	return true;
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
