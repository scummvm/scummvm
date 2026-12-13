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
#include "ngi/sceneobjects.h"
#include "ngi/behavior.h"
#include "ngi/input.h"
#include "ngi/interaction.h"
#include "ngi/gameloader.h"
#include "ngi/messages.h"
#include "ngi/motion.h"
#include "ngi/scene.h"
#include "ngi/soundmanager.h"
#include "ngi/statics.h"
#include "ngi/fullpipe/mobile/chaptermanager.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/mobile/controllerhelpers.h"
#include "ngi/fullpipe/mobile/help.h"
#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/mobile/sc13controller.h"
#include "ngi/fullpipe/mobile/taskmanager.h"

namespace NGI {

// CSc13Controller::CSc13Controller (177A50)
Sc13Controller::Sc13Controller(int sceneId) : FPController(sceneId) {
	_swipeThreshold = 415;
}

// CSc13Controller::~CSc13Controller (177A18)
Sc13Controller::~Sc13Controller() {
}

// CSc13Controller::EnableSwitchToL (177A98)
void Sc13Controller::enableSwitchToL(bool enable) {
	BehaviorMove *queue = _scene->_behaviorController->getAniQueue(_guard->getKey(), QU_STR_RTOL);
	queue->setEnabled(enable);
	queue->_percent = enable;
}

// CSc13Controller::EnableSwitchToR (177AB8)
void Sc13Controller::enableSwitchToR(bool enable) {
	BehaviorMove *queue = _scene->_behaviorController->getAniQueue(_guard->getKey(), QU_STR_LTOR);
	queue->setEnabled(enable);
	queue->_percent = enable;
}

// CSc13Controller::DoShowGum (177AD8)
void Sc13Controller::doShowGum() {
	_scene->runQueue(QU_SC13_SHOWGUM);
}

// CSc13Controller::DoEatGum (177AEC)
void Sc13Controller::doEatGum() {
	BehaviorMove *chew = _scene->_behaviorController->getAniQueue(_guard->getKey(), QU_STR_CHEW);
	if (chew) {
		chew->_percent = 715827882;
		chew->_delay = 0;
	}
}

// CSc13Controller::DoPluuGum (177B18)
void Sc13Controller::doPluuGum() {
	BehaviorMove *chew = _scene->_behaviorController->getAniQueue(_guard->getKey(), QU_STR_CHEW);
	if (chew) {
		chew->_percent = 0;
		chew->_delay = 36;
	}
	BehaviorMove *spit = _scene->_behaviorController->getAniQueue(_guard->getKey(), QU_STR_PLUU);
	if (spit) {
		spit->_percent = 214748364;
		spit->_delay = 10;
	}
}

// CSc13Controller::DoUneatGum (177B64)
void Sc13Controller::doUneatGum() {
	BehaviorMove *chew = _scene->_behaviorController->getAniQueue(_guard->getKey(), QU_STR_CHEW);
	if (chew) {
		chew->_percent = 0;
		chew->_delay = 36;
	}
	BehaviorMove *spit = _scene->_behaviorController->getAniQueue(_guard->getKey(), QU_STR_PLUU);
	if (spit) {
		spit->_percent = 0;
		spit->_delay = 36;
	}
}

// CSc13Controller::TestOpening (177BAC)
void Sc13Controller::testOpening() {
	switch (_handleR->currStatics()->_id) {
	case ST_HDLR_DOWN:
		_scene->runQueue(QU_SC13_OPENFAIL);
		break;
	case ST_HDLR_DOWN_GUM:
		_scene->runQueue(QU_SC13_OPENSUCCESS);
		break;
	case ST_HDLR_GUM:
		_handleR->setStatic(ST_HDLR_DOWN_GUM, false);
		_scene->runQueue(QU_SC13_OPENSUCCESS);
		break;
	default:
		break;
	}
}

// CSc13Controller::DoCloseBridge (177C00): a running opening is turned round at the same frame
void Sc13Controller::doCloseBridge() {
	if (_bridge->currMovement() && _bridge->getLastMovementId() == MV_BDG_OPEN) {
		const Movement *movement = _bridge->currMovement();
		const int count = movement->_currMovement ? movement->_currMovement->_phases.size() : movement->_phases.size();
		const int frame = _bridge->getCurFrame();
		_bridge->stopMovement();
		_bridge->moveToStaticChain(ST_BDG_OPEN2);
		_bridge->startMovement(MV_BDG_CLOSE, 0, -1);
		_bridge->setCurFrame(count - frame, true, false);
	} else {
		_bridge->stopMovement();
		_bridge->moveToStaticChain(ST_BDG_OPEN2);
		_bridge->startMovement(MV_BDG_CLOSE, 0, -1);
	}
}

// CSc13Controller::TestClosing (177CB8)
void Sc13Controller::testClosing() {
	const int staticsId = _handleL->currStatics()->_id;
	if (staticsId == ST_HDLL_UP)
		_scene->runQueue(QU_SC13_CLOSEFAIL, 2);
	else if (staticsId == ST_HDLL_FIRECAN || staticsId == ST_HDLL_HAMMER)
		_scene->runQueue(QU_SC13_CLOSESUCCESS, 2);
}

// CSc13Controller::DoOpenBridge (177D00): a running closing is turned round at the same frame
void Sc13Controller::doOpenBridge() {
	if (_bridge->currMovement() && _bridge->getLastMovementId() == MV_BDG_CLOSE) {
		const Movement *movement = _bridge->currMovement();
		const int count = movement->_currMovement ? movement->_currMovement->_phases.size() : movement->_phases.size();
		const int frame = _bridge->getCurFrame();
		_bridge->stopMovement();
		_bridge->moveToStaticChain(ST_BDG_CLOSED);
		_bridge->startMovement(MV_BDG_OPEN, 0, -1);
		_bridge->setCurFrame(count - frame, true, false);
	} else {
		_bridge->stopMovement();
		_bridge->moveToStaticChain(ST_BDG_CLOSED);
		_bridge->startMovement(MV_BDG_OPEN, 0, -1);
	}
}

// CSc13Controller::DoOpenFast (177DB8)
void Sc13Controller::doOpenFast() {
	_bridge->stopMovement();
	_bridge->moveToStaticChain(ST_BDG_CLOSED);
	_bridge->startMovement(MV_BDG_OPEN, 0, -1);
	_bridge->setCurFrame(15, true, false);
}

// CSc13Controller::DoCloseFast (177E04)
void Sc13Controller::doCloseFast() {
	_bridge->stopMovement();
	_bridge->moveToStaticChain(ST_BDG_OPEN2);
	_bridge->startMovement(MV_BDG_CLOSE, 0, -1);
	_bridge->setCurFrame(21, true, false);
}

// CSc13Controller::DoUpdateBridge (177E50): the bridge link is passable while the bridge is down
void Sc13Controller::doUpdateBridge() {
	MovGraphLink *link = _scene->_motionController->getGraphLink(sO_Bridge);
	if (!link)
		return;
	if (isState(sO_Bridge, sO_Convoluted)) {
		link->_flags |= 0x20000000;
	} else {
		link->_flags &= ~0x20000000;
		g_ngi->_taskManager->deactivateTask("OPEN_BRIDGE_SC13");
	}
}

// CSc13Controller::DoStopWhirlgig (177F18)
void Sc13Controller::doStopWhirlgig() {
	_whirligig->setCurFrame(_whirligig->getCurFrame(), false, false);
	g_ngi->_soundManager.stop(SND_13_018);
	g_ngi->_soundManager.play(SND_13_033, 0, -1.0f, -1.0f, 0);
	g_ngi->_soundManager.play(SND_13_037, 1, -1.0f, -1.0f, 0);
}

// CSc13Controller::DoStartWhirlgig (177F74)
void Sc13Controller::doStartWhirlgig() {
	_whirligig->setCurFrame(_whirligig->getCurFrame(), true, false);
	g_ngi->_soundManager.play(SND_13_018, 1, -1.0f, -1.0f, 0);
	g_ngi->_soundManager.play(SND_13_034, 0, -1.0f, -1.0f, 0);
	g_ngi->_soundManager.stop(SND_13_037);
}

// CSc13Controller::OnShow (177FD0)
void Sc13Controller::onShow() {
	FPController::onShow();
	if (controllerRunsSceneLogic()) {
		g_ngi->_help->setChapter(4);
		g_ngi->_chapterManager->setActiveChapter(4);
		AniObject *handleL = _scene->findAniObjectById(ANI_HANDLE_L, 0);
		if (handleL && handleL->_hitregion)
			handleL->_hitregion->_top = -27;
		if (!g_ngi->_taskManager->isSceneVisited(_scene->_sceneId)) {
			g_ngi->_taskManager->activateTask("OPEN_BRIDGE_SC13");
			g_ngi->_chapterManager->showChapterDialog("CHAPTER_4", true);
		}
		g_ngi->_taskManager->visitScene(_scene->_sceneId);
	}
	_marginY = 200;
	_marginX = 300;
	_offsetY = 300;
	_offsetX = 400;
	if (!controllerRunsSceneLogic())
		return;

	_whirligig = _scene->findAniObjectById(ANI_WHIRLGIG_13, 0);
	_guard = _scene->findAniObjectById(ANI_STOROZH, 0);
	_handleR = _scene->findAniObjectById(ANI_HANDLE_R, 0);
	_handleL = _scene->findAniObjectById(ANI_HANDLE_L, 0);
	_bridge = _scene->findAniObjectById(ANI_BRIDGE, 0);
	_heroLeft = true;
	MovGraphLink *link = _scene->_motionController->getGraphLink(sO_Bridge);
	bool closed = isState(sO_Bridge, sO_Convoluted);
	if (g_ngi->_gameVersion >= 201611) {
		// 201611 (1.0.4 185000): the handle statics decide too, not only the saved bridge state
		closed = true;
		if (!isState(sO_Bridge, sO_Convoluted) || _handleR->getStaticsId() == ST_HDLR_DOWN_GUM)
			closed = _handleL->getStaticsId() == ST_HDLL_HAMMER;
		if (!closed)
			g_ngi->setState(sO_Bridge, sO_Unconvoluted);
	}
	if (!closed) {
		_guard->_flags &= ~4;
		_bridge->stopMovement();
		_bridge->moveToStaticChain(ST_BDG_OPEN2);
		if (link)
			link->_flags &= ~0x20000000;
		_whirligig->startMovement(MV_WHR13_SPIN, 0, -1);
		_whirligig->setCurFrame(30, false, false);
	} else {
		_bridge->stopMovement();
		_bridge->moveToStaticChain(ST_BDG_CLOSED);
		if (link)
			link->_flags |= 0x20000000;
	}
	if (_scene->_currentEntranceId == 0)
		onMessage("MSG_SC13_START_SOUND", "", nullptr);
}

// CSc13Controller::GetCursorType (1782BC)
int Sc13Controller::getCursorType(float x, float y) {
	return FPController::getCursorType(x, y);
}

// CSc13Controller::OnMouseLKeyUp (1782C4)
bool Sc13Controller::onMouseLKeyUp(uint32 id, float x, float y) {
	return FPController::onMouseLKeyUp(id, x, y);
}

// CSc13Controller::OnMessage (1782CC)
void Sc13Controller::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	if (!controllerRunsSceneLogic()) {
		FPController::onMessage(message, param, queue);
		return;
	}
	if (message == "MSG_SC13_SHOWGUM") {
		doShowGum();
	} else if (message == "MSG_SC13_UPDATEBRIDGE") {
		doUpdateBridge();
	} else if (message == "MSG_SC13_EATGUM") {
		doEatGum();
	} else if (message == "MSG_SC13_UNEATGUM") {
		doUneatGum();
	} else if (message == "MSG_SC13_STOPWHIRLGIG") {
		doStopWhirlgig();
	} else if (message == "MSG_SC13_STARTWHIRLGIG") {
		doStartWhirlgig();
	} else if (message == "MSG_SC13_TESTOPEN") {
		testOpening();
	} else if (message == "MSG_SC13_CLOSEBRIDGE") {
		doCloseBridge();
	} else if (message == "MSG_SC13_TESTCLOSE") {
		testClosing();
	} else if (message == "MSG_SC13_OPENBRIDGE") {
		doOpenBridge();
	} else if (message == "MSG_SC13_OPENFAST") {
		doOpenFast();
	} else if (message == "MSG_SC13_CLOSEFAST") {
		doCloseFast();
	} else if (message == "MSG_SC14_MOVEHANDLE") {
		AniObject *handle = _scene->findAniObjectById(ANI_HANDLE_L, 0);
		handle->setPositionF(199.0f, 471.0f);
		handle->_z = 7;
	} else if (message == "MSG_SC13_START_SOUND") {
		if (isState(sO_Bridge, sO_Convoluted))
			g_ngi->playSound(SND_13_018, 1);
		else
			g_ngi->playSound(SND_13_037, 1);
	} else {
		FPController::onMessage(message, param, queue);
	}
}

// CSc13Controller::UpdateScroll (178520): the guard turns to the side the hero is on
void Sc13Controller::updateScroll() {
	FPController::updateScroll();
	if (!controllerRunsSceneLogic())
		return;
	if (_heroLeft && hero()->getCenterF().x < 1022.0f) {
		_scene->runQueue(QU_STR_RTOL);
		_heroLeft = false;
		return;
	}
	if (!_heroLeft && hero()->getCenterF().x > 1022.0f) {
		_scene->runQueue(QU_STR_LTOR);
		_heroLeft = true;
	}
}

// CSc13Controller::OnUpdate (17859C): INT_095 works only while the hero is right of the bridge
void Sc13Controller::onUpdate(uint32 elapsed) {
	FPController::onUpdate(elapsed);
	if (!controllerRunsSceneLogic())
		return;
	bool heroRight = false;
	if (isState(sO_Bridge, sO_Convoluted))
		heroRight = hero()->getCenterF().x >= 1022.0f;
	getGameLoaderInteractionController()->setActive("INT_095", 0, 0, heroRight ? 0.0f : 1.0f, 0.0f);
}

} // End of namespace NGI
