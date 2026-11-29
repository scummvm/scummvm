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

#include "common/hashmap.h"
#include "common/str.h"

#include "ngi/ngi.h"
#include "ngi/behavior.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/guimanager.h"
#include "ngi/input.h"
#include "ngi/interaction.h"
#include "ngi/messages.h"
#include "ngi/motion.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/xmlnode.h"
#include "ngi/fullpipe/arcadeinterface.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/exitmanager.h"
#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/sc29controller.h"
#include "ngi/fullpipe/taskmanager.h"
#include "ngi/fullpipe/tutorialmanager.h"

namespace NGI {

namespace {

// the marks of the subsystems that are not ported: once per kind
void warnOnce(const char *what) {
	static Common::HashMap<Common::String, bool> reported;
	if (!reported.contains(what)) {
		reported[what] = true;
		warning("STUB/untested: %s", what);
	}
}

// CAniObject::SetStatic(id, mirror) (F22BC): the mirror argument is stored in +64 of the object (flags 8 here). The correction of the position that the
// original makes for a changed mirror is the one of AniObject::setStatic (it does not model the argument)
void setStaticMirror(AniObject *ani, int staticsId, bool mirror) {
	ani->setStatic(staticsId);
	if (mirror)
		ani->_flags |= 8;
	else
		ani->_flags &= ~8;
}

// CAniObject::MoveToStatic (F1B0C) is not ported (the instant chain of linked movements, tracking/entities.csv "pending"); like the other ported controllers
// the object is put into the statics (SetStatic)
void moveToStatic(AniObject *ani, int staticsId) {
	warnOnce("CAniObject::MoveToStatic (CSc29Controller: SetStatic is used)");
	ani->setStatic(staticsId);
}

// a message of the queue (CCommand(5) with the parameter "msg"): its name goes to the controllers (CScene::Message), its id to the scene handlers
Command *messageCommand(const char *name) {
	uint32 id = 0;
	g_ngi->_gameProject->_objectIds.findId(name, id);
	Command *command = new Command(0, kCmdMessage, id, 0, 0, 0, 0, 0, 0, 0);
	command->_messageName = name;
	command->_excFlags |= 3;
	return command;
}

// CCommand(3, 1) with the parameters aniId, moveId and copy: START_MOVEMENT that waits
Command *movementCommand(const AniObject *ani, int movementId) {
	Command *command = new Command(ani->_id, kCmdStartMovement, movementId, 0, 0, 0, 1, 0, 0, 0);
	command->_param = ani->_copyId;
	command->_excFlags |= 2;
	return command;
}

// CCommand::SetParamFloat(command, "x", value): the attribute of the XML command and, for SHOW, the field that the handler of the command reads
void setParamX(Command *command, float value) {
	command->_args["x"] = Common::String::format("%f", value);
	command->_x = (int)value;
}

// CMessageQueue::SetObjectCopy: every command of the queue gets the copy of the object ("copy" is 0 in the commands of the XML queues)
void setObjectCopy(MessageQueue *queue, int copyId) {
	queue->setObjectCopy(0, copyId);
}

// CScene::RunQueue(scene, queue, state, ani) (12287E, 1228AE): the queue gets the scene and the interrupt state and runs; the object (when given) owns it
bool runQueueObject(Scene *scene, MessageQueue *queue, AniObject *ani, int interruptState) {
	queue->_scene = scene;
	if (interruptState != 4)
		queue->_interruptState = interruptState;
	if (!queue->run(ani)) {
		g_ngi->_globalMessageQueueList->deleteQueueById(queue->_id);
		return false;
	}
	return true;
}

// CMessageQueue +56 (the number of the command that runs) is not -1: the queue is running, i.e. it is still in the global list
bool isQueueRunning(MessageQueue *queue) {
	for (uint i = 0; i < g_ngi->_globalMessageQueueList->size(); i++) {
		if ((*g_ngi->_globalMessageQueueList)[i] == queue)
			return true;
	}
	return false;
}

} // End of anonymous namespace

// CSc29Controller::CSc29Controller (18E3F4)
Sc29Controller::Sc29Controller(int sceneId) : FPController(sceneId), _tutorial("ARCADE_TUTORIAL_29") {
	_shootDelay = 6225;
}

// CSc29Controller::~CSc29Controller (18E378): no RemoveCopies, Scene::~Scene deletes the copies
Sc29Controller::~Sc29Controller() {
	if (!_greenBalls.empty() || !_flyingGreenBalls.empty() || !_redBalls.empty() || !_flyingRedBalls.empty() || !_bearders.empty())
		warning("STUB/untested: CSc29Controller::~CSc29Controller (RemoveCopies is not run, the scene deletes the copies)");
}

// CSc29Controller::CleanXml (18C9F8)
void Sc29Controller::cleanXml() {
	_tutorial = "ARCADE_TUTORIAL_29";
}

// CSc29Controller::CanSwipeMan (18C9E2): not while the hero rides, nor while the arcade runs
bool Sc29Controller::canSwipeMan(float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::canSwipeMan(x, y);
	if (_manIsRiding)
		return false;
	return !_arcadeIsOn;
}

// CSc29Controller::DoJump (18CA34)
bool Sc29Controller::doJump() {
	AniObject *man = hero();
	bool result;
	if (!man->_movement || man->_movement->_id == MV_MAN29_RUN || man->_movement->_id == MV_MAN29_STANDUP) {
		result = true;
		_rideBackEnabled = false;
		_manIsHit = false;
		_reachedFarRight = true;
		moveToStatic(man, ST_MAN29_RUNR);
		man->startMovement(MV_MAN29_JUMP, 0, -1);
	} else {
		result = false;
	}
	const Common::Point center = man->getCenter();
	_manX = center.x;
	_manY = center.y;
	return result;
}

// CSc29Controller::DoBend (18CAB8)
bool Sc29Controller::doBend() {
	AniObject *man = hero();
	bool result;
	if (!man->_movement || man->_movement->_id == MV_MAN29_RUN || man->_movement->_id == MV_MAN29_STANDUP) {
		result = true;
		_rideBackEnabled = false;
		_manIsHit = false;
		_reachedFarRight = true;
		moveToStatic(man, ST_MAN29_RUNR);
		man->startMovement(MV_MAN29_BEND, 0, -1);
	} else {
		result = false;
	}
	const Common::Point center = man->getCenter();
	_manX = center.x;
	_manY = center.y;
	return result;
}

// CSc29Controller::UpdateManRideback (18CB3C): the hero runs back to the left
void Sc29Controller::updateManRideback(uint32 elapsed) {
	_manX = _manX - (float)elapsed * _manSpeed;
	hero()->setCenter(Common::Point((int)_manX, (int)_manY));
}

// CSc29Controller::TryShoot (18CB74)
void Sc29Controller::tryShoot() {
	if (!_arcadeIsOn)
		return;
	if (!(_manX < 1310.0f))
		return;
	if (random31() > 0x3FFFFFFF && !_shooter1->_movement && _shooter1->_statics->_staticsId == ST_STR1_RIGHT) {
		_shooter1->startMovement(MV_STR1_SHOOT, 0, -1);
		_shootCountdown = 0;
		return;
	}
	if (!_shooter2->_movement && _shooter2->_statics->_staticsId == ST_STR2_RIGHT && (_shooter2->_flags & 4)) {
		_shooter2->startMovement(MV_STR2_SHOOT, 0, -1);
		_shootCountdown = 0;
	}
}

// CSc29Controller::HitAssGreen (18CC1C)
void Sc29Controller::hitAssGreen() {
	if (_ass->_statics->_staticsId == ST_ASS_NORM) {
		setStaticMirror(_ass, ST_ASS_NORM, false);
		_ass->startMovement(MV_ASS_HITGREEN, 0, -1);
	}
}

// CSc29Controller::HitAssRed (18CC60)
void Sc29Controller::hitAssRed() {
	if (_ass->_statics->_staticsId == ST_ASS_NORM) {
		setStaticMirror(_ass, ST_ASS_NORM, false);
		_ass->startMovement(MV_ASS_HITRED, 0, -1);
	}
}

// CSc29Controller::HitsManRed (18CCA4)
bool Sc29Controller::hitsManRed(AniObject *ani, int maxX) {
	if (!_arcadeIsOn || _manIsHit)
		return false;
	const float x = (float)ani->getCenter().x;
	if ((x >= _manX + 42.0f || x <= _manX + 8.0f) && (x < _manX + 8.0f || (float)maxX > (_manX + 25.0f) + _manSpeed))
		return false;
	AniObject *man = hero();
	// (id & ~4) != MV_MAN29_BEND: neither the bend (2091) nor the run (2095)
	if (man->_movement && (man->_movement->_id & ~4) != MV_MAN29_BEND &&
			(man->_movement->_id != MV_MAN29_JUMP || (man->_movement->_curFrame > 2 && man->_movement->_curFrame <= 6)))
		return false;
	return _arcadeIsOn;
}

// CSc29Controller::HitsManGreen (18CD80)
bool Sc29Controller::hitsManGreen(AniObject *ani, int maxX) {
	if (!_arcadeIsOn || _manIsHit)
		return false;
	const float x = (float)ani->getCenter().x;
	if ((x >= _manX + 40.0f || x <= _manX + 10.0f) && (x < _manX + 40.0f || (float)maxX > (_manX + 25.0f) + _manSpeed))
		return false;
	AniObject *man = hero();
	if (man->_movement) {
		const int id = man->_movement->_id;
		if (id != MV_MAN29_JUMP && id != MV_MAN29_RUN && (id != MV_MAN29_BEND || (man->_movement->_curFrame > 0 && man->_movement->_curFrame <= 5)))
			return false;
	}
	return _arcadeIsOn;
}

// CSc29Controller::CheckTutorial (18CE58)
void Sc29Controller::checkTutorial() {
	if (_tutorial != "UNDEF") {
		if (g_ngi->_sceneStack.size() == 1) {
			if (!g_ngi->_tutorialManager->activateTutorial(_tutorial))
				_tutorial = "UNDEF";
		}
	}
}

// CSc29Controller::UpdateButtons (18CEE8): GUI positions are integers, the step fraction is lost
void Sc29Controller::updateButtons(uint32 elapsed) {
	const float margin = 0.0f + (float)g_ngi->_wideOfs;
	if (_arcadeIsOn && g_ngi->getStateId(sO_LeftPipe_29) != g_ngi->getStateValue(sO_LeftPipe_29, sO_IsOpened)) {
		if (_arrowDown->_visible) {
			const float x = (float)_arrowDown->_pos.x;
			if (x >= 50.0f - margin)
				_arrowDown->setPos(Common::Point((int)(50.0f - margin), 495));
			else
				_arrowDown->setPos(Common::Point((int)(x + (float)elapsed * 0.15f), 495));
		} else {
			const float width = (float)_arrowDown->_size.x;
			const float x = -width - 50.0f;
			_arrowDown->setPos(Common::Point((int)(x - margin), 495));
			_arrowDown->show();
		}
		const int screenWidth = g_ngi->gameWidth(); // CRender +36
		if (!_arrowUp->_visible) {
			_arrowUp->setPos(Common::Point((int)(margin + ((float)screenWidth + 50.0f)), 495));
			_arrowUp->show();
			return;
		}
		const float width = (float)_arrowUp->_size.x;
		const float x = (float)_arrowUp->_pos.x;
		const float target = ((float)screenWidth - width) - 50.0f;
		if (x <= margin + target)
			_arrowUp->setPos(Common::Point((int)(margin + target), 495));
		else
			_arrowUp->setPos(Common::Point((int)(x - (float)elapsed * 0.15f), 495));
	} else {
		if (_arrowDown->_visible) {
			const float width = (float)_arrowDown->_size.x;
			const float x = (float)_arrowDown->_pos.x;
			_arrowDown->setPos(Common::Point((int)(x - (float)elapsed * 0.15f), 495));
			if ((float)_arrowDown->_pos.x < -width - margin)
				_arrowDown->hide();
		}
		if (_arrowUp->_visible) {
			const float x = (float)_arrowUp->_pos.x;
			const int screenWidth = g_ngi->gameWidth();
			_arrowUp->setPos(Common::Point((int)(x + (float)elapsed * 0.15f), 495));
			if ((float)_arrowUp->_pos.x > margin + (float)screenWidth)
				_arrowUp->hide();
		}
	}
}

// CSc29Controller::DoJumpfromL (18D230): the hero steps off the porter at the left pipe
void Sc29Controller::doJumpfromL() {
	_scene->_motionController->activate();
	getGameLoaderInteractionController()->enable();
	hero()->_flags |= 8; // +64
	setStaticMirror(hero(), ST_MAN_RIGHT, false);
	if (!_scene->runQueue(QU_SC29_MANFROM_L, 2))
		warning("sc29::DoJumpFromL: m_scene->RunQueue() returned false!");
	_scrollingDisabled = true;
}

// CSc29Controller::UpdateManRide (18D2B8)
void Sc29Controller::updateManRide() {
	if (_manX < 497.0f && !_scrollingDisabled)
		doJumpfromL();
}

// CSc29Controller::DoJumpfromR (18D2E4): the hero steps off the porter at the right pipe
void Sc29Controller::doJumpfromR() {
	_scene->_motionController->activate();
	getGameLoaderInteractionController()->enable();
	if (!_scene->runQueue(QU_SC29_MANFROM_R, 2))
		warning("sc29::DoJumpFromR: m_scene->RunQueue() returned false!");
	_arcadeIsOn = false;
	_rideBackEnabled = false;
	warnOnce("CHintManager::HideHint (CSc29Controller)");
	warnOnce("CBaseSettings::SetSaving (the saves are not blocked during the arcade, CSc29Controller)");
}

// CSc29Controller::UpdateManRideRight (18D374)
void Sc29Controller::updateManRideRight() {
	AniObject *man = hero();
	if (man->_statics->_staticsId == ST_MAN29_RUNR) {
		if (_manX <= 1436.0f) {
			_shootDelay = (int)(_shootDelayMin + ((_shootDelayMax - _shootDelayMin) * (1310.0f - _manX)) / 959.0f);
			if (!_manIsHit && !man->getMessageQueue()) {
				const Common::Point center = man->getCenter();
				man->setCenter(Common::Point(center.x, 427));
				man->startMovement(MV_MAN29_RUN, 0, -1);
			}
		} else {
			doJumpfromR();
		}
	}
	const Common::Point center = man->getCenter();
	_manX = center.x;
	_manY = center.y;
}

// CSc29Controller::DoJumptoR (18D458): the hero steps on the porter at the right pipe
void Sc29Controller::doJumptoR() {
	warnOnce("CBaseSettings::SetSaving (the saves are not blocked during the arcade, CSc29Controller)");
	_scene->_motionController->deactivate();
	getGameLoaderInteractionController()->disable();
	if (!_scene->runQueue(QU_SC29_MANTO_R, 2))
		warning("sc29::DoJumptoR: m_scene->RunQueue() returned false!");
	_manIsRiding = true;
	_scrollingDisabled = false;
}

// CSc29Controller::CountLoopBeardeds (18D4DC)
void Sc29Controller::countLoopBeardeds(uint32 elapsed) {
	for (uint i = 0; i < _bearders.size(); i++) {
		if (!_bearders[i]._walking) {
			if (_arcadeIsOn && (uint)_bearders[i]._counter > 0x9BA) {
				if (random31() > 0x3FFFFFFF && _manX > 700.0f && _manX < 1100.0f) {
					MessageQueue *queue = new MessageQueue(_scene->findMessageQueue(QU_SC29_BRD1), 0, 0);
					setParamX(queue->getCommandByIndex(0), _manX + 350.0f);
					setObjectCopy(queue, _bearders[i]._ani->_copyId);
					if (!runQueueObject(_scene, queue, nullptr, 4))
						warning("sc29::CountLoopBeardeds: m_scene->RunQueue() returned false!");
					_bearders[i]._walking = true;
					_bearders[i]._counter = 0;
				} else if (_manX > 700.0f && _manX < 1350.0f) {
					MessageQueue *queue = new MessageQueue(_scene->findMessageQueue(QU_SC29_BRD2), 0, 0);
					setParamX(queue->getCommandByIndex(0), _manX - 200.0f);
					setObjectCopy(queue, _bearders[i]._ani->_copyId);
					if (!runQueueObject(_scene, queue, nullptr, 4))
						warning("sc29::CountLoopBeardeds: m_scene->RunQueue() returned false!");
					_bearders[i]._walking = true;
					_bearders[i]._counter = 0;
				}
			}
			_bearders[i]._counter += elapsed;
			continue;
		}

		AniObject *ani = _bearders[i]._ani;
		const Common::Point center = ani->getCenter();
		float x = center.x;
		const float y = center.y;
		if (!ani->_movement && ani->_statics->_staticsId == ST_BRDCMN_RIGHT) {
			x = x - (float)elapsed * 0.092f;
			if ((x - _manX) < 100.0f || !_arcadeIsOn) {
				MessageQueue *queue = new MessageQueue(_scene->findMessageQueue(QU_SC29_BRDOUT1), 0, 0);
				setObjectCopy(queue, _bearders[i]._ani->_copyId);
				if (!runQueueObject(_scene, queue, nullptr, 4))
					warning("sc29::CountLoopBeardeds: m_scene->RunQueue() returned false!");
				_bearders[i]._walking = false;
				_bearders[i]._counter = 0;
			}
		}
		if (!_bearders[i]._ani->_movement && _bearders[i]._ani->_statics->_staticsId == ST_BRDCMN_GOR)
			_bearders[i]._ani->startMovement(MV_BRDCMN_GOR, 0, -1);
		ani = _bearders[i]._ani;
		if (ani->_movement && ani->_movement->_id == MV_BRDCMN_GOR) {
			const float manX = _manX;
			x = x - (float)elapsed * 0.048f;
			if ((manX - x) < 60.0f || (x - manX) < -260.0f || !_arcadeIsOn) {
				setStaticMirror(ani, ST_BRDCMN_RIGHT, false);
				MessageQueue *queue = new MessageQueue(_scene->findMessageQueue(QU_SC29_BRDOUT2), 0, 0);
				setObjectCopy(queue, _bearders[i]._ani->_copyId);
				if (!runQueueObject(_scene, queue, nullptr, 4))
					warning("sc29::CountLoopBeardeds: m_scene->RunQueue() returned false!");
				_bearders[i]._walking = false;
				_bearders[i]._counter = 0;
			}
		}
		_bearders[i]._ani->setCenter(Common::Point((int)x, (int)y));
	}
}

// CSc29Controller::CalcScore (18D90C)
void Sc29Controller::calcScore() {
	g_ngi->arcadeInterface().setCounter((int)(((_manX - 497.0f) * 7.0f) / 813.0f));
}

// CSc29Controller::CanShowHelp (18D948): not while the arcade interface is shown
bool Sc29Controller::canShowHelp() {
	if (!controllerRunsSceneLogic())
		return FPController::canShowHelp();
	return g_ngi->arcadeInterface().getState() == ArcadeInterface::kHidden;
}

// CSc29Controller::DoJumptoL (18D958)
void Sc29Controller::doJumptoL() {
	warnOnce("CBaseSettings::SetSaving (the saves are not blocked during the arcade, CSc29Controller)");
	_scene->_motionController->deactivate();
	getGameLoaderInteractionController()->disable();
	if (!_scene->runQueue(QU_SC29_MANTO_L, 2))
		warning("sc29::DoJumptoL: m_scene->RunQueue() returned false!");
	_arcadeIsOn = true;
	if (g_ngi->getStateId(sO_LeftPipe_29) != g_ngi->getStateValue(sO_LeftPipe_29, sO_IsOpened)) {
		warnOnce("CHintManager::ShowHint, SetHideCondition (CSc29Controller::DoJumptoL)");
		// CFPController::FlurryArcadeStart (the analytics event of the start of the arcade) is not ported
		if (g_ngi->arcadeInterface().getState() == ArcadeInterface::kHidden) {
			g_ngi->arcadeInterface().init(155.0f, -100.0f, 64.0f, 0.0f, 7, 0, true);
			g_ngi->arcadeInterface().scrollIn();
		}
	}
}

// CSc29Controller::TryEscapeShooters (18DAC0)
void Sc29Controller::tryEscapeShooters() {
	if (!_shooter1->_movement && !_shooter2->_movement && _shooter1->_statics->_staticsId == ST_STR1_RIGHT) {
		_shootCountdown = 0;
		setStaticMirror(_shooter1, ST_STR1_STAND, false);
		setStaticMirror(_shooter2, ST_STR2_STAND, false);
		_scene->runQueue(QU_SC29_ESCAPE, 2);
		_ass->_flags &= ~4;
		g_ngi->arcadeInterface().scrollOut();
		warnOnce("CAchievementsManager::AddActivatingCounter ACHIEVEMENT_ARCADE_29 (CSc29Controller::TryEscapeShooters)");
		// CFPController::FlurryArcadeEnd is not ported
	}
	g_ngi->_taskManager->deactivateTask("FIND_EXIT_PORTER_SC29");
}

// CSc29Controller::UpdateManPosition (18DBE4)
void Sc29Controller::updateManPosition(uint32 elapsed) {
	if (_arcadeIsOn) {
		_manX = _manX + (float)elapsed * _manSpeed;
		hero()->setCenter(Common::Point((int)_manX, (int)_manY));
		if (_manX > 1310.0f)
			tryEscapeShooters();
		calcScore();
	} else if (_manIsRiding) {
		_manX = _manX - (float)elapsed * 0.092f;
		hero()->setCenter(Common::Point((int)_manX, (int)_manY));
	}
}

// CSc29Controller::OnClickPorter (18DC78): MSG_SC29_PORTER_CLICK comes back here
void Sc29Controller::onClickPorter() {
	const float heroX = _manX;
	const Common::Point porterCenter = _porter->getCenter();
	AniObject *man = hero();
	if (heroX <= (float)porterCenter.x) {
		Common::Point center = man->getCenter();
		_manX = center.x;
		_manY = center.y;
		if (fabsf(351.0f - _manX) <= 3.0f && fabsf(443.0f - _manY) <= 3.0f) {
			if (!man->_movement && man->_statics->_staticsId == ST_MAN_RIGHT && !(man->_flags & 8)) {
				doJumptoL();
				return;
			}
		}
		if (_manX != 351.0f || _manY != 443.0f) {
			MessageQueue *queue = mctlStartMove(351, 443, true, ST_MAN_RIGHT, false);
			if (queue)
				queue->addCommandToEnd(messageCommand("MSG_SC29_PORTER_CLICK"));
		}
	} else {
		Common::Point center = man->getCenter();
		_manX = center.x;
		_manY = center.y;
		if (fabsf(1582.0f - _manX) <= 3.0f && fabsf(445.0f - _manY) <= 3.0f) {
			if (!man->_movement && man->_statics->_staticsId == ST_MAN_RIGHT && (man->_flags & 8)) {
				doJumptoR();
				return;
			}
		}
		if (_manX != 1582.0f || _manY != 445.0f) {
			MessageQueue *queue = mctlStartMove(1582, 445, true, ST_MAN_RIGHT, true);
			if (queue)
				queue->addCommandToEnd(messageCommand("MSG_SC29_PORTER_CLICK"));
		}
	}
}

// CSc29Controller::DoHitMan (18DEA8)
void Sc29Controller::doHitMan() {
	AniObject *man = hero();
	_manIsHit = true;
	moveToStatic(man, ST_MAN29_RUNR);
	man->setCenter(Common::Point((int)_manX, (int)_manY));

	MakeQueueStruct make;
	make.ani = man;
	make.staticsId2 = ST_MAN29_SITR;
	make.movementId = MV_MAN29_HIT;
	make.cycleCount = 1; // 1.0f in the original structure
	make.x1 = _manX <= 638.0f ? 351 : 0;
	make.y1 = 443;
	make.destZ = 10;
	make.flags = _manX <= 638.0f ? 70 : 68;
	calcScore();
	MessageQueue *queue = g_ngi->_aniHandler->makeRunQueue(&make);
	if (queue) {
		if (_manX <= 638.0f) {
			// the analytics events (lose_count_ANI_PORTER ...) and FlurryArcadeClean are not ported
			g_ngi->arcadeInterface().scrollOut();
			warnOnce("CAchievementsManager::BlockActivatingCounter ACHIEVEMENT_ARCADE_29 (CSc29Controller::DoHitMan)");
			queue->addCommandToEnd(movementCommand(man, MV_MAN29_STANDUP_NORM));
			queue->addCommandToEnd(messageCommand("MSG_SC29_STOPRIDE"));
			_manIsRiding = false;
			_arcadeIsOn = false;
			_reachedFarRight = false;
			_rideBackEnabled = false;
			warnOnce("CBaseSettings::SetSaving (the saves are not blocked during the arcade, CSc29Controller)");
		} else {
			queue->addCommandToEnd(movementCommand(man, MV_MAN29_STANDUP));
		}
		queue->addCommandToEnd(messageCommand("MSG_SC29_STOP_HITQUEUE"));
		runQueueObject(_scene, queue, man, 2);
		_hitQueue = queue;
	}
}

// CSc29Controller::RemoveCopies (18E290)
void Sc29Controller::removeCopies() {
	for (Common::List<AniObject *>::iterator it = _greenBalls.begin(); it != _greenBalls.end(); ++it) {
		_scene->removeAni(*it);
		delete *it;
	}
	_greenBalls.clear();
	for (uint i = 0; i < _flyingGreenBalls.size(); i++) {
		_scene->removeAni(_flyingGreenBalls[i]);
		delete _flyingGreenBalls[i];
	}
	_flyingGreenBalls.clear();
	for (Common::List<AniObject *>::iterator it = _redBalls.begin(); it != _redBalls.end(); ++it) {
		_scene->removeAni(*it);
		delete *it;
	}
	_redBalls.clear();
	for (uint i = 0; i < _flyingRedBalls.size(); i++) {
		_scene->removeAni(_flyingRedBalls[i]);
		delete _flyingRedBalls[i];
	}
	_flyingRedBalls.clear();
	for (uint i = 0; i < _bearders.size(); i++) {
		_scene->removeAni(_bearders[i]._ani);
		delete _bearders[i]._ani;
	}
	_bearders.clear();
}

// CSc29Controller::DoWinArcadeNow (18E5C8)
void Sc29Controller::doWinArcadeNow() {
	if (_shooter2->_flags & 4) {
		_shootCountdown = 0;
		setStaticMirror(_shooter1, ST_STR1_STAND, false);
		setStaticMirror(_shooter2, ST_STR2_STAND, false);
		_shooter2->_flags &= ~4;
		while (!_flyingGreenBalls.empty()) {
			AniObject *ball = _flyingGreenBalls[0];
			_flyingGreenBalls.remove_at(0);
			ball->_flags &= ~4;
			_greenBalls.push_back(ball);
		}
		while (!_flyingRedBalls.empty()) {
			AniObject *ball = _flyingRedBalls[0];
			_flyingRedBalls.remove_at(0);
			ball->_flags &= ~4;
			_redBalls.push_back(ball);
		}
		_ass->_flags &= ~4;
		_scene->runQueue(QU_SC29_ESCAPE, 2);
	}
	_manSpeed = _manSpeed * 4.0f;
	g_ngi->setState(sO_LeftPipe_29, g_ngi->getStateValue(sO_LeftPipe_29, sO_IsOpened));
	g_ngi->_exitManager->setExitState(PIC_SC29_LTRUBA, 1);
}

// CSc29Controller::SkipArcade (18E700): the skip button of the arcade interface
void Sc29Controller::skipArcade() {
	if (!controllerRunsSceneLogic()) {
		FPController::skipArcade();
		return;
	}
	g_ngi->arcadeInterface().scrollOut();
	doWinArcadeNow();
	// CFPController::FlurryArcadeSkip (the analytics event) is not ported
}

// CSc29Controller::UpdateShellFlight (18E740)
void Sc29Controller::updateShellFlight(uint32 elapsed) {
	for (int i = 0; i < (int)_flyingGreenBalls.size(); i++) {
		AniObject *ball = _flyingGreenBalls[i];
		const Common::Point center = ball->getCenter();
		float x = (float)center.x - (float)elapsed * _greenSpeed;
		const float y = center.y;
		if (x < 186.0f) {
			_greenBalls.push_back(ball);
			ball->_flags &= ~4;
			hitAssGreen();
			_flyingGreenBalls.remove_at(i);
			--i;
			// CFlurryEventManager (total_moves_ANI_PORTER, first_move_ANI_PORTER) is not ported
			continue;
		}
		if (hitsManGreen(ball, (int)x)) {
			_greenBalls.push_back(ball);
			doHitMan();
			g_ngi->playSound(SND_29_014, 0);
			ball->startMovement(MV_SHG_HITMAN, 0, -1);
			_hitBall = ball->_id;
			_flyingGreenBalls.remove_at(i);
			--i;
			// CFlurryEventManager (total_moves, first_move, failcount_ANI_PORTER) is not ported
			continue;
		}
		ball->setCenter(Common::Point((int)x, (int)y));
	}
	for (int j = 0; j < (int)_flyingRedBalls.size(); j++) {
		AniObject *ball = _flyingRedBalls[j];
		const Common::Point center = ball->getCenter();
		float x = (float)center.x - (float)elapsed * _redSpeed;
		const float y = center.y;
		if (x < 147.0f) {
			// CFlurryEventManager (total_moves_ANI_PORTER, first_move_ANI_PORTER) is not ported
			_redBalls.push_back(ball);
			ball->_flags &= ~4;
			hitAssRed();
			_flyingRedBalls.remove_at(j);
			--j;
			continue;
		}
		if (hitsManRed(ball, (int)x)) {
			// CFlurryEventManager (total_moves, first_move, failcount_ANI_PORTER) is not ported
			_redBalls.push_back(ball);
			doHitMan();
			g_ngi->playSound(SND_29_027, 0);
			ball->startMovement(MV_SHR_HITMAN, 0, -1);
			_hitBall = ball->_id;
			_flyingRedBalls.remove_at(j);
			--j;
			continue;
		}
		ball->setCenter(Common::Point((int)x, (int)y));
	}
}

// CSc29Controller::DoShootGreen (18EB64): the first free green shell flies from the first shooter
void Sc29Controller::doShootGreen() {
	if (!_greenBalls.empty()) {
		const Common::Point center = _shooter1->getCenter();
		const float x = center.x - 113.0f;
		const float y = center.y - 48.0f;
		AniObject *ball = _greenBalls.front();
		_greenBalls.pop_front();
		setStaticMirror(ball, ST_SHG_NORM, false);
		ball->_flags |= 4;
		ball->setCenter(Common::Point((int)x, (int)y));
		_flyingGreenBalls.push_back(ball);
	}
}

// CSc29Controller::DoShootRed (18EBF0): the first free red shell flies from the second shooter
void Sc29Controller::doShootRed() {
	if (!_redBalls.empty()) {
		const Common::Point center = _shooter2->getCenter();
		const float x = center.x - 101.0f;
		const float y = center.y - 14.0f;
		AniObject *ball = _redBalls.front();
		_redBalls.pop_front();
		setStaticMirror(ball, ST_SHR_NORM, false);
		ball->_flags |= 4;
		ball->setCenter(Common::Point((int)x, (int)y));
		_flyingRedBalls.push_back(ball);
	}
}

// CSc29Controller::ReadSettingsXml (18EC7C): "redSpeed" in the file, "redspeed" in code (default)
void Sc29Controller::readSettingsXml() {
	Common::ScopedPtr<XmlNode> document(loadXmlDocument("data/sc_29_settings.xml"));
	if (document) {
		const XmlNode &settings = document->child("SETTINGS");
		const XmlNode &man = settings.child("MAN");
		const XmlNode &shoot = settings.child("SHOOT");
		_manSpeed = man.attrFloat("speed", 0.024f);
		_shootDelayMin = shoot.attrFloat("delayMin", 2.075f) * 1000.0f;
		_shootDelayMax = shoot.attrFloat("delayMax", 6.225f) * 1000.0f;
		_greenSpeed = shoot.attrFloat("greenSpeed", 0.36f);
		_redSpeed = shoot.attrFloat("redspeed", 0.36f);
	}
}

// CSc29Controller::OnShow (18EDDC)
void Sc29Controller::onShow() {
	FPController::onShow();
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
	if (!controllerRunsSceneLogic())
		return;

	if (!g_ngi->_taskManager->isSceneVisited(_scene->_sceneId))
		g_ngi->_taskManager->activateTask("FIND_EXIT_PORTER_SC29");
	g_ngi->_taskManager->visitScene(_scene->_sceneId);
	_manSpeed = 0.024f;
	_shootDelayMin = 2075.0f;
	_shootDelayMax = 6225.0f;
	_greenSpeed = 0.36f;
	_redSpeed = 0.36f;
	readSettingsXml();
	_porter = _scene->findAniObjectById(ANI_PORTER, 0);
	_shooter1 = _scene->findAniObjectById(ANI_SHOOTER1, 0);
	_shooter2 = _scene->findAniObjectById(ANI_SHOOTER2, 0);
	_ass = _scene->findAniObjectById(ANI_ASS, 0);
	if (!_arrowUp)
		_arrowUp = _scene->_guiManager->getElement("BTN_ARROW_UP");
	if (_arrowUp->_visible)
		_arrowUp->hide();
	if (!_arrowDown)
		_arrowDown = _scene->_guiManager->getElement("BTN_ARROW_DOWN");
	if (_arrowDown->_visible)
		_arrowDown->hide();

	_greenBalls.clear();
	_flyingGreenBalls.clear();
	AniObject *green = _scene->findAniObjectById(ANI_SHELL_GREEN, 0);
	for (int i = 3; i != 0; --i) {
		AniObject *copy = new AniObject(green);
		_scene->addAni(copy, true);
		_greenBalls.push_back(copy);
	}
	_redBalls.clear();
	_flyingRedBalls.clear();
	AniObject *red = _scene->findAniObjectById(ANI_SHELL_RED, 0);
	for (int i = 3; i != 0; --i) {
		AniObject *copy = new AniObject(red);
		_scene->addAni(copy, true);
		_redBalls.push_back(copy);
	}
	_bearders.clear();
	AniObject *bearded = g_ngi->findScene(SC_COMMON)->findAniObjectById(ANI_BEARDED_CMN, 0);
	AniObject *copy = new AniObject(bearded);
	setStaticMirror(copy, ST_BRDCMN_EMPTY, false);
	_scene->addAni(copy, true);
	Bearded entry;
	entry._ani = copy;
	_bearders.push_back(entry);

	_manIsRiding = false;
	_arcadeIsOn = false;
	_reachedFarRight = false;
	_rideBackEnabled = false;
	_shootCountdown = 0;
	_shootDelay = (int)_shootDelayMax;
	_manIsHit = false;
	_scrollingDisabled = false;
	_scrollSpeed = 0;
	_hitBall = 0;
	_hitQueue = nullptr;
}

// CSc29Controller::OnHide (18F0C8)
void Sc29Controller::onHide() {
	if (controllerRunsSceneLogic()) {
		warnOnce("CBaseSettings::SetSaving (the saves are not blocked during the arcade, CSc29Controller)");
		// the analytics event of a lost arcade is not ported
		removeCopies();
		warnOnce("CHintManager::HideHint (CSc29Controller)");
	}
	FPController::onHide();
}

// CSc29Controller::OnKeyUp (18F234): cheat keys, W wins the arcade, Q skips it
void Sc29Controller::onKeyUp(uint32 key) {
	FPController::onKeyUp(key);
	if (!controllerRunsSceneLogic())
		return;
	if (key == 87) {
		if (_reachedFarRight)
			doWinArcadeNow();
	} else if (key == 81) {
		skipArcade();
	}
}

// CSc29Controller::GetCursorType (18F264)
int Sc29Controller::getCursorType(float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::getCursorType(x, y);
	if (g_ngi->_inputController->isObjectHit(ANI_PORTER))
		return 1;
	if (g_ngi->_inputController->isObjectHit(PIC_SC29_LTRUBA))
		return 3;
	return FPController::getCursorType(x, y);
}

// CSc29Controller::OnUpdate (18F2A4)
void Sc29Controller::onUpdate(uint32 elapsed) {
	if (!controllerRunsSceneLogic()) {
		FPController::onUpdate(elapsed);
		return;
	}
	FPController::onUpdate(elapsed);
	// with a dialog over the scene and the hit queue running, the hero gives the position
	if (g_ngi->_sceneStack.size() > 1) {
		if (_hitQueue && isQueueRunning(_hitQueue)) {
			const Common::Point center = hero()->getCenter();
			_manX = center.x;
			_manY = center.y;
		}
	}
	updateShellFlight(elapsed);
	updateButtons(elapsed);
	if (!_porter->_movement)
		_porter->startMovement(MV_PTR_MOVEFAST, 0, -1);
	if (_manIsRiding)
		updateManRide();
	else if (_arcadeIsOn && !hero()->_movement)
		updateManRideRight();
	if (_reachedFarRight)
		updateManPosition(elapsed);
	else if (_rideBackEnabled)
		updateManRideback(elapsed);
	_shootCountdown = elapsed + _shootCountdown;
	if (_shootCountdown > _shootDelay)
		tryShoot();
	countLoopBeardeds(elapsed);
}

// CSc29Controller::OnMouseLKeyDown (18F38C)
bool Sc29Controller::onMouseLKeyDown(uint32 id, float x, float y) {
	return FPController::onMouseLKeyDown(id, x, y);
}

// CSc29Controller::OnMouseLKeyUp (18F394)
bool Sc29Controller::onMouseLKeyUp(uint32 id, float x, float y) {
	const bool result = FPController::onMouseLKeyUp(id, x, y);
	if (!controllerRunsSceneLogic())
		return result;
	if (!result && !_manIsRiding && !_arcadeIsOn && _porter->hit((int)x, (int)y))
		onClickPorter();
	return result;
}

// CSc29Controller::OnMouseRKeyUp (18F3DE)
bool Sc29Controller::onMouseRKeyUp(uint32 id, float x, float y) {
	return FPController::onMouseRKeyUp(id, x, y);
}

// CSc29Controller::OnMessage (18F3E8): the first message is tested alone, also goes to the base
void Sc29Controller::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	if (!controllerRunsSceneLogic()) {
		FPController::onMessage(message, param, queue);
		return;
	}
	if (message == "MSG_SC29_ENABLEPORTER") {
		_reachedFarRight = true;
		_rideBackEnabled = false;
		_manIsHit = false;
	}
	if (message == "MSG_SC29_DISABLEPORTER") {
		_reachedFarRight = false;
	} else if (message == "MSG_SC29_ENABLERIDEBACK") {
		_rideBackEnabled = true;
		_reachedFarRight = false;
	} else if (message == "MSG_SC29_DISABLERIDEBACK") {
		_rideBackEnabled = false;
	} else if (message == "MSG_SC29_STOPRIDE") {
		_manIsRiding = false;
		_arcadeIsOn = false;
		_reachedFarRight = false;
		_rideBackEnabled = false;
		_scene->_motionController->activate();
		getGameLoaderInteractionController()->enable();
		warnOnce("CHintManager::HideHint (CSc29Controller)");
		warnOnce("CBaseSettings::SetSaving (the saves are not blocked during the arcade, CSc29Controller)");
	} else if (message == "MSG_SC29_SHOOTGREEN") {
		doShootGreen();
	} else if (message == "MSG_SC29_SHOOTRED") {
		doShootRed();
	} else if (message == "MSG_SC29_SHOWLASTGREEN") {
		if (!_greenBalls.empty()) {
			AniObject *ball = _greenBalls.back();
			ball->_flags |= 4;
			ball->startMovement(MV_SHG_HITASS, 0, -1);
		}
	} else if (message == "MSG_SC29_SHOWLASTRED") {
		// the original tests the green list but takes the last red one (reads garbage if it is empty)
		if (!_greenBalls.empty()) {
			if (_redBalls.empty()) {
				warning("STUB/untested: CSc29Controller::OnMessage MSG_SC29_SHOWLASTRED with no red shell (the original reads the sentinel of the list)");
			} else {
				AniObject *ball = _redBalls.back();
				ball->_flags |= 4;
				ball->startMovement(MV_SHR_HITASS, 0, -1);
			}
		}
	} else if (message == "MSG_SC29_LAUGH") {
		if (_hitBall == ANI_SHELL_GREEN)
			g_ngi->playSound(SND_29_028, 0);
		else
			g_ngi->playSound(SND_29_029, 0);
	} else if (message == "MSG_CMN_WINARCADE") {
		doWinArcadeNow();
	} else if (message == "MSG_SC29_PORTER_CLICK") {
		onClickPorter();
	} else if (message == "MSG_SC29_STOP_HITQUEUE") {
		_hitQueue = nullptr;
	} else if (message == "MSG_SC29_ENDARCADE") {
		g_ngi->setState(sO_LeftPipe_29, g_ngi->getStateValue(sO_LeftPipe_29, sO_IsOpened));
		g_ngi->_exitManager->setExitState(PIC_SC29_LTRUBA, 1);
	} else {
		FPController::onMessage(message, param, queue);
	}
}

// CSc29Controller::OnGuiEvent (18F6CC): the arrow buttons jump and bend while the arcade runs
void Sc29Controller::onGuiEvent(const Common::String &id, const Common::String &event) {
	FPController::onGuiEvent(id, event);
	if (!controllerRunsSceneLogic())
		return;
	if (event == "press") {
		if (id == "BTN_ARROW_UP") {
			if (_arcadeIsOn)
				doJump();
		} else if (id == "BTN_ARROW_DOWN") {
			if (_arcadeIsOn)
				doBend();
		}
	}
}

// CSc29Controller::UpdateScroll (18F770)
void Sc29Controller::updateScroll() {
	if (!controllerRunsSceneLogic()) {
		FPController::updateScroll();
		return;
	}
	if (_arcadeIsOn) {
		const float cameraX = (float)_scene->_x;
		const float right = cameraX + (float)g_ngi->gameWidth(); // CRender +36
		if (_manX > right - 500.0f)
			_targetX = (right - 350.0f) - _manX;
		if (_manX < cameraX + 100.0f)
			_targetX = (_manX - cameraX) - 100.0f;
		FPController::limitScroll();
		testScroll();
	} else if (_follow) {
		if (_manIsRiding) {
			defaultScroll();
			testScroll();
		} else {
			FPController::updateScroll();
		}
	}
	const Common::Point center = hero()->getCenter();
	_manX = center.x;
	_manY = center.y;
}

// CSc29Controller::OnRender (18F834): the arcade interface over the scene while it is not hidden
void Sc29Controller::onRender(Common::Point scroll) {
	FPController::onRender(scroll);
	if (g_ngi->arcadeInterface().getState() != ArcadeInterface::kHidden)
		g_ngi->arcadeInterface().render();
}

} // End of namespace NGI
