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
#include "ngi/behavior.h"
#include "ngi/font.h"
#include "ngi/gfx.h"
#include "ngi/guimanager.h"
#include "ngi/input.h"
#include "ngi/interaction.h"
#include "ngi/inventory.h"
#include "ngi/messages.h"
#include "ngi/motion.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/fullpipe/chaptermanager.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/exitmanager.h"
#include "ngi/fullpipe/inventorycontroller.h"
#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/sc03controller.h"
#include "ngi/fullpipe/scenes.h"
#include "ngi/fullpipe/taskmanager.h"
#include "ngi/fullpipe/tutorialmanager.h"

namespace NGI {

// CSc03Controller::OnShow: after CFPController::OnShow the margins and offsets of the camera (the rest is in scene03_initScene)
void Sc03Controller::onShow() {
	FPController::onShow();
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
	_boot = _scene->findAniObjectById(ANI_SC4_BOOT, 0);
}

// CSc03Controller::IsInventoryEnabled: CTutorialManager::IsTutorialCompleted
bool Sc03Controller::isInventoryEnabled() {
	return g_ngi->_tutorialManager->isTutorialCompleted();
}

// CSc03Controller::OnMouseLKeyDown and OnMouseLKeyUp (1644A0, 164518): after the tutorial of the ladder or of the egg the touch goes nowhere, and
// after the tutorial of the boot only a touch on the boot counts. Then the base class, then CLift::OnButtonDown / OnButtonUp (they stay in
// FPController::onTap and the lift code of the scene, D02/D17).
bool Sc03Controller::tutorialBlocksTouch() const {
	if (_tutorial == "AFTER_TUTORIAL_USE_LADDER" || _tutorial == "AFTER_TUTORIAL_GIVE_EGG")
		return true;
	return _tutorial == "AFTER_TUTORIAL_MAKE_TASK_BOOT" && _boot != g_ngi->_inputController->getHitObject();
}

bool Sc03Controller::onMouseLKeyDown(uint32 id, float x, float y) {
	if (tutorialBlocksTouch())
		return true;
	return FPController::onMouseLKeyDown(id, x, y);
}

bool Sc03Controller::onMouseLKeyUp(uint32 id, float x, float y) {
	if (tutorialBlocksTouch())
		return true;
	return FPController::onMouseLKeyUp(id, x, y);
}

bool Sc03Controller::hasEggBootOrEaten() const {
	return g_ngi->_inventory->getItemByName("ANI_INV_EGGBOOT")->_counter > 0 || g_vars->swallowedEgg1->_value.intValue != 0;
}

// CSc03Controller::CheckTutorial (163834): MAKE_TASK_BOOT, SEE_INVENTORY, USE_LADDER,
// GIVE_EGG, LAST, each followed by an "AFTER_..." that waits for the player
void Sc03Controller::checkTutorial() {
	TutorialManager *manager = g_ngi->_tutorialManager.get();
	if (!manager->isActive()) {
		if (_tutorial != "UNDEF")
			_tutorial = "UNDEF";
		return;
	}
	if (!canInterruptManQueue() || _tutorial == "UNDEF" || g_ngi->_sceneStack.size() != 1)
		return;
	if (manager->activateTutorial(_tutorial))
		return;
	const Common::String previous = _tutorial;
	if (_tutorial == "TUTORIAL_MAKE_TASK_BOOT") {
		_tutorial = "AFTER_TUTORIAL_MAKE_TASK_BOOT";
	} else if (_tutorial == "AFTER_TUTORIAL_MAKE_TASK_BOOT") {
		if (g_ngi->_inventory->getItemByName("ANI_INV_BOOT")->_counter > 0 || hasEggBootOrEaten()) {
			manager->findTutorial("TUTORIAL_MAKE_TASK_BOOT")->setState(4);
			_tutorial = "TUTORIAL_SEE_INVENTORY";
		}
	} else if (_tutorial == "TUTORIAL_SEE_INVENTORY") {
		_tutorial = "AFTER_TUTORIAL_SEE_INVENTORY";
	} else if (_tutorial == "AFTER_TUTORIAL_SEE_INVENTORY") {
		g_ngi->_taskManager->showActiveTaskDialog(true);
		_tutorial = "TUTORIAL_USE_LADDER";
	} else if (_tutorial == "TUTORIAL_USE_LADDER") {
		_tutorial = "AFTER_TUTORIAL_USE_LADDER";
	} else if (_tutorial == "AFTER_TUTORIAL_USE_LADDER") {
		if (hasEggBootOrEaten())
			_tutorial = "TUTORIAL_GIVE_EGG";
	} else if (_tutorial == "TUTORIAL_GIVE_EGG") {
		_tutorial = "AFTER_TUTORIAL_GIVE_EGG";
	} else if (_tutorial == "AFTER_TUTORIAL_GIVE_EGG") {
		if (g_ngi->_inventory->getItemByName("ANI_INV_EGGBOOT")->_counter == 0) {
			manager->findTutorial("TUTORIAL_GIVE_EGG")->setState(4);
			_tutorial = "TUTORIAL_LAST";
		}
	} else {
		_tutorial = "UNDEF";
	}
	if (previous != _tutorial)
		checkTutorial();
}

// CSc03Controller::OnRender: a cloud with the text at a fixed place of the screen
void Sc03Controller::onRender(Common::Point) {
	if (g_vars->scene03_hintTimer <= 0 || !g_vars->scene03_hintFont)
		return;

	if (PictureObject *cloud = _scene->findPictureObjectById(23509, 0)) // 0x5BD5
		cloud->_picture->blitTo(g_ngi->_backgroundSurface, Common::Point(500, 200));
	g_vars->scene03_hintFont->drawCentered(g_ngi->_backgroundSurface, Common::Rect(520, 215, 520 + 113, 215 + 71), g_vars->scene03_hintText);
}

} // End of namespace NGI
