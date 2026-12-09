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
#include "ngi/anihandler.h"
#include "ngi/behavior.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/input.h"
#include "ngi/interaction.h"
#include "ngi/messages.h"
#include "ngi/motion.h"
#include "ngi/scene.h"
#include "ngi/sceneobjects.h"
#include "ngi/statics.h"
#include "ngi/fullpipe/mobile/achievements.h"
#include "ngi/fullpipe/mobile/chaptermanager.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/mobile/controllerhelpers.h"
#include "ngi/fullpipe/mobile/help.h"
#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/mobile/sc28controller.h"
#include "ngi/fullpipe/mobile/taskmanager.h"

namespace NGI {

// CSc28Controller::CSc28Controller (18B118)
Sc28Controller::Sc28Controller(int sceneId) : FPController(sceneId), _flyPack(new FlyPack()) {
}

// CSc28Controller::~CSc28Controller (18B0B8): the fly pack and the highlight go with it
Sc28Controller::~Sc28Controller() {
}

// CSc28Controller::DoStartWork1 (18B198)
void Sc28Controller::doStartWork1() {
	hero()->_flags &= ~4;
	AniObject *worker = _scene->findAniObjectById(ANI_MAN_28, 0);
	worker->setStatic(ST_MAN28_RIGHT, false);
	const Common::Point heroPos = hero()->getPosition();
	worker->setOldAniPos(heroPos.x + 50, heroPos.y + 50, worker->_z);
	worker->_z = hero()->_z;
	worker->_flags |= 4;
	if (!_scene->isQueueStarted(QU_SC28_LIFT1_WORK))
		_scene->runQueueWithAni(QU_SC28_LIFT1_WORK, hero(), 2);
}

// CSc28Controller::DoShowAfter1 (18B230)
void Sc28Controller::doShowAfter1() {
	AniObject *worker = _scene->findAniObjectById(ANI_MAN_28, 0);
	hero()->setStatic(ST_MAN_SIT, false);
	hero()->_flags |= 8; // CVisibleObject +64 (mirror)
	hero()->_z = worker->_z;
	hero()->_flags |= 4;
}

// CSc28Controller::TryFlies (18B270)
void Sc28Controller::tryFlies() {
	if (_flyPending) {
		_flyPack->addFly(_scene, 1013, 329, 60, 4);
		_flyPack->_flies.back().idleTicks = 2490;
		_flyPack->_flies.back().countdown = scaledRandom(12) + 12;
		_flyPack->addFly(_scene, 1074, 311, 60, 4);
		_flyPack->_flies.back().idleTicks = 2490;
		_flyPack->_flies.back().countdown = scaledRandom(12) + 12;
	}
	_flyPending = false;
}

// CSc28Controller::DoEnterLift6 (18B360)
void Sc28Controller::doEnterLift6() {
	g_ngi->_achievementsManager->addActivatingCounter("ACHIEVEMENT_DOORS", 15, "DoEnterLift6");
	_scene->_behaviorController->enableAllQueuesForAni(hero()->getKey(), 0);
	g_ngi->_aniHandler->detachAllObjects();
	AniObject *aunt = _scene->findAniObjectById(ANI_TIOTIA, 1);
	int queueId;
	if (aunt && (aunt->_flags & 4))
		queueId = QU_SC28_LIFT6_START2;
	else
		queueId = QU_SC28_LIFT6_START;
	if (!_scene->isQueueStarted(queueId))
		_scene->runQueueWithAni(queueId, hero(), 2);
}

// CSc28Controller::DoEnterLift5 (18B428)
void Sc28Controller::doEnterLift5() {
	g_ngi->_achievementsManager->addActivatingCounter("ACHIEVEMENT_DOORS", 15, "DoEnterLift5");
	if (!_scene->isQueueStarted(QU_SC28_LIFT5_START))
		_scene->runQueueWithAni(QU_SC28_LIFT5_START, hero(), 2);
}

// CSc28Controller::DoEnterLift4 (18B4A8)
void Sc28Controller::doEnterLift4() {
	g_ngi->_achievementsManager->addActivatingCounter("ACHIEVEMENT_DOORS", 15, "DoEnterLift4");
	_scene->_behaviorController->enableAllQueuesForAni(hero()->getKey(), 0);
	g_ngi->_aniHandler->detachAllObjects();
	if (!_scene->isQueueStarted(QU_SC28_WMN_START) && !_scene->isQueueStarted(QU_WMN_SHOWBEFORE) &&
			!_scene->isQueueStarted(QU_SC28_ENTERWMN) && !_scene->isQueueStarted(QU_SC28_WORKINSIDE) &&
			!_scene->isQueueStarted(QU_SC28_WMN_END))
		_scene->runQueueWithAni(QU_SC28_WMN_START, hero(), 2);
}

// CSc28Controller::DoEnterLift3 (18B584)
void Sc28Controller::doEnterLift3() {
	g_ngi->_achievementsManager->addActivatingCounter("ACHIEVEMENT_DOORS", 15, "DoEnterLift3");
	if (!_scene->isQueueStarted(QU_SC28_LIFT3_START))
		_scene->runQueueWithAni(QU_SC28_LIFT3_START, hero(), 2);
}

// CSc28Controller::DoEnterLift2 (18B604)
void Sc28Controller::doEnterLift2() {
	g_ngi->_achievementsManager->addActivatingCounter("ACHIEVEMENT_DOORS", 15, "DoEnterLift2");
	if (!_scene->isQueueStarted(QU_SC28_LIFT2_START))
		_scene->runQueueWithAni(QU_SC28_LIFT2_START, hero(), 2);
}

// CSc28Controller::DoEnterLift1 (18B684)
void Sc28Controller::doEnterLift1() {
	g_ngi->_achievementsManager->addActivatingCounter("ACHIEVEMENT_DOORS", 15, "DoEnterLift1");
	hero()->_objectFlags |= 8;
	_scene->_behaviorController->enableAllQueuesForAni(hero()->getKey(), 0);
	g_ngi->_aniHandler->detachAllObjects();
	if (!_scene->isQueueStarted(QU_SC28_LIFT1_START) && !_scene->isQueueStarted(QU_SC28_LIFT1_END))
		_scene->runQueueWithAni(QU_SC28_LIFT1_START, hero(), 2);
}

// CSc28Controller::DoEnterLift0 (18B734)
void Sc28Controller::doEnterLift0() {
	g_ngi->_achievementsManager->addActivatingCounter("ACHIEVEMENT_DOORS", 15, "DoEnterLift0");
	if (!_scene->isQueueStarted(QU_SC28_LIFT0_START) && !_scene->isQueueStarted(QU_SC28_LIFT0_FINISH))
		_scene->runQueueWithAni(QU_SC28_LIFT0_START, hero(), 2);
}

// CSc28Controller::TryVtorpers (18B7C4)
void Sc28Controller::tryVtorpers() {
	random31();
	if (!_secondGroup) {
		unlockCatalogItem("ANI_BIGHEAD");
		bool started;
		if (_headLeft) {
			MessageQueue *queue = copyQueue(_scene, QU_GLV28_GOR);
			queue->getCommandByIndex(0)->setParamInt("x", _scene->_x - 40);
			started = _scene->runQueueObject(queue, nullptr, 3);
		} else {
			MessageQueue *queue = copyQueue(_scene, QU_GLV28_GOL);
			queue->getCommandByIndex(0)->setParamInt("x", _scene->_x + 840);
			started = _scene->runQueueObject(queue, nullptr, 3);
		}
		if (!started) {
			// CLogger::WriteLog(1, ...)
			warning("sc28::TryVtorPers: m_scene->RunQueue() returned false!");
		}
		_headLeft = !_headLeft;
	} else {
		// the three faces: the copy, x and the y offsets of each one
		static const int leftX[3] = { -20, -40, -60 };
		static const int rightX[3] = { 1044, 1064, 1084 };
		static const int offsetY[3] = { 0, 20, 40 };
		const int queueId = _vtorpersLeft ? QU_BRD28_GOR : QU_BRD28_GOL;
		bool started = true;
		for (int i = 0; i < 3; i++) {
			MessageQueue *queue = copyQueue(_scene, queueId);
			for (uint j = 0; j < queue->getCount(); j++)
				queue->getCommandByIndex(j)->setParamInt("copy", i + 1);
			queue->getCommandByIndex(0)->setParamInt("x", _scene->_x + (_vtorpersLeft ? leftX[i] : rightX[i]));
			if (i > 0) {
				Command *first = queue->getCommandByIndex(0);
				first->setParamInt("y", first->getParamInt("y", 0) + offsetY[i]);
			}
			queue->setObjectCopyAll(i + 1);
			started = _scene->runQueueObject(queue, nullptr, 3);
			if (!started) {
				// CLogger::WriteLog(1, ...)
				warning("sc28::TryVtorPers: m_scene->RunQueue() returned false!");
			}
		}
		_vtorpersLeft = !_vtorpersLeft;
	}
	_secondGroup = !_secondGroup;
}

// CSc28Controller::OnClickLift (18BD30)
void Sc28Controller::onClickLift(uint lift) {
	if (!canInterruptManQueue())
		return;
	static const float liftX[7] = { 531.0f, 824.0f, 1055.0f, 1286.0f, 1517.0f, 1748.0f, 1979.0f };
	static const float liftY[7] = { 412.0f, 472.0f, 472.0f, 472.0f, 472.0f, 472.0f, 472.0f };
	float x = 0.0f;
	float y = 0.0f;
	int staticsId = ST_MAN_UP;
	if (lift <= 6) {
		x = liftX[lift];
		y = liftY[lift];
		if (lift == 0)
			staticsId = ST_MAN_RIGHT;
	}
	const Vector2 center = hero()->getCenterF();
	if (fabsf(x - center.x) > 20.0f || fabsf(y - hero()->getCenterF().y) > 20.0f ||
			hero()->currMovement() || staticsId != hero()->currStatics()->_staticsId) {
		if (!_scene->isQueueStarted(QU_SC28_WMN_START) && !_scene->isQueueStarted(QU_WMN_SHOWBEFORE) &&
				!_scene->isQueueStarted(QU_SC28_ENTERWMN) && !_scene->isQueueStarted(QU_SC28_WORKINSIDE) &&
				!_scene->isQueueStarted(QU_SC28_WMN_END) && !_scene->isQueueStarted(QU_SC28_LIFT1_END) &&
				!_scene->isQueueStarted(QU_SC28_LIFT0_FINISH) && !_scene->isQueueStarted(QU_SC28_LIFT0_START)) {
			if (!_walkQueue || (_lastTargetX - x) > 10.0f || (_lastTargetY - y) > 10.0f) {
				MessageQueue *queue = mctlStartMove(x, y, true, staticsId, false);
				if (queue)
					queue->addCommandToEnd(messageCommand("MSG_SC28_CLICKLIFT", 0, 2, Common::String::format("%d", lift).c_str()));
			}
		}
		return;
	}
	switch (lift) {
	case 0: {
		AniObject *door = _scene->findAniObjectById(ANI_LIFT_28, 0);
		if (_timer == -1 && door->currStatics()->_staticsId == ST_LFT28_CLOSED && !door->currMovement())
			doEnterLift0();
		break;
	}
	case 1:
		doEnterLift1();
		break;
	case 2:
		doEnterLift2();
		break;
	case 3:
		doEnterLift3();
		break;
	case 4:
		doEnterLift4();
		break;
	case 5:
		doEnterLift5();
		break;
	case 6:
		doEnterLift6();
		break;
	default:
		break;
	}
}

// CSc28Controller::MakeFaces (18C0A8): the shuffle of the faces is drawn but not used
void Sc28Controller::makeFaces(MessageQueue *queue) {
	_scene->findPictureObjectById(PIC_SC28_DARK4, 0)->_flags &= ~4;
	_pictureToShow = nullptr;
	if (queue) {
		Common::Array<uint> faces;
		faces.push_back(MV_WMN28_IN_1);
		faces.push_back(MV_WMN28_IN_2);
		faces.push_back(MV_WMN28_IN_3);
		faces.push_back(MV_WMN28_IN_4);
		faces.push_back(MV_WMN28_IN_5);
		for (int i = 5; i != 0; --i)
			faces.remove_at((uint32)(faces.size() * random31()) >> 31);
	}
}

// CSc28Controller::OnSceneInit (18C174)
void Sc28Controller::onSceneInit() {
	FPController::onSceneInit();
	_highlight.reset(new Highlight(_scene, PIC_POT_SEL));
}

// CSc28Controller::OnShow (18C1A0)
void Sc28Controller::onShow() {
	FPController::onShow();
	if (controllerRunsSceneLogic()) {
		g_ngi->_help->setChapter(8);
		g_ngi->_chapterManager->setActiveChapter(8);
		if (!g_ngi->_taskManager->isSceneVisited(_scene->_sceneId)) {
			g_ngi->_taskManager->activateTask("GET_POT_SC28");
			g_ngi->_chapterManager->showChapterDialog("CHAPTER_8", true);
		}
		g_ngi->_taskManager->visitScene(_scene->_sceneId);
		_potion = _scene->findAniObjectById(ANI_INV_POT, 0);
		_potionInteraction = getGameLoaderInteractionController()->findInteractionByName("INT_151_1");
		_potionInteraction->_activity = 0.0f;
	}
	_marginY = 200;
	_marginX = 300;
	_offsetY = 300;
	_offsetX = 400;
	if (!controllerRunsSceneLogic())
		return;

	_flyPending = true;
	_vtorpersLeft = true;
	_pictureToHide = nullptr;
	_pictureToShow = nullptr;
	_headLeft = false;
	_secondGroup = false;
	_lift6Inside = false;
	AniObject *door = _scene->findAniObjectById(ANI_LIFT_28, 0);
	if (door->currStatics()->_staticsId == ST_LFT28_OPEN) {
		door->moveToStaticChain(ST_LFT28_CLOSED);
		_scene->findPictureObjectById(PIC_SC28_DARK0, 0)->_flags |= 4;
	}
	_flyPack->init(g_ngi->getGameLoaderGameVar()->getSubVarByName("SC_28"));
}

// CSc28Controller::OnHide (18C358)
void Sc28Controller::onHide() {
	if (!controllerRunsSceneLogic()) {
		FPController::onHide();
		return;
	}
	hideAction(_scene, ANI_BEARDED_CMN, 1);
	hideAction(_scene, ANI_BIGHEAD, 0);
	hideAction(_scene, ANI_TIOTIA, 0);
	hideAction(_scene, ANI_MAN_28, 0);
	hideAction(_scene, ANI_WOMAN_28, 0);
	_flyPack->deleteAllFlies();
	FPController::onHide();
}

// CSc28Controller::GetCursorType (18C3B4)
int Sc28Controller::getCursorType(float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::getCursorType(x, y);
	GameObject *hit = g_ngi->_inputController->getInteractHitObject();
	if (hit) {
		const uint16 id = hit->_id;
		if (id == ANI_LIFT || id == ANI_LIFT_28)
			return 1;
		if (id == ANI_INV_POT)
			return 119 - (_potionInteraction->_activity >= 1.0f ? 1 : 0);
	}
	return FPController::getCursorType(x, y);
}

// CSc28Controller::OnUpdate (18C410)
void Sc28Controller::onUpdate(uint32 elapsed) {
	if (!controllerRunsSceneLogic()) {
		FPController::onUpdate(elapsed);
		return;
	}
	FPController::onUpdate(elapsed);
	if (_timer != -1) {
		_timer += elapsed;
		if (_timer >= _timerLimit) {
			_timer = -1;
			MessageQueue *queue = _scene->findMessageQueue(QU_SC28_LIFT0_FINISH);
			if (queue)
				_scene->runQueueObject(queue, nullptr, 3);
		}
	}
	if (_pictureToHide) {
		_pictureToHide->_flags &= ~4;
		_pictureToHide = nullptr;
	}
	if (_pictureToShow) {
		_pictureToShow->_flags |= 4;
		_pictureToShow = nullptr;
	}
	for (uint i = 0; i < _flyPack->_flies.size(); i++) {
		GutlFly &fly = _flyPack->_flies[i];
		if (fly.idleTicks == 1)
			fly.ani->_z = 15;
	}
	const bool active = _potionInteraction->_activity >= 1.0f && (_potion->_flags & 4);
	_highlight->update(elapsed, active);
	HitregionObject *region = _potion->_hitregion;
	float edge = 20.0f;
	if (_potionInteraction->_activity < 1.0f) {
		edge = 0.0f;
		region->_left = 0.0f;
		region->_top = 0.0f;
	} else {
		region->_left = -20.0f;
		region->_top = -20.0f;
	}
	region->_right = edge;
	region->_bottom = edge;
	_flyPack->onUpdate(elapsed);
	for (uint i = 0; i < _flyPack->_flies.size(); i++) {
		GutlFly &fly = _flyPack->_flies[i];
		if ((uint)(fly.idleTicks - 1) <= 0x52)
			fly.ani->_z = 15;
	}
}

// CSc28Controller::OnMouseLKeyUp (18C540)
bool Sc28Controller::onMouseLKeyUp(uint32 id, float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::onMouseLKeyUp(id, x, y);
	if (_lift6Inside) {
		if (!_scene->isQueueStarted(QU_SC28_LIFT6_END))
			_scene->runQueueWithAni(QU_SC28_LIFT6_END, hero(), 2);
		_scene->_behaviorController->disableAllMusic();
		enableSound(SND_MUS_5, true);
		_lift6Inside = false;
	}
	GameObject *hit = g_ngi->_inputController->getInteractHitObject();
	if (!hit)
		return FPController::onMouseLKeyUp(id, x, y);
	if ((uint16)hit->_id != ANI_LIFT && (uint16)hit->_id != ANI_LIFT_28)
		return FPController::onMouseLKeyUp(id, x, y);
	onClickLift((uint16)hit->_copyId);
	resetSwipeParams();
	return true;
}

// CSc28Controller::OnMessage (18C5D4)
void Sc28Controller::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	if (!controllerRunsSceneLogic()) {
		FPController::onMessage(message, param, queue);
		return;
	}
	if (message == "MSG_SC28_ENDCABIN" || message == "MSG_SC28_ENDLIFT6" || message == "MSG_SC28_ENDLIFT1") {
		_scene->_behaviorController->enableAllQueuesForAni(hero()->getKey(), 1);
		g_ngi->_aniHandler->detachAllObjects();
		g_ngi->_aniHandler->attachObject(hero()->_id);
	} else if (message == "MSG_SC28_LIFT6INSIDE") {
		_lift6Inside = true;
	} else if (message == "MSG_SC28_LIFT6MUSIC") {
		_scene->_behaviorController->disableAllMusic();
		enableSound(SND_MUS_28, true);
	} else if (message == "MSG_SC28_STARTWORK1") {
		doStartWork1();
	} else if (message == "MSG_SC28_MAKEFACES") {
		makeFaces(queue);
	} else if (message == "MSG_SC28_LIFT1_SHOWAFTER") {
		doShowAfter1();
	} else if (message == "MSG_SC28_CLICKLIFT") {
		onClickLift(atoi(param.c_str()));
	} else if (message == "MSG_SC28_TURNON_1") {
		_pictureToHide = _scene->findPictureObjectById(PIC_SC28_DARK1, 0);
	} else if (message == "MSG_SC28_TURNOFF_1") {
		_pictureToShow = _scene->findPictureObjectById(PIC_SC28_DARK1, 0);
		_pictureToShow->_flags |= 4;
	} else if (message == "MSG_SC28_TURNON_2") {
		_pictureToHide = _scene->findPictureObjectById(PIC_SC28_DARK2, 0);
		tryFlies();
	} else if (message == "MSG_SC28_TURNOFF_2") {
		_pictureToShow = _scene->findPictureObjectById(PIC_SC28_DARK2, 0);
		_pictureToShow->_flags |= 4;
	} else if (message == "MSG_SC28_TURNON_3") {
		_pictureToHide = _scene->findPictureObjectById(PIC_SC28_DARK3, 0);
	} else if (message == "MSG_SC28_TURNOFF_3") {
		_pictureToShow = _scene->findPictureObjectById(PIC_SC28_DARK3, 0);
		_pictureToShow->_flags |= 4;
	} else if (message == "MSG_SC28_TURNON_4") {
		_pictureToHide = _scene->findPictureObjectById(PIC_SC28_DARK4, 0);
	} else if (message == "MSG_SC28_TURNOFF_4") {
		_pictureToShow = _scene->findPictureObjectById(PIC_SC28_DARK4, 0);
		_pictureToShow->_flags |= 4;
	} else if (message == "MSG_SC28_TURNON_6") {
		_pictureToHide = _scene->findPictureObjectById(PIC_SC28_DARK6, 0);
	} else if (message == "MSG_SC28_TURNOFF_6") {
		_pictureToShow = _scene->findPictureObjectById(PIC_SC28_DARK6, 0);
		_pictureToShow->_flags |= 4;
	} else if (message == "MSG_SC28_TURNON_0") {
		_pictureToHide = _scene->findPictureObjectById(PIC_SC28_DARK0, 0);
	} else if (message == "MSG_SC28_TURNOFF_0") {
		_pictureToShow = _scene->findPictureObjectById(PIC_SC28_DARK0, 0);
		_pictureToShow->_flags |= 4;
	} else if (message == "MSG_SC28_TRYVTORPERS") {
		tryVtorpers();
	} else if (message == "MSG_SC28_START_TIME") {
		_timer = 0;
	} else if (message == "MSG_SC28_STOP_TIME" || (message == "INTERACT_PRESTART" && param == "INT_151_1")) {
		_timer = -1;
	} else if (message == "MSG_RESETDEST") {
		// nothing, the base class does not see it
	} else if (message == "MSG_DISABLE_HELP_7_1") {
		g_ngi->_help->disableHelpWithId(PIC_HELP_7_01);
	} else if (message == "MSG_BREAK_GRIT") {
		if (interactionCommandNum("INT_351") != -1) {
			AniObject *grit = _scene->findAniObjectById(ANI_GRIT1, 0);
			if (grit->currMovement())
				grit->setCurFrame(7, true);
			else
				grit->startMovement(MV_GRIT1_FALL, 0, -1);
		}
	} else {
		FPController::onMessage(message, param, queue);
	}
}

// CSc28Controller::UpdateScroll (18C9D4)
void Sc28Controller::updateScroll() {
	if (_follow)
		FPController::updateScroll();
}

} // End of namespace NGI
