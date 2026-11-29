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
#include "ngi/fullpipe/sc01controller.h"
#include "ngi/fullpipe/scenes.h"
#include "ngi/fullpipe/taskmanager.h"
#include "ngi/fullpipe/tutorialmanager.h"

namespace NGI {

// CSc01Controller::OnShow: after CFPController::OnShow the margins and offsets of the camera (the rest is in scene01_initScene), and the tutorial
// that is active when the scene is shown again through the entrance 0 (TUTORIAL_LAST is the one of the way back)
void Sc01Controller::onShow() {
	FPController::onShow();
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;

	if (const Tutorial *active = g_ngi->_tutorialManager->findActiveTutorial()) {
		if (_scene->_currentEntranceId == 0 && active->_id == "TUTORIAL_LAST")
			_tutorial = "TUTORIAL_LAST";
	}
	if (_tutorial == "AFTER_TUTORIAL_USE_TRANSITION")
		_tutorial = "TUTORIAL_LAST";
}

// CSc01Controller::OnGuiEvent: BTN_SKIP ends the tutorials and shows the exits of scenes 1 and 3
void Sc01Controller::onGuiEvent(const Common::String &id, const Common::String &event) {
	FPController::onGuiEvent(id, event);
	if (event != "unpress" || id != "BTN_SKIP")
		return;
	g_ngi->_tutorialManager->deactivate();
	static_cast<InventoryController *>(g_ngi->_inventory->_controller.get())->setHelperVisible(false);
	if (GuiElement *button = g_ngi->_inventory->_guiManager->getElement("BTN_SKIP"))
		button->hideAndDeactivate();
	for (uint i = 0; i < g_ngi->_exitManager->getNumExits(); i++) {
		Exit *exit = g_ngi->_exitManager->getExitNum(i);
		if (exit->getSceneId() == SC_1 || exit->getSceneId() == SC_3)
			exit->setState(1);
	}
}

// CSc01Controller::IsInventoryEnabled: after the entrance queue; while it runs only the skip button
bool Sc01Controller::isInventoryEnabled() {
	GuiElement *skip = g_ngi->_inventory->_guiManager ? g_ngi->_inventory->_guiManager->getElement("BTN_SKIP") : nullptr;
	CursorController *cursor = g_ngi->_inputController;
	return !isEntranceQueueRunning() || (skip && skip->hit(Common::Point(cursor->_hotSceneX, cursor->_hotSceneY)));
}

bool Sc01Controller::isEntranceQueueRunning() const {
	for (const MessageQueue *queue : *g_ngi->_globalMessageQueueList) {
		if (queue->_queueId == QU_SC1_ENTER && !queue->_isFinished)
			return true;
	}
	return false;
}

// CSc01Controller::CheckTutorial (1625D8): FIRST, MOVE_MAN, SEE_TASK, USE_TRANSITION in turn
void Sc01Controller::checkTutorial() {
	TutorialManager *manager = g_ngi->_tutorialManager.get();
	if (!manager->isActive()) {
		if (_tutorial != "UNDEF")
			_tutorial = "UNDEF";
		return;
	}
	if (isEntranceQueueRunning())
		return;
	if (_tutorial == "AFTER_TUTORIAL_USE_TRANSITION" || _tutorial == "UNDEF")
		return;
	if (g_ngi->_sceneStack.size() != 1)
		return;
	if (manager->activateTutorial(_tutorial))
		return;
	const Common::String previous = _tutorial;
	if (_tutorial == "TUTORIAL_FIRST")
		_tutorial = "TUTORIAL_MOVE_MAN";
	else if (_tutorial == "TUTORIAL_MOVE_MAN")
		_tutorial = "TUTORIAL_SEE_TASK";
	else if (_tutorial == "TUTORIAL_SEE_TASK")
		_tutorial = "TUTORIAL_USE_TRANSITION";
	else if (_tutorial == "TUTORIAL_USE_TRANSITION")
		_tutorial = "AFTER_TUTORIAL_USE_TRANSITION";
	else if (_tutorial != "AFTER_TUTORIAL_USE_TRANSITION")
		_tutorial = "UNDEF";
	if (previous != _tutorial)
		checkTutorial();
}

} // End of namespace NGI
