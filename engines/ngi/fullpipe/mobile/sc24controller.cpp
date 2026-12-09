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
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/fullpipe/mobile/chaptermanager.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/mobile/controllerhelpers.h"
#include "ngi/fullpipe/mobile/exitmanager.h"
#include "ngi/fullpipe/mobile/help.h"
#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/mobile/sc24controller.h"
#include "ngi/fullpipe/mobile/taskmanager.h"

namespace NGI {

// CSc24Controller::CSc24Controller (1847B4)
Sc24Controller::Sc24Controller(int sceneId) : FPController(sceneId) {
	_heroCenterX = 0;
	_heroCenterY = 0;
	_marginX = 0;
	_marginY = 0;
	_offsetX = 0;
	_offsetY = 0;
}

// CSc24Controller::~CSc24Controller (18477C)
Sc24Controller::~Sc24Controller() {
}

// CSc24Controller::OnShow (184800)
void Sc24Controller::onShow() {
	FPController::onShow();
	if (controllerRunsSceneLogic()) {
		g_ngi->_help->setChapter(7);
		g_ngi->_chapterManager->setActiveChapter(7);
		if (!g_ngi->_taskManager->isSceneVisited(_scene->_sceneId)) {
			g_ngi->_taskManager->activateTask("FULL_RELEASE_POOL_SC24");
			g_ngi->_chapterManager->showChapterDialog("CHAPTER_7", true);
		}
		g_ngi->_taskManager->visitScene(_scene->_sceneId);
	}
	_marginY = 200;
	_marginX = 300;
	_offsetY = 300;
	_offsetX = 400;
	if (!controllerRunsSceneLogic())
		return;

	_water = _scene->findAniObjectById(ANI_WATER24, 0);
	_jet = _scene->findAniObjectById(ANI_JET24, 0);
	_drop = _scene->findAniObjectById(ANI_DROP_24, 0);
	const int poolState = g_ngi->getStateId(sO_Pool);
	const int overflowed = g_ngi->getStateValue(sO_Pool, sO_Overflowed);
	if (poolState == overflowed) {
		_jet->_flags |= 4;
		_jetFlows = true;
		_waterLowers = false;
	} else {
		_jet->_flags &= ~4;
		_jetFlows = false;
		_water->setStatic(ST_WTR24_FLOWLOWER, false);
		_waterLowers = true;
	}
	const int filledState = g_ngi->getStateId(sO_Pool);
	const int filled = g_ngi->getStateValue(sO_Pool, sO_Full);
	_poolFilled = filledState >= filled;
	if (_poolFilled) {
		_water->_flags |= 4;
		g_ngi->setState(sO_LadderDown_24, g_ngi->getStateValue(sO_LadderDown_24, sO_IsClosed));
		g_ngi->_exitManager->setFixedZ(PIC_SC24_LADDERD, true);
	} else {
		_water->_flags &= ~4;
		g_ngi->setState(sO_LadderDown_24, g_ngi->getStateValue(sO_LadderDown_24, sO_IsOpened));
		g_ngi->_exitManager->setFixedZ(PIC_SC24_LADDERD, false);
	}
	BehaviorController *behavior = _scene->_behaviorController.get();
	if (isState(sO_Pool, sO_Overflowed)) {
		behavior->enableAllQueuesForAni(_drop->getKey(), 0);
	} else if (isState(sO_Pool, sO_Full)) {
		behavior->getAniQueue(_drop->getKey(), QU_DRP24_TOFLOOR)->setEnabled(false);
		behavior->getAniQueue(_drop->getKey(), QU_DRP24_TOWATER)->setEnabled(true);
		behavior->getAniQueue(_drop->getKey(), QU_DRP24_TOWATER2)->setEnabled(false);
	} else if (isState(sO_Pool, sO_HalfFull)) {
		behavior->getAniQueue(_drop->getKey(), QU_DRP24_TOFLOOR)->setEnabled(false);
		behavior->getAniQueue(_drop->getKey(), QU_DRP24_TOWATER)->setEnabled(false);
		behavior->getAniQueue(_drop->getKey(), QU_DRP24_TOWATER2)->setEnabled(true);
	} else {
		behavior->getAniQueue(_drop->getKey(), QU_DRP24_TOFLOOR)->setEnabled(true);
		behavior->getAniQueue(_drop->getKey(), QU_DRP24_TOWATER)->setEnabled(false);
		behavior->getAniQueue(_drop->getKey(), QU_DRP24_TOWATER2)->setEnabled(false);
	}
	if (_scene->_currentEntranceId == 0)
		onMessage("MSG_SC24_START_SOUND", "", nullptr);
}

// CSc24Controller::GetCursorType (184D10)
int Sc24Controller::getCursorType(float x, float y) {
	return FPController::getCursorType(x, y);
}

// CSc24Controller::OnUpdate (184D18)
void Sc24Controller::onUpdate(uint32 elapsed) {
	FPController::onUpdate(elapsed);
	if (!controllerRunsSceneLogic())
		return;
	if (_poolFilled && !_water->currMovement()) {
		if (_waterLowers)
			_water->startMovement(MV_WTR24_FLOWLOWER, 0, -1);
		else
			_water->startMovement(MV_WTR24_FLOW, 0, -1);
	}
	if (_jetFlows && !_jet->currMovement())
		_jet->startMovement(MV_JET24_FLOW, 0, -1);
}

// CSc24Controller::OnMessage (184DAC)
void Sc24Controller::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	if (!controllerRunsSceneLogic()) {
		FPController::onMessage(message, param, queue);
		return;
	}
	if (message == "MSG_SC24_START_SOUND") {
		if (isState(sO_Pool, sO_Overflowed))
			g_ngi->playSound(SND_24_007, 1);
		else if (isState(sO_Pool, sO_Full))
			g_ngi->playSound(SND_24_006, 1);
	} else {
		FPController::onMessage(message, param, queue);
	}
}

} // End of namespace NGI
