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
#include "ngi/gfx.h"
#include "ngi/messages.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/luntik/dialogs.h"
#include "ngi/luntik/framework.h"
#include "ngi/luntik/ids.h"
#include "ngi/luntik/settings.h"
#include "ngi/luntik/luntik1/playhelp.h"
#include "ngi/luntik/luntik1/scenes.h"

namespace NGI {

namespace Luntik {

namespace Luntik1 {

namespace {

enum {
	ANI_SC42_BOX_BG = 6090,
	ANI_SC42_BOX_SM = 6096,
	ANI_SC42_BOX_LN = 6102,
	ANI_SC42_BOX_ST = 6108,
	ANI_SC42_BOX_TK = 6114,
	ANI_SC42_BOX_TN = 6120,
	TK_SC42_LUN_003 = 6130,
	TK_SC42_LUN_010 = 6137,
	TK_SC42_LUN_011 = 6138,
	TK_SC42_LUN_012 = 6139,
	MSG_SC42_DISABLE_BUTTON = 6140,
	MSG_SC42_ENABLE_BUTTON = 6141,
	MSG_SC42_SHOW_BUTTON = 6142,
	MSG_SC42_HIDE_BUTTON = 6143,
	MSG_SC42_BUTTON = 6144,
	MSG_SC42_ACTIVATE_BUTTON = 6145,
	MSG_SC42_BUTTON_HIDDEN = 6146,
	TK_SC42_LUN_013 = 6921,
	ANI_SC42_BAR = 7343,
	SND_42_046 = 7899,
	SND_42_047 = 7903,
	QU_SC40_FROMGAME = 8106,
	SND_00_045 = 8171,
	MSG_CHEAT_WIN = 109
};

// the six boxes in pairs: big and small, long and short, thick and thin (478064)
const int kBoxes[6] = {
	ANI_SC42_BOX_BG, ANI_SC42_BOX_SM, ANI_SC42_BOX_LN, ANI_SC42_BOX_ST, ANI_SC42_BOX_TK, ANI_SC42_BOX_TN
};

// the question of every box, TK_SC42_LUN_004 to TK_SC42_LUN_009 (47807C)
const int kQuestions[6] = {
	6131, 6132, 6133, 6134, 6135, 6136
};

// One of the six boxes (vtable 478094, 28 bytes)
class Sc42Box : public SceneObject {
public:
	// sc42_Box_ctor (413950)
	Sc42Box(int aniId, int x, int y) : _aniId(aniId), _x(x), _y(y) {}

	// sc42_Box_init (413990)
	bool init(Scene *scene) override {
		_ani = scene->findAniObjectById(_aniId, -1);

		return true;
	}

	void update(int elapsed) override;
	void onLeftDown() override;
	bool handleMessage(Command *cmd) override;

private:
	void startFirst();
	void startSecond();
	void show();
	void hide();

	int _flags = 0; // +8: 1 enabled, 2 hovered, 4 first movement, 8 second movement
	int _aniId; // +12
	int _x; // +16
	int _y; // +20
	AniObject *_ani = nullptr; // +24
};

// sc42_Box_update (4139C0)
void Sc42Box::update(int elapsed) {
	if (_flags & 1) {
		if (PlayHelp::hitCursor(_ani))
			_flags |= 2;
		else
			_flags &= 0xFD;
	}

	if (_flags & 4) {
		if (!_ani || !_ani->currMovement())
			startSecond();
	}

	if (_flags & 8) {
		if (!_ani || !_ani->currMovement())
			hide();
	}
}

// sc42_Box_onLButtonDown (413A40)
void Sc42Box::onLeftDown() {
	if ((_flags & 2) && _ani && (_ani->_flags & 4)) {
		PlayHelp::postMessage(MSG_SC42_DISABLE_BUTTON);
		PlayHelp::postMessage(MSG_SC42_BUTTON, _aniId);
	} else if (!(_flags & 1)) {
		if (_ani == g_ngi->_currentScene->findAniObjectAtPos(g_ngi->_mouseVirtX, g_ngi->_mouseVirtY))
			Popovich::sound_playById(SND_00_045, 0, 0, -1);
	}
}

// sc42_Box_startFirst (413B80)
void Sc42Box::startFirst() {
	Movement *movement = _ani->getMovementByIndex(1);

	_ani->startMovement(static_cast<uint16>(movement->_id), 0, -1);
	_flags = 4;
}

// sc42_Box_startSecond (413BB0)
void Sc42Box::startSecond() {
	Movement *movement = _ani->getMovementByIndex(2);

	_ani->startMovement(static_cast<uint16>(movement->_id), 0, -1);
	_flags = 8;
}

// sc42_Box_show (413BE0)
void Sc42Box::show() {
	Movement *movement = _ani->getMovementByIndex(1);

	_ani->show1(_x, _y, static_cast<uint16>(movement->_id), 0);
}

// sc42_Box_hide (413C10)
void Sc42Box::hide() {
	_ani->hide();
	_flags = 0;
	PlayHelp::postMessage(MSG_SC42_BUTTON_HIDDEN);
}

// sc42_Box_handleMessage (413CA0)
bool Sc42Box::handleMessage(Command *cmd) {
	switch (cmd->_messageNum) {
	case MSG_SC42_DISABLE_BUTTON:
		_flags = 0;
		return true;
	case MSG_SC42_ENABLE_BUTTON:
		_flags = 1;
		return true;
	case MSG_SC42_SHOW_BUTTON:
		if (_aniId == static_cast<uint16>(cmd->_parentId))
			show();

		return true;
	case MSG_SC42_HIDE_BUTTON:
		if (_aniId == static_cast<uint16>(cmd->_parentId))
			hide();

		return true;
	case MSG_SC42_ACTIVATE_BUTTON:
		if (_aniId == static_cast<uint16>(cmd->_parentId))
			startFirst();

		return true;
	default:
		return SceneObject::handleMessage(cmd);
	}
}

// The game (vtable 4780C0, 48 bytes): two boxes of a pair, the child picks the one asked for
class Sc42Game : public LevelObject {
public:
	// sc42_Game_ctor (413D50)
	explicit Sc42Game(Scene *scene) : LevelObject(scene) {}

	bool init(Scene *scene) override;
	void update(int elapsed) override;
	bool handleMessage(Command *cmd) override;
	// sc42_Game_isWaiting (4143E0), sc42_Game_getQuestionTalk (4143F0)
	bool canIdleHint() override { return _state == 4; }
	int hintId() override { return _target >= 0 ? kQuestions[_target] : 0; }

	void setBar(HudBar *bar) { _bar = bar; }

private:
	void onAnswer(int boxId);
	void onBoxHidden();
	void nextRound();
	void win();
	// the other box of the pair of the target
	int otherBox() const { return kBoxes[_pair + (_target + 1) % 2]; }

	int _state = 1; // +8
	int _goal = 7; // +16
	HudBar *_bar = nullptr; // +32
	int _pair = 0; // +36: 0, 2 or 4, the index of the first box of the pair
	int _target = -1; // +40: the index of the box that is asked for
};

void postButtonsEnable(bool enable) {
	PlayHelp::postMessage(enable ? MSG_SC42_ENABLE_BUTTON : MSG_SC42_DISABLE_BUTTON);
}

// sc42_postShowHide (4142B0)
void postShowHide(bool show, int boxId) {
	PlayHelp::postMessage(show ? MSG_SC42_SHOW_BUTTON : MSG_SC42_HIDE_BUTTON, boxId);
}

// sc42_Game_init (413DB0)
bool Sc42Game::init(Scene *scene) {
	if (isLevelDone())
		_bar->setValue(_goal);

	return true;
}

// sc42_Game_update (413DE0)
void Sc42Game::update(int elapsed) {
	switch (_state) {
	case 1:
		if (!PlayHelp::isTalking()) {
			_pair = 2 * (PlayHelp::cRand() % 3);
			postShowHide(true, kBoxes[_pair]);
			postShowHide(true, kBoxes[_pair + 1]);
			_target = _pair + PlayHelp::cRand() % 2;
			luntik_say(ANI_LUNTIK, kQuestions[_target]);
			_state = 2;
		}
		break;
	case 2:
		if (!PlayHelp::isTalking()) {
			postButtonsEnable(true);
			_state = 4;
		}
		break;
	case 16:
		if (!PlayHelp::isTalking())
			postShowHide(false, otherBox());
		break;
	case 32:
		if (!PlayHelp::isTalking())
			nextRound();
		break;
	case 64:
		if (!PlayHelp::isTalking()) {
			if (!isLevelDone()) {
				g_levelFlags |= 1u << _levelIndex;
				g_ngi->_modalObject = new AlbumDialog(_levelIndex);
			}

			_state = 0x8000;
		}
		break;
	case 0x8000:
		PlayHelp::postMessage(MSG_GOTO_PLAYROOM);
		break;
	default:
		break;
	}
}

// sc42_Game_handleMessage (414080)
bool Sc42Game::handleMessage(Command *cmd) {
	switch (cmd->_messageNum) {
	case MSG_CHEAT_WIN:
		win();
		return true;
	case MSG_SC42_BUTTON:
		onAnswer(static_cast<uint16>(cmd->_parentId));
		return true;
	case MSG_SC42_BUTTON_HIDDEN:
		onBoxHidden();
		return true;
	default:
		return SceneObject::handleMessage(cmd);
	}
}

// sc42_Game_onAnswer (4140D0)
void Sc42Game::onAnswer(int boxId) {
	_state = 8;
	postButtonsEnable(false);

	if (_goal > _rightAnswers) {
		registerAnswer(boxId == kBoxes[_target]);

		if (boxId == kBoxes[_target]) {
			Popovich::sound_playById(SND_42_046, 0, 0, -1);
			luntik_say(ANI_LUNTIK, TK_SC42_LUN_010);
			PlayHelp::postMessage(MSG_SC42_ACTIVATE_BUTTON, kBoxes[_target]);
		} else {
			Popovich::sound_playById(SND_42_047, 0, 0, -1);
			luntik_say(ANI_LUNTIK, TK_SC42_LUN_011);
			postShowHide(false, kBoxes[_target]);
			postShowHide(false, otherBox());
		}
	}
}

// sc42_Game_onBoxHidden (4141B0)
void Sc42Game::onBoxHidden() {
	if (_state == 8)
		_state = 16;
	else if (_state == 16)
		_state = 32;
}

// sc42_Game_nextRound (4141D0)
void Sc42Game::nextRound() {
	if (_goal <= _rightAnswers) {
		win();
		return;
	}

	if (!isLevelDone())
		_bar->setValue(_rightAnswers);

	_state = 1;
	luntik_say(ANI_LUNTIK, TK_SC42_LUN_003);
}

// sc42_Game_win (4143C0)
void Sc42Game::win() {
	_state = 64;
	settings_saveLevelFlags();
	luntik_say(ANI_LUNTIK, TK_SC42_LUN_012);
}

} // End of anonymous namespace

// sc42_messageHandler (4135B0)
int sc42_messageHandler(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	for (uint i = 0; i < sceneObjects().size(); i++)
		sceneObjects()[i]->handleMessage(cmd);

	if (cmd->_messageNum == MSG_HELP_TALK)
		luntik_say(ANI_LUNTIK, TK_SC42_LUN_013);
	else if (cmd->_messageNum == MSG_GOTO_PLAYROOM)
		PlayHelp::preloadScene(SC_40, QU_SC40_FROMGAME);

	return 0;
}

// sc42_init (413620): the six boxes, the bar, the game and the hints
void sc42_init(Scene *scene, const Entrance &entrance) {
	addSceneObject(new Sc42Box(ANI_SC42_BOX_BG, 508, 335));
	addSceneObject(new Sc42Box(ANI_SC42_BOX_SM, 622, 373));
	addSceneObject(new Sc42Box(ANI_SC42_BOX_LN, 564, 316));
	addSceneObject(new Sc42Box(ANI_SC42_BOX_ST, 453, 354));
	addSceneObject(new Sc42Box(ANI_SC42_BOX_TK, 618, 350));
	addSceneObject(new Sc42Box(ANI_SC42_BOX_TN, 440, 383));

	HudBar *bar = new HudBar(ANI_SC42_BAR, 503, 44, 0);

	addSceneObject(bar);

	Sc42Game *game = new Sc42Game(scene);

	game->setBar(bar);
	addSceneObject(game);
	idleHints_createLevel(scene, game);
}

} // End of namespace Luntik1

} // End of namespace Luntik

} // End of namespace NGI
