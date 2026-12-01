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
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/fullpipe/achievements.h"
#include "ngi/fullpipe/chaptermanager.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/controllerhelpers.h"
#include "ngi/fullpipe/exitmanager.h"
#include "ngi/fullpipe/lift.h"
#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/sc15controller.h"
#include "ngi/fullpipe/taskmanager.h"

namespace NGI {

// CSc15Controller::CSc15Controller (17AF6C)
Sc15Controller::Sc15Controller(int sceneId) : FPController(sceneId) {
	_heroCenterX = 0;
	_heroCenterY = 0;
}

// CSc15Controller::~CSc15Controller (17AF34)
Sc15Controller::~Sc15Controller() {
}

// CSc15Controller::OnShow (17AFA4)
void Sc15Controller::onShow() {
	FPController::onShow();
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
	if (!controllerRunsSceneLogic())
		return;

	g_ngi->_chapterManager->setActiveChapter(5);
	if (!g_ngi->_taskManager->isSceneVisited(_scene->_sceneId))
		g_ngi->_chapterManager->showChapterDialog("CHAPTER_5", true);
	g_ngi->_taskManager->visitScene(_scene->_sceneId);
	_chantTimer = 0;
	g_ngi->_exitManager->setExitState(PIC_SC15_LTRUBA, 0);
	AniObject *grandma = _scene->findAniObjectById(ANI_GRANDMA_ASS, 0);
	if (isState(sO_Grandma, sO_In_15)) {
		grandma->setStatic(ST_GMS_BOOT, false);
		grandma->setPosition(Common::Point(97, 399));
		g_ngi->setState(sO_LeftPipe_15, g_ngi->getStateValue(sO_LeftPipe_15, sO_IsClosed));
	} else if (isState(sO_Grandma, sO_In_15_1)) {
		grandma->setStatic(ST_GMS_BOOT, false);
		grandma->setPosition(Common::Point(86, 399));
		g_ngi->setState(sO_LeftPipe_15, g_ngi->getStateValue(sO_LeftPipe_15, sO_IsClosed));
	} else if (isState(sO_Grandma, sO_In_15_2)) {
		grandma->setStatic(ST_GMS_BOOT, false);
		grandma->setPosition(Common::Point(71, 399));
		g_ngi->setState(sO_LeftPipe_15, g_ngi->getStateValue(sO_LeftPipe_15, sO_IsClosed));
	} else if (isState(sO_Grandma, sO_In_15_3)) {
		grandma->setStatic(ST_GMS_BOOT, false);
		grandma->setPosition(Common::Point(49, 399));
		g_ngi->setState(sO_LeftPipe_15, g_ngi->getStateValue(sO_LeftPipe_15, sO_IsClosed));
	} else if (isState(sO_Grandma, sO_WithoutBoot)) {
		grandma->setStatic(ST_GMS_BOOT, false);
		grandma->setPosition(Common::Point(97, 399));
		grandma->setStatic(ST_GMS_BOOTLESS2, false);
		g_ngi->setState(sO_LeftPipe_15, g_ngi->getStateValue(sO_LeftPipe_15, sO_IsClosed));
	} else {
		grandma->_flags &= ~4;
		g_ngi->setState(sO_LeftPipe_15, g_ngi->getStateValue(sO_LeftPipe_15, sO_IsOpened));
		g_ngi->_exitManager->setExitState(PIC_SC15_LTRUBA, 1);
	}
	if (isState(sO_CoinSlot_1, sO_IsFull)) {
		AniObject *coin = g_ngi->findScene(SC_15)->findAniObjectById(ANI_SC4_COIN, 0);
		if (coin)
			coin->_flags |= 4;
		g_ngi->setState(sO_CoinSlot_1, g_ngi->getStateValue(sO_CoinSlot_1, sO_Empty));
	}
	_plusMinus = _scene->findAniObjectById(ANI_PLUSMINUS, 2);
	_plusMinus->setStatic(isState(sO_Guard_2, sO_Off) ? ST_PMS_MINUS : ST_PMS_PLUS, false);
	_ladder = _scene->findPictureObjectById(PIC_SC15_LADDER, 0);
	_ladder->_z = 5;
	_boot = _scene->findAniObjectById(ANI_BOOT_15, 0);
	if (isState(sO_Boot_15, sO_IsPresent))
		_boot->_flags |= 4;
	else
		_boot->_flags &= ~4;
	g_ngi->lift().enableButton(sO_Level5, projectId("ST_LBN_5N"));
	g_ngi->lift().initLift(_scene, hero(), QU_SC15_ENTERLIFT, QU_SC15_EXITLIFT);
	unlockCatalogItem("ANI_GUARD2");
}

// CSc15Controller::OnHide (17B678)
void Sc15Controller::onHide() {
	if (controllerRunsSceneLogic())
		_walkQueue = nullptr;
	FPController::onHide();
}

// CSc15Controller::GetCursorType (17B684): the lift buttons, the left pipe
int Sc15Controller::getCursorType(float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::getCursorType(x, y);
	if (g_ngi->lift().getCursorType(x, y))
		return 116;
	if (g_ngi->_inputController->isObjectHit(PIC_SC15_LTRUBA))
		return 3;
	return FPController::getCursorType(x, y);
}

// CSc15Controller::OnUpdate (17B6F4)
void Sc15Controller::onUpdate(uint32 elapsed) {
	FPController::onUpdate(elapsed);
	if (!controllerRunsSceneLogic())
		return;
	if (_chantTimer > 0) {
		_chantTimer--;
		if (_chantTimer == 0)
			g_ngi->playSound(SND_15_001, 1);
	}
}

// CSc15Controller::OnMouseLKeyDown (17B72C)
bool Sc15Controller::onMouseLKeyDown(uint32 id, float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::onMouseLKeyDown(id, x, y);
	if (FPController::onMouseLKeyDown(id, x, y))
		return true;
	return g_ngi->lift().onButtonDown(x, y);
}

// CSc15Controller::OnMouseLKeyUp (17B748)
bool Sc15Controller::onMouseLKeyUp(uint32 id, float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::onMouseLKeyUp(id, x, y);
	if (FPController::onMouseLKeyUp(id, x, y))
		return true;
	return g_ngi->lift().onButtonUp(x, y);
}

// CSc15Controller::OnMessage (17B764)
void Sc15Controller::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	if (!controllerRunsSceneLogic()) {
		FPController::onMessage(message, param, queue);
		return;
	}
	if (message == "MSG_SC15_PULL") {
		_plusMinus->setStatic(_plusMinus->_statics->_staticsId == ST_PMS_MINUS ? ST_PMS_PLUS : ST_PMS_MINUS, false);
	} else if (message == "MSG_SC15_LADDERTOBACK") {
		_ladder->_z = 60;
	} else if (message == "MSG_SC15_STOPCHANTING") {
		g_ngi->stopAllSoundInstances(SND_15_001);
		_chantTimer = 120;
	} else if (message == "MSG_SC4_HIDEBOOT") {
		_boot->_flags &= ~4;
	} else if (message == "MSG_SC15_ASSDRYG") {
		if (random31() <= 0x3FFFFFFF)
			g_ngi->playSound(SND_15_011, 0);
		else
			g_ngi->playSound(SND_15_006, 0);
	} else if (message == "MSG_SET_ACHIEVEMENT_ACTIVITY") {
		AchievementsManager *achievements = g_ngi->_achievementsManager.get();
		if (achievements->isActivatingItem("ACHIEVEMENT_GUARD_2", "guard21")) {
			if (achievements->isActivatingItem("ACHIEVEMENT_GUARD_2", "guard22"))
				achievements->addActivatingCounter("ACHIEVEMENT_GUARD_2", 12, "guard23");
			else
				achievements->addActivatingCounter("ACHIEVEMENT_GUARD_2", 12, "guard22");
		} else {
			achievements->addActivatingCounter("ACHIEVEMENT_GUARD_2", 12, "guard21");
		}
	} else {
		FPController::onMessage(message, param, queue);
	}
}

} // End of namespace NGI
