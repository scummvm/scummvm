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
#include "ngi/gameloader.h"
#include "ngi/input.h"
#include "ngi/inventory.h"
#include "ngi/messages.h"
#include "ngi/motion.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/fullpipe/chaptermanager.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/controllerhelpers.h"
#include "ngi/fullpipe/help.h"
#include "ngi/fullpipe/lift.h"
#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/sc35controller.h"
#include "ngi/fullpipe/taskmanager.h"

namespace NGI {

namespace {

// n * lrand48() / 0x7FFFFFFF as the original, for a value that was drawn earlier
int scaleRandom(int n, uint32 value) {
	const int32 product = (int32)((uint32)n * value);
	return product / 0x7FFFFFFF;
}

} // End of anonymous namespace

// CSc35Controller::CSc35Controller (193BAC)
Sc35Controller::Sc35Controller(int sceneId) : FPController(sceneId), _flyPack(new FlyPack()) {
}

// CSc35Controller::~CSc35Controller (193B60): the fly pack goes with it
Sc35Controller::~Sc35Controller() {
}

// CSc35Controller::OnShrink (193C0C)
void Sc35Controller::onShrink() {
	_scene->_motionController->lockLink(sO_CloseThing, false);
}

// CSc35Controller::TryFly (193C40)
void Sc35Controller::tryFly() {
	AniObject *fly = _scene->findAniObjectById(ANI_FLY, 0);
	if (fly && (fly->_flags & 4))
		return;
	if (random31() % 30 != 0)
		return;
	int exitY;
	int baseY;
	if (random31() & 1) {
		exitY = 600;
		baseY = 0;
	} else {
		exitY = 0;
		baseY = 600;
	}
	const int count = scaledRandom(3);
	for (int i = 0; count >= i; i++) {
		const uint32 randomX = random31();
		const uint32 randomY = random31();
		_flyPack->addFly(_scene, scaleRandom(55, randomX) + 1057, 40 * i + baseY + scaleRandom(60, randomY), 4, 1);
		GutlFly &added = _flyPack->_flies.back();
		added.targetX = 1084;
		added.targetY = exitY;
		added.maxSpeed = 0.4000002443790436; // the bits 0x3FD9999AA0000000 of the original
	}
	_flyTimer = 0;
}

// CSc35Controller::StartFlagLeft (193D40)
void Sc35Controller::startFlagLeft() {
	_flag->setStatic(ST_FLG_NORM, false);
	_flag->startMovement(MV_FLG_STARTL, 0, -1);
	_flagStarts = true;
}

// CSc35Controller::StartFlagRight (193D84)
void Sc35Controller::startFlagRight() {
	_flag->setStatic(ST_FLG_NORM, false);
	_flag->startMovement(MV_FLG_STARTR, 0, -1);
	_flagStarts = true;
}

// CSc35Controller::TestHose (193DC8): the hose feeds the bellows, else the flow starts
void Sc35Controller::testHose() {
	if (!isState(sO_Tap_35, sO_TurnedOn))
		return;
	if ((_hose->_flags & 4) && _hose->_statics->_staticsId == ST_HZE_NORM) {
		_scene->_behaviorController->enableAllQueuesForAni(hero(), 0);
		_scene->_behaviorController->getAniQueue(_bellows->_id, QU_PDV_SML_BLINK)->setEnabled(false);
		_scene->_behaviorController->getAniQueue(_bellows->_id, QU_PDV_SML_TRY)->setEnabled(false);
		_bellows->setStatic(ST_PDV_SMALL, false);
		_scene->runQueueObject(copyQueue(_scene, QU_SC35_EATHOZE), _bellows, 2);
		_scene->_motionController->lockLink(sO_CloseThing, true);
		g_ngi->playSound(SND_35_012, 1);
	} else {
		if (_flowTimer == 0)
			_flowTimer = 98;
		g_ngi->playSound(SND_35_011, 1);
	}
}

// CSc35Controller::StopFlow (193F2C)
void Sc35Controller::stopFlow() {
	g_ngi->setState(sO_Tap_35, g_ngi->getStateValue(sO_Tap_35, sO_TurnedOff));
	g_ngi->stopAllSoundInstances(SND_35_011);
	g_ngi->playSound(SND_35_026, 0);
}

// CSc35Controller::OnShow (193FB0)
void Sc35Controller::onShow() {
	FPController::onShow();
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
	if (!controllerRunsSceneLogic())
		return;

	g_ngi->_help->setChapter(11);
	g_ngi->_chapterManager->setActiveChapter(11);
	if (!g_ngi->_taskManager->isSceneVisited(_scene->_sceneId)) {
		g_ngi->_taskManager->activateTask("GET_PIPE_SC35");
		g_ngi->_taskManager->activateTask("GET_COIN_SC35");
		g_ngi->_chapterManager->showChapterDialog("CHAPTER_11", true);
	}
	g_ngi->_taskManager->visitScene(_scene->_sceneId);
	AniObject *hammer = _scene->findAniObjectById(ANI_HAMMER38, 0);
	if (g_ngi->_inventory->getItemByName("ANI_INV_HAMMER")->_counter != 0)
		hammer->_flags &= ~4;
	else
		hammer->_flags |= 4;
	_flagStarts = false;
	_flagStops = false;
	_hose = _scene->findAniObjectById(ANI_HOSE, 0);
	_bellows = _scene->findAniObjectById(ANI_PUZODUV, 0);
	_flag = _scene->findAniObjectById(ANI_FLAG, 0);
	_flowTimer = 0;
	_flyTimer = 0;
	MovGraphLink *link = _scene->_motionController->getGraphLink(sO_CloseThing);
	if (_bellows->_statics->_staticsId == ST_PDV_LARGE)
		link->_flags |= 0x20000000;
	else
		link->_flags &= ~0x20000000;
	if (g_ngi->getStateValue(sO_Tap_35, sO_TurnedOn) != 0 && (_hose->_flags & 4) && _hose->_statics->_staticsId == ST_HZE_NORM) {
		g_ngi->playSound(SND_35_012, 1);
		testHose();
	}
	g_ngi->lift().enableButton(sO_Level6, projectId("ST_LBN_6N"));
	g_ngi->lift().initLift(_scene, hero(), QU_SC35_ENTERLIFT, QU_SC35_EXITLIFT);
	_flyPack->init(g_ngi->getGameLoaderGameVar()->getSubVarByName("SC_35"));
}

// CSc35Controller::OnHide (1942A4)
void Sc35Controller::onHide() {
	if (controllerRunsSceneLogic())
		_flyPack->deleteAllFlies();
	FPController::onHide();
}

// CSc35Controller::GetCursorType (1942BA)
int Sc35Controller::getCursorType(float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::getCursorType(x, y);
	if (g_ngi->lift().getCursorType(x, y))
		return 116;
	return FPController::getCursorType(x, y);
}

// CSc35Controller::OnUpdate (1942E8)
void Sc35Controller::onUpdate(uint32 elapsed) {
	FPController::onUpdate(elapsed);
	if (!controllerRunsSceneLogic())
		return;
	if (!_flag->_movement) {
		if (_flagStarts) {
			const int staticsId = _flag->_statics->_staticsId;
			if (staticsId == ST_FLG_RIGHT)
				_flag->startMovement(MV_FLG_CYCLER, 0, -1);
			else if (staticsId == ST_FLG_LEFT)
				_flag->startMovement(MV_FLG_CYCLEL, 0, -1);
		} else if (_flagStops) {
			const int staticsId = _flag->_statics->_staticsId;
			if (staticsId == ST_FLG_RIGHT)
				_flag->startMovement(MV_FLG_STOPR, 0, -1);
			else if (staticsId == ST_FLG_LEFT)
				_flag->startMovement(MV_FLG_STOPL, 0, -1);
			_flagStops = false;
		}
	}
	if (_flowTimer > 0) {
		_flowTimer--;
		if (_flowTimer == 0)
			stopFlow();
	}
	_flyTimer += elapsed;
	if (_flyTimer > 13280)
		tryFly();
	if (isSoundPlayed(SND_CMN_060)) {
		if (_flyPack->_flies.empty() || _flyPack->_flies.back().y <= 0 || _flyPack->_flies.back().y >= 600)
			_flyPack->deleteAllFlies();
	}
	_flyPack->onUpdate(elapsed);
}

// CSc35Controller::OnMouseLKeyDown (194440)
bool Sc35Controller::onMouseLKeyDown(uint32 id, float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::onMouseLKeyDown(id, x, y);
	if (FPController::onMouseLKeyDown(id, x, y))
		return true;
	return g_ngi->lift().onButtonDown(x, y);
}

// CSc35Controller::OnMouseLKeyUp (19445C)
bool Sc35Controller::onMouseLKeyUp(uint32 id, float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::onMouseLKeyUp(id, x, y);
	if (FPController::onMouseLKeyUp(id, x, y))
		return true;
	return g_ngi->lift().onButtonUp(x, y);
}

// CSc35Controller::OnMessage (194478)
void Sc35Controller::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	if (!controllerRunsSceneLogic()) {
		FPController::onMessage(message, param, queue);
		return;
	}
	if (message == "MSG_SC32_STARTFLAGLEFT") {
		startFlagLeft();
	} else if (message == "MSG_SC32_STARTFLAGRIGHT") {
		startFlagRight();
	} else if (message == "MSG_SC32_STOPFLAG") {
		_flagStarts = false;
		_flagStops = true;
	} else if (message == "MSG_SC35_STARTFLOW" || message == "MSG_SC35_PLUGHOSE") {
		testHose();
	} else if (message == "MSG_SC35_SHRINK") {
		onShrink();
	} else if (message == "MSG_SC35_CHECKPIPESOUND") {
		if (isState(sO_Tap_35, sO_TurnedOn)) {
			g_ngi->stopAllSoundInstances(SND_35_011);
			g_ngi->playSound(SND_35_012, 1);
			_flowTimer = 0;
		}
	} else if (message == "MSG_SC35_STOPFLOW") {
		stopFlow();
	} else if (message == "MSG_SC35_MOVEFIREFIGHTER") {
		AniObject *firefighter = _scene->findAniObjectById(ANI_FIREFIGHTER, 0);
		firefighter->setPosition(Common::Point(998, 411));
		firefighter->_z = 30;
	} else if (message == "MSG_DISABLE_HELP_9_1") {
		g_ngi->_help->disableHelpWithId(PIC_HELP_9_01);
	} else if (message == "MSG_SC35_TASK_ACT_COIN") {
		if (!isState(sO_Tap_35, sO_TurnedOn))
			return;
		if ((_hose->_flags & 4) && _hose->_statics->_staticsId == ST_HZE_NORM)
			return;
		g_ngi->_taskManager->activateTask("GET_COIN_SC35");
	} else if (message == "MSG_BREAK_GRIT") {
		if (interactionCommandNum("INT_376") != -1) {
			AniObject *grit = _scene->findAniObjectById(ANI_GRIT2, 0);
			if (grit->_movement)
				grit->setCurFrame(9, true, false);
			else
				grit->startMovement(MV_GRIT2_FALL, 0, -1);
		}
	} else {
		FPController::onMessage(message, param, queue);
	}
}

// CSc35Controller::UpdateScroll (1947C0)
void Sc35Controller::updateScroll() {
	FPController::updateScroll();
}

} // End of namespace NGI
