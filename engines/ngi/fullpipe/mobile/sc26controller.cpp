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
#include "ngi/messages.h"
#include "ngi/motion.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/fullpipe/mobile/achievements.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/mobile/controllerhelpers.h"
#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/mobile/sc26controller.h"
#include "ngi/fullpipe/mobile/taskmanager.h"

namespace NGI {

// CSc26Controller::CSc26Controller (186968)
Sc26Controller::Sc26Controller(int sceneId) : FPController(sceneId) {
}

// CSc26Controller::~CSc26Controller (186930)
Sc26Controller::~Sc26Controller() {
}

// CSc26Controller::DoHideChi (18699C)
void Sc26Controller::doHideChi() {
	_scene->runQueue(QU_CHI_HIDE, 2);
}

// CSc26Controller::DoShowChi (1869B0)
void Sc26Controller::doShowChi() {
	_scene->runQueue(QU_CHI_SHOW, 2);
}

// CSc26Controller::DoHideVent (1869C4)
void Sc26Controller::doHideVent() {
	if (_activeVent)
		_activeVent->_flags &= ~4;
}

// CSc26Controller::DoShowVent (1869D8)
void Sc26Controller::doShowVent() {
	if (!_activeVent)
		return;
	if (_activeVent->currStatics()->_id == ST_VNT26_UP2)
		_activeVent->setStatic(ST_VNT26_RIGHT2, false);
	else if (_activeVent->currStatics()->_id == ST_VNT26_RIGHT2)
		_activeVent->setStatic(ST_VNT26_UP2, false);
	else
		return;
	_activeVent->_flags |= 4;
}

// CSc26Controller::SetAniState (186A20)
void Sc26Controller::setAniState() {
	static const char *const valves[] = { sO_Valve2_26, sO_Valve3_26, sO_Valve4_26, sO_Valve5_26 };
	for (int i = 0; i < 4; i++) {
		AniObject *vent = _scene->findAniObjectById(ANI_VENT, i + 1);
		vent->_flags |= 4;
		vent->setStatic(isState(valves[i], sO_Closed) ? ST_VNT26_RIGHT2 : ST_VNT26_UP2, false);
	}
}

// CSc26Controller::UpdatePool (186C08)
void Sc26Controller::updatePool() {
	if (isState(sO_Valve1_26, sO_Opened))
		g_ngi->setState(sO_Pool, sO_Overfull);
	else if (isState(sO_Pool, sO_Overfull))
		g_ngi->setState(sO_Pool, sO_Full);

	if (isState(sO_Pool, sO_Overfull) || isState(sO_Pool, sO_Full)) {
		Task *task = g_ngi->_taskManager->findTask("HALF_RELEASE_POOL_SC26");
		if (!task || task->_state != 0)
			g_ngi->_taskManager->activateTask("HALF_RELEASE_POOL_SC26");
		else
			g_ngi->_taskManager->activateTask("FULL_RELEASE_POOL_SC24");
	}

	// 201509 compares the state names as strings (1.0.4 195670: the state numbers)
	const bool byNumber = g_ngi->_gameVersion >= 201611;
	if (isState(sO_Valve2_26, sO_Opened) && (byNumber ? g_ngi->getStateId(sO_Pool) >= g_ngi->getStateValue(sO_Pool, sO_Full)
			: g_ngi->getState(sO_Pool).compareTo(sO_Full) >= 0)) {
		g_ngi->setState(sO_Pool, sO_HalfFull);
		Task *task = g_ngi->_taskManager->findTask("HALF_RELEASE_POOL_SC26");
		if (task && (task->_state == 1 || task->_state == 2)) {
			g_ngi->_taskManager->deactivateTask("HALF_RELEASE_POOL_SC26");
			g_ngi->_taskManager->activateTask("GET_TO_CURLING_SC25");
		}
	}

	if (isState(sO_Valve3_26, sO_Opened) && (byNumber ? g_ngi->getStateId(sO_Pool) >= g_ngi->getStateValue(sO_Pool, sO_HalfFull)
			: g_ngi->getState(sO_Pool).compareTo(sO_HalfFull) >= 0)) {
		g_ngi->_achievementsManager->addActivatingCounter("ACHIEVEMENT_POOL_3", 35, "UNDEF");
		g_ngi->setState(sO_Pool, sO_Empty);
		g_ngi->_taskManager->deactivateTask("FULL_RELEASE_POOL_SC24");
		g_ngi->_taskManager->activateTask("GET_POTTIE_LOPATA_SC25");
	}
}

// CSc26Controller::DoSpinVent (187170)
void Sc26Controller::doSpinVent(AniObject *vent) {
	static const char *const valves[] = { sO_Valve1_26, sO_Valve2_26, sO_Valve3_26, sO_Valve4_26, sO_Valve5_26 };
	static const int queues[][2] = {
		{ QU_SC26_OPEN1, QU_SC26_CLOSE1 }, { QU_SC26_OPEN2, QU_SC26_CLOSE2 }, { QU_SC26_OPEN3, QU_SC26_CLOSE3 },
		{ QU_SC26_OPEN4, QU_SC26_CLOSE4 }, { QU_SC26_OPEN5, QU_SC26_CLOSE5 }
	};
	const int copy = vent->_copyId;
	if (copy < 0 || copy > 4)
		return;
	MessageQueue *queue = copyQueue(_scene, queues[copy][isState(valves[copy], sO_Closed) ? 0 : 1]);
	if (queue) {
		queue->setIntState(2);
		_scene->runQueueObject(queue, hero(), 4);
	}
}

// CSc26Controller::UpdateDrop (187444)
void Sc26Controller::updateDrop() {
	_scene->_behaviorController->enableAllQueuesForAni(_drop->getKey(), !isState(sO_Valve5_26, sO_Closed));
}

// CSc26Controller::DoTestVent (1874B8)
void Sc26Controller::doTestVent() {
	if (!_activeVent)
		return;
	if (_activeVent->_copyId == 0) {
		if (isState(sO_Valve1_26, sO_Opened))
			g_ngi->stopAllSoundInstances(SND_26_018);
		else
			g_ngi->playSound(SND_26_018, 1);
		if (isState(sO_Valve2_26, sO_Opened)) {
			if (!_scene->runQueue(QU_SC26_AUTOCLOSE2, 4)) {
				// CLogger::WriteLog(1, ...)
				warning("sc26::DoTestVent: m_scene->RunQueue(QU) returned false!");
			}
			g_ngi->playSound(SND_26_020, 0);
		}
		if (isState(sO_Valve3_26, sO_Opened)) {
			if (!_scene->runQueue(QU_SC26_AUTOCLOSE3, 4)) {
				// CLogger::WriteLog(1, ...)
				warning("sc26::DoTestVent: m_scene->RunQueue(QU) returned false!");
			}
			g_ngi->playSound(SND_26_020, 0);
		}
	} else if (_activeVent->_copyId == 1) {
		g_ngi->playSound(isState(sO_Valve2_26, sO_Opened) ? SND_26_020 : SND_26_019, 0);
		if (isState(sO_Pool, sO_Overfull) || isState(sO_Pool, sO_Full))
			g_ngi->playSound(SND_26_003, 0);
		if (isState(sO_Valve1_26, sO_Opened)) {
			g_ngi->stopAllSoundInstances(SND_26_018);
			if (!_scene->runQueue(QU_SC26_AUTOCLOSE1, 4)) {
				// CLogger::WriteLog(1, ...)
				warning("sc26::DoTestVent: m_scene->RunQueue(QU) returned false!");
			}
		}
	} else if (_activeVent->_copyId == 2) {
		g_ngi->playSound(isState(sO_Valve3_26, sO_Opened) ? SND_26_020 : SND_26_019, 0);
		if (isState(sO_Pool, sO_Overfull) || isState(sO_Pool, sO_Full) || isState(sO_Pool, sO_HalfFull))
			g_ngi->playSound(SND_26_003, 0);
		if (isState(sO_Valve1_26, sO_Opened)) {
			g_ngi->stopAllSoundInstances(SND_26_018);
			if (!_scene->runQueue(QU_SC26_AUTOCLOSE1, 4)) {
				// CLogger::WriteLog(1, ...)
				warning("sc26::DoTestVent: m_scene->RunQueue(QU) returned false!");
			}
		}
	}
}

// CSc26Controller::OnClickVent (187B78)
bool Sc26Controller::onClickVent(AniObject *vent) {
	if (vent->_copyId == 0 && isState(sO_Hatch_26, sO_Opened))
		return false;
	if (hero()->getMessageQueue()) {
		Command *cmd = hero()->getMessageQueue()->getCurCommand();
		if (cmd) {
			const CommandParams args = cmd->_args;
			for (CommandParams::const_iterator it = args.begin(); it != args.end(); ++it) {
				if (it->_value == "MSG_SC26_CLICKVENT") {
					hero()->getMessageQueue()->stop(false);
					hero()->setQueue(nullptr);
				}
			}
		}
	}
	if (hero()->getMessageQueue() && canInterruptManQueue()) {
		hero()->getMessageQueue()->stop(false);
		hero()->setQueue(nullptr);
	}
	if (hero()->getMessageQueue())
		return false;
	_activeVent = vent;
	const Vector2 ventCenter = vent->getCenterF();
	const float x = ventCenter.x - 19.0f;
	const float y = ventCenter.y + 61.0f;
	const Vector2 heroCenter = hero()->getCenterF();
	if (fabsf(x - heroCenter.x) > 3.0f || fabsf(y - heroCenter.y) > 3.0f || hero()->currMovement()) {
		MessageQueue *queue = mctlStartMove(x, y, true, ST_MAN_UP, false);
		if (queue) {
			queue->addCommandToEnd(messageCommand("MSG_SC26_CLICKVENT", 0, 2,
					Common::String::format("%d", (vent->_copyId << 16) | (uint16)vent->_id).c_str()));
			queue->setIntState(2);
		}
	} else {
		doSpinVent(vent);
	}
	return true;
}

// CSc26Controller::OnShow (187E10)
void Sc26Controller::onShow() {
	FPController::onShow();
	if (controllerRunsSceneLogic()) {
		g_ngi->_taskManager->visitScene(_scene->_sceneId);
		_chi = _scene->findAniObjectById(ANI_CHHI, 0);
		_drop = _scene->findAniObjectById(ANI_DROP_26, 0);
		_sockPicture = _scene->findPictureObjectById(PIC_SC26_SOCK, 0);
		_sock = _scene->findAniObjectById(ANI_SOCK_26, 0);
		_vent = _scene->findAniObjectById(ANI_VENT, 0);
	}
	_marginY = 200;
	_marginX = 300;
	_offsetY = 300;
	_offsetX = 400;
	if (!controllerRunsSceneLogic())
		return;

	setAniState();
	if (isState(sO_Valve1_26, sO_Opened))
		g_ngi->playSound(SND_26_018, 1);
	updateDrop();
}

// CSc26Controller::GetCursorType (187F24)
int Sc26Controller::getCursorType(float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::getCursorType(x, y);
	VisibleObject *hit = g_ngi->_inputController->getInteractHitObject();
	if (!hit)
		return FPController::getCursorType(x, y);
	if ((uint16)hit->_id == ANI_VENT)
		return 1;
	if (hit->_id == PIC_SC26_LTRUBA && hit->_copyId == 0)
		return 3;
	return FPController::getCursorType(x, y);
}

// CSc26Controller::OnUpdate (187F64)
void Sc26Controller::onUpdate(uint32 elapsed) {
	FPController::onUpdate(elapsed);
}

// CSc26Controller::OnMouseLKeyUp (187F6C)
bool Sc26Controller::onMouseLKeyUp(uint32 id, float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::onMouseLKeyUp(id, x, y);
	VisibleObject *hit = g_ngi->_inputController->getInteractHitObject();
	if (!hit || (uint16)hit->_id != ANI_VENT)
		return FPController::onMouseLKeyUp(id, x, y);
	onClickVent(static_cast<AniObject *>(hit));
	return true;
}

// CSc26Controller::OnMessage (187FB0)
void Sc26Controller::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	if (!controllerRunsSceneLogic()) {
		FPController::onMessage(message, param, queue);
		return;
	}
	if (message == "MSG_SC26_CLICKVENT") {
		const int fullId = atoi(param.c_str());
		_vent = _scene->findAniObjectById(fullId & 0xFFFF, fullId >> 16);
		if (_vent)
			onClickVent(_vent);
	} else if (message == "MSG_SC26_HIDEVENT") {
		doHideVent();
	} else if (message == "MSG_SC26_SHOWVENT") {
		doShowVent();
	} else if (message == "MSG_SC26_TESTVENT") {
		doTestVent();
	} else if (message == "MSG_SC26_UPDATEPOOL") {
		updatePool();
	} else if (message == "MSG_SC26_HIDECHI") {
		doHideChi();
	} else if (message == "MSG_SC26_SHOWCHI") {
		doShowChi();
	} else if (message == "MSG_SC26_UPDATEDROP") {
		updateDrop();
	} else if (message == "MSG_SC26_MOVELUK") {
		AniObject *hatch = _scene->findAniObjectById(ANI_LUK26, 0);
		hatch->setOldAniPos(94, 381, 27);
	} else {
		FPController::onMessage(message, param, queue);
	}
}

} // End of namespace NGI
