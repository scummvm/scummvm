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
#include "ngi/motion.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/controllerhelpers.h"
#include "ngi/fullpipe/exitmanager.h"
#include "ngi/fullpipe/lift.h"
#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/sc30controller.h"
#include "ngi/fullpipe/taskmanager.h"

namespace NGI {

namespace {

// the hit region of the pipe picture that the leg uncovers (left 80, top 40, right 95, bottom -40)
void moveArrowRegion(Scene *scene) {
	PictureObject *pipe = scene->findPictureObjectById(PIC_SC30_LTRUBA, 0);
	const Dims size = pipe->getFullSize();
	pipe->_hitRegion = Common::Rect(80, 40, size.x + 95, size.y - 40);
	g_ngi->_exitManager->setExitOffset(PIC_SC30_LTRUBA, 0, 0);
}

} // End of anonymous namespace

// CSc30Controller::CSc30Controller (18F890)
Sc30Controller::Sc30Controller(int sceneId) : FPController(sceneId) {
}

// CSc30Controller::~CSc30Controller (18F858)
Sc30Controller::~Sc30Controller() {
}

// CSc30Controller::DoUpdatePath (18F8C0): the way to the pipe is locked while the leg is down
void Sc30Controller::doUpdatePath() {
	MovGraphLink *link = _scene->_motionController->getGraphLink(sO_WayToPipe);
	if (!link)
		return;
	const int staticsId = _leg->_statics->_staticsId;
	if (staticsId == ST_LEG_DOWN || (staticsId & ~4) == ST_LEG_DOWN1 || staticsId == ST_LEG_DOWN3)
		link->_flags |= 0x20000000;
	else
		link->_flags &= ~0x20000000;
}

// CSc30Controller::OnLeaveScene (18F938): empty in the original
void Sc30Controller::onLeaveScene() {
}

// CSc30Controller::OnShow (18F93C)
void Sc30Controller::onShow() {
	FPController::onShow();
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
	if (!controllerRunsSceneLogic())
		return;

	if (!g_ngi->_taskManager->isSceneVisited(_scene->_sceneId))
		g_ngi->_taskManager->activateTask("USE_POTS_SC30");
	g_ngi->_taskManager->visitScene(_scene->_sceneId);
	_leg = _scene->findAniObjectById(ANI_LEG, 0);
	if (isState(sO_Leg, sO_ShowsHeel)) {
		_leg->setStatic(ST_LEG_UP, false);
	} else if (isState(sO_Leg, sO_WithoutJugs)) {
		_leg->setStatic(ST_LEG_DOWN, false);
	} else if (isState(sO_Leg, sO_WithBig)) {
		_leg->setStatic(ST_LEG_DOWN1, false);
	} else if (isState(sO_Leg, sO_WithSmall)) {
		_leg->setStatic(ST_LEG_DOWN2, false);
	} else if (isState(sO_Leg, sO_WithAll)) {
		_leg->setStatic(ST_LEG_EMPTY, false);
		moveArrowRegion(_scene);
	}
	doUpdatePath();
	_fromLift = _scene->_currentEntranceId != LiftUp && _scene->_currentEntranceId != LiftDown;
	g_ngi->lift().enableButton(sO_Level8, projectId("ST_LBN_8N"));
	g_ngi->lift().initLift(_scene, hero(), QU_SC30_ENTERLIFT, QU_SC30_EXITLIFT);
}

// CSc30Controller::GetCursorType (18FC50)
int Sc30Controller::getCursorType(float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::getCursorType(x, y);
	if (g_ngi->lift().getCursorType(x, y))
		return 116;
	if (g_ngi->_inputController->isObjectHit(PIC_SC30_LTRUBA))
		return 3;
	return FPController::getCursorType(x, y);
}

// CSc30Controller::OnUpdate (18FCC0)
void Sc30Controller::onUpdate(uint32 elapsed) {
	FPController::onUpdate(elapsed);
}

// CSc30Controller::OnMouseLKeyDown (18FCC8)
bool Sc30Controller::onMouseLKeyDown(uint32 id, float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::onMouseLKeyDown(id, x, y);
	if (FPController::onMouseLKeyDown(id, x, y))
		return true;
	return g_ngi->lift().onButtonDown(x, y);
}

// CSc30Controller::OnMouseLKeyUp (18FCE4)
bool Sc30Controller::onMouseLKeyUp(uint32 id, float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::onMouseLKeyUp(id, x, y);
	if (FPController::onMouseLKeyUp(id, x, y))
		return true;
	return g_ngi->lift().onButtonUp(x, y);
}

// CSc30Controller::OnMessage (18FD00)
void Sc30Controller::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	if (!controllerRunsSceneLogic()) {
		FPController::onMessage(message, param, queue);
		return;
	}
	if (message == "MSG_SC30_UPDATEPATH") {
		doUpdatePath();
	} else if (message == "MSG_SC30_LEAVESCENE") {
		onLeaveScene();
	} else if (message == "MSG_SC30_MOVELEG") {
		AniObject *leg = _scene->findAniObjectById(ANI_LEG, 0);
		leg->setPosition(Common::Point(183, 488));
		leg->_z = 30;
	} else if (message == "MSG_SC30_MOVELEG1") {
		AniObject *leg = _scene->findAniObjectById(ANI_LEG, 0);
		leg->setPosition(Common::Point(183, 486));
		leg->_z = 30;
	} else if (message == "MSG_SC30_MOVE_ARROW") {
		moveArrowRegion(_scene);
	} else {
		FPController::onMessage(message, param, queue);
	}
}

} // End of namespace NGI
