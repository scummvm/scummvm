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
#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/constants.h"

#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/messages.h"
#include "ngi/gameloader.h"
#include "ngi/modal.h"
#include "ngi/motion.h"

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

namespace {

// CLiftController (the scene SC_LIFT, pushed over the scene by CLift::SwitchToBigView): a panel with a big copy of every lift button of the
// scene. A tap on an enabled button lights it (CLiftController::OnMouseLKeyUp), 100 ms later its button of the scene is pressed
// (CLift::OnButtonUpBig, lift_animateButton) and the panel closes; a tap anywhere else closes it.
class ModalLiftView : public BaseModalObject {
public:
	explicit ModalLiftView(Scene &view) : _view(view) {}

	const Scene *getScene() const override { return &_view; }

	~ModalLiftView() override {
		for (const Button &button : _buttons) {
			_view.removeAni(button.big);
			delete button.big;
		}
	}

	// CLift::SwitchToBigView + CLiftController::SortButtons
	bool open() {
		_background = _view.findPictureObjectById(23038, 0); // PIC_LIFT_BGR
		AniObject *bigButton = _view.findAniObjectById(23039, 0); // ANI_LIFTBUTTON_BIG
		if (!_background || !bigButton) {
			debugC(2, kDebugSceneLogic, "ModalLiftView: background %p, big button %p", (void *)_background, (void *)bigButton);
			return false;
		}

		Common::Array<AniObject *> small;
		for (AniObject *ani : g_ngi->_currentScene->_renderableAnis) {
			if (ani->_id == ANI_LIFTBUTTON && ani->_statics)
				small.push_back(ani);
		}
		// LiftButtonSort: by y, equal y by x
		for (uint i = 1; i < small.size(); ++i) {
			for (uint j = i; j > 0; --j) {
				const AniObject *a = small[j - 1];
				const AniObject *b = small[j];
				if (!(a->_y == b->_y ? a->_x > b->_x : a->_y > b->_y))
					break;
				SWAP(small[j - 1], small[j]);
			}
		}
		if (small.empty()) {
			debugC(2, kDebugSceneLogic, "ModalLiftView: the scene has no lift buttons");
			return false;
		}

		for (uint i = 0; i < small.size(); ++i) {
			AniObject *big = new AniObject(bigButton);
			_view.addAni(big, true);
			big->_flags |= 4;
			big->_statics = big->getStatic(small[i]->_statics->_staticsId - 30);
			Common::Point center(_background->_x + 52 + (i & 1) * 65, _background->_y + 64 + (i >> 1) * 85);
			if (i + 1 == small.size() && small[i]->_x > small[0]->_x)
				center.x = _background->_x + 52 + 65;
			big->setCenter(center);

			Button button;
			button.big = big;
			button.small = small[i];
			_buttons.push_back(button);
		}

		return true;
	}

	bool init(int elapsed) override {
		if (_finished)
			return false;
		if (_selected) {
			_time += elapsed;
			if (_time > 100) {
				g_ngi->lift_animateButton(_selected->small);
				return false;
			}
		}
		return true;
	}

	void update() override {
		g_ngi->_currentScene->render();
		if (g_ngi->_inventoryScene && g_ngi->_inventoryScene->_guiManager)
			g_ngi->_inventoryScene->_guiManager->render(g_ngi->_backgroundSurface);
		_background->render();
		for (const Button &button : _buttons)
			button.big->render();
	}

	bool handleMessage(Command *cmd) override {
		if (cmd->_cmd != kCmdMessage || cmd->_messageNum != kMsgLButtonUp)
			return false;
		if (_selected)
			return true;

		AniObject *hit = _view.findAniObjectAtPos(cmd->_x, cmd->_y);
		if (hit && hit->_id == 23039 && hit->_statics && (hit->_statics->_staticsId - 23040) % 3 == 0) {
			for (Button &button : _buttons) {
				if (button.big == hit)
					_selected = &button;
			}
		}
		if (!_selected) {
			_finished = true;
			return true;
		}

		g_ngi->playSound(SND_CMN_032, 0);
		hit->_statics = hit->getStatic(hit->_statics->_staticsId + 2); // CLiftController::GetStaticsHilite
		return true;
	}

	bool pollEvent() override { return true; }
	void saveload() override {}

private:
	struct Button {
		AniObject *big = nullptr;
		AniObject *small = nullptr;
	};

	Scene &_view;
	PictureObject *_background = nullptr;
	Common::Array<Button> _buttons;
	Button *_selected = nullptr;
	int _time = 0;
	bool _finished = false;
};

} // End of anonymous namespace

// CLift::OnButtonUp (the tap on the lift door or on a GD_SCn_LIFT area of the scene): CLift::SwitchToBigView
bool NGIEngine::lift_switchToBigView() {
	uint32 viewId;
	if (!_lift || !_liftEnterMQ || _modalObject || !_aniMan || !_aniMan->isIdle() || !getGameLoaderInteractionController()->_enabled ||
			!_gameProject->_objectIds.findId("SC_LIFT", viewId)) {
		debugC(2, kDebugSceneLogic, "lift_switchToBigView: not now (lift %p, enter queue %p, modal %p, idle %d)", (void *)_lift, (void *)_liftEnterMQ,
			(void *)_modalObject, _aniMan ? _aniMan->isIdle() : -1);
		return false;
	}

	Scene *view = findScene(viewId);
	if (!view) {
		debugC(2, kDebugSceneLogic, "lift_switchToBigView: scene %d is not loaded", viewId);
		return false;
	}

	Common::ScopedPtr<ModalLiftView> modal(new ModalLiftView(*view));
	if (!modal->open())
		return false;

	modal->_parentObj = _modalObject;
	_modalObject = modal.release();
	return true;
}

void NGIEngine::lift_setButton(const char *name, int state) {
	GameVar *var = lift_buttonStates();

	if (var)
		var->setSubVarAsInt(name, isAndroidFullPipe() ? lift_androidButton(state) : state);
}

// CLift::ResetButtons (CStateManager::SetStartStates): every button starts pushed
void NGIEngine::lift_resetButtons() {
	GameVar *var = lift_buttonStates();

	if (!var || !isAndroidFullPipe())
		return;

	static const char *const floors[10] = { sO_Level0, sO_Level1, sO_Level2, sO_Level3, sO_Level4, sO_Level5, sO_Level6, sO_Level7, sO_Level8, sO_Level9 };

	for (int floor = 0; floor < 10; ++floor)
		var->setSubVarAsInt(floors[floor], kLiftButtonBase + 3 * (floor == 0 ? 9 : floor - 1) + 1);
}

void NGIEngine::lift_init(Scene *sc, int enterSeq, int exitSeq) {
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

	// Android: the buttons are copies of the animation of the common scene (ADDANI) and only in the list of the drawn animations
	Common::Array<AniObject *> &anis = isAndroidFullPipe() ? sc->_renderableAnis : sc->_aniObjects;

	for (uint i = 0; i < anis.size(); i++) {
		AniObject *ani = anis[i];

		if (ani->_id == ANI_LIFTBUTTON)
			ani->_statics = ani->getStatic(lift_getButtonIdP(ani->_statics->_staticsId));
	}

	GameVar *var = lift_buttonStates();
	if (var) {
		for (var = var->_subVars; var; var = var->_nextVarObj) {
			for (uint i = 0; i < anis.size(); i++) {
				AniObject *ani = anis[i];

				if (ani->_id == ANI_LIFTBUTTON) {
					int id = lift_getButtonIdN(ani->_statics->_staticsId);

					if (id == var->_value.intValue)
						ani->_statics = ani->getStatic(id);
				}

			}
		}
	}
}

void NGIEngine::lift_exitSeq(Command *cmd) {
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
	if (_lift->_movement) {
		if (_lift->_movement->_id == MV_LFT_CLOSE) {
			_lift->setQueue(nullptr);
		} else if (_lift->_movement->_id == MV_LFT_OPEN) {
			int ph = _lift->_movement->_curFrame;

			_lift->setStatic(ST_LFT_OPEN_NEW);
			_lift->startMovement(MV_LFT_CLOSE, 0, -1);

			if (_lift->_movement->_currMovement)
				_lift->_movement->setCurFrame(_lift->_movement->_currMovement->_phases.size() - ph);
			else
				_lift->_movement->setCurFrame(_lift->_movement->_phases.size() - ph);
		} else {
			_lift->setStatic(ST_LFT_OPEN_NEW);

			_lift->startMovement(MV_LFT_CLOSE, 0, -1);
		}
	} else {
		if (_lift->_statics->_staticsId == ST_LFT_CLOSED ) {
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
	MessageQueue *mq;
	Command *ex;

	if (abs(_liftX - _aniMan->_x) > 1 || abs(_liftY - _aniMan->_y) > 1 || _aniMan->_movement || _aniMan->_statics->_staticsId != ST_MAN_UP) {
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
	if (_lift->_movement) {
		if (_lift->_movement->_id == MV_LFT_OPEN) {
			_lift->setQueue(nullptr);
		} else if (_lift->_movement->_id == MV_LFT_CLOSE) {
			int idx = _lift->_movement->_curFrame;

			_lift->setStatic(ST_LFT_CLOSED);
			_lift->startMovement(MV_LFT_OPEN, 0, -1);

			if (_lift->_movement->_currMovement)
				_lift->_movement->setCurFrame(_lift->_movement->_currMovement->_phases.size() - idx);
			else
				_lift->_movement->setCurFrame(_lift->_movement->_phases.size() - idx);
		} else {
			_lift->setStatic(ST_LFT_CLOSED);
			_lift->startMovement(MV_LFT_OPEN, 0, -1);
		}
	} else if (_lift->_statics->_staticsId == ST_LFT_OPEN_NEW) {
		_lift->setStatic(ST_LFT_OPEN_NEW);
	} else {
		_lift->startMovement(MV_LFT_OPEN, 0, -1);
	}
}

void NGIEngine::lift_clickButton() {
	if (_lastLiftButton)
		lift_walkAndGo();
}

void NGIEngine::lift_goAnimation() {
	if (_lastLiftButton) {
		int parentId = _currentScene->_sceneId;
		int buttonId = lift_getButtonIdN(_lastLiftButton->_statics->_staticsId);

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

				if (isAndroidFullPipe()) {
					// CLift::OnGo: the SETSC command names the destination scene and its entrance (the data.xml PASSAGE)
					ex = new Command(pre.sceneId, kCmdSetScene, pre.param, 0, 0, 0, 1, 0, 0, 0);
				} else {
					ex = new Command(parentId, kCmdMessage, kMsgPreloadScene, 0, 0, 0, 1, 0, 0, 0);

					ex->_param = buttonId;
				}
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
		_lastLiftButton->_statics = _lastLiftButton->getStatic(lift_getButtonIdN(_lastLiftButton->_statics->_staticsId));
		_lastLiftButton = nullptr;
	}
}

void NGIEngine::lift_animateButton(AniObject *button) {
	int butId = lift_getButtonIdP(button->_statics->_staticsId);

	if (butId && butId != button->_statics->_staticsId) {
		if (button == _lastLiftButton) {
			playSound(SND_CMN_032, 0);
		} else {
			if (_lastLiftButton) {
				int id = lift_getButtonIdN(_lastLiftButton->_statics->_staticsId);

				if (id)
					_lastLiftButton->_statics = _lastLiftButton->getStatic(id);

				_lastLiftButton = nullptr;
			}

			if (_aniMan->isIdle() && !(_aniMan->_flags & 0x100)) {
				_lastLiftButton = button;
				button->_statics = button->getStatic(butId);

				Command *ex = new Command(0, kCmdSound, SND_CMN_032, 0, 0, 0, 1, 0, 0, 0);
				ex->_excFlags |= 3;
				ex->_z = 1;
				ex->postMessage();

				int id = lift_getButtonIdH(_lastLiftButton->_statics->_staticsId);

				if (id) {
					_lastLiftButton->_statics = _lastLiftButton->getStatic(id);

					lift_walkAndGo();
				}
			}
		}
	}
}

void NGIEngine::lift_startExitQueue() {
	MessageQueue *mq = new MessageQueue(_liftExitMQ, 0, 0);

	mq->run(nullptr);
}

void NGIEngine::lift_hoverButton(Command *cmd) {
	if (_lastLiftButton) {
		if (!(cmd->_param & 2) || _liftX != cmd->_x || _liftY != cmd->_y) {
			_lastLiftButton->_statics = _lastLiftButton->getStatic(lift_getButtonIdN(_lastLiftButton->_statics->_staticsId));
			_lastLiftButton = nullptr;
		}
	}
}

bool NGIEngine::lift_checkButton(const char *varName) {
	GameVar *var = lift_buttonStates();

	if (var)
		return lift_getButtonIdP(var->getSubVarByName(varName)->_value.intValue) > 0;

	return false;
}

void NGIEngine::lift_setButtonStatics(Scene *sc, int buttonId) {
	Common::Array<AniObject *> &anis = isAndroidFullPipe() ? sc->_renderableAnis : sc->_aniObjects;

	for (uint i = 0; i < anis.size(); i++) {
		AniObject *ani = anis[i];

		if (ani->_id == ANI_LIFTBUTTON) {
			int id = lift_getButtonIdN(ani->_statics->_staticsId);

			if (id == buttonId)
				ani->_statics = ani->getStatic(id);
		}
	}
}


} // End of namespace NGI
