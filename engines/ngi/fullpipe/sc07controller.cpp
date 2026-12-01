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
#include "ngi/fullpipe/achievements.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/controllerhelpers.h"
#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/sc07controller.h"
#include "ngi/fullpipe/taskmanager.h"

namespace NGI {

// CSc07Controller::CSc07Controller (16E2B8)
Sc07Controller::Sc07Controller(int sceneId) : FPController(sceneId) {
}

// CSc07Controller::~CSc07Controller (16E280)
Sc07Controller::~Sc07Controller() {
}

// CSc07Controller::DoShowBox (16E2EC)
void Sc07Controller::doShowBox() {
	_box->setPosition(Common::Point(493, 473));
	_box->_z = 25;
	AniObject *sitter = _scene->findAniObjectById(ANI_CORNERSITTER, 0);
	sitter->setPosition(Common::Point(621, 418));
	sitter->_z = 20;
	_box->_flags |= 4;
}

// CSc07Controller::DoHideBox (16E360)
void Sc07Controller::doHideBox() {
	_box->_flags &= ~4;
}

// CSc07Controller::DoHideLuke (16E370)
void Sc07Controller::doHideLuke(bool closing) {
	_luke->_flags &= ~4;
	AniObject *sitter = _scene->findAniObjectById(ANI_CORNERSITTER, 0);
	if (closing && sitter->getLastMovementId() == MV_CST_CLOSELUKE) {
		_hooligan->moveToStaticChain(ST_HGN_LOOK);
		_hooligan->_flags &= ~4;
	}
}

// CSc07Controller::DoOpenLuke (16E3BC)
void Sc07Controller::doOpenLuke() {
	_luke->_flags |= 4;
	if (!_hatchQueue)
		_hatchQueue = _scene->_behaviorController->getAniQueue(ANI_CORNERSITTER, QU_CST_CLOSELUKE);
	_hatchQueue->_percent = _hatchPercent;
	warnOnce("CSc07Controller::DoOpenLuke: the timer of the behavior queue (+12) is kept per animation here");
}

// CSc07Controller::DoCloseLuke (16E3FC)
void Sc07Controller::doCloseLuke() {
	if (!_hatchQueue)
		_hatchQueue = _scene->_behaviorController->getAniQueue(ANI_CORNERSITTER, QU_CST_CLOSELUKE);
	_hatchPercent = _hatchQueue->_percent;
	_hatchQueue->_percent = 0;
	warnOnce("CSc07Controller::DoCloseLuke: the timer of the behavior queue (+12) of QU_CST_CLOSELUKE and QU_HGN_OPENLUKE is kept per animation here");
	_hooligan->moveToStaticChain(ST_HGN_LUKE);
	_hooligan->_flags |= 4;
}

// CSc07Controller::OnShow (16E458)
void Sc07Controller::onShow() {
	FPController::onShow();
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
	if (!controllerRunsSceneLogic())
		return;

	if (!g_ngi->_taskManager->isSceneVisited(_scene->_sceneId))
		g_ngi->_taskManager->activateTask("GET_HANDLE_SC7");
	g_ngi->_taskManager->visitScene(_scene->_sceneId);
	_hatchQueue = nullptr;
	_luke = _scene->findAniObjectById(ANI_LUKE, 0);
	_box = _scene->findAniObjectById(ANI_SC7_BOX, 0);
	_hooligan = _scene->findAniObjectById(ANI_HOOLIGAN, 0);
	_plusMinus = _scene->findAniObjectById(ANI_PLUSMINUS, 1);
	_plusMinus->setStatic(isState(sO_Guard_1, sO_Off) ? ST_PMS_MINUS : ST_PMS_PLUS, false);
	if (isState(sO_HareTheNooksiter, sO_WithoutHandle))
		_scene->findAniObjectById(ANI_CORNERSITTER, 0)->setStatic(ST_CST_HANDLELESS, false);
	if (!(_luke->_flags & 4)) {
		_hooligan->_flags |= 4;
		_hooligan->moveToStaticChain(ST_HGN_LUKE);
	}
	unlockCatalogItem("ANI_GUARD1");
}

// CSc07Controller::GetCursorType (16E664)
int Sc07Controller::getCursorType(float x, float y) {
	return FPController::getCursorType(x, y);
}

// CSc07Controller::OnMessage (16E66C)
void Sc07Controller::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	if (!controllerRunsSceneLogic()) {
		FPController::onMessage(message, param, queue);
		return;
	}
	if (message == "MSG_SC7_SHOWBOX") {
		doShowBox();
	} else if (message == "MSG_SC7_HIDEBOX") {
		doHideBox();
	} else if (message == "MSG_SC7_HIDELUKE") {
		doHideLuke(param == "MV_CST_CLOSELUKE");
	} else if (message == "MSG_SC7_OPENLUKE") {
		doOpenLuke();
	} else if (message == "MSG_SC7_CLOSELUKE") {
		doCloseLuke();
	} else if (message == "MSG_SC7_PULL") {
		_plusMinus->setStatic(_plusMinus->_statics->_staticsId == ST_PMS_MINUS ? ST_PMS_PLUS : ST_PMS_MINUS, false);
	} else if (message == "MSG_SET_ACHIEVEMENT_ACTIVITY") {
		AchievementsManager *achievements = g_ngi->_achievementsManager.get();
		if (achievements->isActivatingItem("ACHIEVEMENT_GUARD_2", "guard11")) {
			if (achievements->isActivatingItem("ACHIEVEMENT_GUARD_2", "guard12"))
				achievements->addActivatingCounter("ACHIEVEMENT_GUARD_2", 12, "guard13");
			else
				achievements->addActivatingCounter("ACHIEVEMENT_GUARD_2", 12, "guard12");
		} else {
			achievements->addActivatingCounter("ACHIEVEMENT_GUARD_2", 12, "guard11");
		}
	} else {
		FPController::onMessage(message, param, queue);
	}
}

// CSc07Controller::OnUpdate (16E8D4)
void Sc07Controller::onUpdate(uint32 elapsed) {
	FPController::onUpdate(elapsed);
}

} // End of namespace NGI
