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
#include "ngi/input.h"
#include "ngi/messages.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/fullpipe/mobile/achievements.h"
#include "ngi/fullpipe/mobile/chaptermanager.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/mobile/controllerhelpers.h"
#include "ngi/fullpipe/mobile/help.h"
#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/mobile/sc31controller.h"
#include "ngi/fullpipe/mobile/taskmanager.h"

namespace NGI {

// CSc31Controller::CSc31Controller (18FE8C)
Sc31Controller::Sc31Controller(int sceneId) : FPController(sceneId) {
}

// CSc31Controller::~CSc31Controller (18FE54)
Sc31Controller::~Sc31Controller() {
}

// CSc31Controller::DoTestCactus (18FEBC)
void Sc31Controller::doTestCactus(MessageQueue *queue) {
	if ((_cactus->_flags & 4) && _cactus->currStatics()->_id == ST_CTS31_GROWN2 && queue)
		queue->stop(false);
}

// CSc31Controller::OnShow (18FEE4)
void Sc31Controller::onShow() {
	FPController::onShow();
	if (controllerRunsSceneLogic()) {
		g_ngi->_help->setChapter(8);
		g_ngi->_chapterManager->setActiveChapter(9);
		if (!g_ngi->_taskManager->isSceneVisited(_scene->_sceneId))
			g_ngi->_chapterManager->showChapterDialog("CHAPTER_9", true);
		g_ngi->_taskManager->visitScene(_scene->_sceneId);
	}
	_marginY = 200;
	_marginX = 300;
	_offsetY = 300;
	_offsetX = 400;
	if (!controllerRunsSceneLogic())
		return;

	_chantTimer = 0;
	_cactus = _scene->findAniObjectById(ANI_CACTUS_31, 0);
	if (!isState(sO_Cactus, sO_HasGrown)) {
		// 202104: only entering from below hides them (a loaded game has entrance 0)
		if (g_ngi->_gameVersion < 202104 || _scene->_currentEntranceId == QU_SC31_ENTER_DOWN) {
			_cactus->_flags &= ~4;
			hero()->_flags &= ~4;
		}
	} else {
		_cactus->moveToStaticChain(ST_CTS31_GROWN2);
		_cactus->_z = 22;
		_cactus->_flags |= 4;
	}
	_plusMinus = _scene->findAniObjectById(ANI_PLUSMINUS, 3);
	_plusMinus->setStatic(isState(sO_Guard_3, sO_Off) ? ST_PMS_MINUS : ST_PMS_PLUS, false);
	unlockCatalogItem("ANI_GUARD3");
}

// CSc31Controller::GetCursorType (1900F4)
int Sc31Controller::getCursorType(float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::getCursorType(x, y);
	if (!g_ngi->_inputController->isObjectHit(PIC_SC31_DTRUBA))
		return FPController::getCursorType(x, y);
	if (!(_cactus->_flags & 4))
		return FPController::getCursorType(x, y);
	return 0;
}

// CSc31Controller::OnUpdate (190158)
void Sc31Controller::onUpdate(uint32 elapsed) {
	FPController::onUpdate(elapsed);
	if (!controllerRunsSceneLogic())
		return;
	if (_chantTimer > 0) {
		_chantTimer--;
		if (_chantTimer == 0)
			g_ngi->playSound(SND_31_001, 1);
	}
}

// CSc31Controller::OnMouseLKeyUp (190190)
bool Sc31Controller::onMouseLKeyUp(uint32 id, float x, float y) {
	if (controllerRunsSceneLogic() && (_cactus->_flags & 4) && _cactus->currMovement())
		return false;
	return FPController::onMouseLKeyUp(id, x, y);
}

// CSc31Controller::OnMouseLKeyDown (1901B0)
bool Sc31Controller::onMouseLKeyDown(uint32 id, float x, float y) {
	if (controllerRunsSceneLogic() && (_cactus->_flags & 4) && _cactus->currMovement())
		return false;
	return FPController::onMouseLKeyDown(id, x, y);
}

// CSc31Controller::OnMessage (1901D0)
void Sc31Controller::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	if (!controllerRunsSceneLogic()) {
		FPController::onMessage(message, param, queue);
		return;
	}
	if (message == "MSG_SC31_PULL") {
		_plusMinus->setStatic(_plusMinus->currStatics()->_id == ST_PMS_MINUS ? ST_PMS_PLUS : ST_PMS_MINUS, false);
	} else if (message == "MSG_SC15_STOPCHANTING") {
		g_ngi->stopAllSoundInstances(SND_31_001);
		_chantTimer = 120;
	} else if (message == "MSG_SC31_TESTCACTUS") {
		doTestCactus(queue);
	} else if (message == "MSG_SET_ACHIEVEMENT_ACTIVITY") {
		AchievementsManager *achievements = g_ngi->_achievementsManager.get();
		if (achievements->isActivatingItem("ACHIEVEMENT_GUARD_2", "guard31")) {
			if (achievements->isActivatingItem("ACHIEVEMENT_GUARD_2", "guard32"))
				achievements->addActivatingCounter("ACHIEVEMENT_GUARD_2", 12, "guard33");
			else
				achievements->addActivatingCounter("ACHIEVEMENT_GUARD_2", 12, "guard32");
		} else {
			achievements->addActivatingCounter("ACHIEVEMENT_GUARD_2", 12, "guard31");
		}
	} else {
		FPController::onMessage(message, param, queue);
	}
}

} // End of namespace NGI
