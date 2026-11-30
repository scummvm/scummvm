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
#include "ngi/fullpipe/controllerhelpers.h"
#include "ngi/fullpipe/exitmanager.h"
#include "ngi/fullpipe/inventorycontroller.h"
#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/sc02controller.h"
#include "ngi/fullpipe/scenes.h"
#include "ngi/fullpipe/taskmanager.h"
#include "ngi/fullpipe/tutorialmanager.h"

namespace NGI {

// CSc02Controller::CSc02Controller (162E38): the tutorial stays empty until OnShow or CleanXml
Sc02Controller::Sc02Controller(int sceneId) : FPController(sceneId), _flyPack(new FlyPack()) {
}

// CSc02Controller::CleanXml (162DD0)
void Sc02Controller::cleanXml() {
	_tutorial = "TUTORIAL_DO_EGG";
}

// CSc02Controller::OnHideLadder (162EA8)
void Sc02Controller::onHideLadder() {
	_scene->findPictureObjectById(PIC_SC2_LADDER, 0)->_flags &= ~4;
	hero()->_z = 25;
}

// CSc02Controller::OnShowLadder (162ECC)
void Sc02Controller::onShowLadder() {
	_scene->findPictureObjectById(PIC_SC2_LADDER, 0)->_flags |= 4;
}

// CSc02Controller::IsInventoryEnabled (162EE4): CTutorialManager::IsTutorialCompleted
bool Sc02Controller::isInventoryEnabled() {
	return g_ngi->_tutorialManager->isTutorialCompleted();
}

// CSc02Controller::OnClickLadder (163168): when the hero can take a new queue and the interaction under the cursor is not the one of the lower pipe, the
// interaction of the lower pipe (CInteractionController::FindInteraction(scene, PIC_SC2_DTRUBA, -1)) runs (CInteract::Run). Not ported: running an interaction by
// its object (the engine starts them through handleObjectInteraction by the tap)
void Sc02Controller::onClickLadder() {
	if (!canInterruptManQueue())
		return;
	if (_interactObjectId == 0 || _interactObjectId != PIC_SC2_DTRUBA)
		warnOnce("CSc02Controller::OnClickLadder: CInteractionController::FindInteraction(scene, PIC_SC2_DTRUBA, -1) and CInteract::Run are not ported");
}

// CSc02Controller::OnShow (1631A0): after CFPController::OnShow the scene is visited, the margins and offsets of the camera, the sleeping Guv the Drawer lies, the
// ladder shows, the box opens after a time when it is closed, the flies of the scene (SC_2) are made; the tutorial of the egg is next (the one of the ladder is over).
// Scene logic that sceneHandler02 does too (scene02_initScene) waits for controllerRunsSceneLogic().
void Sc02Controller::onShow() {
	FPController::onShow();
	const bool sceneLogic = controllerRunsSceneLogic();
	if (sceneLogic)
		g_ngi->_taskManager->visitScene(_scene->_sceneId);
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
	_guvTheDrawer = _scene->findAniObjectById(ANI_DADAYASHIK, 0);
	if (sceneLogic) {
		if (g_ngi->getStateId(sO_GuvTheDrawer) == g_ngi->getStateValue(sO_GuvTheDrawer, sO_IsSleeping))
			_guvTheDrawer->setStatic(ST_DYAS_LIES);
		_scene->findPictureObjectById(PIC_SC2_LADDER, 0)->_flags |= 4;
		_boxDelay = 0;
		AniObject *box = _scene->findAniObjectById(ANI_SC2_BOX, 0);
		if (box && (box->_flags & 4)) {
			_boxOpen = false;
		} else {
			_boxOpen = true;
			_boxDelay = scaledRandom(8300) + 12450;
		}
		_flyPack->init(g_ngi->getGameLoaderGameVar()->getSubVarByName("SC_2"));
	}
	_eggInteracting = false;
	_tutorial = "TUTORIAL_DO_EGG";
	g_ngi->_tutorialManager->findTutorial("TUTORIAL_USE_LADDER")->setState(4);
}

// CSc02Controller::OnHide (16335C)
void Sc02Controller::onHide() {
	_flyPack->deleteAllFlies();
	_boxOpen = false;
	FPController::onHide();
	_eggInteracting = false;
}

// CSc02Controller::GetCursorType (16337E): the one of CFPController
int Sc02Controller::getCursorType(float x, float y) {
	return FPController::getCursorType(x, y);
}

// CSc02Controller::OnUpdate (163388): the box lets a fly out, takes it back later; the flies move
void Sc02Controller::onUpdate(uint32 elapsed) {
	if (!controllerRunsSceneLogic()) {
		FPController::onUpdate(elapsed);
		return;
	}
	FPController::onUpdate(elapsed);
	if (_boxOpen) {
		if (_boxDelay > 0) {
			_boxDelay -= elapsed;
			_flyPack->onUpdate(elapsed);
			return;
		}
		if (_flyPack->_flies.size() > 0) {
			GutlFly &fly = _flyPack->_flies[0];
			if (fly.y != -50) {
				fly.targetY = -50;
				_flyPack->onUpdate(elapsed);
				return;
			}
			_flyPack->deleteAllFlies();
			_boxOpen = false;
			_boxDelay = scaledRandom(8300) + 12450;
		} else {
			_flyPack->addFly(_scene, scaledRandom(700) + 100, -50, 0, 0);
			_boxDelay = scaledRandom(41500) + 83000;
		}
	}
	_flyPack->onUpdate(elapsed);
}

// CSc02Controller::OnMessage (163450): ladder, man put up (MSG_SC2_PUTMANUP: z 0), grit
// (INT_277_1), egg end; ladder and man are also in sceneHandler02 (guarded the same way)
void Sc02Controller::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	if (message == "MSG_SC2_END_INTER") {
		_eggInteracting = false;
		return;
	}
	if (!controllerRunsSceneLogic()) {
		FPController::onMessage(message, param, queue);
		return;
	}
	if (message == "MSG_SC2_HIDELADDER") {
		onHideLadder();
	} else if (message == "MSG_SC2_SHOWLADDER") {
		onShowLadder();
	} else if (message == "MSG_SC2_PUTMANUP") {
		hero()->_z = 0;
	} else if (message == "MSG_SC2_LADDERCLICK") {
		onClickLadder();
	} else if (message == "MSG_BREAK_GRIT") {
		if (interactionCommandNum("INT_277_1") != -1) {
			AniObject *grit = _scene->findAniObjectById(ANI_GRIT1, 0);
			if (grit->_movement)
				grit->setCurFrame(7, true);
			else
				grit->startMovement(MV_GRIT1_FALL, 0, -1);
		}
	} else {
		FPController::onMessage(message, param, queue);
	}
}

// CSc02Controller::OnMouseLKeyUp (1635A8): while the egg interaction INT_418 runs the touches are ignored (it starts when the interaction under the cursor is
// INT_418), and after the tutorial of the egg the touch goes nowhere. Not ported: CInteractionController::FindInteractionUnderCursor (the interaction INT_418
// never starts the flag here)
bool Sc02Controller::onMouseLKeyUp(uint32 id, float x, float y) {
	Interact *underCursor = NGI::findInteractionUnderCursor();
	if (_eggInteracting)
		return true;
	if (underCursor && underCursor->_actionName == "INT_418")
		_eggInteracting = true;
	if (_tutorial == "AFTER_TUTORIAL_DO_EGG")
		return true;
	return FPController::onMouseLKeyUp(id, x, y);
}

// CSc02Controller::OnKeyUp (163628): the one of CFPController
void Sc02Controller::onKeyUp(uint32 key) {
	FPController::onKeyUp(key);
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
