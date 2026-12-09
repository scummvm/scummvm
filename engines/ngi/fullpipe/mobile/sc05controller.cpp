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
#include "ngi/messages.h"
#include "ngi/motion.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/mobile/controllerhelpers.h"
#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/mobile/sc05controller.h"
#include "ngi/fullpipe/mobile/taskmanager.h"

namespace NGI {

// CSc05Controller::CSc05Controller (169B54)
Sc05Controller::Sc05Controller(int sceneId) : FPController(sceneId), _flyPack(new FlyPack()) {
}

// CSc05Controller::~CSc05Controller (169B08): the fly pack goes with it
Sc05Controller::~Sc05Controller() {
}

// CSc05Controller::UpdateLastpush (169BB0)
void Sc05Controller::updateLastpush() {
	if (hero()->currMovement() && (uint)(hero()->getLastMovementId() - MV_MANHDL_HANDLEDOWN) <= 1)
		_pushTime = g_system->getMillis();
	else
		_pushTime = 0;
}

// CSc05Controller::TryFly (169BE0)
void Sc05Controller::tryFly() {
	if (_flyTimer <= 83000)
		return;
	if (random31() & 1)
		return;
	const int count = random31() / 715827882;
	for (int i = 0; i <= count; i++) {
		const int x = scaledRandom(55) + 538;
		const int y = 30 * i + 520 + scaledRandom(60);
		_flyPack->addFly(_scene, x, y, 4, 1);
		GutlFly &fly = _flyPack->_flies.back();
		fly.targetX = 585;
		fly.targetY = -70;
		fly.maxSpeed = 0.3;
	}
	_flyTimer = 0;
}

// CSc05Controller::ShowHandle (169CC0)
void Sc05Controller::showHandle() {
	_scene->findAniObjectById(ANI_HANDLE, 0)->_flags |= 4;
}

// CSc05Controller::HideHandle (169CDC)
void Sc05Controller::hideHandle() {
	_scene->findAniObjectById(ANI_HANDLE, 0)->_flags &= ~4;
}

// CSc05Controller::MakeManFlight (169CF8)
void Sc05Controller::makeManFlight() {
	g_ngi->_taskManager->deactivateTask("FIND_EXIT_SWING_SC11");
	MessageQueue *queue;
	if (_hatch->currStatics()->_staticsId == ST_BLK_OPEN) {
		queue = copyQueue(_scene, QU_SC5_MANFLY);
	} else {
		if (!g_ngi->_taskManager->isTaskClosed("GET_VANTUZ_SC11"))
			g_ngi->_taskManager->activateTask("GET_VANTUZ_SC11");
		queue = copyQueue(_scene, QU_SC5_MANBUMP);
	}
	_scene->runQueueObject(queue, nullptr, 2);
}

// CSc05Controller::OpenLuke (169DE4)
void Sc05Controller::openLuke() {
	if (isState(sO_WeirdWacko, sO_WithPlunger)) {
		g_ngi->_taskManager->deactivateTask("OPEN_HANDLE_SC5");
		g_ngi->_taskManager->activateTask("FIND_EXIT_SWING_SC11");
	}
	_hatch->stopMovement();
	_hatch->moveToStaticChain(ST_BLK_CLOSED);
	_hatch->startMovement(MV_BLK_OPEN, 0, -1);
	updateLastpush();
	tryFly();
}

// CSc05Controller::CloseLuke (169ED8)
void Sc05Controller::closeLuke() {
	if (isState(sO_WeirdWacko, sO_WithPlunger))
		g_ngi->_taskManager->activateTask("OPEN_HANDLE_SC5");
	_hatch->stopMovement();
	_hatch->moveToStaticChain(ST_BLK_OPEN);
	_hatch->startMovement(MV_BLK_CLOSE, 0, -1);
	updateLastpush();
}

// CSc05Controller::DoOtmFeedback (169FA0): the frozen man works the handle after the hero
void Sc05Controller::doOtmFeedback() {
	int staticsId;
	int movementId;
	if (isState(sO_WeirdWacko, sO_InGlasses)) {
		staticsId = ST_OTM_GLS_LEFT;
		movementId = _handle->currStatics()->_staticsId == ST_HDL_DOWN ? MV_OTM_HANDLEUP : MV_OTM_HANDLEDOWN;
	} else if (isState(sO_WeirdWacko, sO_WithDrawer)) {
		staticsId = ST_OTM_BOX_LEFT;
		movementId = _handle->currStatics()->_staticsId == ST_HDL_DOWN ? MV_OTM_BOXHANDLEUP : MV_OTM_BOXHANDLEDOWN;
	} else {
		return;
	}
	if (_wacko->currMovement())
		_wacko->stopMovement();
	MessageQueue *queue = new MessageQueue(_scene, true, 1); // CMessageQueue(scene, 1, 1)
	if (staticsId == _wacko->currStatics()->_staticsId) {
		queue->addCommandToEnd(movementCommand(_wacko->_id, movementId));
	} else {
		queue->addCommandToEnd(moveToStaticCommand(_wacko->_id, _wacko->_copyId, staticsId));
		queue->addCommandToEnd(movementCommand(_wacko->_id, movementId));
	}
	_scene->runQueueObject(queue, _wacko, 2);
}

// CSc05Controller::OnShow (16A29C)
void Sc05Controller::onShow() {
	FPController::onShow();
	if (controllerRunsSceneLogic()) {
		if (!g_ngi->_taskManager->isSceneVisited(_scene->_sceneId))
			g_ngi->_taskManager->activateTask("FIND_GLASS_SC5");
		g_ngi->_taskManager->visitScene(_scene->_sceneId);
	}
	_marginY = 200;
	_marginX = 300;
	_offsetY = 300;
	_offsetX = 400;
	if (!controllerRunsSceneLogic())
		return;

	_handle = _scene->findAniObjectById(ANI_HANDLE, 0);
	_wacko = _scene->findAniObjectById(ANI_OTMOROZ, 0);
	_hatch = _scene->findAniObjectById(ANI_BIGLUK, 0);
	_pushTime = 0;
	_feedbackCount = 1;
	_flyTimer = 83000;
	if (isState(sO_WeirdWacko, sO_InGlasses)) {
		_wacko->moveToStaticChain(ST_OTM_GLS_LEFT);
		_hatch->moveToStaticChain(ST_BLK_CLOSED);
		_handle->moveToStaticChain(ST_HDL_UP);
	} else if (isState(sO_WeirdWacko, sO_WithDrawer)) {
		_wacko->moveToStaticChain(ST_OTM_BOX_LEFT);
		_hatch->moveToStaticChain(ST_BLK_CLOSED);
		_handle->moveToStaticChain(ST_HDL_UP);
	} else if (isState(sO_WeirdWacko, sO_WithPlunger)) {
		_wacko->moveToStaticChain(ST_OTM_VNT_LEFT);
	} else {
		_wacko->moveToStaticChain(ST_OTM_VNT_LEFT);
		_handle->moveToStaticChain(ST_HDL_BROKEN);
		_hatch->moveToStaticChain(ST_BLK_CLOSED);
	}
}

// CSc05Controller::OnHide (16A4A4)
void Sc05Controller::onHide() {
	if (!controllerRunsSceneLogic()) {
		FPController::onHide();
		return;
	}
	_wacko->stopMovementToPrev(false);
	_handle->stopMovementToPrev(false);
	_handle->_flags |= 4;
	_hatch->stopMovementToPrev(false);
	_flyPack->deleteAllFlies();
	FPController::onHide();
}

// CSc05Controller::GetCursorType (16A4F4)
int Sc05Controller::getCursorType(float x, float y) {
	return FPController::getCursorType(x, y);
}

// CSc05Controller::OnKeyUp (16A4FC)
void Sc05Controller::onKeyUp(uint32 key) {
	FPController::onKeyUp(key);
}

// CSc05Controller::DoTestLuke (16A504): the hero leaves for the pipe; the frozen man goes with him
void Sc05Controller::doTestLuke(MessageQueue *queue) {
	if (_scene->findAniObjectById(ANI_BIGLUK, 0)->currStatics()->_staticsId == ST_BLK_CLOSED) {
		Command *command = setSceneCommand(SC_4, TrubaRight, "SC_4", "TrubaRight");
		_scene->execCmd(command, 1);
		delete command;
		return;
	}
	if (_wacko->currMovement()) {
		const int nextStatic = _wacko->currMovement()->_nextStatic->_staticsId;
		_wacko->stopMovement();
		_wacko->moveToStaticChain(nextStatic);
	}
	int staticsId = 0;
	int movementId = 0;
	if (isState(sO_WeirdWacko, sO_InGlasses)) {
		staticsId = ST_OTM_GLS_LEFT;
		movementId = MV_OTM_HANDLEUP;
	} else if (isState(sO_WeirdWacko, sO_WithDrawer)) {
		staticsId = ST_OTM_BOX_LEFT;
		movementId = MV_OTM_BOXHANDLEUP;
	} else {
		Command *command = setSceneCommand(SC_4, TrubaRight, "SC_4", "TrubaRight");
		_scene->execCmd(command, 1);
		delete command;
		return;
	}
	if (_wacko->currStatics()->_staticsId != staticsId) {
		_wacko->stopMovement();
		_wacko->moveToStaticChain(staticsId);
	}
	MessageQueue *newQueue = new MessageQueue(_scene, true, 1);
	newQueue->addCommandToEnd(movementCommand(ANI_OTMOROZ, movementId));
	newQueue->addCommandToEnd(setSceneCommand(SC_4, TrubaRight, "SC_4", "TrubaRight"));
	_scene->runQueueObject(newQueue, nullptr, 4);
}

// CSc05Controller::OnMessage (16A8D0)
void Sc05Controller::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	if (!controllerRunsSceneLogic()) {
		FPController::onMessage(message, param, queue);
		return;
	}
	if (message == "MSG_SC5_HANDLEUP") {
		_handle->moveToStaticChain(ST_HDL_UP);
		closeLuke();
	} else if (message == "MSG_SC5_HANDLEDOWN") {
		_handle->moveToStaticChain(ST_HDL_DOWN);
		openLuke();
	} else if (message == "MSG_SC5_FL_HANDLE") {
		// the analytics event switcher_pressed is not ported (D43)
	} else if (message == "MSG_SC5_TESTLUK") {
		doTestLuke(queue);
	} else if (message == "MSG_SC5_SHOWHANDLE") {
		showHandle();
	} else if (message == "MSG_SC5_HIDEHANDLE") {
		hideHandle();
	} else if (message == "MSG_SC5_MAKEMANFLIGHT") {
		makeManFlight();
	} else if (message == "MSG_SC5_MAKEOTMFEEDBACK") {
		if (!hero()->currMovement() || (uint)(hero()->getLastMovementId() - MV_MANHDL_HANDLEDOWN) > 1) {
			doOtmFeedback();
			_pushTime = 0;
		}
	} else if (message == "MSG_SC5_BGRSOUNDON") {
		g_ngi->playSound(SND_5_026, 1);
	} else if (message == "MSG_SC5_BGRSOUNDOFF") {
		g_ngi->stopAllSoundInstances(SND_5_026);
	} else if (message == "MSG_SC5_MOVEOTMOROZ") {
		_wacko->setPosition(Common::Point(217, 360));
		_wacko->_z = 20;
	} else {
		FPController::onMessage(message, param, queue);
	}
}

// CSc05Controller::OnUpdate (16AB8C)
void Sc05Controller::onUpdate(uint32 elapsed) {
	if (!controllerRunsSceneLogic()) {
		FPController::onUpdate(elapsed);
		return;
	}
	FPController::onUpdate(elapsed);
	if (_pushTime != 0) {
		if (g_system->getMillis() - _pushTime > 62 &&
				((!hero()->currMovement() && !hero()->getMessageQueue()) || (uint)(hero()->getLastMovementId() - MV_MANHDL_HANDLEDOWN) > 1)) {
			if (_feedbackCount & 1)
				doOtmFeedback();
			_pushTime = 0;
			_feedbackCount++;
		}
	}
	_flyTimer += elapsed;
	if (isSoundPlayed(SND_CMN_060)) {
		if (_flyPack->_flies.empty() || _flyPack->_flies.back().y <= 0)
			_flyPack->deleteAllFlies();
	}
	_flyPack->onUpdate(elapsed);
}

} // End of namespace NGI
