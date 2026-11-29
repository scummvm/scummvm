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

#include "common/formats/xmlparser.h"
#include "common/hash-str.h"
#include "common/hashmap.h"

#include "ngi/ngi.h"
#include "ngi/behavior.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/input.h"
#include "ngi/interaction.h"
#include "ngi/messages.h"
#include "ngi/motion.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/fullpipe/arcadeinterface.h"
#include "ngi/fullpipe/chaptermanager.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/lift.h"
#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/sc06controller.h"
#include "ngi/fullpipe/taskmanager.h"
#include "ngi/fullpipe/tutorialmanager.h"

namespace NGI {

namespace {

// Android obj.h ST_LBN_3N: the pushed-in normal statics of the button of the third floor (constants.h has the number of the Windows game, 2759)
const int kLiftButton3 = 23076;

void warnOnce(const char *what) {
	static Common::HashMap<Common::String, bool> reported;
	if (!reported.contains(what)) {
		reported[what] = true;
		warning("STUB/untested: %s", what);
	}
}

// CBaseSettings::SetSaving (CGame +112): the saves are blocked while the arcade runs
void setSaving(bool) {
	warnOnce("CBaseSettings::SetSaving (CSc06Controller: the saves are not blocked during the arcade)");
}

// CHintManager::ShowHint / HideHint / SetHideCondition (the hint glow of the arcade)
void hintManager(const char *what) {
	warnOnce(what);
}

// CAniObject::GetCurFrame (F112C): the frame of the movement, -1 when there is none
int getCurFrame(const AniObject *ani) {
	return ani->_movement ? ani->_movement->_curFrame : -1;
}

// CAniObject::SetCurFrame (F0C76): the movement goes to the frame, when there is one. The flag (a3, CMovement +63: the timer of the phase goes on) is not modelled.
void setCurFrame(AniObject *ani, int frame, bool keepPhaseTimer) {
	if (!ani->_movement)
		return;
	if (keepPhaseTimer)
		warnOnce("CAniObject::SetCurFrame: the flag CMovement +63 (the phase timer goes on) is not modelled");
	ani->_movement->setCurFrame(frame);
}

// the +164 of the object: the statics that it is in
int getStaticsId(const AniObject *ani) {
	return ani->_statics ? ani->_statics->_staticsId : 0;
}

// CFPController::HideAction (1490B0): the copies of the object from `copy` on lose their movement and are hidden, up to the first copy that does not exist
void hideAction(Scene *scene, int id, int copy) {
	AniObject *ani;
	do {
		ani = scene->findAniObjectById(id, copy);
		if (ani) {
			ani->stopMovement();
			ani->_flags &= ~4;
		}
		++copy;
	} while (ani);
}

// CCommand::CCommand(kind, wait) as the XML loader of the scenes leaves it
Command *newCommand(int kind, bool wait) {
	Command *command = new Command();
	command->_cmd = kind;
	command->_wait = wait;
	command->_excFlags = 2;
	return command;
}

// START_MOVEMENT with the parameters aniId and moveId
Command *movementCommand(int aniId, int movementId) {
	Command *command = newCommand(kCmdStartMovement, true);
	command->_parentId = aniId;
	command->_messageNum = movementId;
	command->_args["aniId"] = Common::String::format("%d", aniId);
	command->_args["moveId"] = Common::String::format("%d", movementId);
	return command;
}

// PAUSE with the parameter delay
Command *pauseCommand(int delay) {
	Command *command = newCommand(kCmdPause, true);
	command->_messageNum = delay;
	command->_args["delay"] = Common::String::format("%d", delay);
	return command;
}

// QUEUE with the parameter id and, when given, interupt
Command *queueCommand(int queueId, const char *name, const char *interrupt) {
	Command *command = newCommand(kCmdQueue, true);
	command->_messageNum = queueId;
	command->_args["id"] = name;
	if (interrupt)
		command->_args["interupt"] = interrupt;
	return command;
}

// MESSAGE with the parameter msg (waiting for nothing)
Command *messageCommand(const char *name) {
	uint32 id = 0;
	Command *command = newCommand(kCmdMessage, false);
	command->_messageName = name;
	command->_args["msg"] = name;
	if (g_ngi->_gameProject->_objectIds.findId(name, id))
		command->_messageNum = id;
	return command;
}

// CScene::RunQueueWithAni (1228AE) for a queue that was built here: the object gets the queue and it runs with the interrupt state (CMessageQueue::Run)
void runQueueWithAni(MessageQueue *queue, AniObject *ani, int interruptState) {
	if (interruptState != 4)
		queue->_interruptState = interruptState;
	if (!queue->run(ani))
		delete queue;
}

// CMessageQueue copy ctor + SetObjectCopy + CScene::RunQueue(queue, 4, 0), for this ball copy
void runQueueForCopy(Scene *scene, int queueId, int copyId) {
	MessageQueue *queue = scene->findMessageQueue(queueId);
	if (!queue)
		return;
	MessageQueue *copy = new MessageQueue(queue, 0, 0);
	copy->_scene = scene;
	copy->setObjectCopy(-1, copyId);
	if (!copy->run(nullptr))
		delete copy;
}

// the original runs the scene's queue itself (-1 before its first command); we run copies
int getCurCommandNum(const MessageQueue *queue) {
	warnOnce("CMessageQueue::GetCurCommandNum of a queue of the scene (the engine runs copies of the queues, the template never runs)");
	return -1;
}

// CInteractionController::FindInteraction(name) and CMessageQueue +56 of its queue (the number of the command that runs, -1 before the interaction starts):
// the engine has no interactions by name and runs copies of their queues
int getInteractionCurCommandNum(const char *name) {
	warnOnce("CSc06Controller::OnMessage MSG_BREAK_GRIT: CInteractionController::FindInteraction by name (INT_277, INT_229) and the command number of its queue");
	return -1;
}

// sc_6_settings.xml (CSc06Controller::ReadSettingsXml)
class Scene06SettingsParser : public Common::XMLParser {
public:
	int _numDrops = 15;
	int _numDropsToWin = 5;
	int _momJumpN1 = -3;
	int _momJumpN2 = 4;
	float _momJumpDelay = 2.0f;

private:
	CUSTOM_XML_PARSER(Scene06SettingsParser) {
		XML_KEY(SETTINGS)
			XML_KEY(DROPS)
				XML_PROP(numDrops, false)
				XML_PROP(numDropsToWin, false)
			KEY_END()
			XML_KEY(MOM)
				XML_PROP(momJumpN1, false)
				XML_PROP(momJumpN2, false)
				XML_PROP(momJumpDelay, false)
			KEY_END()
		KEY_END()
	} PARSER_END()

	bool parserCallback_SETTINGS(ParserNode *) {
		return true;
	}

	bool parserCallback_DROPS(ParserNode *node) {
		_numDrops = atoi(node->values.getValOrDefault("numDrops", "15").c_str());
		_numDropsToWin = atoi(node->values.getValOrDefault("numDropsToWin", "5").c_str());
		return true;
	}

	bool parserCallback_MOM(ParserNode *node) {
		_momJumpN1 = atoi(node->values.getValOrDefault("momJumpN1", "-3").c_str());
		_momJumpN2 = atoi(node->values.getValOrDefault("momJumpN2", "4").c_str());
		_momJumpDelay = (float)atof(node->values.getValOrDefault("momJumpDelay", "2.0").c_str());
		return true;
	}
};

} // End of anonymous namespace

// CSc06Controller::CSc06Controller (16AD28): Mumsy's catch region is 100 x 70
Sc06Controller::Sc06Controller(int sceneId) : FPController(sceneId), _tutorial("PREV_ARCADE_TUTORIAL_06") {
	_region.createRectRgn(0.0f, 0.0f, 100.0f, 70.0f);
}

// CSc06Controller::CleanXml (16AC7C)
void Sc06Controller::cleanXml() {
	_tutorial = "PREV_ARCADE_TUTORIAL_06";
}

// CSc06Controller::CanSwipeMan (16AC3C): not while the hero holds a ball in the arcade
bool Sc06Controller::canSwipeMan(float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::canSwipeMan(x, y);
	if (_arcadeRunning)
		return !_holdingBall;
	return true;
}

// CSc06Controller::OnRemoveCopies (16AC58)
void Sc06Controller::onRemoveCopies() {
	_liquidCopy = nullptr;
}

// CSc06Controller::CanShowHelp (16AC60)
bool Sc06Controller::canShowHelp() {
	if (!controllerRunsSceneLogic())
		return FPController::canShowHelp();
	if (_arcadeRunning)
		return !_holdingBall;
	return true;
}

// CSc06Controller::MoveLiquid (16AE98): fills the glass, true when full
bool Sc06Controller::moveLiquid() {
	const float fraction = (float)(_dropsShown + 1) / (float)_numDrops;

	_liquid->_windowLeft = 0.0f;
	_liquid->_windowTop = fraction;
	_liquid->_windowRight = 1.0f;
	_liquid->_windowBottom = 1.0f;
	_liquidCopy->_windowLeft = 0.0f;
	_liquidCopy->_windowTop = 0.0f;
	_liquidCopy->_windowRight = 1.0f;
	_liquidCopy->_windowBottom = 0.05f;

	// CVisibleObject::GetY, CPictureObject::GetFullSize, CVisibleObject::GetSize
	const float top = (float)_liquid->getPosition().y;
	const float height = (float)_liquid->getFullSize().y * _liquid->_scaleY;
	const float bottom = top + fraction * height;
	const float surfaceHeight = ((float)_liquidCopy->getFullSize().y * _liquidCopy->_scaleY) * (_liquidCopy->_windowBottom - _liquidCopy->_windowTop);
	_liquidCopy->setPosition(Common::Point(_liquidCopy->getPosition().x, (int)(bottom - surfaceHeight)));

	if (fraction >= 1.0f) {
		_liquid->_flags &= ~4;
		_liquidCopy->_flags &= ~4;
	}
	return fraction >= 1.0f;
}

// CSc06Controller::TryWalker (16AF40): one chance in ten while at least four balls are to come
void Sc06Controller::tryWalker() {
	if (_numDrops - _dropsShown > 3) {
		if (random31() % 10 == 0) {
			AniObject *eggie = _scene->findAniObjectById(ANI_EGGIE, 0);
			if (!eggie || !(eggie->_flags & 4)) {
				const int queueId = _eggieRight ? QU_EGG6_GOR : QU_EGG6_GOL;
				_scene->runQueue(queueId, 3);
				_walkTimer = 0;
				_eggieRight = !_eggieRight;
			}
		}
	}
}

// CSc06Controller::TryCreateNextBall (16AFAC): the pipe gives the next ball, or it is done
void Sc06Controller::tryCreateNextBall() {
	if (_dropsShown < _numDrops && _ballsCaught < _numDropsToWin) {
		_scene->runQueue(QU_SC6_DROPS3, 2);
		return;
	}
	_ballDrop->stopMovement();
	_ballDrop->setStatic(ST_BDP_NORM);
}

// CSc06Controller::DoShootBall (16AFFC): the ball starts 60 pixels up and left of the hero
void Sc06Controller::doShootBall() {
	if (!_ballInHands)
		return;
	_flyingBall = _ballInHands;
	_ballInHands = nullptr;
	_flyingBall->_flags |= 4;
	const Common::Point position = hero()->getPosition();
	const float x = (float)position.x - 60.0f;
	const float y = (float)position.y - 60.0f;
	_flyingBall->setPosition(Common::Point((int)x, (int)y));
	_flyingBall->_z = 27;
}

// CSc06Controller::StartDragMan (16B064): the hero swings his arm back
void Sc06Controller::startDragMan() {
	_manActive = true;
	_manTimer = 0;
	hero()->startMovement(MV_MAN6_THROWBALL, 0, -1);
	setCurFrame(hero(), 0, false);
	_aiming = true;
}

// CSc06Controller::DoInstHandle (16B0A8): the handle is put on (MSG_SC6_INSTHANDLE)
void Sc06Controller::doInstHandle() {
	if (!_scene->runQueue(QU_SC6_SHOWHANDLE, 4)) {
		// CLogger::WriteLog(1, ...)
		warning("sc6::DoShowHandle: m_scene->RunQueue() returned false!");
	}
	_button->setStatic(ST_BTN6_ON);
}

// CSc06Controller::OnPushButton (16B150): the button knocks the plugged handle off
void Sc06Controller::onPushButton() {
	_handle = _scene->findAniObjectById(ANI_INV_HANDLE, 0);
	if (_handle && (_handle->_flags & 4) && getStaticsId(_handle) == ST_HDL_PLUGGED)
		_scene->runQueue(QU_SC6_FALLHANDLE, 2);
}

// CSc06Controller::CheckTutorial (16B194): the arcade tutorial comes when Mumsy plays
void Sc06Controller::checkTutorial() {
	if (_tutorial == "UNDEF")
		return;
	if (g_ngi->_sceneStack.size() != 1)
		return;
	if (g_ngi->_tutorialManager->activateTutorial(_tutorial))
		return;
	const Common::String previous = _tutorial;
	if (_tutorial == "PREV_ARCADE_TUTORIAL_06") {
		if (g_ngi->getStateId(sO_BigMumsy) == g_ngi->getStateValue(sO_BigMumsy, sO_IsPlaying))
			_tutorial = "ARCADE_TUTORIAL_06";
	} else {
		_tutorial = "UNDEF";
	}
	if (previous != _tutorial)
		checkTutorial();
}

// CSc06Controller::DoUpdatePath (16B2E4): closes the exits (Mumsy away / arcade running)
void Sc06Controller::doUpdatePath() {
	MctlCompound *controller = _scene->_motionController.get();
	const bool gone = g_ngi->getStateId(sO_BigMumsy) == g_ngi->getStateValue(sO_BigMumsy, sO_IsGone);
	controller->lockLink(sO_CloseThing, !gone);
	controller->lockLink(sO_CloseThing2, _arcadeRunning);
}

// CSc06Controller::DoStartDrops (16B3A8): the arcade starts
void Sc06Controller::doStartDrops() {
	setSaving(false);
	_scene->runQueue(QU_SC6_DROPS, 4);
	_mumsy->setStatic(ST_MOM_SITS);
	g_ngi->setState(sO_BigMumsy, g_ngi->getStateValue(sO_BigMumsy, sO_IsPlaying));
	g_ngi->setState(sO_Hint_2_02, g_ngi->getStateValue(sO_Hint_2_02, sO_Enabled));
	_scene->runQueue(QU_MOM_STANDUP, 2);
	_scene->_behaviorController->getAniQueue(_mumsy->_id, QU_MOM_JUMPFW)->_delay = (int)((double)_momJumpDelay * 1000.0);
	_scene->_behaviorController->getAniQueue(_mumsy->_id, QU_MOM_JUMPBK)->_delay = (int)((double)_momJumpDelay * 1000.0);
	_arcadeRunning = true;
	_dropsShown = 0;
	_momPos = 0;
	_ballsCaught = 0;
	_ballInBag = false;
	_liquid->_flags |= 4;
	_liquidCopy->_flags |= 4;
	moveLiquid();
	doUpdatePath();
}

// CSc06Controller::OnSpinHandle (16B528): the trampoline handle sets Mumsy's state and the arrow
void Sc06Controller::onSpinHandle() {
	if (g_ngi->getStateId(sO_TummyTrampie) == g_ngi->getStateValue(sO_TummyTrampie, sO_IsEating)) {
		g_ngi->setState(sO_TummyTrampie, g_ngi->getStateValue(sO_TummyTrampie, sO_IsSleeping));
		_arrow->setStatic(ST_SC6_ARROW_4);
	} else if (g_ngi->getStateId(sO_TummyTrampie) == g_ngi->getStateValue(sO_TummyTrampie, sO_IsDrinking)) {
		g_ngi->setState(sO_TummyTrampie, g_ngi->getStateValue(sO_TummyTrampie, sO_IsScratchingBelly));
		_arrow->setStatic(ST_SC6_ARROW_2);
	} else if (g_ngi->getStateId(sO_TummyTrampie) == g_ngi->getStateValue(sO_TummyTrampie, sO_IsScratchingBelly)) {
		g_ngi->setState(sO_TummyTrampie, g_ngi->getStateValue(sO_TummyTrampie, sO_IsEating));
		_arrow->setStatic(ST_SC6_ARROW_3);
	} else if (g_ngi->getStateId(sO_TummyTrampie) == g_ngi->getStateValue(sO_TummyTrampie, sO_IsSleeping)) {
		g_ngi->setState(sO_TummyTrampie, g_ngi->getStateValue(sO_TummyTrampie, sO_IsDrinking));
		_arrow->setStatic(ST_SC6_ARROW_1);
	}

	if (g_ngi->getStateId(sO_TummyTrampie) == g_ngi->getStateValue(sO_TummyTrampie, sO_IsSleeping)) {
		if (g_ngi->getStateId(sO_TummyTrampie) != g_ngi->getStateValue(sO_TummyTrampie, sO_IsSleeping))
			return;
		g_ngi->_taskManager->deactivateTask("SLEEP_BATUTA_SC8");
		g_ngi->_taskManager->activateTask("FIND_EXIT_BATUTA_SC8");
	} else {
		g_ngi->_taskManager->activateTask("SLEEP_BATUTA_SC8");
	}
}

// CSc06Controller::DoManShoot (16B8C8): the throw strength comes from the swing frame
void Sc06Controller::doManShoot() {
	if (_ballInHands) {
		_ballSpeedX = ((float)(getCurFrame(hero()) + 4) * 0.02f) * 4.0f;
		_ballSpeedY = ((float)(getCurFrame(hero()) + 4) * 0.01f) * 5.0f;
		int frame = 11;
		if (getCurFrame(hero()) > 3)
			frame = 9;
		setCurFrame(hero(), frame, false);
	}
	_powerArrow->_flags &= ~4;
	_aimAngle = 205.0f;
	_aimScale = 0.7f;
	_powerArrow->_rotation = 3.5779249668f;
	_powerArrow->_scaleX = _aimScale;
	_powerArrow->_scaleY = 1.0f;
	_aiming = false;
	hintManager("CHintManager::SetHideCondition (CSc06Controller::DoManShoot)");
}

// CSc06Controller::GetCursorTypeTop (16B980): the cursor over Mumsy in the arcade
int Sc06Controller::getCursorTypeTop(float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::getCursorTypeTop(x, y);
	if (_arcadeRunning && g_ngi->_inputController->isObjectHit(_mumsy))
		return 0;
	return -1;
}

// CSc06Controller::ManNextFunc (16B9A8): every 83 ms; aim frame = strength (distance / 10, max 8),
// the ball flies at frame 12
void Sc06Controller::manNextFunc(uint32 elapsed) {
	const uint32 time = elapsed + _manTimer;
	if (time > 83) {
		_manTimer = time - 83;
		int frame = getCurFrame(hero());
		bool flag = _aiming;
		if (_aiming) {
			CursorController *cursor = g_ngi->_inputController;
			const float dx = cursor->_hotSceneX - (float)_dragX;
			const float dy = cursor->_hotSceneY - (float)_dragY;
			frame = (int)(sqrt((double)dx * (double)dx + (double)(dy * dy)) * 0.1);
			if (frame > 8)
				frame = 8;
			_aimAngle = ((float)frame * 2.2f) + 205.0f;
			_aimScale = ((float)frame * 0.125f) + 0.7f;
			flag = false;
		} else {
			frame = frame + 1;
			if (frame == 12) {
				doShootBall();
				_manActive = false;
				_manTimer = 0;
				flag = true;
			}
		}
		setCurFrame(hero(), frame, flag);
	} else {
		_manTimer = time;
	}
}

// CSc06Controller::OnUTrubaClick (16BAB8): runs the ladder interaction
void Sc06Controller::onUTrubaClick() {
	if (!canInterruptManQueue())
		return;
	if (_interactObjectId == PIC_SC6_LADDER)
		return;
	if (getGameLoaderInteractionController()->_enabled) {
		// CInteractionController::FindInteraction(scene, PIC_SC6_LADDER, -1) and CInteract::Run(scene)
		warnOnce("CSc06Controller::OnUTrubaClick: CInteract::Run (the interaction with the ladder PIC_SC6_LADDER is not run)");
	}
}

// CSc06Controller::DoTakeBall (16BAF8): the hero takes the ball, interaction and walking off
void Sc06Controller::doTakeBall() {
	if (_dropsShown == 1) {
		hintManager("CHintManager::ShowHint (CSc06Controller::DoTakeBall)");
		// CFPController::FlurryArcadeStart("ANI_MAMASHA"): analytics not ported
	}
	_holdingBall = true;
	_scene->_behaviorController->enableAllQueuesForAni(hero(), false);
	if (_currentBall) {
		_currentBall->_flags &= ~4;
		hero()->startMovement(MV_MAN6_TAKEBALL, 0, -1);
		_ballInHands = _currentBall;
		_currentBall = nullptr;
		_scene->_motionController->deactivate();
		getGameLoaderInteractionController()->disable();
	}
	g_ngi->setState(sO_Hint_2_02, 0);
}

// CSc06Controller::OnBallClick (16BBC4): take the ball at the pipe, else walk there first
void Sc06Controller::onBallClick() {
	if (!_currentBall || _currentBall->_movement || getStaticsId(_currentBall) != ST_NBL_NORM)
		return;

	const Common::Point center = hero()->getCenter();
	if ((fabsf(1158.0f - (float)center.x) <= 2.0f && fabsf(452.0f - (float)center.y) <= 2.0f && !hero()->_movement && getStaticsId(hero()) == ST_MAN_RIGHT &&
			(hero()->_flags & 8)) || _holdingBall) {
		doTakeBall();
		return;
	}

	MessageQueue *queue = mctlStartMove(1158, 452, true, ST_MAN_RIGHT, true);
	if (g_ngi->arcadeInterface().getState() == ArcadeInterface::kHidden) {
		g_ngi->arcadeInterface().init(450.0f, -100.0f, -64.0f, 0.0f, 5, 0, true);
		g_ngi->arcadeInterface().scrollIn();
	}
	if (queue)
		queue->addCommandToEnd(messageCommand("MSG_SC6_TAKEBALL"));
}

// CSc06Controller::DoStopArcade (16BD44): all balls given and none in the air, Mumsy leaves
void Sc06Controller::doStopArcade() {
	_scene->_behaviorController->getAniQueue(ANI_MAMASHA, QU_MOM_LOOKEMPTY)->setEnabled(true);
	_scene->_behaviorController->getAniQueue(ANI_MAMASHA, QU_MOM_OPENEYE)->setEnabled(true);
	g_ngi->arcadeInterface().scrollOut();
	_holdingBall = false;

	int takeMovement;
	switch (_ballsCaught) {
	case 1:
		takeMovement = MV_MOM_TAKE1;
		break;
	case 2:
		takeMovement = MV_MOM_TAKE2;
		break;
	case 3:
		takeMovement = MV_MOM_TAKE3;
		break;
	case 4:
		takeMovement = MV_MOM_TAKE4;
		break;
	case 5:
		takeMovement = MV_MOM_TAKE5;
		break;
	default:
		takeMovement = 0;
		break;
	}

	MessageQueue *queue = new MessageQueue(_scene, true, 1);
	queue->addCommandToEnd(pauseCommand(50));
	if (_ballsCaught < _numDropsToWin) {
		warnOnce("CAchievementsManager::BlockActivatingCounter ACHIEVEMENT_ARCADE_6 (achievements are not ported)");
		if (takeMovement != 0)
			queue->addCommandToEnd(movementCommand(ANI_MAMASHA, takeMovement));
		if (_momPos <= 0) {
			int jump = 0;
			if (_momPos != 0) {
				while (jump > _momPos) {
					queue->addCommandToEnd(movementCommand(ANI_MAMASHA, MV_MOM_JUMPFW));
					--jump;
				}
			}
		} else {
			for (int i = 0; i < _momPos; ++i)
				queue->addCommandToEnd(movementCommand(ANI_MAMASHA, MV_MOM_JUMPBK));
		}
		queue->addCommandToEnd(queueCommand(QU_MOM_SITDOWN, "QU_MOM_SITDOWN", nullptr));
		// CFlurryEventManager lose_count/game_..._lose, FlurryArcadeClean: analytics not ported
	} else {
		warnOnce("CAchievementsManager::AddActivatingCounter ACHIEVEMENT_ARCADE_6 (achievements are not ported)");
		g_ngi->setState(sO_BigMumsy, g_ngi->getStateValue(sO_BigMumsy, sO_IsGone));
		if (g_ngi->getStateId(sO_ClockAxis) == g_ngi->getStateValue(sO_ClockAxis, sO_IsNotAvailable))
			g_ngi->setState(sO_ClockAxis, g_ngi->getStateValue(sO_ClockAxis, sO_WithoutHandle));
		queue->addCommandToEnd(movementCommand(ANI_MAMASHA, takeMovement));
		if (_momPos >= -3) {
			queue->addCommandToEnd(movementCommand(ANI_MAMASHA, MV_MOM_STARTBK));
			for (int j = 0; _momPos + 2 >= j; ++j)
				queue->addCommandToEnd(movementCommand(ANI_MAMASHA, MV_MOM_CYCLEBK));
			queue->addCommandToEnd(movementCommand(ANI_MAMASHA, MV_MOM_STOPBK));
		}
		queue->addCommandToEnd(queueCommand(QU_MOM_TOLIFT, "QU_MOM_TOLIFT", "never"));
		g_ngi->setState(sO_Hint_2_03, g_ngi->getStateValue(sO_Hint_2_03, sO_Enabled));
		g_ngi->_taskManager->deactivateTask("GET_DEVICE_SC6");
		// CFPController::FlurryArcadeEnd("ANI_MAMASHA"): the analytics are not ported
	}
	_mumsy->stopMovementToPrev(false);
	runQueueWithAni(queue, _mumsy, 2);
	_scene->_behaviorController->enableAllQueuesForAni(hero(), true);
	_ballsCaught = 0;
	_arcadeRunning = false;
	_follow = nullptr;
	hintManager("CHintManager::HideHint (CSc06Controller::DoStopArcade)");
	g_ngi->setState(sO_Hint_2_02, 0);
	setSaving(true);
}

// CSc06Controller::DoShowNextBall (16C534)
void Sc06Controller::doShowNextBall() {
	if (_balls.empty())
		return;
	_currentBall = _balls.remove_at(0);
	runQueueForCopy(_scene, QU_SC6_SHOWNEXTBALL, _currentBall->_copyId);
	++_dropsShown;
}

// CSc06Controller::SkipArcade (16C5A4): skip button or Q; waits (+213) if a ball is out
void Sc06Controller::skipArcade() {
	if (!controllerRunsSceneLogic()) {
		FPController::skipArcade();
		return;
	}
	g_ngi->arcadeInterface().scrollOut();
	if (_ballsCaught == _numDropsToWin)
		return;
	if (_flyingBall) {
		_skipArcade = true;
		return;
	}
	MessageQueue *drops = _scene->findMessageQueue(QU_SC6_DROPS3);
	if (drops && getCurCommandNum(drops) != -1 && _ballInBag) {
		if (getCurCommandNum(drops) == 0) {
			// ANI_BALLDROP plays backwards: CMovement +61 set, +92 = frame count - 1 - itself
			warnOnce("CSc06Controller::SkipArcade: the movement of ANI_BALLDROP is turned back (CMovement +61, +92)");
		}
		_skipArcade = true;
		return;
	}
	if (_ballInBag) {
		_skipArcade = true;
		return;
	}
	if (_ballInHands) {
		hero()->setStatic(ST_MAN_RIGHT);
		hero()->_flags |= 8;
		_ballInHands->_flags &= ~4;
		_balls.push_back(_ballInHands);
		_ballInHands = nullptr;
	}
	_skipArcade = false;
	_scene->_behaviorController->getAniQueue(ANI_MAMASHA, QU_MOM_LOOKEMPTY)->setEnabled(true);
	_scene->_behaviorController->getAniQueue(ANI_MAMASHA, QU_MOM_OPENEYE)->setEnabled(true);
	_holdingBall = false;

	int takeMovement;
	switch (_ballsCaught) {
	case 1:
		takeMovement = MV_MOM_TAKE1;
		break;
	case 2:
		takeMovement = MV_MOM_TAKE2;
		break;
	case 3:
		takeMovement = MV_MOM_TAKE3;
		break;
	case 4:
		takeMovement = MV_MOM_TAKE4;
		break;
	case 5:
		takeMovement = MV_MOM_TAKE5;
		break;
	default:
		takeMovement = 0;
		break;
	}

	MessageQueue *queue = new MessageQueue(_scene, true, 1);
	queue->addCommandToEnd(pauseCommand(50));
	g_ngi->setState(sO_BigMumsy, g_ngi->getStateValue(sO_BigMumsy, sO_IsGone));
	if (g_ngi->getStateId(sO_ClockAxis) == g_ngi->getStateValue(sO_ClockAxis, sO_IsNotAvailable))
		g_ngi->setState(sO_ClockAxis, g_ngi->getStateValue(sO_ClockAxis, sO_WithoutHandle));
	if (takeMovement != 0)
		queue->addCommandToEnd(movementCommand(ANI_MAMASHA, takeMovement));
	if (_momPos >= -3) {
		queue->addCommandToEnd(movementCommand(ANI_MAMASHA, MV_MOM_STARTBK));
		for (int i = 0; _momPos + 2 >= i; ++i)
			queue->addCommandToEnd(movementCommand(ANI_MAMASHA, MV_MOM_CYCLEBK));
		queue->addCommandToEnd(movementCommand(ANI_MAMASHA, MV_MOM_STOPBK));
	}
	queue->addCommandToEnd(queueCommand(QU_MOM_TOLIFT, "QU_MOM_TOLIFT", "never"));
	g_ngi->setState(sO_Hint_2_03, g_ngi->getStateValue(sO_Hint_2_03, sO_Enabled));
	g_ngi->_taskManager->deactivateTask("GET_DEVICE_SC6");
	// CFPController::FlurryArcadeSkip("ANI_MAMASHA"): the analytics are not ported
	_mumsy->stopMovementToPrev(false);
	runQueueWithAni(queue, _mumsy, 2);
	_scene->_behaviorController->enableAllQueuesForAni(hero(), true);
	_ballsCaught = 0;
	_arcadeRunning = false;
	_follow = nullptr;
	hintManager("CHintManager::HideHint (CSc06Controller::SkipArcade)");
	g_ngi->setState(sO_Hint_2_02, 0);
	setSaving(true);
}

// CSc06Controller::DoTakeLastDrop (16CAB0)
void Sc06Controller::doTakeLastDrop() {
	if (_currentBall) {
		_currentBall->startMovement(MV_NBL_OUT, 0, -1);
		_balls.push_back(_currentBall);
		_currentBall = nullptr;
	}
	if (_arcadeRunning && _dropsShown < _numDrops) {
		_scene->runQueue(QU_SC6_DROPS2, 4);
		return;
	}
	_ballDrop->stopMovement();
	_ballDrop->setStatic(ST_BDP_NORM);
}

// CSc06Controller::DoFallBall (16CB38): the missed ball falls to y 475 and returns to the pool
void Sc06Controller::doFallBall() {
	_ballY = 475.0f;
	_flyingBall->setCenter(Common::Point((int)_ballX, (int)475.0f));
	runQueueForCopy(_scene, QU_SC6_FALLBALL, _flyingBall->_copyId);
	_balls.push_back(_flyingBall);
	_flyingBall = nullptr;
	if (!_skipArcade)
		tryCreateNextBall();
	tryWalker();
}

// CSc06Controller::PutBallToBag (16CBC0): finishes a running jump, then bags the ball
void Sc06Controller::putBallToBag() {
	if (!_flyingBall)
		return;
	_flyingBall->_flags &= ~4;
	_balls.push_back(_flyingBall);
	_flyingBall = nullptr;
	++_ballsCaught;
	if (!_mumsy->_movement || (uint)((_mumsy->_movement->_id) - MV_MOM_JUMPFW) > 1) {
		_mumsy->setStatic(ST_MOM_STANDS);
	} else {
		float moveX = 0.0f;
		float moveY = 0.0f;
		bool done = false;
		if (_mumsy->_movement->_id == MV_MOM_JUMPFW) {
			if (getCurFrame(_mumsy) > 5) {
				const Common::Point size = _mumsy->_movement->getCenterMovementSize(1, -1);
				moveX = (float)size.x;
				moveY = (float)size.y;
				++_momPos;
				done = true;
			}
		} else if (getCurFrame(_mumsy) > 4) {
			const Common::Point size = _mumsy->_movement->getCenterMovementSize(1, -1);
			moveX = (float)size.x;
			moveY = (float)size.y;
			--_momPos;
			done = true;
		}
		if (!done) {
			const Common::Point size = _mumsy->_movement->getCenterMovementSize(0, getCurFrame(_mumsy));
			moveX = -(float)size.x;
			moveY = -(float)size.y;
		}
		const Common::Point center = _mumsy->getCenter();
		const float x = (float)center.x + moveX;
		const float y = (float)center.y + moveY;
		_mumsy->setStatic(ST_MOM_STANDS);
		_mumsy->setCenter(Common::Point((int)x, (int)y));
	}
	_scene->runQueue(QU_MOM_PUTBALL, 2);
	_ballInBag = true;
	if (!_skipArcade)
		tryCreateNextBall();
}

// CSc06Controller::TestBallFlight (16CD14): caught in the region at Mumsy, lost below the floor
void Sc06Controller::testBallFlight() {
	if (_ballY <= 475.0f) {
		const Common::Point center = _mumsy->getCenter();
		_region.moveRegionTo((float)center.x + 20.0f, (float)center.y + 0.0f);
		if (_region.ptInRegion(_ballX, _ballY)) {
			// CFlurryEventManager first_move/total_moves: analytics not ported
			putBallToBag();
			g_ngi->arcadeInterface().incCounter();
		}
	} else {
		doFallBall();
		// CFlurryEventManager failcount/first_move/total_moves: analytics not ported
	}
}

// CSc06Controller::DoWinArcade (16CEA0): MSG_CMN_WINARCADE (and key W)
void Sc06Controller::doWinArcade() {
	g_ngi->setState(sO_BigMumsy, g_ngi->getStateValue(sO_BigMumsy, sO_IsGone));
	if (g_ngi->getStateId(sO_ClockAxis) == g_ngi->getStateValue(sO_ClockAxis, sO_IsNotAvailable))
		g_ngi->setState(sO_ClockAxis, g_ngi->getStateValue(sO_ClockAxis, sO_WithoutHandle));
	if (_arcadeRunning) {
		_manActive = false;
		_manTimer = 0;
		hero()->setStatic(ST_MAN_RIGHT);
		hero()->_flags |= 8;
		if (_spareBall) {
			_spareBall->_flags &= ~4;
			_balls.push_back(_spareBall);
			_spareBall = nullptr;
		}
		if (_flyingBall) {
			_flyingBall->_flags &= ~4;
			_balls.push_back(_flyingBall);
			_flyingBall = nullptr;
		}
		if (_ballInHands) {
			_ballInHands->_flags &= ~4;
			_balls.push_back(_ballInHands);
			_ballInHands = nullptr;
		}
		_arcadeRunning = false;
		_aiming = false;
	}
	_mumsy->_flags &= ~4;
	doUpdatePath();
	_scene->_motionController->activate();
	getGameLoaderInteractionController()->enable();
	_scene->_behaviorController->enableAllQueuesForAni(hero(), true);
	hintManager("CHintManager::HideHint (CSc06Controller::DoWinArcade)");
	g_ngi->setState(sO_Hint_2_02, 0);
	g_ngi->_taskManager->deactivateTask("GET_DEVICE_SC6");
	setSaving(true);
}

// CSc06Controller::OnSceneInit (16D0D0): objects, Mumsy's jump queues and their percents
void Sc06Controller::onSceneInit() {
	FPController::onSceneInit();
	_mumsy = _scene->findAniObjectById(ANI_MAMASHA, 0);
	_handle = _scene->findAniObjectById(ANI_INV_HANDLE, 0);
	_button = _scene->findAniObjectById(ANI_BUTTON_6, 0);
	_ballDrop = _scene->findAniObjectById(ANI_BALLDROP, 0);
	_liquid = _scene->findPictureObjectById(PIC_SC6_LIQUID, 0);
	_liquidCopy = _scene->findPictureObjectById(PIC_SC6_LIQUID, 1);
	_powerArrow = _scene->findPictureObjectById(PIC_POWER_ARROW, 0);
	_jumpFwQueue = _scene->_behaviorController->getAniQueue(_mumsy->_id, QU_MOM_JUMPFW);
	_jumpBkQueue = _scene->_behaviorController->getAniQueue(_mumsy->_id, QU_MOM_JUMPBK);
	_jumpFwPercent = _jumpFwQueue->_percent;
	_jumpBkPercent = _jumpBkQueue->_percent;
}

// CSc06Controller::ReadSettingsXml (16D17C): data/sc_6_settings.xml, values stay when unreadable
void Sc06Controller::readSettingsXml() {
	Scene06SettingsParser settings;
	if (!settings.loadFile("data/sc_6_settings.xml") || !settings.parse()) {
		warning("Could not read sc_6_settings.xml");
		return;
	}
	_numDrops = settings._numDrops;
	_numDropsToWin = settings._numDropsToWin;
	_momJumpN1 = settings._momJumpN1;
	_momJumpN2 = settings._momJumpN2;
	_momJumpDelay = settings._momJumpDelay;
}

// CSc06Controller::OnShow (16D2B4): camera margins; the rest is scene logic
void Sc06Controller::onShow() {
	FPController::onShow();
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
	if (!controllerRunsSceneLogic())
		return;

	warnOnce("CHelp::SetChapter (CSc06Controller::OnShow)");
	g_ngi->_chapterManager->setActiveChapter(2);
	if (!g_ngi->_taskManager->isSceneVisited(_scene->_sceneId)) {
		g_ngi->_chapterManager->showChapterDialog("CHAPTER_2", true);
		g_ngi->_taskManager->activateTask("GET_DEVICE_SC6");
	}
	g_ngi->_taskManager->visitScene(_scene->_sceneId);
	_arrow = _scene->findAniObjectById(ANI_SC6_ARROW, 0);
	_arrow->_objectFlags |= 8;
	_numDrops = 15;
	_numDropsToWin = 5;
	_momJumpN1 = -3;
	_momJumpN2 = 4;
	_momJumpDelay = 2.0f;
	readSettingsXml();
	_holdingBall = false;
	_aimAngle = 205.0f;
	_aimScale = 0.7f;
	_powerArrow->_rotation = 3.5779249668f;
	_powerArrow->_scaleX = _aimScale;
	_powerArrow->_scaleY = 1.0f;
	_powerArrow->setPosition(Common::Point(980, 390));
	const Common::Point arrowCenter = _powerArrow->getCenter();
	_arrowX = (float)arrowCenter.x;
	_arrowY = (float)arrowCenter.y;
	if (!_liquidCopy) {
		_liquidCopy = new PictureObject(_liquid);
		_scene->addPicture(_liquidCopy);
	}
	_arcadeRunning = false;
	_aiming = false;
	_currentBall = nullptr;
	_ballInHands = nullptr;
	_flyingBall = nullptr;
	_dropsShown = 0;
	_balls.clear();
	_ballsCaught = 0;
	_walkTimer = 0;
	_eggieRight = true;
	AniObject *ball = _scene->findAniObjectById(ANI_NEWBALL, 0);
	ball->_flags &= ~4;
	ball->setStatic(ST_NBL_NORM);
	_ballDrop->setStatic(ST_BDP_NORM);
	_ballDrop->setPosition(Common::Point(1059, 162));
	_ballDrop->_z = 27;
	_ballDrop->_flags |= 4;
	_balls.push_back(ball);
	for (int i = 3; i != 0; --i) {
		AniObject *copy = new AniObject(ball);
		copy->_flags &= ~4;
		copy->setStatic(ST_NBL_NORM);
		_scene->addAni(copy, true);
		_balls.push_back(copy);
	}
	if (g_ngi->getStateId(sO_BigMumsy) == g_ngi->getStateValue(sO_BigMumsy, sO_IsPlaying))
		g_ngi->setState(sO_BigMumsy, g_ngi->getStateValue(sO_BigMumsy, sO_IsSleeping));
	if (g_ngi->getStateId(sO_BigMumsy) != g_ngi->getStateValue(sO_BigMumsy, sO_IsSleeping))
		_mumsy->_flags &= ~4;
	g_ngi->lift().enableButton(sO_Level3, kLiftButton3);
	g_ngi->lift().initLift(_scene, hero(), QU_SC6_ENTERLIFT, QU_SC6_EXITLIFT);
	doUpdatePath();
	_scene->findAniObjectById(ANI_MAMASHA, 0)->setStatic(ST_MOM_SITS);
	_scene->findAniObjectById(ANI_MAMASHA, 0)->setPosition(Common::Point(660, 378));
	_scene->_behaviorController->getAniQueue(ANI_MAMASHA, QU_MOM_LOOKEMPTY)->setEnabled(true);
	_scene->_behaviorController->getAniQueue(ANI_MAMASHA, QU_MOM_OPENEYE)->setEnabled(true);
	warnOnce("CCatalogManager::UnlockItem ANI_MAMASHA (the catalog is not ported)");
}

// CSc06Controller::OnHide (16D74C)
void Sc06Controller::onHide() {
	if (!controllerRunsSceneLogic()) {
		FPController::onHide();
		return;
	}
	// CFPController::FlurryArcadeClean("ANI_MAMASHA"): the analytics are not ported
	if (g_ngi->arcadeInterface().getState() != ArcadeInterface::kHidden)
		g_ngi->arcadeInterface().scrollOut();
	setSaving(true);
	hideAction(_scene, ANI_NEWBALL, 1);
	hideAction(_scene, ANI_EGGIE, 0);
	_scene->_behaviorController->enableAllQueuesForAni(hero(), true);
	g_ngi->setState(sO_Hint_2_02, 0);
	_dropsShown = -1;
	moveLiquid();
	hintManager("CHintManager::HideHint (CSc06Controller::OnHide)");
	if (_arcadeRunning) {
		// CFlurryEventManager lose_count/game_..._lose: analytics not ported
	}
	FPController::onHide();
}

// CSc06Controller::OnKeyUp (16D9C8): W wins the arcade, Q skips it
void Sc06Controller::onKeyUp(uint32 key) {
	FPController::onKeyUp(key);
	if (!controllerRunsSceneLogic())
		return;
	if (key == 87)
		doWinArcade();
	else if (key == 81)
		skipArcade();
}

// CSc06Controller::OnMouseLKeyDown (16D9EE): on the hero with the ball he starts to aim
bool Sc06Controller::onMouseLKeyDown(uint32 id, float x, float y) {
	const bool result = FPController::onMouseLKeyDown(id, x, y);
	if (!controllerRunsSceneLogic())
		return result;
	if (!result && _ballInHands) {
		CursorController *cursor = g_ngi->_inputController;
		if (cursor->isObjectHit(hero()) && !hero()->_movement && getStaticsId(hero()) == ST_MAN6_BALL) {
			_dragX = (int)cursor->_hotSceneX;
			_dragY = (int)cursor->_hotSceneY;
			startDragMan();
			return true;
		}
	}
	return result;
}

// CSc06Controller::OnMouseLKeyUp (16DA4E)
bool Sc06Controller::onMouseLKeyUp(uint32 id, float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::onMouseLKeyUp(id, x, y);

	bool result;
	bool onBall = false;
	_touching = false;
	GameObject *hit = g_ngi->_inputController->getInteractHitObject();
	if (hit) {
		if (_currentBall == hit) {
			onBall = true;
			if (_dropsShown == 1)
				onBallClick();
		}
	}
	if (_aiming) {
		doManShoot();
		result = true;
	} else if (onBall) {
		result = true;
	} else if (_holdingBall) {
		result = FPController::onMouseLKeyUp(id, x, y);
	} else {
		result = g_ngi->lift().onButtonUp(x, y);
		if (!result)
			result = FPController::onMouseLKeyUp(id, x, y);
	}
	if (_arcadeRunning && _mumsy == hit)
		return true;
	return result;
}

// CSc06Controller::GetCursorType (16DAE4): lift, then the aim cursor over hero or ball
int Sc06Controller::getCursorType(float x, float y) {
	if (!controllerRunsSceneLogic())
		return FPController::getCursorType(x, y);
	if (g_ngi->lift().getCursorType(x, y))
		return 116;
	if (!_arcadeRunning)
		return FPController::getCursorType(x, y);
	if (_aiming)
		return 107;
	if (g_ngi->_inputController->isObjectHit(hero())) {
		if (getStaticsId(hero()) != ST_MAN6_BALL)
			return FPController::getCursorType(x, y);
	} else if (!g_ngi->_inputController->isObjectHit(_currentBall)) {
		return FPController::getCursorType(x, y);
	}
	return 1;
}

// CSc06Controller::OnUpdate (16DB5C): jump percent, egg, ball flight, swing, end of arcade
void Sc06Controller::onUpdate(uint32 elapsed) {
	FPController::onUpdate(elapsed);
	if (!controllerRunsSceneLogic())
		return;

	if (_arcadeRunning) {
		_jumpBkQueue->_percent = _momPos > _momJumpN1 ? _jumpBkPercent : 0;
		_jumpFwQueue->_percent = _momPos < _momJumpN2 ? _jumpFwPercent : 0;
		if (_aiming) {
			++_walkTimer;
			if (_walkTimer > 599)
				tryWalker();
		}
	} else {
		_jumpFwQueue->_percent = 0;
		_jumpBkQueue->_percent = 0;
	}
	if (_flyingBall) {
		const Common::Point center = _flyingBall->getCenter();
		_ballX = (float)center.x;
		_ballY = (float)center.y;
		const float time = (float)elapsed;
		_ballX = _ballX - (time * _ballSpeedX);
		_ballY = _ballY - (time * _ballSpeedY);
		_flyingBall->setCenter(Common::Point((int)_ballX, (int)_ballY));
		const float slowdown = time * 0.001f;
		if (_ballSpeedX >= slowdown)
			_ballSpeedX = _ballSpeedX - slowdown;
		_ballSpeedY = _ballSpeedY - (time * 0.002f);
		testBallFlight();
	}
	if (_manActive)
		manNextFunc(elapsed);
	if (_arcadeRunning && !_currentBall && !_ballInHands && !_flyingBall && _dropsShown >= _numDrops && !_ballDrop->_movement && !_mumsy->_movement &&
			!_ballInBag)
		doStopArcade();
}

// CSc06Controller::OnRender (16DCD0): arcade interface and the strength arrow
void Sc06Controller::onRender(Common::Point scroll) {
	FPController::onRender(scroll);
	if (!controllerRunsSceneLogic())
		return;
	if (g_ngi->arcadeInterface().getState() != ArcadeInterface::kHidden)
		g_ngi->arcadeInterface().render(Common::Point());
	if (_powerArrow && _aiming && _manActive) {
		_powerArrow->_rotation = (float)((double)_aimAngle * 3.14159265358979 / 180.0);
		_powerArrow->_scaleX = _aimScale;
		_powerArrow->_scaleY = 1.0f;
		_powerArrow->setCenter(Common::Point((int)_arrowX, (int)_arrowY));
	}
}

// CSc06Controller::UpdateScroll (16DD68): at the pipe (x > 1088, y < 470) the camera keeps the hero
void Sc06Controller::updateScroll() {
	if (!controllerRunsSceneLogic()) {
		FPController::updateScroll();
		return;
	}
	if (!_follow)
		return;
	const Common::Point center = _follow->getCenter();
	_heroCenterX = (float)center.x;
	_heroCenterY = (float)center.y;
	if (!_arcadeRunning || _heroCenterY > 470.0f || _heroCenterX < 1088.0f) {
		FPController::updateScroll();
		return;
	}
	const float sceneX = (float)_scene->_x;
	const float width = (float)g_ngi->gameWidth();
	if (_heroCenterX >= sceneX + 600.0f) {
		if (_heroCenterX > (sceneX + width) - 50.0f)
			_targetX = (_heroCenterX - (sceneX + width)) + 70.0f;
	} else {
		_targetX = (_heroCenterX - sceneX) - 700.0f;
	}
	limitScroll();
	testScroll();
}

// CSc06Controller::OnMessage (16DE4C)
void Sc06Controller::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	if (!controllerRunsSceneLogic()) {
		FPController::onMessage(message, param, queue);
		return;
	}
	if (message == "MSG_SC6_START_DROP")
		moveLiquid();
	if (message == "MSG_SC6_TAKEBALL") {
		onBallClick();
		return;
	}
	if (message == "MSG_SC6_SHOWNEXTBALL") {
		doShowNextBall();
		return;
	}
	if (message == "MSG_SC6_INSTHANDLE") {
		doInstHandle();
		return;
	}
	if (message == "MSG_SPINHANDLE") {
		onSpinHandle();
		return;
	}
	if (message == "MSG_SC6_BTNPUSH") {
		onPushButton();
		return;
	}
	if (message == "MSG_SC6_UTRUBACLICK") {
		onUTrubaClick();
		return;
	}
	if (message == "MSG_SC6_STARTDROPS") {
		if (g_ngi->getStateId(sO_BigMumsy) != g_ngi->getStateValue(sO_BigMumsy, sO_IsSleeping))
			return;
		doStartDrops();
		return;
	}
	if (message == "MSG_SC6_ENABLEDROPS") {
		doStartDrops();
		return;
	}
	if (message == "MSG_SC6_BEARDEDTAKEBALL") {
		if (_dropsShown >= _numDrops) {
			_ballDrop->stopMovement();
			_ballDrop->setStatic(ST_BDP_NORM);
		}
		return;
	}
	if (message == "MSG_SC6_TESTNUMBALLS") {
		_ballInBag = false;
		if (_ballsCaught >= _numDropsToWin && _arcadeRunning) {
			doStopArcade();
			return;
		}
		if (_skipArcade)
			skipArcade();
		return;
	}
	if (message == "MSG_SC6_RESTORESCROLL") {
		_follow = hero();
		_scene->_motionController->activate();
		getGameLoaderInteractionController()->enable();
		doUpdatePath();
		return;
	}
	if (message == "MSG_SC6_SLEEP_MAMASHA") {
		g_ngi->setState(sO_BigMumsy, g_ngi->getStateValue(sO_BigMumsy, sO_IsSleeping));
		return;
	}
	if (message == "MSG_SC6_JUMPFW") {
		++_momPos;
		return;
	}
	if (message == "MSG_SC6_JUMPBK") {
		--_momPos;
		return;
	}
	if (message == "MSG_CMN_WINARCADE") {
		doWinArcade();
		return;
	}
	if (message == "MSG_SC6_DISABLE_MAMASHA_IDLE") {
		_scene->_behaviorController->getAniQueue(ANI_MAMASHA, QU_MOM_LOOKEMPTY)->setEnabled(false);
		_scene->_behaviorController->getAniQueue(ANI_MAMASHA, QU_MOM_OPENEYE)->setEnabled(false);
		return;
	}
	if (message != "MSG_BREAK_GRIT") {
		if (message == "MSG_SC6_END_FALL") {
			if (_skipArcade)
				skipArcade();
			return;
		}
		FPController::onMessage(message, param, queue);
		return;
	}

	// MSG_BREAK_GRIT: breaks (INT_229) or falls (INT_277) once its interaction has started
	AniObject *grit;
	if (getInteractionCurCommandNum("INT_277") == -1) {
		if (getInteractionCurCommandNum("INT_229") == -1)
			return;
		grit = _scene->findAniObjectById(ANI_GRIT_6, 0);
		if (!grit->_movement) {
			grit->startMovement(MV_GRT6_BREAK, 0, -1);
			return;
		}
		setCurFrame(grit, 9, true);
	} else {
		grit = _scene->findAniObjectById(ANI_GRIT1, 0);
		if (!grit->_movement) {
			grit->startMovement(MV_GRIT1_FALL, 0, -1);
			return;
		}
		setCurFrame(grit, 7, true);
	}
}

} // End of namespace NGI
