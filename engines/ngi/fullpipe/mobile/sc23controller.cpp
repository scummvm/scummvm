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

#include "common/util.h"

#include "ngi/ngi.h"
#include "ngi/behavior.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/input.h"
#include "ngi/interaction.h"
#include "ngi/messages.h"
#include "ngi/motion.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/fullpipe/mobile/achievements.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/mobile/controllerhelpers.h"
#include "ngi/fullpipe/mobile/exitmanager.h"
#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/mobile/sc23controller.h"
#include "ngi/fullpipe/mobile/taskmanager.h"

namespace NGI {

namespace {

bool isNear(float value, float target) {
	return ABS(value - target) <= 3.0f;
}

} // End of anonymous namespace

// CSc23Controller::CSc23Controller (182A90)
Sc23Controller::Sc23Controller(int sceneId) : FPController(sceneId), _flyPack(new FlyPack()) {
	_wheelPos[0] = 367;
	_wheelPos[1] = 129;
	_wheelPos[2] = 390;
	_wheelPos[3] = 129;
	_wheelPos[4] = 419;
	_wheelPos[5] = 129;
	_wheelPos[6] = 444;
	_wheelPos[7] = 129;
}

// CSc23Controller::~CSc23Controller (182A34)
Sc23Controller::~Sc23Controller() {
}

// CSc23Controller::CheckOnCalendar (182B4C)
void Sc23Controller::checkOnCalendar() {
	bool onCalendar = false;
	if (!hero()->_movement && hero()->getStaticsId() == ST_MAN_STANDLADDER) {
		if (hero()->getCenter().x == 405) {
			if (hero()->getCenter().y == 220)
				onCalendar = true;
		}
	}
	_onCalendar = onCalendar;
}

// CSc23Controller::DoCalendarExit (182BB0)
void Sc23Controller::doCalendarExit() {
	if (!hero()->_movement && hero()->getStaticsId() == ST_MAN_STANDLADDER && !hero()->_queue) {
		MessageQueue *queue = copyQueue(_scene, QU_SC23_FROMCALENDAREXIT);
		_scene->runQueueObject(queue, nullptr, 2);
		_calendarState = 2;
	}
}

// the statics a wheel is in, or ends in
int Sc23Controller::wheelStage(const AniObject *wheel) const {
	if (wheel->_movement)
		return wheel->_movement->_nextStatic->_staticsId;
	return wheel->getStaticsId();
}

// CSc23Controller::CanStartKiss (182C10)
bool Sc23Controller::canStartKiss() {
	const int stage0 = wheelStage(_wheels[0]);
	const int stage1 = wheelStage(_wheels[1]);
	const int stage2 = wheelStage(_wheels[2]);
	const int stage3 = wheelStage(_wheels[3]);
	int expected;
	if (stage0 == ST_CND_1) {
		if (stage1 != ST_CND_4) {
			if (stage1 == ST_CND_1 && stage2 == ST_CND_1 && stage3 == ST_CND_1)
				g_ngi->_achievementsManager->addActivatingCounter("ACHIEVEMENT_1111", 100, "UNDEF");
			return false;
		}
		if (stage2 != ST_CND_0)
			return false;
		expected = ST_CND_2;
	} else {
		if (stage0 != ST_CND_0 || stage1 != ST_CND_2 || stage2 != ST_CND_1)
			return false;
		expected = ST_CND_4;
	}
	if (stage3 != expected)
		return false;
	return (_giraffee->_flags & 4) != 0;
}

// CSc23Controller::GetWheelToWheelStat (182D68)
int Sc23Controller::getWheelToWheelStat(int staticsId) const {
	static const int stages[10] = { ST_CND_0, ST_CND_1, ST_CND_2, ST_CND_3, ST_CND_4, ST_CND_5, ST_CND_6, ST_CND_7, ST_CND_8, ST_CND_9 };
	const uint index = (uint)(staticsId - ST_23M_CND_0);
	if (index <= 9)
		return stages[index];
	return 0;
}

// CSc23Controller::OnHideStool (182D88)
void Sc23Controller::onHideStool() {
	_scene->findAniObjectById(ANI_TABURETTE, 0)->_flags &= ~4;
}

// CSc23Controller::OnShowStool (182DA4)
void Sc23Controller::onShowStool() {
	_scene->runQueue(QU_SC23_SHOWSTOOL, 4, false);
}

// CSc23Controller::DoStartKiss (182DC4)
void Sc23Controller::doStartKiss() {
	_kiss->stopQueue();
	_kiss->stopMovement(false);
	_kiss->moveToStaticChain(ST_GRFU_UP);
	g_ngi->stopAllSoundInstances(SND_MUS_SC04_LOOP);
	g_ngi->playSound(SND_MUS_SC04_STOP2, 0);
	_scene->runQueue(QU_SC23_STARTKISS, 4, false);
	g_ngi->_taskManager->deactivateTask("USE_CALENDAR_SC23");
}

// CSc23Controller::DoSpinWheel1 (182E60)
void Sc23Controller::doSpinWheel1() {
	AniObject *wheel = _wheels[0];
	switch (wheel->getStaticsId()) {
	case ST_CND_0:
		wheel->startMovement(MV_CND_0_1, 0, -1);
		break;
	case ST_CND_1:
		wheel->startMovement(MV_CND_1_2, 0, -1);
		break;
	case ST_CND_2:
		wheel->startMovement(MV_CND_2_3, 0, -1);
		break;
	case ST_CND_3:
		wheel->setStatic(ST_CND_9, false);
		_wheels[0]->startMovement(MV_CND_9_0, 0, -1);
		break;
	default:
		break;
	}
	if (canStartKiss())
		doStartKiss();
}

// CSc23Controller::DoSpinWheel2 (182F2C)
void Sc23Controller::doSpinWheel2() {
	AniObject *wheel = _wheels[1];
	switch (wheel->getStaticsId()) {
	case ST_CND_0:
		wheel->startMovement(MV_CND_0_1, 0, -1);
		break;
	case ST_CND_1:
		wheel->startMovement(MV_CND_1_2, 0, -1);
		break;
	case ST_CND_2:
		wheel->startMovement(MV_CND_2_3, 0, -1);
		break;
	case ST_CND_3:
		wheel->startMovement(MV_CND_3_4, 0, -1);
		break;
	case ST_CND_4:
		_wheels[1]->startMovement(MV_CND_4_5, 0, -1);
		break;
	case ST_CND_5:
		wheel->startMovement(MV_CND_5_6, 0, -1);
		break;
	case ST_CND_6:
		wheel->startMovement(MV_CND_6_7, 0, -1);
		break;
	case ST_CND_7:
		wheel->startMovement(MV_CND_7_8, 0, -1);
		break;
	case ST_CND_8:
		_wheels[1]->startMovement(MV_CND_8_9, 0, -1);
		break;
	case ST_CND_9:
		_wheels[1]->startMovement(MV_CND_9_0, 0, -1);
		break;
	default:
		break;
	}
	if (canStartKiss())
		doStartKiss();
}

// CSc23Controller::DoSpinWheel3 (1830A0)
void Sc23Controller::doSpinWheel3() {
	AniObject *wheel = _wheels[2];
	const int staticsId = wheel->getStaticsId();
	if (staticsId == ST_CND_0) {
		wheel->startMovement(MV_CND_0_1, 0, -1);
	} else if (staticsId == ST_CND_1) {
		wheel->setStatic(ST_CND_9, false);
		_wheels[2]->startMovement(MV_CND_9_0, 0, -1);
	}
	if (canStartKiss())
		doStartKiss();
}

// CSc23Controller::DoSpinWheel4 (18312C)
void Sc23Controller::doSpinWheel4() {
	AniObject *wheel = _wheels[3];
	switch (wheel->getStaticsId()) {
	case ST_CND_0:
		wheel->startMovement(MV_CND_0_1, 0, -1);
		break;
	case ST_CND_1:
		wheel->startMovement(MV_CND_1_2, 0, -1);
		break;
	case ST_CND_2:
		wheel->startMovement(MV_CND_2_3, 0, -1);
		break;
	case ST_CND_3:
		wheel->startMovement(MV_CND_3_4, 0, -1);
		break;
	case ST_CND_4:
		_wheels[3]->startMovement(MV_CND_4_5, 0, -1);
		break;
	case ST_CND_5:
		wheel->startMovement(MV_CND_5_6, 0, -1);
		break;
	case ST_CND_6:
		wheel->startMovement(MV_CND_6_7, 0, -1);
		break;
	case ST_CND_7:
		wheel->startMovement(MV_CND_7_8, 0, -1);
		break;
	case ST_CND_8:
		_wheels[3]->startMovement(MV_CND_8_9, 0, -1);
		break;
	case ST_CND_9:
		_wheels[3]->startMovement(MV_CND_9_0, 0, -1);
		break;
	default:
		break;
	}
	if (canStartKiss())
		doStartKiss();
}

// CSc23Controller::SyncWheels (1832A0)
void Sc23Controller::syncWheels(const Common::Array<AniObject *> &miniWheels) {
	for (uint i = 0; i < _wheels.size(); i++)
		_wheels[i]->setStatic(getWheelToWheelStat(miniWheels[i]->getStaticsId()), false);
	if (canStartKiss())
		doStartKiss();
}

// CSc23Controller::OnBtnClick (1832F8)
void Sc23Controller::onBtnClick() {
	if (_onCalendar)
		return;

	if (hero()->_queue) {
		if (canInterruptManQueue()) {
			hero()->_queue->stop(false);
			hero()->setQueue(nullptr);
		}
	}
	if (hero()->_queue) {
		if (!hero()->_movement && hero()->getStaticsId() == ST_MAN_STANDLADDER) {
			if (g_ngi->getState(sO_UpperHatch_23) == sO_Opened) {
				g_ngi->pushScene(SC_23_MINI);
				_mini->syncWheels(_wheels);
			}
		}
		return;
	}

	Common::Point center = hero()->getCenter();
	if (isNear(center.x, 405)) {
		center = hero()->getCenter();
		if (isNear(center.y, 220)) {
			_onCalendar = true;
			return;
		}
	}
	center = hero()->getCenter();
	bool mirror = isNear(center.x, 276);
	if (mirror) {
		center = hero()->getCenter();
		mirror = isNear(center.y, 438);
		if (mirror) {
			if (hero()->_movement) {
				mirror = false;
			} else {
				mirror = hero()->getStaticsId() == ST_MAN_RIGHT;
				if (mirror) {
					MessageQueue *queue = copyQueue(_scene, QU_SC23_TOCALENDAR);
					queue->addCommandToEnd(messageCommand("MSG_SC23_TOCALENDAR"));
					_scene->runQueueObject(queue, hero(), 2);
					return;
				}
			}
		}
	}
	MessageQueue *started = mctlStartMove(276, 438, true, ST_MAN_RIGHT, mirror);
	if (started)
		started->addCommandToEnd(messageCommand("MSG_SC23_TOCALENDAR"));
}

// CSc23Controller::DoCalendarFrom (183568)
void Sc23Controller::doCalendarFrom(float x, float y) {
	if (!hero()->_movement && hero()->getStaticsId() == ST_MAN_STANDLADDER && !hero()->_queue) {
		CursorController *cursor = g_ngi->_inputController;
		if (cursor->getHitObjectId() != GD_SC23_MINI) {
			MessageQueue *queue = copyQueue(_scene, QU_SC23_FROMCALENDAR);
			if (cursor->getInteractHitObjectId() != PIC_SC23_LADDERU)
				queue->addCommandToEnd(createMouseCommand(_scene, x, y, cursor->getObjectId()));
			hero()->setQueue(queue);
			_scene->runQueueObject(queue, nullptr, 2);
			_onCalendar = false;
			_calendarState = 0;
		}
	}
}

// CSc23Controller::OnstoolMousedown (183624)
bool Sc23Controller::onStoolMouseDown(float x, float y) {
	const bool canInterrupt = canInterruptManQueue();
	if (canInterrupt) {
		MessageQueue *queue = copyQueue(_scene, QU_SC23_FROMSTOOL);
		queue->addCommandToEnd(createMouseCommand(_scene, x, y, g_ngi->_inputController->getObjectId()));
		_scene->runQueueObject(queue, hero(), 2);
	}
	return canInterrupt;
}

// CSc23Controller::OnShow (183690)
void Sc23Controller::onShow() {
	FPController::onShow();
	if (controllerRunsSceneLogic()) {
		g_ngi->_taskManager->visitScene(_scene->_sceneId);
	}
	_marginY = 200;
	_marginX = 300;
	_offsetY = 300;
	_offsetX = 400;
	if (!controllerRunsSceneLogic())
		return;

	if (_scene->_currentEntranceId != 0)
		g_ngi->_exitManager->setExitAngle(PIC_SC23_LADDERU, 0.0f);
	_wheels.clear();
	AniObject *source = _scene->findAniObjectById(ANI_CALENDWHEEL, 0);
	for (int i = 0; i < 4; i++) {
		AniObject *wheel = _scene->findAniObjectById(ANI_CALENDWHEEL, i);
		if (!wheel) {
			wheel = new AniObject(source);
			// CScene::AddAni(wheel, 0): the copy number
			wheel->assignCopyId(&_scene->_aniObjects);
			_scene->addAni(wheel, true);
			wheel->setStatic(ST_CND_0, false);
			wheel->setOldAniPos((int)_wheelPos[i * 2], (int)_wheelPos[i * 2 + 1], wheel->_z);
		}
		_wheels.push_back(wheel);
	}
	_onCalendar = false;
	_field261 = false;
	_calendarState = 0;
	_kiss = _scene->findAniObjectById(ANI_GIRAFFE_TOP, 0);
	_giraffee = _scene->findAniObjectById(ANI_GIRAFFEE, 0);
	_flyPack->init(g_ngi->getGameLoaderGameVar()->getSubVarByName("SC_23"));

	if (g_ngi->getState(sO_UpperHatch_23) == sO_Opened) {
		_scene->findPictureObjectById(PIC_SC23_BOXOPEN, 0)->_flags |= 4;
		_scene->findPictureObjectById(PIC_SC23_BOXCLOSED, 0)->_flags &= ~4;
		_scene->findPictureObjectById(PIC_SC23_BTN1, 0)->_flags |= 4;
		_scene->findPictureObjectById(PIC_SC23_BTN2, 0)->_flags |= 4;
		_scene->findPictureObjectById(PIC_SC23_BTN3, 0)->_flags |= 4;
		_scene->findPictureObjectById(PIC_SC23_BTN4, 0)->_flags |= 4;
		if (_giraffee->getStaticsId() == ST_GRFG_EMPTY || !(_giraffee->_flags & 4)) {
			_giraffee->moveToStaticChain(ST_GRFG_BALD);
			_giraffee->_flags |= 4;
		}
		for (uint i = 0; i < 4; i++)
			_wheels[i]->_flags |= 4;
		_scene->findAniObjectById(ANI_LUK23_U, 0)->moveToStaticChain(ST_LUK23U_OPEN);
	} else {
		_scene->findPictureObjectById(PIC_SC23_BOXOPEN, 0)->_flags &= ~4;
		_scene->findPictureObjectById(PIC_SC23_BOXCLOSED, 0)->_flags |= 4;
		_scene->findPictureObjectById(PIC_SC23_BTN1, 0)->_flags &= ~4;
		_scene->findPictureObjectById(PIC_SC23_BTN2, 0)->_flags &= ~4;
		_scene->findPictureObjectById(PIC_SC23_BTN3, 0)->_flags &= ~4;
		_scene->findPictureObjectById(PIC_SC23_BTN4, 0)->_flags &= ~4;
		_giraffee->_flags &= ~4;
		for (uint i = 0; i < 4; i++)
			_wheels[i]->_flags &= ~4;
		_scene->findAniObjectById(ANI_LUK23_U, 0)->moveToStaticChain(ST_LUK23U_CLOSED);
		_flyPack->addFly(_scene, 600, 90, 0, 0);
	}

	if (g_ngi->getState(sO_LowerHatch_23) == sO_Opened) {
		_kiss->_flags |= 4;
		if (g_ngi->getState(sO_LowerPipe_21) == sO_IsOpened) {
			_kiss->moveToStaticChain(ST_GRFU_KISS);
			_giraffee->_flags &= ~4;
		} else {
			_kiss->moveToStaticChain(ST_GRFU_UP);
			bool giraffeeShown = false;
			if (g_ngi->getState(sO_UpperHatch_23) == sO_Opened)
				giraffeeShown = (_giraffee->_flags & 4) != 0;
			if (giraffeeShown)
				_kiss->setCenter(Common::Point(614, 362));
			else
				_kiss->setCenter(Common::Point(618, 350));
			if (canStartKiss())
				_wheels[1]->setStatic(ST_CND_5, false);
		}
		_scene->findAniObjectById(ANI_LUK23_D, 0)->moveToStaticChain(ST_LUK23_OPEN);
		_scene->findAniObjectById(ANI_TABURETTE, 0)->setCenter(Common::Point(700, 535));
	} else {
		_kiss->_flags &= ~4;
		_scene->findAniObjectById(ANI_LUK23_D, 0)->moveToStaticChain(ST_LUK23_CLOSED);
	}
	if (g_ngi->getState(sO_UpperHatch_23) == sO_Opened)
		_scene->_behaviorController->getAniQueue(_kiss->_id, QU_GRFU_TURN_UD)->setEnabled(false);

	_mini = static_cast<Sc23MiniController *>(&sceneController(*g_ngi->findScene(SC_23_MINI)));
	BehaviorController *behavior = _scene->_behaviorController.get();
	if (g_ngi->getState(sO_LowerPipe_21) == sO_IsOpened) {
		behavior->enableAllMusic();
	} else if (g_ngi->getState(sO_CoinSlot_22) != sO_IsFull) {
		behavior->enableAllMusic();
	} else {
		behavior->disableAllMusic();
		if (isSoundPlayed(SND_MUS_SC04_LOOP))
			warning("STUB/untested: CSc23Controller::OnShow: CSound::Attenuate with the music volume and pan 50");
		else
			g_ngi->playSound(SND_MUS_SC04_LOOP, 0);
	}
}

// CSc23Controller::OnHide (183D34)
void Sc23Controller::onHide() {
	_wheels.clear();
	_flyPack->deleteAllFlies();
	FPController::onHide();
}

// CSc23Controller::GetCursorType (183D54)
int Sc23Controller::getCursorType(float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::getCursorType(x, y);

	CursorController *cursor = g_ngi->_inputController;
	if (cursor->isObjectHit(PIC_SC23_LADDERU) && !_onCalendar)
		return cursor->getObject() ? 101 : 4;
	if (cursor->isObjectHit(PIC_SC23_BTN1) || cursor->isObjectHit(PIC_SC23_BTN2)
		|| cursor->isObjectHit(PIC_SC23_BTN3) || cursor->isObjectHit(PIC_SC23_BTN4)
		|| cursor->isObjectHit(ANI_CALENDWHEEL))
		return 1;
	return FPController::getCursorType(x, y);
}

// CSc23Controller::OnUpdate (183DF4)
void Sc23Controller::onUpdate(uint32 elapsed) {
	if (!controllerRunsSceneLogic()) {
		FPController::onUpdate(elapsed);
		return;
	}

	if (g_ngi->getState(sO_CoinSlot_22) == sO_IsFull) {
		if (g_ngi->getState(sO_LowerPipe_21) == sO_IsOpened) {
			if (!isSoundPlayed(SND_MUS_SC04_STOP2))
				_scene->_behaviorController->enableAllMusic();
		} else if (!isSoundPlayed(SND_MUS_SC04_LOOP)) {
			if (!isSoundPlayed(SND_MUS_SC04_STOP2))
				g_ngi->playSound(SND_MUS_SC04_LOOP, 0);
		}
	}
	FPController::onUpdate(elapsed);
	_flyPack->onUpdate(elapsed);
}

// CSc23Controller::OnMouseLKeyUp (183F10)
bool Sc23Controller::onMouseLKeyUp(uint32 id, float x, float y) {
	const bool handled = FPController::onMouseLKeyUp(id, x, y);
	if (!controllerRunsSceneLogic() || handled)
		return handled;

	GameObject *hit = g_ngi->_inputController->getInteractHitObject();
	if (hit && hit->_id == ANI_CALENDWHEEL)
		onWheelClick(static_cast<AniObject *>(hit));
	checkOnCalendar();
	if (_onCalendar) {
		// the original reads the id of the hit object without a test
		const int hitId = hit ? hit->_id : 0;
		if (hitId == PIC_SC23_LADDER) {
			doCalendarExit();
		} else if (hitId == GD_SC23_MINI) {
			if (g_ngi->getState(sO_UpperHatch_23) == sO_Opened) {
				g_ngi->pushScene(SC_23_MINI);
				_mini->syncWheels(_wheels);
			}
		} else {
			doCalendarFrom(x, y);
		}
	} else if (hit && hit->_id == PIC_SC23_LADDERU) {
		onBtnClick();
	}
	return handled;
}

// CSc23Controller::OnMessage (184030)
void Sc23Controller::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	if (!controllerRunsSceneLogic()) {
		FPController::onMessage(message, param, queue);
		return;
	}

	if (message == "MSG_SC23_CLICKBTN1" || message == "MSG_SC23_CLICKBTN2" || message == "MSG_SC23_CLICKBTN3"
		|| message == "MSG_SC23_CLICKBTN4" || message == "MSG_SC23_TOCALENDAR") {
		onBtnClick();
	} else if (message == "MSG_SC23_SPINWHEEL1") {
		doSpinWheel1();
	} else if (message == "MSG_SC23_SPINWHEEL2") {
		doSpinWheel2();
	} else if (message == "MSG_SC23_SPINWHEEL3") {
		doSpinWheel3();
	} else if (message == "MSG_SC23_SPINWHEEL4") {
		doSpinWheel4();
	} else if (message == "MSG_SC22_HIDESTOOL") {
		onHideStool();
	} else if (message == "MSG_SC23_HIDEGIRAFFEE") {
		_giraffee->_flags &= ~4;
	} else if (message == "MSG_SC23_TAKETABURETTE") {
		Interact *interact = getGameLoaderInteractionController()->findInteraction(_scene, ANI_TABURETTE, -1);
		interact->run(_scene);
	} else {
		FPController::onMessage(message, param, queue);
	}
}

// CSc23Controller::IsNeedReact (1841C0)
bool Sc23Controller::isNeedReact(float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::isNeedReact(x, y);

	if (g_ngi->_inputController->getObject() || !canInterruptManQueue())
		return FPController::isNeedReact(x, y);
	GameObject *hit = _scene->getVisObjVHitInteract(x, y);
	if (_interactObjectId == (hit ? hit->_id : 0))
		return FPController::isNeedReact(x, y);
	Interact *interact = getGameLoaderInteractionController()->findInteraction(x, y);
	if (!interact)
		return FPController::isNeedReact(x, y);
	interact = getGameLoaderInteractionController()->findInteraction(x, y);
	bool needed = false;
	if (interact->_actionName == "INT_125A")
		needed = g_ngi->getState(sO_UpperHatch_23) != sO_Opened;
	if (!needed)
		return FPController::isNeedReact(x, y);
	return false;
}

// CSc23MiniController::CSc23MiniController (184574)
Sc23MiniController::Sc23MiniController(int sceneId) : FPController(sceneId) {
	static const float buttonOffsets[8] = { 108, 409, 99, 0, 124, 0, 97, 0 };
	static const float wheelOffsets[8] = { 116, 314, 94, 0, 118, 0, 98, 0 };
	for (int i = 0; i < 8; i++) {
		_buttonOffsets[i] = buttonOffsets[i];
		_wheelOffsets[i] = wheelOffsets[i];
	}
	_stage[0] = 0;
	_stage[1] = ST_23M_CND_3;
	_stage[2] = 0;
	_stage[3] = ST_23M_CND_1;
	_stage[4] = 0;
	_sc23 = static_cast<Sc23Controller *>(&sceneController(*g_ngi->findScene(SC_23)));
}

// CSc23MiniController::~CSc23MiniController (184514)
Sc23MiniController::~Sc23MiniController() {
}

// CSc23MiniController::OnShow (184678)
void Sc23MiniController::onShow() {
	FPController::onShow();
	if (!controllerRunsSceneLogic())
		return;

	const Common::Point origin = _scene->findPictureObjectById(PIC_23M_BGR, 0)->getPosition();
	AniObject *button = _scene->findAniObjectById(ANI_23M_BUTTON, 0);
	AniObject *wheel = _scene->findAniObjectById(ANI_23M_CALENDWHEEL, 0);
	float buttonX = origin.x;
	float buttonY = origin.y;
	float wheelX = origin.x;
	float wheelY = origin.y;
	for (int i = 0; i < 4; i++) {
		button = new AniObject(button);
		button->assignCopyId(&_scene->_aniObjects);
		_scene->addAni(button, true);
		button->_flags |= 4;
		buttonX += _buttonOffsets[i * 2];
		buttonY += _buttonOffsets[i * 2 + 1];
		button->setCenter(Common::Point((int)buttonX, (int)buttonY));

		wheel = new AniObject(wheel);
		wheel->assignCopyId(&_scene->_aniObjects);
		_scene->addAni(wheel, true);
		wheel->_flags |= 4;
		wheelX += _wheelOffsets[i * 2];
		wheelY += _wheelOffsets[i * 2 + 1];
		wheel->setCenter(Common::Point((int)wheelX, (int)wheelY));

		_buttons.push_back(button);
		_wheels.push_back(wheel);
	}
}

// CSc23MiniController::OnHide (1842F6)
void Sc23MiniController::onHide() {
	if (!controllerRunsSceneLogic()) {
		FPController::onHide();
		return;
	}
	_scene->removeCopies();
	_buttons.clear();
	_wheels.clear();
}

// CSc23MiniController::OnMouseLKeyDown (1842E0)
bool Sc23MiniController::onMouseLKeyDown(uint32 id, float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::onMouseLKeyDown(id, x, y);
	return false;
}

// CSc23MiniController::OnMouseRKeyUp (1842E4)
bool Sc23MiniController::onMouseRKeyUp(uint32 id, float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::onMouseRKeyUp(id, x, y);
	return false;
}

// CSc23MiniController::OnMouseRKeyDown (1842E8)
bool Sc23MiniController::onMouseRKeyDown(uint32 id, float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::onMouseRKeyDown(id, x, y);
	return false;
}

// CSc23MiniController::OnMouseLKeyUpTop (1842EC)
bool Sc23MiniController::onMouseLKeyUpTop(uint32 id, float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::onMouseLKeyUpTop(id, x, y);
	return false;
}

// CSc23MiniController::IsInventoryEnabled (1842F2)
bool Sc23MiniController::isInventoryEnabled() {
	if (!controllerRunsSceneLogic())
		return FPController::isInventoryEnabled();
	return false;
}

// CSc23MiniController::TryStartNextMove (184318)
void Sc23MiniController::tryStartNextMove(AniObject *wheel) {
	int staticsId = wheel->getStaticsId();
	if ((uint)wheel->_copyId < 5 && _stage[wheel->_copyId] == staticsId)
		wheel->setStatic(ST_23M_CND_9, false);
	// CAniObject::FindMovement(i): the i-th movement in the order of the ids
	Common::Array<int> ids;
	for (uint i = 0; i < wheel->_movements.size(); i++)
		ids.push_back(wheel->_movements[i]->_id);
	Common::sort(ids.begin(), ids.end());
	for (uint i = 0; i < ids.size(); i++) {
		Movement *movement = wheel->getMovement(ids[i]);
		staticsId = wheel->getStaticsId();
		if (movement->_prevStatic->_staticsId == staticsId) {
			wheel->startMovement(movement->_id, 0, -1);
			return;
		}
	}
}

// CSc23MiniController::GetWheelToWheelStat (184384)
int Sc23MiniController::getWheelToWheelStat(int staticsId) const {
	static const int stages[18] = {
		ST_23M_CND_0, ST_23M_CND_1, 0, ST_23M_CND_2, 0, ST_23M_CND_3, 0, ST_23M_CND_4, 0,
		ST_23M_CND_5, 0, ST_23M_CND_6, 0, ST_23M_CND_7, 0, ST_23M_CND_8, 0, ST_23M_CND_9
	};
	const uint index = (uint)(staticsId - ST_CND_0);
	if (index <= 0x11)
		return stages[index];
	return 0;
}

// CSc23MiniController::SyncWheels (1843A4)
void Sc23MiniController::syncWheels(const Common::Array<AniObject *> &mainWheels) {
	for (uint i = 0; i < mainWheels.size(); i++)
		_wheels[i]->setStatic(getWheelToWheelStat(mainWheels[i]->getStaticsId()), false);
}

// CSc23MiniController::OnUpdate (1843EA)
void Sc23MiniController::onUpdate(uint32 elapsed) {
	if (!controllerRunsSceneLogic()) {
		FPController::onUpdate(elapsed);
		return;
	}
	g_ngi->getSceneInStack(0)->update((int)elapsed);
}

// CSc23MiniController::OnGuiEvent (184404)
void Sc23MiniController::onGuiEvent(const Common::String &id, const Common::String &event) {
	if (!controllerRunsSceneLogic()) {
		FPController::onGuiEvent(id, event);
		return;
	}
	if (event == "unpress" && id == "PIC_23M_OK") {
		_sc23->syncWheels(_wheels);
		g_ngi->popScene();
	}
}

// CSc23MiniController::GetCursorType (184448)
int Sc23MiniController::getCursorType(float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::getCursorType(x, y);
	GameObject *hit = g_ngi->_inputController->getInteractHitObject();
	if (hit)
		return hit->_id == ANI_23M_BUTTON;
	return 0;
}

// CSc23MiniController::OnMouseLKeyUp (184468)
bool Sc23MiniController::onMouseLKeyUp(uint32 id, float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::onMouseLKeyUp(id, x, y);

	GameObject *hit = g_ngi->_inputController->getInteractHitObject();
	if (hit) {
		if (hit->_id == ANI_23M_BUTTON) {
			g_ngi->playSound(SND_CMN_080, 0);
			tryStartNextMove(_wheels[hit->_copyId - 1]);
			static_cast<AniObject *>(hit)->startMovement(MV_23M_BUTTON, 0, -1, false, false, false, -1);
		}
	} else {
		g_ngi->popScene();
	}
	return true;
}

} // End of namespace NGI
