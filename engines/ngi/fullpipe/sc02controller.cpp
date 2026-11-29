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
#include "ngi/fullpipe/sc02controller.h"
#include "ngi/fullpipe/scenes.h"
#include "ngi/fullpipe/taskmanager.h"
#include "ngi/fullpipe/tutorialmanager.h"

namespace NGI {

// CSc02Controller::OnShow: after CFPController::OnShow the margins and offsets of the camera, the tutorial of the egg (the one of the ladder is over)
void Sc02Controller::onShow() {
	FPController::onShow();
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
	_eggInteracting = false;
	_tutorial = "TUTORIAL_DO_EGG";
	g_ngi->_tutorialManager->findTutorial("TUTORIAL_USE_LADDER")->setState(4);
}

// CSc02Controller::OnHide
void Sc02Controller::onHide() {
	FPController::onHide();
	_eggInteracting = false;
}

// CSc02Controller::OnMessage: the end of the egg interaction (the other messages are in the scene handler, sceneHandler02)
void Sc02Controller::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	if (message == "MSG_SC2_END_INTER")
		_eggInteracting = false;
	else
		FPController::onMessage(message, param, queue);
}

// CSc02Controller::OnMouseLKeyUp: while the egg interaction INT_418 runs the touches are ignored, and after the tutorial of the egg the touch
// goes nowhere. Not ported: CInteractionController::FindInteractionUnderCursor (the interaction INT_418 never starts the flag here)
bool Sc02Controller::onMouseLKeyUp(uint32 id, float x, float y) {
	static bool reported = false;
	if (!reported) {
		reported = true;
		warning("STUB/untested: CSc02Controller::OnMouseLKeyUp: CInteractionController::FindInteractionUnderCursor (INT_418) is not ported");
	}
	if (_eggInteracting)
		return true;
	if (_tutorial == "AFTER_TUTORIAL_DO_EGG")
		return true;
	return FPController::onMouseLKeyUp(id, x, y);
}

// CSc02Controller::CheckTutorial (162F24): the egg tutorial (DO_EGG), then the map one
void Sc02Controller::checkTutorial() {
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
	if (_tutorial == "TUTORIAL_DO_EGG") {
		_tutorial = "AFTER_TUTORIAL_DO_EGG";
	} else if (_tutorial == "AFTER_TUTORIAL_DO_EGG") {
		if (g_ngi->_inventory->getItemByName("ANI_INV_EGGBOOT")->_counter > 0) {
			manager->findTutorial("TUTORIAL_DO_EGG")->setState(4);
			manager->finishTutorial("TUTORIAL_USE_CONTINUE_BUTTON");
			_tutorial = "TUTORIAL_SEE_MAP";
		}
	} else if (_tutorial == "TUTORIAL_SEE_MAP" && manager->findTutorial("TUTORIAL_SEE_MAP")->_state == 4) {
		manager->finishTutorial("TUTORIAL_USE_MAP");
		_tutorial = "UNDEF";
	}
	if (manager->isTutorialCompleted())
		_tutorial = "UNDEF";
	if (previous != _tutorial)
		checkTutorial();
}

} // End of namespace NGI
