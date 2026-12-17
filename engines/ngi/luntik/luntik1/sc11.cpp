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
#include "ngi/gameloader.h"
#include "ngi/messages.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/luntik/framework.h"
#include "ngi/luntik/ids.h"
#include "ngi/luntik/settings.h"
#include "ngi/luntik/luntik1/p2common.h"
#include "ngi/luntik/luntik1/scenes.h"

namespace NGI {

namespace Luntik {

namespace Luntik1 {

namespace {

enum {
	ANI_SC11_PCHEL = 5046,
	MV_SC11_PCHEL_DEF = 5047,
	ST_SC11_PCHEL = 5048,
	MV_SC11_PCHEL_DN = 5051,
	MV_SC11_PCHEL_TAKE_PYLCA = 5052,
	ANI_SC11_PCH01 = 5053,
	PIC_SC11_01_ACT = 5231,
	MSG_SC11_BUTTON = 5241,
	MSG_SC11_ENABLE_BUTTON = 5242,
	MSG_SC11_DISABLE_BUTTON = 5243,
	QU_SC11_01 = 5244,
	MSG_SC11_STARTNEW = 5254,
	TK_SC11_LUN_002 = 5258,
	TK_SC11_LUN_003 = 5259,
	TK_SC11_LUN_004 = 5260,
	ANI_SC11_BAR = 5261,
	TK_SC11_LUN_005 = 6913,
	TK_SC11_LUN_006 = 6930,
	TK_SC11_LUN_007 = 6931,
	QU_SC10_FROMGAME = 8103,
	QU_SC11_LOOSE = 8144,
	SND_11_032 = 8157,
	MSG_SC11_PLAY_SND = 8167,
	SND_00_045 = 8171,
	MSG_SC11_CHEAT_WIN = 109
};

// the state of the bee
enum {
	kBeeReady = 1,
	kBeeFlyingOut = 2,
	kBeeDone = 4,
	kBeeTaking = 8,
	kBeeFlyingDown = 0x10,
	kBeeIdle = 0x20
};

// the state of the level
enum {
	kStart = 0,
	kAnswered = 1,
	kWaitPress = 2,
	kButtonsOn = 4,
	kWon = 8,
	kAlbumDone = 16,
	kLost = 32
};

// the result of an answer (the state of sc11_Answer)
enum {
	kRight = 1,
	kTooBig = 2,
	kTooSmall = 4
};

// The bee that takes the pollen (vtable 47784C, 20 bytes)
class Sc11Pchel : public SceneObject {
public:
	// sc11_Pchel_init (409870)
	bool init(Scene *scene) override {
		_ani = scene->findAniObjectById(ANI_SC11_PCHEL, -1);
		_state = kBeeReady;

		return true;
	}

	// sc11_Pchel_update (4098A0)
	void update(int elapsed) override {
		if ((_state & kBeeFlyingOut) && !isMoving()) {
			_state = kBeeTaking;

			// guard: the original reads the hero without a test
			if (g_heroLuntik)
				g_heroLuntik->setFlags(g_heroLuntik->_flags | 2);
		}

		if ((_state & kBeeTaking) && !isMoving())
			nextStep();

		if ((_state & kBeeFlyingDown) && !isMoving()) {
			_state = kBeeDone;

			if (g_heroLuntik)
				g_heroLuntik->setFlags(g_heroLuntik->_flags & 0xFFFD);
		}
	}

	// sc11_Pchel_nextStep (409930)
	void nextStep() {
		if (_counter) {
			_ani->startMovement(MV_SC11_PCHEL_TAKE_PYLCA, 0, -1);
			_counter--;
		} else {
			_state = kBeeFlyingDown;
			_ani->startMovement(MV_SC11_PCHEL_DN, 0, -1);
		}
	}

	// sc11_Pchel_start (409970)
	void start(int count) {
		_state = kBeeFlyingOut;
		_counter = count;
		_ani->setStatic(ST_SC11_PCHEL);
	}

	// sc11_Pchel_idle (409990)
	void idle() {
		_state = kBeeIdle;
		_ani->setStatic(ST_SC11_PCHEL);
		_ani->startMovement(MV_SC11_PCHEL_DEF, 0, -1);
	}

	int _state = 0; // +8
	int _counter = 0; // +12: the pollen still to take
	AniObject *_ani = nullptr; // +16

private:
	bool isMoving() const {
		return _ani && _ani->currMovement();
	}
};

// The animation of the answer of the child (vtable 477878, 20 bytes), made by the level
class Sc11Answer : public SceneObject {
public:
	// sc11_Answer_ctor (4099C0)
	Sc11Answer(int answer, int result) : _result(result), _answer(answer) {}

	// sc11_Answer_init (4099F0)
	bool init(Scene *scene) override {
		if (_answer >= 1 && _answer <= 10) {
			_ani = scene->findAniObjectById(ANI_SC11_PCH01 + 12 * (_answer - 1), -1);
			runQueueByIdWithAni(nullptr, QU_SC11_01 + _answer - 1, 0);
		}

		_result |= 0x10;

		return true;
	}

	// sc11_Answer_update (409B80)
	void update(int elapsed) override {
		const int result = _result;

		if ((_result & 0x10) && !isMoving()) {
			int movementId = 0;
			Movement *movement = nullptr;

			if (result & kRight)
				movement = _ani ? _ani->getMovementByIndex(3) : nullptr;
			else if (result & kTooBig)
				movement = _ani ? _ani->getMovementByIndex(4) : nullptr;
			else if (result & kTooSmall)
				movement = _ani ? _ani->getMovementByIndex(5) : nullptr;

			if (movement)
				movementId = static_cast<uint16>(movement->_id);

			// guard: the original starts the movement of a missing ani
			if (_ani)
				_ani->startMovement(movementId, 0, -1);

			_result = (_result & 0xFFFFFFCF) | 0x20;
		}

		if ((_result & 0x20) && !isMoving()) {
			if (_ani)
				_ani->hide();

			postGameMessage(MSG_SC11_STARTNEW);
			release(true);
		}
	}

	int _result; // +8: 1 right, 2 too big, 4 too small, then 0x10 runs and 0x20 ends
	int _answer; // +12
	AniObject *_ani = nullptr; // +16

private:
	bool isMoving() const {
		return _ani && _ani->currMovement();
	}
};

// A number button (vtable 4778A4, 24 bytes)
class Sc11Button : public SceneObject {
public:
	// sc11_Button_ctor (409C90)
	Sc11Button(int pictureId, int value) : _pictureId(pictureId), _value(value) {}

	// sc11_Button_init (409CC0)
	bool init(Scene *scene) override {
		_picture = scene->findPictureObjectById(static_cast<uint16>(_pictureId), 0);

		return true;
	}

	// sc11_Button_update (409CE0)
	void update(int elapsed) override {
		if (!(_flags & 1) || !_picture)
			return;

		_picture->_flags |= 4;

		PictureObject *under = g_ngi->_currentScene->findPictureObjectAtPos(g_ngi->_mouseVirtX, g_ngi->_mouseVirtY);

		if (_picture == under) {
			_flags |= 2;
		} else {
			_flags &= ~2;
			_picture->_flags &= ~4;
		}
	}

	// sc11_Button_onLButtonDown (409D50)
	void onLeftDown() override {
		if (_flags & 2) {
			postGameMessage(MSG_SC11_BUTTON, _value);
		} else if (!(_flags & 1) && _picture) {
			_picture->_flags |= 4;

			if (_picture == g_ngi->_currentScene->findPictureObjectAtPos(g_ngi->_mouseVirtX, g_ngi->_mouseVirtY))
				Popovich::sound_playById(SND_00_045, 0, 0, -1);

			_picture->_flags &= ~4;
		}
	}

	// sc11_Button_handleMessage (409E50)
	bool handleMessage(Command *cmd) override {
		if (cmd->_messageNum == MSG_SC11_ENABLE_BUTTON) {
			_flags |= 1;

			return true;
		}

		if (cmd->_messageNum == MSG_SC11_DISABLE_BUTTON) {
			_flags &= ~3;

			if (_picture)
				_picture->_flags &= ~4;

			return true;
		}

		return SceneObject::handleMessage(cmd);
	}

	int _flags = 0; // +8: 1 enabled, 2 hovered
	int _pictureId; // +12
	PictureObject *_picture = nullptr; // +16
	int _value; // +20
};

// The level (vtable 4778D0, 48 bytes)
class Sc11Level : public LevelObject {
public:
	// sc11_Level_ctor (409EA0)
	Sc11Level(Scene *scene, Sc11Pchel *bee) : LevelObject(scene), _bee(bee) {}

	// sc12_Level_setBar (40B620), the same method serves SC_11
	void setBar(HudBar *bar) {
		_bar = bar;
	}

	// sc11_Level_init (409EE0)
	bool init(Scene *scene) override {
		if (isLevelDone())
			_bar->setValue(_rounds);

		return true;
	}

	// sc11_Level_update (409F10)
	void update(int elapsed) override {
		if (sceneIsTalking())
			return;

		if (_bee->_state & kBeeReady) {
			if (_state == kAnswered) {
				if (needsHelp()) {
					game_postLooseInGame();
					_state = kLost;
				} else {
					luntik_say(ANI_LUNTIK, TK_SC11_LUN_007);
					_state = kStart;
				}
			} else {
				_target = gameRand() % 10 + 1;
				_bee->start(_target);
			}
		} else if (_bee->_state & kBeeDone) {
			if (_state == kWaitPress) {
				postGameMessage(MSG_SC11_ENABLE_BUTTON);
				_state = kButtonsOn;
			} else if (_state != kButtonsOn) {
				luntik_say(ANI_LUNTIK, TK_SC11_LUN_006);
				_state = kWaitPress;
			}
		}

		if (_state == kWon) {
			levelOpenAlbum(this);
			_state = kAlbumDone;
		} else if (_state == kAlbumDone) {
			postGameMessage(MSG_GOTO_PLAYROOM);
		}
	}

	// sc11_Level_handleMessage (40A140)
	bool handleMessage(Command *cmd) override {
		switch (cmd->_messageNum) {
		case MSG_SC11_CHEAT_WIN:
			win();
			return true;
		case MSG_SC11_BUTTON:
			onAnswer(static_cast<uint16>(cmd->_parentId));
			return true;
		case MSG_SC11_STARTNEW:
			nextRound();
			return true;
		case MSG_SC11_PLAY_SND:
			Popovich::sound_playById(countSound(), 0, 0, -1);
			return true;
		default:
			return SceneObject::handleMessage(cmd);
		}
	}

	// sc11_Level_canHelpTalk (40A520): the bee is done
	bool canIdleHint() override {
		return (_bee->_state & kBeeDone) != 0;
	}

	// sc11_Level_countSound (40A1C0): the sound of the pollen that was taken
	int countSound() const {
		const int count = _target - _bee->_counter;

		if (count >= 1 && count <= 10)
			return SND_11_032 + count - 1;

		return 0;
	}

	// sc11_Level_onAnswer (40A240)
	void onAnswer(int answer) {
		postGameMessage(MSG_SC11_DISABLE_BUTTON);

		if (_rounds <= _rightAnswers)
			return;

		_answer = answer;
		registerAnswer(answer == _target);

		int result;

		if (_target <= _answer)
			result = (_target < _answer) + 1;
		else
			result = kTooSmall;

		Sc11Answer *object = new Sc11Answer(_answer, result);

		object->init(g_ngi->_currentScene);
		addSceneObject(object);
		_bee->idle();
	}

	// sc11_Level_nextRound (40A4A0)
	void nextRound() {
		if (!isLevelDone())
			_bar->setValue(_rightAnswers);

		if (_rounds <= _rightAnswers) {
			win();
			return;
		}

		_bee->_state = kBeeReady;

		if (_target == _answer)
			luntik_say(ANI_LUNTIK, TK_SC11_LUN_002);
		else
			luntik_say(ANI_LUNTIK, TK_SC11_LUN_003);

		_state = kAnswered;
	}

	// sc11_Level_win (40A500)
	void win() {
		_state = kWon;
		settings_saveLevelFlags();
		luntik_say(ANI_LUNTIK, TK_SC11_LUN_004);
	}

	int _state = kStart; // +8
	int _rounds = 10; // +16
	Sc11Pchel *_bee; // +32
	HudBar *_bar = nullptr; // +36
	int _target = 0; // +40
	int _answer = 0; // +44
};

} // End of anonymous namespace

// sc11_init (4093C0)
void sc11_init(Scene *scene, const Entrance &entrance) {
	Sc11Pchel *bee = new Sc11Pchel();

	addSceneObject(bee);

	HudBar *bar = new HudBar(ANI_SC11_BAR, 111, 603, 0);

	addSceneObject(bar);

	Sc11Level *level = new Sc11Level(scene, bee);

	level->setBar(bar);
	addSceneObject(level);

	for (int i = 0; i < 10; i++)
		addSceneObject(new Sc11Button(PIC_SC11_01_ACT + i, i + 1));

	idleHints_createLevel(scene, level);
}

// sc11_messageHandler (409330)
int sc11_messageHandler(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	forwardToObjects(cmd);

	switch (cmd->_messageNum) {
	case MSG_HELP_TALK:
		luntik_say(ANI_LUNTIK, TK_SC11_LUN_005);
		break;
	case MSG_GOTO_PLAYROOM:
		g_ngi->_gameLoader->preloadScene(SC_10, QU_SC10_FROMGAME);
		break;
	case MSG_LOOSE_IN_GAME:
		runQueueByIdWithAni(nullptr, QU_SC11_LOOSE, 0);
		break;
	default:
		break;
	}

	return 0;
}

} // End of namespace Luntik1

} // End of namespace Luntik

} // End of namespace NGI
