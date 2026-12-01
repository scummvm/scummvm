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
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/controllerhelpers.h"
#include "ngi/fullpipe/lift.h"
#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/sc10controller.h"
#include "ngi/fullpipe/taskmanager.h"

namespace NGI {

// CSc10Controller::CSc10Controller (1739A0)
Sc10Controller::Sc10Controller(int sceneId) : FPController(sceneId) {
}

// CSc10Controller::~CSc10Controller (173950): the highlight goes with it
Sc10Controller::~Sc10Controller() {
}

// CSc10Controller::CanTakeGum (1739DC): the blower is blowing and has not finished the frame 41
bool Sc10Controller::canTakeGum() {
	return _blower->_movement && _blower->getLastMovementId() == MV_NDV_BLOW2 && _blower->getCurFrame() <= 41;
}

// CSc10Controller::DoHideGum (173A0C)
void Sc10Controller::doHideGum() {
	_gum->_flags &= ~4;
	_pack->_flags &= ~4;
	_pack2->_flags &= ~4;
}

// CSc10Controller::DoShowGum (173A32)
void Sc10Controller::doShowGum() {
	if (_gumEnabled)
		_gum->_flags |= 4;
	_pack->_flags |= 4;
	_pack2->_flags |= 4;
}

// CSc10Controller::DoTakeGum (173A68): the hero walks next to the gum, then takes it
void Sc10Controller::doTakeGum() {
	if (!_gumEnabled)
		return;
	const float targetX = (float)_gum->getCenter().x - 139.0f;
	const float targetY = (float)_gum->getCenter().y - 48.0f;
	if (fabsf(targetX - (float)hero()->getCenter().x) > 3.0f || fabsf(targetY - (float)hero()->getCenter().y) > 3.0f ||
			hero()->_movement) {
		MessageQueue *queue = mctlStartMove((int)targetX, (int)targetY, true, ST_MAN_RIGHT, false);
		if (queue) {
			queue->addCommandToEnd(messageCommand("MSG_SC10_CLICKGUM"));
			queue->_interruptState = 2; // CMessageQueue::SetIntState(2)
		}
	} else {
		_gumEnabled = false;
		_scene->runQueueWithAni(QU_SC10_TAKEGUM, hero(), 2);
		// CFPController::FlurryItemFound (analytics) is not ported (D43)
	}
}

// CSc10Controller::OnClickGum (173C2C)
void Sc10Controller::onClickGum() {
	if (!_gumEnabled)
		return;
	if (canTakeGum()) {
		doTakeGum();
	} else {
		_blower->setStatic(ST_NDV_SIT, false);
		if (isState(sO_Inflater, sO_WithGum))
			_blower->startMovement(MV_NDV_DENIES, 0, -1);
		else
			_blower->startMovement(MV_NDV_DENY_NOGUM, 0, -1);
	}
}

// CSc10Controller::OnSceneInit (173CF4)
void Sc10Controller::onSceneInit() {
	FPController::onSceneInit();
	_highlight.reset(new Highlight(_scene, PIC_GUM_SEL));
}

// CSc10Controller::OnShow (173D20)
void Sc10Controller::onShow() {
	FPController::onShow();
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
	if (!controllerRunsSceneLogic())
		return;

	g_ngi->_taskManager->visitScene(_scene->_sceneId);
	_gum = _scene->findAniObjectById(ANI_GUM, 0);
	_pack = _scene->findAniObjectById(ANI_PACHKA, 0);
	_pack2 = _scene->findAniObjectById(ANI_PACHKA2, 0);
	_blower = _scene->findAniObjectById(ANI_NADUVATEL, 0);
	_blower->setStatic(ST_NDV_SIT, false);
	_ladder = _scene->findPictureObjectById(PIC_SC10_LADDER, 0);
	_ladder->_z = 0;
	g_ngi->lift().enableButton(sO_Level1, projectId("ST_LBN_1N"));
	g_ngi->lift().initLift(_scene, hero(), QU_SC10_ENTERLIFT, QU_SC10_EXITLIFT);
	if (isState(sO_Inflater, sO_WithGum)) {
		_gumEnabled = true;
		_gum->_flags |= 4;
	} else {
		_gumEnabled = false;
		_gum->_flags &= ~4;
	}
	doShowGum();
	// the analytics parameter gum_start (CFlurryEventManager) is not ported (D43)
}

// CSc10Controller::GetCursorType (173F0C): the lift buttons, the gum (the blower must be blowing)
int Sc10Controller::getCursorType(float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::getCursorType(x, y);
	if (g_ngi->lift().getCursorType(x, y))
		return 116;
	if ((g_ngi->_inputController->isObjectHit(_gum) || g_ngi->_inputController->isObjectHit(_pack)) && _gumEnabled)
		return !canTakeGum() + 118;
	return FPController::getCursorType(x, y);
}

// CSc10Controller::OnMouseLKeyDown (173F72)
bool Sc10Controller::onMouseLKeyDown(uint32 id, float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::onMouseLKeyDown(id, x, y);
	if (FPController::onMouseLKeyDown(id, x, y))
		return true;
	return g_ngi->lift().onButtonDown(x, y);
}

// CSc10Controller::OnMouseLKeyUp (173F8E)
bool Sc10Controller::onMouseLKeyUp(uint32 id, float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::onMouseLKeyUp(id, x, y);
	if (FPController::onMouseLKeyUp(id, x, y))
		return true;
	return g_ngi->lift().onButtonUp(x, y);
}

// CSc10Controller::OnMessage (173FAC)
void Sc10Controller::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	if (!controllerRunsSceneLogic()) {
		FPController::onMessage(message, param, queue);
		return;
	}
	if (message == "MSG_SC10_CLICKGUM") {
		onClickGum();
	} else if (message == "MSG_SC10_HIDEGUM") {
		doHideGum();
	} else if (message == "MSG_SC10_SHOWGUM") {
		doShowGum();
	} else if (message == "MSG_SC10_LADDERTOBACK") {
		_ladder->_z = 49;
	} else if (message == "MSG_SC10_LADDERTOFORE") {
		_ladder->_z = 0;
	} else {
		FPController::onMessage(message, param, queue);
	}
}

// CSc10Controller::OnUpdate (174084)
void Sc10Controller::onUpdate(uint32 elapsed) {
	FPController::onUpdate(elapsed);
	if (!controllerRunsSceneLogic())
		return;
	_highlight->update(elapsed, canTakeGum() ? (_gum->_flags & 4) != 0 : false);
}

// CSc10Controller::OnRender (1740B4)
void Sc10Controller::onRender(Common::Point scroll) {
	FPController::onRender(scroll);
}

} // End of namespace NGI
