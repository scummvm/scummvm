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
#include "ngi/input.h"
#include "ngi/inventory.h"
#include "ngi/messages.h"
#include "ngi/motion.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/mobile/sc17controller.h"
#include "ngi/fullpipe/mobile/taskmanager.h"
#include "ngi/fullpipe/mobile/tutorialmanager.h"
#include "ngi/fullpipe/mobile/statemanager.h"

namespace NGI {

// CSc17Controller::CSc17Controller (17CBE8)
Sc17Controller::Sc17Controller(int sceneId) : FPController(sceneId), _tutorial("PREV_EXTRA_TUTORIAL_SEE_HIGHLIGHT"), _flyPack(new FlyPack()) {
}

// CSc17Controller::~CSc17Controller (17CB80): the fly pack goes with it
Sc17Controller::~Sc17Controller() {
}

// CSc17Controller::CleanXml (17CBD4): only compares the tutorial with the PREV_EXTRA name
void Sc17Controller::cleanXml() {
}

// CSc17Controller::DoShowSugar (17CC80)
void Sc17Controller::doShowSugar() {
	_scene->runQueue(QU_SC17_SHOWSUGAR);
	_sugarShown = true;
}

// CSc17Controller::DoHideSugar (17CC9C)
void Sc17Controller::doHideSugar() {
	AniObject *sugar = _scene->findAniObjectById(ANI_INV_SUGAR, 0);
	if (sugar)
		sugar->_flags &= ~4;
}

// CSc17Controller::DoShowBottle (17CCBC)
void Sc17Controller::doShowBottle() {
	_scene->runQueue(QU_SC17_SHOWBOTTLE);
}

// CSc17Controller::DoTakeSugar (17CCD0)
void Sc17Controller::doTakeSugar() {
	AniObject *moonshiner = _scene->findAniObjectById(ANI_SAMOGONSHCHIK, 0);
	moonshiner->setStatic(ST_SMG_SIT, false);
	_scene->runQueue(QU_SMG_FILLBOTTLE, 2);
	_sugarShown = false;
}

// CSc17Controller::DoTestTruba (17CD0C): the hand shows the fig unless it does
void Sc17Controller::doTestTruba() {
	if (!_hand->currMovement() || _hand->currMovement()->_id != MV_HND17_FIGA) {
		_hand->setStatic(ST_HND17_EMPTY, false);
		_hand->startMovement(MV_HND17_FIGA, 0, -1);
	}
}

// CSc17Controller::DoDrop (17CD58)
void Sc17Controller::doDrop() {
	AniObject *mug = _scene->findAniObjectById(ANI_MUG_17, 0);
	AniObject *jet = _scene->findAniObjectById(ANI_JET_17, 0);
	if (mug && (mug->_flags & 4)) {
		mug->setStatic(ST_MUG17_EMPTY, false);
		_scene->runQueue(QU_SC17_FILLMUG_DROP);
	} else if (jet) {
		_scene->runQueue(QU_JET17_DROP);
	}
}

// CSc17Controller::StartFly (17CDB8): a fly enters from the top, leaves after 6 stops
void Sc17Controller::startFly() {
	_flyPack->addFly(_scene, 239, -50, 20, 4);
	GutlFly &fly = _flyPack->_flies[0];
	fly.countdown = scaledRandom(4) + 6;
	fly.exitX = 239;
	fly.exitY = -50;
}

// CSc17Controller::CheckTutorial (17CE00): the highlight tutorial once the hero has the bottle
void Sc17Controller::checkTutorial() {
	if (_tutorial == "UNDEF")
		return;
	if (g_ngi->_sceneStack.size() != 1)
		return;
	if (g_ngi->_tutorialManager->activateTutorial(_tutorial))
		return;
	const Common::String previous = _tutorial;
	if (_tutorial != "PREV_EXTRA_TUTORIAL_SEE_HIGHLIGHT") {
		_tutorial = "UNDEF";
	} else {
		const InventoryItem *bottle = g_ngi->_inventory->getItemByName("ANI_INV_BOTTLE");
		if (bottle && bottle->_counter > 0)
			_tutorial = "EXTRA_TUTORIAL_SEE_HIGHLIGHT";
	}
	if (previous != _tutorial)
		checkTutorial();
}

// CSc17Controller::DoFillBottle (17CF7C)
void Sc17Controller::doFillBottle() {
	AniObject *bottle = _scene->findAniObjectById(ANI_INV_BOTTLE, 0);
	AniObject *mug = _scene->findAniObjectById(ANI_MUG_17, 0);
	AniObject *boot = _scene->findAniObjectById(ANI_BOOT_17, 0);
	if (bottle && (bottle->_flags & 4)) {
		_scene->runQueue(QU_SC17_FILLBOTTLE, 2);
	} else if (mug && (mug->_flags & 4) && mug->currStatics()->_id == ST_MUG17_EMPTY) {
		_scene->runQueue(QU_SC17_FILLMUG, 2);
		g_ngi->_taskManager->activateTask("GET_SUGAR_SC19");
	} else if (boot && (boot->_flags & 4)) {
		_scene->runQueue(QU_SC17_FILLBOOT, 2);
		g_ngi->_taskManager->activateTask("GET_SUGAR_SC19");
	} else {
		_scene->runQueue(QU_JET17_FLOW, 2);
		g_ngi->_taskManager->activateTask("GET_SUGAR_SC19");
	}
}

// CSc17Controller::OnShow (17D094): camera margins; the rest is scene logic
void Sc17Controller::onShow() {
	FPController::onShow();
	if (controllerRunsSceneLogic()) {
		if (!g_ngi->_taskManager->isSceneVisited(_scene->_sceneId))
			g_ngi->_taskManager->activateTask("FIND_EXIT_HAND_SC17");
		g_ngi->_taskManager->visitScene(_scene->_sceneId);

		AniObject *tumba = _scene->findAniObjectById(ANI_SC17_TUMBA, 0);
		tumba->setStatic(ST_SC17_TUMBA_STATE1, false);
		tumba->setOldAniPos(470, 419, 40);
	}
	_marginY = 200;
	_marginX = 300;
	_offsetY = 300;
	_offsetX = 400;
	if (!controllerRunsSceneLogic())
		return;


	_sugarShown = false;
	_heroX = 0;
	_flyTimer = 0;
	_flyState = 1;
	_hand = _scene->findAniObjectById(ANI_HAND17, 0);
	// the hand asks for the coin (the cycle is enabled) until the usher has it
	const bool withCoin = g_ngi->getState(sO_UsherHand) == sO_WithCoin;
	_scene->_behaviorController->getAniQueue(_hand->getKey(), QU_HND17_ASK)->setEnabled(false);
	_scene->_behaviorController->getAniQueue(_hand->getKey(), QU_HND17_TOCYCLE)->setEnabled(!withCoin);
	_handAsks = !withCoin;

	_flyPack->init(g_ngi->_stateManager->getRootData("SC_17"), _scene);
	_flyState = atoi(g_ngi->getState(sO_Fly_17).c_str());
	bool flyPending = false;
	if (_flyState <= 0) {
		_flyTimer = scaledRandom(49800) + 49800;
		_flyState = scaledRandom(3) + 1;
		flyPending = true;
	}
	_flyPending = flyPending;
	g_ngi->setState(sO_Fly_17, _flyState - 1);
}

// CSc17Controller::DoTestHand (1.0.4 18A630)
void Sc17Controller::doTestHand() {
	if (g_ngi->getState(sO_UsherHand) == sO_WithCoin)
		return;
	if (!_hand->currMovement() && _hand->getStaticsId() == ST_HND17_EMPTY)
		_hand->setOldAniPos(734, 426, _hand->_z);
}

// CSc17Controller::OnHide (17D2F8)
void Sc17Controller::onHide() {
	_flyPack->deleteAllFlies();
	FPController::onHide();
}

// CSc17Controller::GetCursorType (17D310): key item cursor over the pipes, when asked
int Sc17Controller::getCursorType(float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::getCursorType(x, y);
	CursorController *cursor = g_ngi->_inputController;
	if ((cursor->isObjectHit(PIC_SC17_RTRUBA2) || (cursor->isObjectHit(PIC_SC17_RTRUBA) && _handAsks)) &&
			(g_ngi->_inventory->getItem(ANI_INV_COIN) || g_ngi->_inventory->getItem(ANI_INV_BOOT) || g_ngi->_inventory->getItem(ANI_INV_HAMMER)))
		return 102;
	return FPController::getCursorType(x, y);
}

// CSc17Controller::UpdateScroll (17D394)
void Sc17Controller::updateScroll() {
	FPController::updateScroll();
}

// CSc17Controller::OnUpdate (17D39C)
void Sc17Controller::onUpdate(uint32 elapsed) {
	if (!controllerRunsSceneLogic()) {
		FPController::onUpdate(elapsed);
		return;
	}
	if (g_ngi->_gameVersion >= 201611)
		doTestHand();
	_heroX = (int)hero()->getCenterF().x;
	FPController::onUpdate(elapsed);
	if (_sugarShown)
		doTakeSugar();
	if (_handAsks) {
		const bool left = hero()->getCenterF().x < 410;
		BehaviorController *behavior = _scene->_behaviorController.get();
		behavior->getAniQueue(_hand->getKey(), QU_HND17_TOCYCLE)->setEnabled(left);
		behavior->getAniQueue(_hand->getKey(), QU_HND17_ATTRACT)->setEnabled(left);
		behavior->getAniQueue(_hand->getKey(), QU_HND17_ASK)->setEnabled(!left);
	}
	if (_flyPending) {
		_flyTimer -= elapsed;
		if (_flyTimer < 0) {
			startFly();
			_flyPending = false;
		}
	}
	_flyPack->onUpdate(elapsed);
}

// CSc17Controller::OnMessage (17D4B0)
void Sc17Controller::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	if (!controllerRunsSceneLogic()) {
		FPController::onMessage(message, param, queue);
		return;
	}
	if (message == "MSG_SC17_SHOWSUGAR") {
		doShowSugar();
	} else if (message == "MSG_SC17_HIDESUGAR") {
		doHideSugar();
	} else if (message == "MSG_SC17_SHOWBOTTLE") {
		doShowBottle();
	} else if (message == "MSG_SC17_FILLBOTTLE") {
		doFillBottle();
	} else if (message == "MSG_SC17_TESTTRUBA") {
		doTestTruba();
	} else if (message == "MSG_SC17_UPDATEHAND") {
		const bool withCoin = g_ngi->getState(sO_UsherHand) == sO_WithCoin;
		_scene->_behaviorController->getAniQueue(_hand->getKey(), QU_HND17_ASK)->setEnabled(false);
		_scene->_behaviorController->getAniQueue(_hand->getKey(), QU_HND17_TOCYCLE)->setEnabled(!withCoin);
		_handAsks = !withCoin;
	} else if (message == "MSG_SC17_DROP") {
		doDrop();
	} else if (message == "MSG_DEACT_TUTORIAL_HIGHLIGHT") {
		_tutorial = "AFTER_EXTRA_TUTORIAL_SEE_HIGHLIGHT";
	} else {
		FPController::onMessage(message, param, queue);
	}
}

} // End of namespace NGI
