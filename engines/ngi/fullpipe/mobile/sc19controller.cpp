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
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/mobile/sc19controller.h"
#include "ngi/fullpipe/mobile/taskmanager.h"

namespace NGI {

// CSc19Controller::CSc19Controller (17FFE8)
Sc19Controller::Sc19Controller(int sceneId) : Sc18Controller(sceneId) {
}

// CSc19Controller::~CSc19Controller (17FFB0)
Sc19Controller::~Sc19Controller() {
}

// CSc19Controller::OnShow (18000C)
void Sc19Controller::onShow() {
	_keepCells = false;
	Sc18Controller::onShow();
	if (controllerRunsSceneLogic())
		g_ngi->_taskManager->visitScene(_scene->_sceneId);
	_follow = nullptr;
	_marginY = 200;
	_marginX = 300;
	_offsetY = 300;
	_offsetX = 400;
	if (!controllerRunsSceneLogic())
		return;

	AniObject *cordie = _scene->findAniObjectById(ANI_CORDIE, 0);
	cordie->stopMovement(false);
	if (g_ngi->getState(sO_Sugar) == sO_Present) {
		cordie->setPosition(Common::Point(227, 377));
		cordie->setStatic(ST_CDI_SUGAR, false);
	} else {
		cordie->setPosition(Common::Point(230, 315));
		cordie->setStatic(ST_CDI_EMPTY2, false);
	}
}

// CSc19Controller::OnHide (18014C)
void Sc19Controller::onHide() {
	Sc18Controller::onHide();
}

// CSc19Controller::GetCursorType (180154)
int Sc19Controller::getCursorType(float x, float y) {
	return Sc18Controller::getCursorType(x, y);
}

// CSc19Controller::OnUpdate (18015C)
void Sc19Controller::onUpdate(uint32 elapsed) {
	Sc18Controller::onUpdate(elapsed);
}

// CSc19Controller::OnMouseLKeyUp (180164)
bool Sc19Controller::onMouseLKeyUp(uint32 id, float x, float y) {
	return Sc18Controller::onMouseLKeyUp(id, x, y);
}

// CSc19Controller::OnMessage (18016C)
void Sc19Controller::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	if (!controllerRunsSceneLogic()) {
		Sc18Controller::onMessage(message, param, queue);
		return;
	}

	if (message == "MSG_SC18_SHOWBOYJUMP") {
		doShowBoyJump();
	} else if (message == "MSG_SC18_SHOWGIRLJUMP") {
		doShowGirlJump();
	} else if (message == "MSG_SC18_SHOWMANJUMP") {
		doShowManJump();
	} else if (message == "MSG_SC18_SHOWBOYJUMPTO") {
		doShowBoyJumpto();
	} else if (message == "MSG_SC18_SHOWGIRLJUMPTO") {
		doShowGirlJumpto();
	} else if (message == "MSG_SC19_UPDATENUMRIDES") {
		updateNumRides();
	} else if (message == "MSG_REMOVE_GIRL") {
		g_ngi->setState(sO_Girl, g_ngi->getStateValue(sO_Girl, sO_IsRiding));
	} else if (message == "MSG_SC19_MOVESUGAR") {
		AniObject *cordie = _scene->findAniObjectById(ANI_CORDIE, 0);
		cordie->setStatic(ST_CDI_SUGAR, false);
		cordie = _scene->findAniObjectById(ANI_CORDIE, 0);
		cordie->setPosition(Common::Point(227, 377));
		cordie->_z = 20;
	} else {
		FPController::onMessage(message, param, queue);
	}
}

} // End of namespace NGI
