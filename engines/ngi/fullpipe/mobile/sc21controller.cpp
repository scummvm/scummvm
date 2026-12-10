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
#include "ngi/scene.h"
#include "ngi/sceneobjects.h"
#include "ngi/statics.h"
#include "ngi/fullpipe/mobile/chaptermanager.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/mobile/controllerhelpers.h"
#include "ngi/fullpipe/mobile/exitmanager.h"
#include "ngi/fullpipe/mobile/help.h"
#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/mobile/sc21controller.h"
#include "ngi/fullpipe/mobile/taskmanager.h"

namespace NGI {

// CSc21Controller::CSc21Controller (180D38)
Sc21Controller::Sc21Controller(int sceneId) : FPController(sceneId) {
}

// CSc21Controller::~CSc21Controller (180D00)
Sc21Controller::~Sc21Controller() {
}

// CSc21Controller::MoveTheAss (180D88): the hanging giraffe swings sideways
void Sc21Controller::moveTheAss(uint32 elapsed) {
	const int offset = (int)(cos(_angle) * 10.0);
	_giraffe->setCenterF(_giraffeX + (float)offset, _giraffeY);
	const double angle = (double)elapsed * 0.19635 / 40.0 + _angle;
	if (angle > 6.28318530717958)
		_angle = angle - 6.28318530717958;
	else
		_angle = angle;
}

// CSc21Controller::TrySwitchUp (180E38)
int Sc21Controller::trySwitchUp() {
	return 0;
}

// CSc21Controller::OnShow (180E40)
void Sc21Controller::onShow() {
	FPController::onShow();
	if (controllerRunsSceneLogic()) {
		g_ngi->_help->setChapter(5);
		g_ngi->_chapterManager->setActiveChapter(6);
		if (!g_ngi->_taskManager->isSceneVisited(_scene->_sceneId))
			g_ngi->_chapterManager->showChapterDialog("CHAPTER_6", true);
		g_ngi->_taskManager->visitScene(_scene->_sceneId);
		AniObject *hammer = _scene->findAniObjectById(ANI_HAMMER38, 0);
		bool hammerShown = false;
		if (isState(sO_Bridge, sO_Convoluted))
			hammerShown = g_ngi->_inventory->getItemByName("ANI_INV_HAMMER")->_counter == 0;
		if (hammerShown)
			hammer->_flags |= 4;
		else
			hammer->_flags &= ~4;
	}
	_marginY = 200;
	_marginX = 300;
	_offsetY = 300;
	_offsetX = 400;
	if (!controllerRunsSceneLogic())
		return;

	_giraffe = _scene->findAniObjectById(ANI_GIRAFFE_BOTTOM, 0);
	PictureObject *pipe = _scene->findPictureObjectById(PIC_SC21_DTRUBA, 0);
	if (!isState(sO_LowerPipe_21, sO_IsOpened)) {
		_swinging = false;
		HitregionObject *region = pipe->_hitregion;
		if (region->_left != 150.0f) {
			region->_left += 100.0f;
			region->_top -= 25.0f;
			region->_right += 100.0f;
			region->_bottom -= 25.0f;
		}
	} else {
		_giraffe->moveToStaticChain(ST_GRFB_HANG);
		_swinging = true;
		_angle = 0.0;
		const Vector2 center = _giraffe->getCenterF();
		_giraffeX = center.x;
		_giraffeY = center.y;
		HitregionObject *region = pipe->_hitregion;
		if (region->_left != 50.0f) {
			region->_left -= 100.0f;
			region->_right -= 100.0f;
		}
	}
	g_ngi->_exitManager->setExitOffset(PIC_SC21_DTRUBA, 0, 0);
	if (isState(sO_Cleaners, sO_Deceived)) {
		AniObject *cleaners = _scene->findAniObjectById(ANI_CLEANERS, 0);
		if (cleaners)
			cleaners->moveToStaticChain(ST_CLN_STAND);
	}
}

// CSc21Controller::GetCursorType (181198): the open lower pipe
int Sc21Controller::getCursorType(float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::getCursorType(x, y);
	if (!g_ngi->_inputController->isObjectHit(PIC_SC21_DTRUBA))
		return FPController::getCursorType(x, y);
	if (isState(sO_LowerPipe_21, sO_IsOpened))
		return 2;
	return FPController::getCursorType(x, y);
}

// CSc21Controller::OnUpdate (181254)
void Sc21Controller::onUpdate(uint32 elapsed) {
	FPController::onUpdate(elapsed);
	if (!controllerRunsSceneLogic())
		return;
	if (_swinging)
		moveTheAss(elapsed);
}

// CSc21Controller::OnMessage (181274)
void Sc21Controller::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	if (!controllerRunsSceneLogic()) {
		FPController::onMessage(message, param, queue);
		return;
	}
	if (message == "MSG_SC21_UPDATEASS") {
		if (!isState(sO_LowerPipe_21, sO_IsOpened))
			return;
		_giraffe->setStatic(ST_GRFB_HANG, false);
		_giraffe->setCenterF(_giraffeX, _giraffeY);
		_giraffe->moveToStaticChain(ST_GRFB_SIT);
		_swinging = false;
		g_ngi->setState(sO_LowerPipe_21, g_ngi->getStateValue(sO_LowerPipe_21, sO_IsClosed));
	} else {
		FPController::onMessage(message, param, queue);
	}
}

// CSc21Controller::UpdateScroll (18138C)
void Sc21Controller::updateScroll() {
	if (_follow)
		FPController::updateScroll();
}

} // End of namespace NGI
