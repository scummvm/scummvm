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
	ANI_SC41_KUZA = 5957,
	ANI_SC41_MILA = 5960,
	ANI_SC41_PCHEL = 5963,
	ANI_SC41_BUG = 5967,
	MV_LUN_EAT = 5970,
	ANI_SC41_BAR = 5975,
	ANI_SC41_PICS = 5979,
	MV_SC41_PICS = 5980,
	TK_SC41_LUN_003 = 6065,
	TK_SC41_LUN_004 = 6066,
	TK_SC41_LUN_005 = 6067,
	TK_SC41_LUN_006 = 6068,
	MSG_SC41_ENABLE_BUTTON = 6074,
	MSG_SC41_DISABLE_BUTTON = 6075,
	MSG_SC41_BUTTON = 6076,
	SND_41_002 = 6713,
	TK_SC41_LUN_007 = 6920,
	SND_41_031 = 7898,
	SND_41_032 = 7902,
	QU_SC40_FROMGAME = 8106,
	SND_00_045 = 8171,
	MSG_CHEAT_WIN = 109
};

// what the speakers say of the shapes (477FC4): four rows of four, Mila (unused), Kuza, bee, bug
const int kShapeTalks[16] = {
	6057, 6058, 6059, 6060,
	6049, 6050, 6051, 6052,
	6053, 6054, 6055, 6056,
	6061, 6062, 6063, 6064
};

// One of the three friends who name a shape (vtable 478004, 20 bytes)
class Sc41Friend : public SceneObject {
public:
	// sc41_Friend_ctor (412A50)
	explicit Sc41Friend(int aniId) : _aniId(aniId) {}

	// sc41_Friend_init (412A80)
	bool init(Scene *scene) override {
		_ani = scene->findAniObjectById(_aniId, -1);

		return true;
	}

	void update(int elapsed) override;
	void onLeftDown() override;
	bool handleMessage(Command *cmd) override;

	int _flags = 0; // +8: 1 enabled, 2 hovered
	int _aniId; // +12
	AniObject *_ani = nullptr; // +16
};

// sc41_Friend_update (412AB0)
void Sc41Friend::update(int elapsed) {
	if (_flags & 1) {
		if (PlayHelp::hitCursor(_ani))
			_flags |= 2;
		else
			_flags &= 0xFD;
	}
}

// sc41_Friend_onLButtonDown (412AF0)
void Sc41Friend::onLeftDown() {
	if (_flags & 2) {
		PlayHelp::postMessage(MSG_SC41_BUTTON, _aniId);
	} else if (!(_flags & 1)) {
		if (_ani == g_ngi->_currentScene->findAniObjectAtPos(g_ngi->_mouseVirtX, g_ngi->_mouseVirtY))
			Popovich::sound_playById(SND_00_045, 0, 0, -1);
	}
}

// sc41_Friend_handleMessage (412BE0)
bool Sc41Friend::handleMessage(Command *cmd) {
	if (cmd->_messageNum == MSG_SC41_ENABLE_BUTTON) {
		_flags |= 1;
		return true;
	}

	if (cmd->_messageNum == MSG_SC41_DISABLE_BUTTON) {
		_flags &= 0xFC;
		return true;
	}

	return SceneObject::handleMessage(cmd);
}

// The game (vtable 478030, 72 bytes): the friends name a shape, the child clicks the right one
class Sc41Game : public LevelObject {
public:
	// sc41_Game_ctor (412C20)
	explicit Sc41Game(Scene *scene) : LevelObject(scene) {}

	bool init(Scene *scene) override;
	void update(int elapsed) override;
	bool handleMessage(Command *cmd) override;
	// sc41_Game_isWaiting (413570)
	bool canIdleHint() override { return _state == 8; }

	void setBar(HudBar *bar) { _bar = bar; }

private:
	int pickShapeForSpeaker();
	void pickCorrectSpeaker();
	void makeTalk(Command *cmd, int speaker);
	void onAnswer(int aniId);
	void nextRound();
	void win();

	int _state = 1; // +8
	int _goal = 10; // +16
	int _shape = 0; // +32: the shape that is shown, the frame of the pictures
	int _speaker = -1; // +36: which of the three names it, then the ani of that speaker
	int _ticks = 0; // +40
	Common::Array<int> _namedShapes; // +44: the shapes the speakers named in the round
	AniObject *_pics = nullptr; // +64
	HudBar *_bar = nullptr; // +68
};

// sc41_Game_init (412CD0)
bool Sc41Game::init(Scene *scene) {
	_pics = scene->findAniObjectById(ANI_SC41_PICS, -1);
	_pics->startMovement(MV_SC41_PICS, 0, -1);
	_pics->setFlags(_pics->_flags & 0xFFFE);

	if (isLevelDone())
		_bar->setValue(_goal);

	return true;
}

// sc41_Game_update (412D30)
void Sc41Game::update(int elapsed) {
	switch (_state) {
	case 1:
		if (!PlayHelp::isTalking()) {
			_shape = PlayHelp::cRand() % 4;
			_pics->currMovement()->setCurFrame(_shape);
			Popovich::sound_playById(SND_41_002, 0, 0, -1);
			_state = 2;
		}
		break;
	case 2:
	case 4:
		// the step of the state 4 follows the one of the state 2 at once
		if (_state == 2) {
			if (!PlayHelp::isTalking()) {
				MessageQueue *queue = new MessageQueue(10000);

				pickCorrectSpeaker();

				for (int i = 1; i < 4; i++) {
					Command *cmd = new Command();

					makeTalk(cmd, i);
					queue->addCommandToEnd(cmd);
				}

				queue->run(nullptr);
			}

			_state = 4;
		}

		if (!PlayHelp::isTalking())
			_ticks++;

		if (_ticks > 4) {
			PlayHelp::postMessage(MSG_SC41_ENABLE_BUTTON);
			_state = 8;
		}
		break;
	case 16:
		if (!PlayHelp::isTalking()) {
			g_heroLuntik->startMovement(MV_LUN_EAT, 0, -1);
			_state = 64;
		}
		break;
	case 32:
		if (!PlayHelp::isTalking())
			nextRound();
		break;
	case 64:
		if (!g_heroLuntik->currMovement())
			nextRound();
		break;
	case 128:
		if (PlayHelp::isTalking())
			return;

		if (!isLevelDone()) {
			g_levelFlags |= 1u << _levelIndex;
			g_ngi->_modalObject = new AlbumDialog(_levelIndex);
		}

		_state = 256;
		break;
	case 256:
		PlayHelp::postMessage(MSG_GOTO_PLAYROOM);
		break;
	default:
		break;
	}
}

// sc41_Game_handleMessage (4130C0)
bool Sc41Game::handleMessage(Command *cmd) {
	if (cmd->_messageNum == MSG_CHEAT_WIN) {
		win();
		return true;
	}

	if (cmd->_messageNum == MSG_SC41_BUTTON) {
		onAnswer(static_cast<uint16>(cmd->_parentId));
		return true;
	}

	return SceneObject::handleMessage(cmd);
}

// sc41_Game_pickShapeForSpeaker (413100): the right shape for the chosen speaker, else another one
int Sc41Game::pickShapeForSpeaker() {
	if (_speaker == static_cast<int>(_namedShapes.size())) {
		_namedShapes.push_back(_shape);

		return _shape;
	}

	int shape = PlayHelp::cRand() % 4;

	for (int i = 0; i < static_cast<int>(_namedShapes.size()); i++) {
		if (shape == _namedShapes[i] || shape == _shape) {
			shape = PlayHelp::cRand() % 4;
			i = -1;
		}
	}

	_namedShapes.push_back(shape);

	return shape;
}

// sc41_Game_pickCorrectSpeaker (4132F0)
void Sc41Game::pickCorrectSpeaker() {
	_speaker = PlayHelp::cRand() % 3;
}

// sc41_makeTalk (413310): the command that makes the speaker say the name of a shape
void Sc41Game::makeTalk(Command *cmd, int speaker) {
	cmd->_cmd = kCmdUnused11;
	cmd->_wait = 1;

	switch (speaker) {
	case 0:
		cmd->_parentId = ANI_SC41_MILA;
		break;
	case 1:
		cmd->_parentId = ANI_SC41_KUZA;
		break;
	case 2:
		cmd->_parentId = ANI_SC41_PCHEL;
		break;
	case 3:
		cmd->_parentId = ANI_SC41_BUG;
		break;
	default:
		break;
	}

	const int shape = pickShapeForSpeaker();

	if (shape == _shape)
		_speaker = static_cast<uint16>(cmd->_parentId);

	cmd->_messageNum = kShapeTalks[4 * speaker + shape];
}

// sc41_Game_onAnswer (4133A0)
void Sc41Game::onAnswer(int aniId) {
	PlayHelp::postMessage(MSG_SC41_DISABLE_BUTTON);

	if (_goal > _rightAnswers) {
		registerAnswer(aniId == _speaker);

		if (aniId == _speaker) {
			Popovich::sound_playById(SND_41_031, 0, 0, -1);
			_state = 16;
			luntik_say(ANI_LUNTIK, TK_SC41_LUN_003);
			_pics->currMovement()->setCurFrame(4);

			if (!isLevelDone())
				_bar->setValue(_rightAnswers);
		} else {
			Popovich::sound_playById(SND_41_032, 0, 0, -1);
			_state = 32;
			luntik_say(ANI_LUNTIK, TK_SC41_LUN_004);
			_pics->currMovement()->setCurFrame(5);
		}
	}
}

// sc41_Game_nextRound (413460)
void Sc41Game::nextRound() {
	_namedShapes.clear();
	_ticks = 0;

	if (_goal <= _rightAnswers) {
		win();
	} else {
		_state = 1;
		luntik_say(ANI_LUNTIK, TK_SC41_LUN_005);
	}
}

// sc41_Game_win (413550)
void Sc41Game::win() {
	_state = 128;
	settings_saveLevelFlags();
	luntik_say(ANI_LUNTIK, TK_SC41_LUN_006);
}

} // End of anonymous namespace

// sc41_messageHandler (4127F0)
int sc41_messageHandler(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	for (uint i = 0; i < sceneObjects().size(); i++)
		sceneObjects()[i]->handleMessage(cmd);

	if (cmd->_messageNum == MSG_HELP_TALK)
		luntik_say(ANI_LUNTIK, TK_SC41_LUN_007);
	else if (cmd->_messageNum == MSG_GOTO_PLAYROOM)
		PlayHelp::preloadScene(SC_40, QU_SC40_FROMGAME);

	return 0;
}

// sc41_init (412860): the three friends, the bar, the game and the hints
void sc41_init(Scene *scene, const Entrance &entrance) {
	addSceneObject(new Sc41Friend(ANI_SC41_KUZA));
	addSceneObject(new Sc41Friend(ANI_SC41_PCHEL));
	addSceneObject(new Sc41Friend(ANI_SC41_BUG));

	HudBar *bar = new HudBar(ANI_SC41_BAR, 315, 30, 0);

	addSceneObject(bar);

	Sc41Game *game = new Sc41Game(scene);

	game->setBar(bar);
	addSceneObject(game);
	idleHints_createLevel(scene, game);
}

} // End of namespace Luntik1

} // End of namespace Luntik

} // End of namespace NGI
