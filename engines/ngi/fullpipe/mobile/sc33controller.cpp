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
#include "ngi/objects.h"
#include "ngi/behavior.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/input.h"
#include "ngi/interaction.h"
#include "ngi/messages.h"
#include "ngi/messagequeuebuilder.h"
#include "ngi/motion.h"
#include "ngi/scene.h"
#include "ngi/sceneobjects.h"
#include "ngi/statics.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/mobile/controllerhelpers.h"
#include "ngi/fullpipe/mobile/help.h"
#include "ngi/fullpipe/lift.h"
#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/mobile/sc33controller.h"
#include "ngi/fullpipe/mobile/taskmanager.h"

namespace NGI {

// CSc33Controller::CSc33Controller (1917B4)
Sc33Controller::Sc33Controller(int sceneId) : FPController(sceneId) {
	static const bool target[9] = { false, false, true, false, false, true, false, false, true };
	for (int i = 0; i < 9; i++) {
		_ventOpen[i] = false;
		_ventTarget[i] = target[i];
		_ventX[i] = 0;
	}
}

// CSc33Controller::~CSc33Controller (19177C)
Sc33Controller::~Sc33Controller() {
}

// CSc33Controller::OnHandleDown (191810)
void Sc33Controller::onHandleDown() {
	MessageQueue *queue = _scene->findMessageQueue(QU_SC33_STARTWATER);
	if (queue && !_scene->isQueueRunning(QU_SC33_STARTWATER)) {
		if (!_jettie->currMovement() && !_jettie->getMessageQueue())
			queue->run(3);
	}
}

// CSc33Controller::TurnVent (191848)
void Sc33Controller::turnVent(AniObject *vent) {
	if (vent->_copyId == 2) {
		if (isState(sO_Mug, sO_In_33_OnTap)) {
			if (_scene->findMessageQueue(QU_SC33_MUGFALL))
				_scene->runQueueObject(_scene->findMessageQueue(QU_SC33_MUGFALL), _mug, 2);
		}
	}
	if (vent->currStatics()->_staticsId == ST_VNT33_DOWN)
		vent->startMovement(MV_VNT33_TURNR, 0, -1);
	else if (vent->currStatics()->_staticsId == ST_VNT33_RIGHT)
		vent->startMovement(MV_VNT33_TURND, 0, -1);
	_ventOpen[vent->_copyId] = !_ventOpen[vent->_copyId];
}

// CSc33Controller::OnClickVent (191934)
void Sc33Controller::onClickVent(AniObject *vent) {
	if (vent->currMovement())
		return;
	turnVent(vent);
	switch (vent->_copyId) {
	case 0:
		turnVent(_scene->findAniObjectById(ANI_VENT_33, 2));
		turnVent(_scene->findAniObjectById(ANI_VENT_33, 3));
		break;
	case 1:
		turnVent(_scene->findAniObjectById(ANI_VENT_33, 3));
		turnVent(_scene->findAniObjectById(ANI_VENT_33, 4));
		break;
	case 2:
		turnVent(_scene->findAniObjectById(ANI_VENT_33, 4));
		turnVent(_scene->findAniObjectById(ANI_VENT_33, 0));
		break;
	case 3:
		turnVent(_scene->findAniObjectById(ANI_VENT_33, 0));
		turnVent(_scene->findAniObjectById(ANI_VENT_33, 1));
		break;
	case 4:
		turnVent(_scene->findAniObjectById(ANI_VENT_33, 1));
		turnVent(_scene->findAniObjectById(ANI_VENT_33, 2));
		break;
	default:
		break;
	}
}

// CSc33Controller::TestKubikVents (1919EC)
void Sc33Controller::testKubikVents() {
	const int x = static_cast<int>(_kubik->getPositionF().x);
	for (int i = 0; i < 9; i++) {
		if (((_kubikX - _ventX[i]) ^ (x - _ventX[i])) < 0 && _ventOpen[i] != _ventTarget[i])
			turnVent(_scene->findAniObjectById(ANI_VENT_33, i));
	}
	_kubikX = x;
}

// CSc33Controller::TryKubik (191A54)
void Sc33Controller::tryKubik() {
	if (isState(sO_Cube, sO_In_32))
		_scene->runQueue(QU_KBK33_GO, 3);
}

// CSc33Controller::OnPour (191AFC)
void Sc33Controller::onPour() {
	MessageQueue *queue = new MessageQueue(_scene, true, 1);
	MessageQueueBuilder &builder = g_ngi->messageQueueBuilder();
	builder.setMessageQueue(queue);
	int movementId = MV_JTI33_FLOW;
	if (_mug->_flags & 4) {
		if (_mug->currStatics()->_staticsId == ST_MUG33_EMPTY) {
			if (!isState(sO_Mug, sO_In_33_OnTap) && !isState(sO_Mug, sO_In_33_OnFloor))
				movementId = MV_JTI33_POUR;
		} else if (_mug->currStatics()->_staticsId == ST_MUG33_FULL) {
			movementId = MV_JTI33_POURFULL;
		}
	}
	builder.addCmdStartMove(_jettie->_id, movementId, false, false, false, -1, -1, -1, true, 0);
	_scene->runQueueObject(queue, _jettie, 2);
}

// CSc33Controller::DoTestMug (191844)
void Sc33Controller::doTestMug(MessageQueue *queue) {
}

// CSc33Controller::OnShow (191C94)
void Sc33Controller::onShow() {
	FPController::onShow();
	if (controllerRunsSceneLogic()) {
		g_ngi->_help->setChapter(9);
		if (!g_ngi->_taskManager->isSceneVisited(_scene->_sceneId))
			g_ngi->_taskManager->activateTask("GET_MUG_FULL_SC33");
		g_ngi->_taskManager->visitScene(_scene->_sceneId);
		HitregionObject *region = _scene->findAniObjectById(ANI_HANDLE_L, 0)->_hitregion;
		if (region) {
			region->_top = -47.0f;
			region->_bottom = 0.0f;
		}
		AniObject *tumba = _scene->findAniObjectById(ANI_SC33_TUMBA, 0);
		tumba->setStatic(ST_SC33_TUMBA_STATE1, false);
		tumba->setOldAniPos(289, 427, 40);
	}
	_marginY = 200;
	_marginX = 300;
	_offsetY = 300;
	_offsetX = 400;
	if (!controllerRunsSceneLogic())
		return;

	_mug = _scene->findAniObjectById(ANI_MUG_33, 0);
	_jettie = _scene->findAniObjectById(ANI_JETTIE_FLOW, 0);
	_kubikX = -1;
	_kubik = nullptr;
	_tryInteract = false;
	if (!(_mug->_flags & 4)) {
		if (isState(sO_Mug, sO_In_33_OnTap)) {
			_mug->setStatic(ST_MUG33_EMPTY, false);
			_mug->setCenterF(652.0f, 65.0f);
			_mug->_flags |= 4;
		} else if (isState(sO_Mug, sO_In_33_OnFloor)) {
			_mug->setStatic(ST_MUG33_FALL, false);
			_mug->setCenterF(653.0f, 531.0f);
			_mug->_flags |= 4;
		}
	}
	for (int i = 0; i < 9; i++)
		_ventOpen[i] = _ventTarget[i];
	for (int i = 0; i != 9; i++) {
		AniObject *vent = _scene->findAniObjectById(ANI_VENT_33, i);
		if (vent)
			vent->moveToStaticChain(_ventOpen[i] ? ST_VNT33_RIGHT : ST_VNT33_DOWN);
	}
	if (isState(sO_Cube, sO_In_33)) {
		MessageQueue *queue = copyQueue(_scene, QU_KBK33_START);
		_scene->runQueue(queue, 3);
	}
	for (int i = 0; i != 9; i++)
		_ventX[i] = static_cast<int>(_scene->findAniObjectById(ANI_VENT_33, i)->getPositionF().x);
	if (g_ngi->lift().isButtonEnabled(sO_Level6)) {
		_scene->_behaviorController->disableAllMusic();
		enableSound(SND_MUS_19, true);
	}
}

// CSc33Controller::OnHide (192068)
void Sc33Controller::onHide() {
	if (!controllerRunsSceneLogic()) {
		FPController::onHide();
		return;
	}
	for (int i = 0; i != 9; i++) {
		AniObject *vent = _scene->findAniObjectById(ANI_VENT_33, i);
		if (vent && vent->currMovement())
			vent->stopMovement();
	}
	FPController::onHide();
}

// CSc33Controller::GetCursorType (1920A4)
int Sc33Controller::getCursorType(float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::getCursorType(x, y);
	VisibleObject *hit = g_ngi->_inputController->getInteractHitObject();
	if (hit && ((uint16)hit->_id == ANI_VENT_33 || hit == _mug))
		return 1;
	return FPController::getCursorType(x, y);
}

// CSc33Controller::OnUpdate (1920E0)
void Sc33Controller::onUpdate(uint32 elapsed) {
	if (!controllerRunsSceneLogic()) {
		FPController::onUpdate(elapsed);
		return;
	}
	FPController::onUpdate(elapsed);
	_kubikTimer += elapsed;
	if (_kubikTimer > 36900)
		tryKubik();
	if (_kubik)
		testKubikVents();
	if (_tryInteract) {
		if (!hero()->getMessageQueue() && !hero()->currMovement() && !_jettie->getMessageQueue() && !_jettie->currMovement()) {
			if (_mug->currStatics()->_staticsId == ST_MUG33_EMPTY) {
				Interact *interact = getGameLoaderInteractionController()->findInteractionByName("INT_362");
				getGameLoaderInteractionController()->tryStartInteract(_scene, interact);
			} else if (_mug->currStatics()->_staticsId == ST_MUG33_FULL) {
				Interact *interact = getGameLoaderInteractionController()->findInteractionByName("INT_222");
				getGameLoaderInteractionController()->tryStartInteract(_scene, interact);
			}
			_tryInteract = false;
		}
	}
}

// CSc33Controller::OnMouseLKeyUp (1921E8)
bool Sc33Controller::onMouseLKeyUp(uint32 id, float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::onMouseLKeyUp(id, x, y);
	const bool handled = FPController::onMouseLKeyUp(id, x, y);
	if (!handled) {
		VisibleObject *hit = g_ngi->_inputController->getInteractHitObject();
		if (hit) {
			if ((uint16)hit->_id == ANI_VENT_33) {
				onClickVent(static_cast<AniObject *>(hit));
			} else if (hit == _mug) {
				if (_jettie->getMessageQueue()) {
					_tryInteract = true;
					mctlStartMove(243, 427, true, ST_MAN_RIGHT, false);
					return true;
				}
				if (!isState(sO_Mug, sO_In_33_OnTap))
					return _tryInteract;
				onClickVent(_scene->findAniObjectById(ANI_VENT_33, 2));
			}
		}
	}
	return _tryInteract || handled;
}

// CSc33Controller::OnMessage (1922CC)
void Sc33Controller::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	if (!controllerRunsSceneLogic()) {
		FPController::onMessage(message, param, queue);
		return;
	}
	if (message == "MSG_SC33_POUR") {
		onPour();
	} else if (message == "MSG_SC33_HANDLEDOWN") {
		onHandleDown();
	} else if (message == "MSG_SC33_TRYKUBIK") {
		tryKubik();
	} else if (message == "MSG_SC32_TRUBATOFRONT") {
		_scene->findPictureObjectById(PIC_SC33_LTRUBA, 0)->_z = 0;
	} else if (message == "MSG_SC32_TRUBATOBACK") {
		_scene->findPictureObjectById(PIC_SC33_LTRUBA, 0)->_z = 20;
	} else if (message == "MSG_SC33_TESTMUG") {
		doTestMug(queue);
	} else if (message == "MSG_SC33_UPDATEKUBIK") {
		_kubik = _scene->findAniObjectById(ANI_KUBIK, 0);
		if (_kubik)
			_kubikX = static_cast<int>(_kubik->getPositionF().x);
	} else if (message == "MSG_HIDE_MUG") {
		_mug->_flags &= ~4;
	} else if (message == "MSG_SC33_ACTIVATE_USE_CACTUS") {
		if (!g_ngi->_taskManager->isTaskActivated("USE_DEVICE_SC32"))
			g_ngi->_taskManager->activateTask("USE_CACTUS_SC32");
	} else if (message == "MSG_BREAK_GRIT") {
		if (interactionCommandNum("INT_357") != -1) {
			AniObject *grit = _scene->findAniObjectById(ANI_GRIT2, 0);
			if (grit->currMovement())
				grit->setCurFrame(9, true);
			else
				grit->startMovement(MV_GRIT2_FALL, 0, -1);
		}
	} else {
		FPController::onMessage(message, param, queue);
	}
}

// CSc33Controller::UpdateScroll (192540)
void Sc33Controller::updateScroll() {
	if (_follow)
		FPController::updateScroll();
}

} // End of namespace NGI
