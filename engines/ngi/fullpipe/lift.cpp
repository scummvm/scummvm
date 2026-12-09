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

#include "ngi/objects.h"
#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/constants.h"

#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/messages.h"
#include "ngi/gameloader.h"
#include "ngi/modal.h"
#include "ngi/motion.h"
#include "ngi/fullpipe/mobile/fpcontroller.h"
#include "ngi/fullpipe/lift.h"
#include "ngi/fullpipe/mobile/liftcontroller.h"
#include "ngi/guimanager.h"
#include "ngi/interaction.h"

namespace NGI {

// Button statics: 23070 (scene) or 23040 (big view) + 3 * n: normal, pushed (+1), hilite (+2)
static const int kLiftButtonBase = 23070;
static const int kLiftButtonCount = 10;

static bool lift_isAndroidButton(int objid) {
	return objid >= kLiftButtonBase && objid < kLiftButtonBase + 3 * kLiftButtonCount;
}

int NGIEngine::lift_getButtonIdP(int objid) {
	if (isAndroidFullPipe())
		return lift_isAndroidButton(objid) ? objid + 1 : 0;

	switch (objid) {
	case ST_LBN_0N:
		return ST_LBN_0P;

	case ST_LBN_1N:
		return ST_LBN_1P;

	case ST_LBN_2N:
		return ST_LBN_2P;

	case ST_LBN_3N:
		return ST_LBN_3P;

	case ST_LBN_4N:
		return ST_LBN_4P;

	case ST_LBN_5N:
		return ST_LBN_5P;

	case ST_LBN_6N:
		return ST_LBN_6P;

	case ST_LBN_7N:
		return ST_LBN_7P;

	case ST_LBN_8N:
		return ST_LBN_8P;

	case ST_LBN_9N:
		return ST_LBN_9P;

	default:
		return 0;
	}
}

int NGIEngine::lift_getButtonIdH(int objid) {
	if (isAndroidFullPipe())
		return lift_isAndroidButton(objid) ? objid + 1 : 0;

	switch (objid) {
	case ST_LBN_0P:
		return ST_LBN_0H;

	case ST_LBN_1P:
		return ST_LBN_1H;

	case ST_LBN_2P:
		return ST_LBN_2H;

	case ST_LBN_3P:
		return ST_LBN_3H;

	case ST_LBN_4P:
		return ST_LBN_4H;

	case ST_LBN_5P:
		return ST_LBN_5H;

	case ST_LBN_6P:
		return ST_LBN_6H;

	case ST_LBN_7P:
		return ST_LBN_7H;

	case ST_LBN_8P:
		return ST_LBN_8H;

	case ST_LBN_9P:
		return ST_LBN_9H;

	default:
		return 0;
	}
}

int NGIEngine::lift_getButtonIdN(int objid) {
	if (isAndroidFullPipe())
		return lift_isAndroidButton(objid) ? kLiftButtonBase + (objid - kLiftButtonBase) / 3 * 3 : 0;

	switch (objid) {
	case ST_LBN_0H:
	case ST_LBN_0N:
	case ST_LBN_0P:
		return ST_LBN_0N;

	case ST_LBN_1H:
	case ST_LBN_1N:
	case ST_LBN_1P:
		return ST_LBN_1N;

	case ST_LBN_2H:
	case ST_LBN_2N:
	case ST_LBN_2P:
		return ST_LBN_2N;

	case ST_LBN_3H:
	case ST_LBN_3N:
	case ST_LBN_3P:
		return ST_LBN_3N;

	case ST_LBN_4H:
	case ST_LBN_4N:
	case ST_LBN_4P:
		return ST_LBN_4N;

	case ST_LBN_5H:
	case ST_LBN_5N:
	case ST_LBN_5P:
		return ST_LBN_5N;

	case ST_LBN_6H:
	case ST_LBN_6N:
	case ST_LBN_6P:
		return ST_LBN_6N;

	case ST_LBN_7H:
	case ST_LBN_7N:
	case ST_LBN_7P:
		return ST_LBN_7N;

	case ST_LBN_8H:
	case ST_LBN_8N:
	case ST_LBN_8P:
		return ST_LBN_8N;

	case ST_LBN_9H:
	case ST_LBN_9N:
	case ST_LBN_9P:
		return ST_LBN_9N;

	default:
		return 0;
	}
}

// the states of the object "Кнопки лифта": one per floor, the value is the statics of the button
static GameVar *lift_buttonStates() {
	GameVar *var = g_ngi->getGameLoaderGameVar()->getSubVarByName("OBJSTATES")->getSubVarByName(sO_LiftButtons);

	if (var && g_ngi->isAndroidFullPipe())
		var = var->getSubVarByName("ENUMSTATES");

	return var;
}

// the Windows scene code names the normal statics (ST_LBN_2N ...), Android counts from 23070
static int lift_androidButton(int windowsStaticsId) {
	static const int normal[10] = { ST_LBN_0N, ST_LBN_1N, ST_LBN_2N, ST_LBN_3N, ST_LBN_4N, ST_LBN_5N, ST_LBN_6N, ST_LBN_7N, ST_LBN_8N, ST_LBN_9N };

	for (int floor = 0; floor < 10; ++floor) {
		if (normal[floor] == windowsStaticsId)
			return kLiftButtonBase + 3 * (floor == 0 ? 9 : floor - 1);
	}

	return windowsStaticsId;
}

// CSingleton<CLift>::GetInst
Lift &NGIEngine::lift() {
	if (!_liftManager)
		_liftManager.reset(new Lift());
	return *_liftManager;
}

void NGIEngine::lift_setButton(const char *name, int state) {
	// the scene code of the Windows game passes the normal statics of the button of the floor
	if (isAndroidFullPipe()) {
		lift().enableButton(name, lift_androidButton(state));
		return;
	}

	GameVar *var = lift_buttonStates();

	if (var)
		var->setSubVarAsInt(name, state);
}

// CLift::ResetButtons (CStateManager::SetStartStates): every button starts pushed
void NGIEngine::lift_resetButtons() {
	if (isAndroidFullPipe())
		lift().resetButtons();
}

void NGIEngine::lift_init(Scene *sc, int enterSeq, int exitSeq) {
	if (isAndroidFullPipe()) {
		lift().initLift(sc, _aniMan, enterSeq, exitSeq);
		return;
	}

	_lastLiftButton = nullptr;

	_liftEnterMQ = sc->findMessageQueue(enterSeq);
	if (!_liftEnterMQ)
		return;

	_liftExitMQ = sc->findMessageQueue(exitSeq);

	if (!_liftExitMQ)
		return;

	Command *ex = _liftEnterMQ->getCommandByIndex(0);

	if (!ex)
		return;

	_liftX = ex->_x;
	_liftY = ex->_y;

	_lift = sc->findAniObjectById(ANI_LIFT, -1);

	Common::Array<AniObject *> &anis = sc->_aniObjects;

	for (uint i = 0; i < anis.size(); i++) {
		AniObject *ani = anis[i];

		if (ani->_id == ANI_LIFTBUTTON)
			ani->setCurStatics(ani->getStatic(lift_getButtonIdP(ani->currStatics()->_staticsId)));
	}

	GameVar *var = lift_buttonStates();
	if (var) {
		for (var = var->_subVars; var; var = var->_nextVarObj) {
			for (uint i = 0; i < anis.size(); i++) {
				AniObject *ani = anis[i];

				if (ani->_id == ANI_LIFTBUTTON) {
					int id = lift_getButtonIdN(ani->currStatics()->_staticsId);

					if (id == var->_value.intValue)
						ani->setCurStatics(ani->getStatic(id));
				}

			}
		}
	}
}

void NGIEngine::lift_exitSeq(Command *cmd) {
	// Android: CFPController::OnMessage (CLift) gets the lift messages, the scene handlers too
	if (isAndroidFullPipe())
		return;

	if (cmd) {
		MessageQueue *mq = _globalMessageQueueList->getMessageQueueById(cmd->_parId);

		if (mq)
			mq->activateExCommandsByKind(kCmdSetFlags);
	}

	_lift->setStatic(ST_LFT_CLOSED);

	MessageQueue *mq = new MessageQueue(_globalMessageQueueList->compact());

	Command *ex = new Command(_aniMan->_id, kCmdSetFlags, 256, 0, 0, 0, 1, 0, 0, 0);

	ex->_z = 256;
	ex->_messageNum = 256;
	ex->_excFlags |= 3;
	mq->addCommandToEnd(ex);

	if (!cmd) {
		ex = new Command(_aniMan->_id, kCmdSetAniQueue, 40, 0, 0, 0, 1, 0, 0, 0);
		ex->_param = _aniMan->_copyId;
		ex->_excFlags |= 2;
		mq->addCommandToEnd(ex);
	}

	ex = new Command(_lift->_id, kCmdStartMovement, MV_LFT_OPEN, 0, 0, 0, 1, 0, 0, 0);
	ex->_param = _lift->_copyId;
	ex->_excFlags |= 2;
	mq->addCommandToEnd(ex);

	ex = new Command(_aniMan->_id, kCmdStartMovement, MV_MAN_STARTD, 0, 0, 0, 1, 0, 0, 0);
	ex->_param = _aniMan->_copyId;
	ex->_excFlags |= 2;
	mq->addCommandToEnd(ex);

	ex = new Command(_aniMan->_id, kCmdShow, -1, 0, 0, 0, 1, 0, 0, 0);
	ex->_param = _aniMan->_copyId;
	ex->_z = 10;
	ex->_x = -1;
	ex->_y = -1;
	ex->_excFlags |= 3;
	mq->addCommandToEnd(ex);

	ex = new Command(_aniMan->_id, kCmdSetFlags, 256, 0, 0, 0, 1, 0, 0, 0);
	ex->_excFlags |= 3;
	ex->_z = 256;
	ex->_messageNum = 0;
	mq->addCommandToEnd(ex);

	ex = new Command(0, kCmdMessage, MSG_LIFT_STARTEXITQUEUE, 0, 0, 0, 1, 0, 0, 0);
	ex->_excFlags |= 3;
	mq->addCommandToEnd(ex);

	ex = new Command(_lift->_id, kCmdStartMovement, MV_LFT_CLOSE, 0, 0, 0, 1, 0, 0, 0);
	ex->_param = _lift->_copyId;
	ex->_excFlags |= 2;

	mq->addCommandToEnd(ex);

	mq->run(nullptr);
}

void NGIEngine::lift_closedoorSeq() {
	// Android: CFPController::OnMessage (CLift) gets the lift messages, the scene handlers too
	if (isAndroidFullPipe())
		return;

	if (_lift->currMovement()) {
		if (_lift->currMovement()->_id == MV_LFT_CLOSE) {
			_lift->setQueue(nullptr);
		} else if (_lift->currMovement()->_id == MV_LFT_OPEN) {
			int ph = _lift->currMovement()->_curFrame;

			_lift->setStatic(ST_LFT_OPEN_NEW);
			_lift->startMovement(MV_LFT_CLOSE, 0, -1);

			if (_lift->currMovement()->_currMovement)
				_lift->currMovement()->setCurFrame(_lift->currMovement()->_currMovement->_phases.size() - ph);
			else
				_lift->currMovement()->setCurFrame(_lift->currMovement()->_phases.size() - ph);
		} else {
			_lift->setStatic(ST_LFT_OPEN_NEW);

			_lift->startMovement(MV_LFT_CLOSE, 0, -1);
		}
	} else {
		if (_lift->currStatics()->_staticsId == ST_LFT_CLOSED) {
			_lift->setStatic(ST_LFT_CLOSED);
		} else {
			_lift->startMovement(MV_LFT_CLOSE, 0, -1);
		}
	}

	MessageQueue *mq = new MessageQueue(_globalMessageQueueList->compact());
	Command *ex = new Command(0, kCmdMessage, MSG_LIFT_GO, 0, 0, 0, 1, 0, 0, 0);

	ex->_excFlags |= 3;
	mq->addCommandToEnd(ex);

	if (!mq->run(_lift))
		delete mq;
}

void NGIEngine::lift_walkAndGo() {
	// Android: CFPController::OnMessage (CLift) gets the lift messages, the scene handlers too
	if (isAndroidFullPipe())
		return;

	MessageQueue *mq;
	Command *ex;

	if (abs(_liftX - _aniMan->pivotX()) > 1 || abs(_liftY - _aniMan->pivotY()) > 1 || _aniMan->currMovement() || _aniMan->currStatics()->_staticsId != ST_MAN_UP) {
		mq = getCurrSceneSc2MotionController()->startMove(_aniMan, _liftX, _liftY, 1, ST_MAN_UP);

		if (mq) {
			ex = new Command(0, kCmdMessage, MSG_LIFT_CLICKBUTTON, 0, 0, 0, 1, 0, 0, 0);
			ex->_excFlags |= 3;

			mq->addCommandToEnd(ex);
		}
	} else {
		lift_openLift();

		mq = new MessageQueue(_liftEnterMQ, 0, 0);

		mq->setFlags(mq->getFlags() | 1);

		ex = new Command(_aniMan->_id, kCmdSetAniQueue, 15, 0, 0, 0, 1, 0, 0, 0);
		ex->_param = _aniMan->_copyId;
		ex->_excFlags |= 2;
		mq->addCommandToFront(ex);

		ex = new Command(_aniMan->_id, kCmdShow, -1, 0, 0, 0, 1, 0, 0, 0);
		ex->_param = _aniMan->_copyId;
		ex->_z = _lift->_z + 1;
		ex->_x = -1;
		ex->_y = -1;
		ex->_excFlags |= 3;
		mq->addCommandToEnd(ex);

		ex = new Command(0, kCmdMessage, MSG_LIFT_CLOSEDOOR, 0, 0, 0, 1, 0, 0, 0);
		ex->_excFlags |= 3;
		mq->addCommandToEnd(ex);

		mq->run(nullptr);

		_aniMan->_flags |= 0x100;
	}
}

void NGIEngine::lift_openLift() {
	// Android: CFPController::OnMessage (CLift) gets the lift messages, the scene handlers too
	if (isAndroidFullPipe())
		return;

	if (_lift->currMovement()) {
		if (_lift->currMovement()->_id == MV_LFT_OPEN) {
			_lift->setQueue(nullptr);
		} else if (_lift->currMovement()->_id == MV_LFT_CLOSE) {
			int idx = _lift->currMovement()->_curFrame;

			_lift->setStatic(ST_LFT_CLOSED);
			_lift->startMovement(MV_LFT_OPEN, 0, -1);

			if (_lift->currMovement()->_currMovement)
				_lift->currMovement()->setCurFrame(_lift->currMovement()->_currMovement->_phases.size() - idx);
			else
				_lift->currMovement()->setCurFrame(_lift->currMovement()->_phases.size() - idx);
		} else {
			_lift->setStatic(ST_LFT_CLOSED);
			_lift->startMovement(MV_LFT_OPEN, 0, -1);
		}
	} else if (_lift->currStatics()->_staticsId == ST_LFT_OPEN_NEW) {
		_lift->setStatic(ST_LFT_OPEN_NEW);
	} else {
		_lift->startMovement(MV_LFT_OPEN, 0, -1);
	}
}

void NGIEngine::lift_clickButton() {
	// Android: CFPController::OnMessage (CLift) gets the lift messages, the scene handlers too
	if (isAndroidFullPipe())
		return;

	if (_lastLiftButton)
		lift_walkAndGo();
}

void NGIEngine::lift_goAnimation() {
	// Android: CFPController::OnMessage (CLift) gets the lift messages, the scene handlers too
	if (isAndroidFullPipe())
		return;

	if (_lastLiftButton) {
		int parentId = _currentScene->_sceneId;
		int buttonId = lift_getButtonIdN(_lastLiftButton->currStatics()->_staticsId);

		if (!buttonId)
			return;

		int numItems = _gameLoader->_preloadItems.size();

		for (int i = 0; i < numItems; i++) {
			PreloadItem &pre = _gameLoader->_preloadItems[i];

			if (pre.preloadId2 == buttonId && pre.preloadId1 == _currentScene->_sceneId) {
				MessageQueue *mq = new MessageQueue(_globalMessageQueueList->compact());

				Command *ex = new Command(ANI_MAN, kCmdStartMovement, (pre.param != LiftDown ? MV_MAN_LIFTDOWN : MV_MAN_LIFTUP), 0, 0, 0, 1, 0, 0, 0);

				ex->_param = -1;
				ex->_wait = 1;
				ex->_excFlags |= 2;

				mq->addCommandToEnd(ex);

				ex = new Command(parentId, kCmdMessage, kMsgPreloadScene, 0, 0, 0, 1, 0, 0, 0);

				ex->_param = buttonId;
				ex->_excFlags |= 3;

				mq->addCommandToEnd(ex);

				_aniMan->_flags &= ~0x100;

				if (!mq->run(_aniMan))
					delete mq;

				_aniMan->_flags |= 0x100;

				return;
			}
		}
	}

	lift_exitSeq(nullptr);

	if (_lastLiftButton) {
		_lastLiftButton->setCurStatics(_lastLiftButton->getStatic(lift_getButtonIdN(_lastLiftButton->currStatics()->_staticsId)));
		_lastLiftButton = nullptr;
	}
}

void NGIEngine::lift_animateButton(AniObject *button) {
	// Android: CFPController::OnMessage (CLift) gets the lift messages, the scene handlers too
	if (isAndroidFullPipe())
		return;

	int butId = lift_getButtonIdP(button->currStatics()->_staticsId);

	if (butId && butId != button->currStatics()->_staticsId) {
		if (button == _lastLiftButton) {
			playSound(SND_CMN_032, 0);
		} else {
			if (_lastLiftButton) {
				int id = lift_getButtonIdN(_lastLiftButton->currStatics()->_staticsId);

				if (id)
					_lastLiftButton->setCurStatics(_lastLiftButton->getStatic(id));

				_lastLiftButton = nullptr;
			}

			if (_aniMan->isIdle() && !(_aniMan->_flags & 0x100)) {
				_lastLiftButton = button;
				button->setCurStatics(button->getStatic(butId));

				Command *ex = new Command(0, kCmdSound, SND_CMN_032, 0, 0, 0, 1, 0, 0, 0);
				ex->_excFlags |= 3;
				ex->_z = 1;
				ex->postMessage();

				int id = lift_getButtonIdH(_lastLiftButton->currStatics()->_staticsId);

				if (id) {
					_lastLiftButton->setCurStatics(_lastLiftButton->getStatic(id));

					lift_walkAndGo();
				}
			}
		}
	}
}

void NGIEngine::lift_startExitQueue() {
	// Android: CFPController::OnMessage (CLift) gets the lift messages, the scene handlers too
	if (isAndroidFullPipe())
		return;

	MessageQueue *mq = new MessageQueue(_liftExitMQ, 0, 0);

	mq->run(nullptr);
}

void NGIEngine::lift_hoverButton(Command *cmd) {
	// Android: CFPController::OnMessage (CLift) gets the lift messages, the scene handlers too
	if (isAndroidFullPipe())
		return;

	if (_lastLiftButton) {
		if (!(cmd->_param & 2) || _liftX != cmd->_x || _liftY != cmd->_y) {
			_lastLiftButton->setCurStatics(_lastLiftButton->getStatic(lift_getButtonIdN(_lastLiftButton->currStatics()->_staticsId)));
			_lastLiftButton = nullptr;
		}
	}
}

bool NGIEngine::lift_checkButton(const char *varName) {
	if (isAndroidFullPipe())
		return lift().isButtonEnabled(varName);

	GameVar *var = lift_buttonStates();

	if (var)
		return lift_getButtonIdP(var->getSubVarByName(varName)->_value.intValue) > 0;

	return false;
}

void NGIEngine::lift_setButtonStatics(Scene *sc, int buttonId) {
	if (isAndroidFullPipe()) {
		lift().enableButton(sc, buttonId);
		return;
	}

	Common::Array<AniObject *> &anis = sc->_aniObjects;

	for (uint i = 0; i < anis.size(); i++) {
		AniObject *ani = anis[i];

		if (ani->_id == ANI_LIFTBUTTON) {
			int id = lift_getButtonIdN(ani->currStatics()->_staticsId);

			if (id == buttonId)
				ani->setCurStatics(ani->getStatic(id));
		}
	}
}

// ---- Android: CLift ----

namespace {

void warnOnce(const char *what) {
	static Common::HashMap<Common::String, bool> reported;
	if (!reported.contains(what)) {
		reported[what] = true;
		warning("STUB/untested: %s", what);
	}
}

// the name of the message goes to the controllers (CScene::Message), its id to the scene handlers
Command *messageCommand(const char *name) {
	uint32 id = 0;
	g_ngi->_gameProject->_objectIds.findId(name, id);
	Command *command = new Command(0, kCmdMessage, id, 0, 0, 0, 1, 0, 0, 0);
	command->_messageName = name;
	command->_args["msg"] = name;
	command->_excFlags |= 3;
	return command;
}

Command *movementCommand(const AniObject *ani, int movementId) {
	Command *command = new Command(ani->_id, kCmdStartMovement, movementId, 0, 0, 0, 1, 0, 0, 0);
	command->_param = ani->_copyId;
	command->setMovementParams(ani->_id, movementId, ani->_copyId, false, false, false, -1, -1);
	command->_excFlags |= 2;
	return command;
}

Command *staticCommand(const AniObject *ani, int staticsId) {
	Command *command = new Command(ani->_id, kCmdSetStatic, staticsId, 0, 0, 0, 1, 0, 0, 0);
	command->_param = ani->_copyId;
	command->setStaticParams(ani->_id, staticsId, ani->_copyId);
	command->_excFlags |= 3;
	return command;
}

// LiftButtonSort: by the position (y, then x)
bool liftButtonSort(const AniObject *a, const AniObject *b) {
	return a->pivotY() == b->pivotY() ? a->pivotX() < b->pivotX() : a->pivotY() < b->pivotY();
}

} // End of anonymous namespace

// CLift::CLift: the controller of the lift view is the one of the scene 0x2713
Lift::Lift() {
	Scene *view = g_ngi->findScene(SC_LIFT);
	if (view) {
		if (!view->_controller)
			createSceneController(SC_LIFT);
		_controller = static_cast<LiftController *>(view->_controller.get());
	}
}

// CLift::InitLift
void Lift::initLift(Scene *scene, AniObject *hero, int enterQueueId, int exitQueueId) {
	_scene = scene;
	_selected = nullptr;
	_hero = hero;
	_enterQueue = scene->findMessageQueue(enterQueueId);
	if (!_enterQueue)
		return;
	_exitQueue = scene->findMessageQueue(exitQueueId);
	if (!_exitQueue)
		return;

	Command *first = _enterQueue->getCommandByIndex(0);
	if (!first)
		return;
	_x = first->_x;
	_y = first->_y;
	_lift = scene->findAniObjectById(ANI_LIFT, 1);

	// the buttons are the copies 1, 2 ... of ANI_LIFTBUTTON (ADDANI of SC_COMMON), all start pushed
	_buttons.clear();
	for (int copy = 1; AniObject *button = scene->findAniObjectById(ANI_LIFTBUTTON, copy); ++copy) {
		button->setStatic(_controller->getStaticsPushed(button->currStatics()->_staticsId, false));
		_buttons[button->currStatics()->_staticsId] = button;
	}

	// the state of "lift buttons" per floor: its value is the button's statics when enabled
	GameVar *states = g_ngi->getGameLoaderGameVar()->getSubVarByName("OBJSTATES");
	states = states ? states->getSubVarByName(sO_LiftButtons) : nullptr;
	states = states ? states->getSubVarByName("ENUMSTATES") : nullptr;
	if (!states)
		return;
	for (GameVar *state = states->_subVars; state; state = state->_nextVarObj) {
		for (int copy = 1; AniObject *button = scene->findAniObjectById(ANI_LIFTBUTTON, copy); ++copy) {
			if (_controller->getStaticsNormal(button->currStatics()->_staticsId, false) == state->_value.intValue)
				button->setStatic(state->_value.intValue);
		}
	}
}

// CLift::OpenDoor (153990): a closing door opens from the mirrored frame; another movement
// is replaced by the closed statics and the opening; a door at rest in ST_LFT_OPEN_NEW likewise
void Lift::openDoor() {
	if (_lift->currMovement()) {
		if (_lift->currMovement()->_id == MV_LFT_OPEN)
			return;
		if (_lift->currMovement()->_id == MV_LFT_CLOSE) {
			const Movement *movement = _lift->currMovement()->_currMovement ? _lift->currMovement()->_currMovement : _lift->currMovement();
			const int startFrame = movement->_phases.size() - _lift->currMovement()->_curFrame;
			_lift->startMovement(MV_LFT_OPEN, 0, startFrame);
		} else {
			_lift->setStatic(ST_LFT_CLOSED);
			_lift->startMovement(MV_LFT_OPEN, 0, -1);
		}
	} else if (_lift->currStatics()->_staticsId == ST_LFT_OPEN_NEW) {
		_lift->setStatic(ST_LFT_OPEN_NEW);
	} else {
		_lift->startMovement(MV_LFT_OPEN, 0, -1);
	}
}

// CLift::EnableButton(scene, statics)
void Lift::enableButton(Scene *scene, int staticsId) {
	for (int copy = 1; copy <= 10; ++copy) {
		AniObject *button = scene->findAniObjectById(ANI_LIFTBUTTON, copy);
		if (button && _controller->getStaticsNormal(button->currStatics()->_staticsId, false) == staticsId)
			button->setStatic(staticsId);
	}
}

// the state of "lift buttons" with its name (CStateManager::GetObjStatePtr)
static GameVar *liftStates() {
	GameVar *states = g_ngi->getGameLoaderGameVar()->getSubVarByName("OBJSTATES");
	states = states ? states->getSubVarByName(sO_LiftButtons) : nullptr;
	return states ? states->getSubVarByName("ENUMSTATES") : nullptr;
}

// CLift::EnableButton(name, state)
void Lift::enableButton(const Common::String &name, int state) {
	if (GameVar *states = liftStates())
		states->setSubVarAsInt(name, state);
}

// CLift::IsButtonEnabled
bool Lift::isButtonEnabled(const Common::String &name) {
	GameVar *states = liftStates();
	GameVar *state = states ? states->getSubVarByName(name) : nullptr;
	return state && _controller->isStaticsNormal(state->_value.intValue, false);
}

// CLift::ResetButtons: the floors 0 ... 9 have the pushed statics 23098, 23071, 23074 ... 23095
void Lift::resetButtons() {
	static const char *const floors[10] = { sO_Level0, sO_Level1, sO_Level2, sO_Level3, sO_Level4, sO_Level5, sO_Level6, sO_Level7, sO_Level8, sO_Level9 };

	GameVar *states = liftStates();
	if (!states)
		return;
	for (int floor = 0; floor < 10; ++floor)
		states->setSubVarAsInt(floors[floor], 23070 + 3 * (floor == 0 ? 9 : floor - 1) + 1);
}

// CLift::OnResetDest: the walk to the lift was interrupted, the button comes up
void Lift::onResetDest(MessageQueue *queue) {
	if (_selected && queue && queue->_title == "lift_mctl_queue") {
		_selected->setStatic(_controller->getStaticsNormal(_selected->currStatics()->_staticsId, false));
		_selected = nullptr;
	}
}

// CLift::GetCursorType (153EA0): over the areas GD_SCn_LIFT (23116 ... 23125)
bool Lift::getCursorType(float x, float y) {
	GameObject *hit = g_ngi->_inputController->getInteractHitObject();
	return hit && hit->_id >= 23116 && hit->_id <= 23125;
}

// CLift::OnButtonDown (153EC4): over a lift button of the scene
bool Lift::onButtonDown(float x, float y) {
	GameObject *hit = g_ngi->_inputController->getInteractHitObject();
	return hit && hit->_id == ANI_LIFTBUTTON;
}

// CLift::OnButtonUp(x, y) (155954): the door of the lift (982) and the areas GD_SCn_LIFT
bool Lift::onButtonUp(float x, float y) {
	GameObject *hit = g_ngi->_inputController->getInteractHitObject();
	if (!hit || (hit->_id != ANI_LIFT && (hit->_id < 23116 || hit->_id > 23125)))
		return false;
	return onButtonUp(hit);
}

// CLift::OnButtonUp(ani)
bool Lift::onButtonUp(GameObject *) {
	if (!_controller || !_controller->canInterruptManQueue())
		return false;
	if (!getGameLoaderInteractionController()->_enabled)
		return false;
	switchToBigView();
	return true;
}

// CLift::SwitchToBigView: the cursor item goes back (CInventory::TakeFromCursor), SC_LIFT is pushed
void Lift::switchToBigView() {
	g_ngi->_inventory->takeFromCursor(0.0f, 0.0f);
	g_ngi->pushScene(SC_LIFT);

	Common::Array<AniObject *> buttons;
	for (Common::HashMap<int, AniObject *>::iterator it = _buttons.begin(); it != _buttons.end(); ++it)
		buttons.push_back(it->_value);
	Common::sort(buttons.begin(), buttons.end(), liftButtonSort);
	_controller->sortButtons(buttons);
}

// CLift::OnButtonUpBig: the matching button of the scene is pressed, the hero goes into the lift
bool Lift::onButtonUpBig(AniObject *button) {
	const int pushed = _controller->getStaticsPushed(button->currStatics()->_staticsId, false);
	if (pushed == 0 || pushed == button->currStatics()->_staticsId)
		return false;

	if (button == _selected) {
		g_ngi->playSound(SND_CMN_032, 0);
		return false;
	}
	if (_selected) {
		const int normal = _controller->getStaticsNormal(_selected->currStatics()->_staticsId, false);
		if (normal)
			_selected->setStatic(normal);
		_selected = nullptr;
	}
	if (!_controller->canInterruptManQueue())
		return false;

	_selected = button;
	button->setStatic(pushed);
	const int hilite = _controller->getStaticsHilite(_selected->currStatics()->_staticsId, false);
	if (!hilite)
		return false;
	_selected->setStatic(hilite);
	enterLift();
	return true;
}

// CLift::EnterLift: the hero walks to the lift and the door opens, or it stands there already
void Lift::enterLift() {
	warnOnce("CBaseSettings::SetSaving (the saves are not blocked while the lift moves)");
	const Vector2 center = _hero->getCenterF();
	if (fabsf(_x - center.x) > 3.0f || fabsf(_y - center.y) > 3.0f || _hero->currMovement() || _hero->currStatics()->_staticsId != ST_MAN_UP) {
		MessageQueue *queue = sceneController(*_scene).mctlStartMove(_x, _y, true, ST_MAN_UP, false);
		if (queue) {
			queue->_title = "lift_mctl_queue";
			queue->addCommandToEnd(messageCommand("MSG_LIFT_CLICKBUTTON"));
		}
		return;
	}

	openDoor();
	MessageQueue *queue = new MessageQueue(_enterQueue, 0, 0);
	Command *pause = new Command(0, kCmdPause, 1245, 0, 0, 0, 1, 0, 0, 0);
	pause->_args["delay"] = "1245";
	queue->addCommandToFront(pause);
	Command *show = new Command(_hero->_id, kCmdShow, -1, 0, 0, 0, 1, 0, 0, 0);
	show->_param = _hero->_copyId;
	show->_z = _lift->_z + 1;
	show->_x = -1;
	show->_y = -1;
	show->setParamInt("aniId", _hero->_id);
	show->setParamInt("copy", _hero->_copyId);
	show->setParamFloat("z", _lift->_z + 1);
	show->_excFlags |= 3;
	queue->addCommandToEnd(show);
	queue->addCommandToEnd(messageCommand("MSG_LIFT_CLOSEDOOR"));
	if (!queue->run(_hero))
		delete queue;
}

// CLift::OnClickButton (MSG_LIFT_CLICKBUTTON): the hero is at the lift
void Lift::onClickButton() {
	if (_selected)
		enterLift();
}

// CLift::CloseDoorAndGo (MSG_LIFT_CLOSEDOOR): the door closes, then MSG_LIFT_GO
void Lift::closeDoorAndGo() {
	MessageQueue *queue = new MessageQueue(_scene, true, true); // CMessageQueue(scene, 1, 1)
	if (!_lift->currMovement()) {
		if (_lift->currStatics()->_staticsId == ST_LFT_CLOSED)
			queue->addCommandToEnd(staticCommand(_lift, ST_LFT_CLOSED));
		else
			queue->addCommandToEnd(movementCommand(_lift, MV_LFT_CLOSE));
	} else if (_lift->currMovement()->_id != MV_LFT_CLOSE) {
		if (_lift->currMovement()->_id == MV_LFT_OPEN) {
			Command *close = movementCommand(_lift, MV_LFT_CLOSE);
			const Movement *movement = _lift->currMovement()->_currMovement ? _lift->currMovement()->_currMovement : _lift->currMovement();
			close->_z = movement->_phases.size() - _lift->currMovement()->_curFrame; // the start frame
			queue->addCommandToEnd(close);
		} else {
			queue->addCommandToEnd(staticCommand(_lift, ST_LFT_OPEN_NEW));
			queue->addCommandToEnd(movementCommand(_lift, MV_LFT_CLOSE));
		}
	}
	queue->addCommandToEnd(messageCommand("MSG_LIFT_GO"));
	if (!queue->run(_hero))
		delete queue;
}

// CLift::ExitLift (MSG_LIFT_EXITLIFT): the door opens, the hero comes out
void Lift::exitLift(MessageQueue *queue) {
	_lift->setStatic(ST_LFT_CLOSED);
	MessageQueue *exitQueue = new MessageQueue(_scene, false, 1); // CMessageQueue(scene, 0, 1)
	if (!queue) {
		Command *pause = new Command(0, kCmdPause, 3320, 0, 0, 0, 1, 0, 0, 0);
		pause->_args["delay"] = "3320";
		exitQueue->addCommandToEnd(pause);
	}
	exitQueue->addCommandToEnd(movementCommand(_lift, MV_LFT_OPEN));
	exitQueue->addCommandToEnd(movementCommand(_hero, MV_MAN_STARTD));
	Command *show = new Command(_hero->_id, kCmdShow, -1, 0, 0, 0, 1, 0, 0, 0);
	show->_param = _hero->_copyId;
	show->_z = 10;
	show->_x = -1;
	show->_y = -1;
	show->setParamInt("aniId", _hero->_id);
	show->setParamInt("copy", _hero->_copyId);
	show->setParamFloat("z", 10.0f);
	show->_excFlags |= 3;
	exitQueue->addCommandToEnd(show);
	exitQueue->addCommandToEnd(messageCommand("MSG_LIFT_STARTEXITQUEUE"));
	exitQueue->addCommandToEnd(movementCommand(_lift, MV_LFT_CLOSE));
	if (!exitQueue->run(_hero))
		delete exitQueue;
}

// CLift::OnGo (MSG_LIFT_GO): the hero rides to the pressed button's floor (PASSAGE of data.xml)
void Lift::onGo() {
	if (_selected) {
		const int button = _controller->getStaticsNormal(_selected->currStatics()->_staticsId, false);
		if (button) {
			for (const PreloadItem &passage : g_ngi->_gameLoader->_preloadItems) {
				if (passage.preloadId2 != button || passage.preloadId1 != _scene->_sceneId)
					continue;
				MessageQueue *queue = new MessageQueue(_scene, true, 1); // CMessageQueue(scene, 1, 1)
				Command *ride = new Command(ANI_MAN, kCmdStartMovement, passage.param != LiftDown ? MV_MAN_LIFTDOWN : MV_MAN_LIFTUP, 0, 0, 0, 1, 0, 0, 0);
				ride->_param = -1;
				ride->setMovementParams(ANI_MAN, passage.param != LiftDown ? MV_MAN_LIFTDOWN : MV_MAN_LIFTUP, -1, false, false, false, -1, -1);
				ride->_wait = 1;
				ride->_excFlags |= 2;
				queue->addCommandToEnd(ride);
				Command *scene = new Command(passage.sceneId, kCmdSetScene, passage.param, 0, 0, 0, 1, 0, 0, 0);
				scene->_args["scene"] = g_ngi->_gameProject->_objectIds.findName(passage.sceneId);
				scene->_args["entr"] = g_ngi->_gameProject->_objectIds.findName(passage.param);
				scene->_excFlags |= 3;
				queue->addCommandToEnd(scene);
				Command *achievement = new Command(0, kCmdUser, 0, 0, 0, 0, 1, 0, 0, 0);
				achievement->_messageName = "ADD_ACHIEVEMENT_ACTIVITY";
				achievement->_args["type"] = "ADD_ACHIEVEMENT_ACTIVITY";
				achievement->_args["achievementId"] = "ACHIEVEMENT_LIFT";
				achievement->_args["procent"] = "12";
				achievement->_args["item"] = g_ngi->_gameProject->_objectIds.findName(passage.sceneId);
				achievement->_wait = 0;
				queue->addCommandToEnd(achievement);
				if (!queue->run(_hero))
					delete queue;
				return;
			}
		}
	}

	exitLift(nullptr);
	if (_selected) {
		_selected->setStatic(_controller->getStaticsNormal(_selected->currStatics()->_staticsId, false));
		_selected = nullptr;
	}
}

// CLift::StartExitQueue (MSG_LIFT_STARTEXITQUEUE): the exit queue, then MSG_SET_SAVING
void Lift::startExitQueue() {
	MessageQueue *queue = new MessageQueue(_exitQueue, 0, 0);
	queue->addCommandToEnd(messageCommand("MSG_SET_SAVING"));
	if (!queue->run(nullptr))
		delete queue;
}

} // End of namespace NGI
