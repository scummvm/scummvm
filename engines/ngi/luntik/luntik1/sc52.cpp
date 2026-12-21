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
	ANI_SC52_CHERV_01 = 6375,
	ANI_SC52_MAINCHERV = 6465,
	MV_SC52_MAINCHERV_FOOD_4 = 6469,
	PIC_SC52_BTN_01 = 6489,
	TK_SC52_LUN_006 = 6651,
	TK_SC52_LUN_003 = 6652,
	TK_SC52_LUN_004 = 6653,
	TK_SC52_LUN_005 = 6654,
	MSG_SC52_BUTTON = 6658,
	MSG_SC52_ENABLE_BUTTON = 6659,
	MSG_SC52_DISABLE_BUTTON = 6660,
	MSG_SC52_BUG_SHOW = 6664,
	MSG_SC52_BUG_HIDE = 6665,
	MSG_SC52_BUG_SHOWN = 6666,
	MSG_SC52_BUG_EAT = 6667,
	MSG_SC52_BUG_HIDDEN = 6668,
	MSG_SC52_BUG_OH = 6669,
	TK_SC52_LUN_007 = 6923,
	ANI_SC52_BAR = 8079,
	QU_SC50_FROMGAME = 8107,
	QU_SC52_LOOSE = 8147,
	SND_00_045 = 8171,
	MSG_SC52_CHEAT_WIN = 109
};

// the state of a worm
enum {
	kWormIdle = 1,
	kWormDelay = 2,
	kWormAppearing = 4,
	kWormShown = 8,
	kWormEaten = 16,
	kWormOh = 32,
	kWormHidden = 64
};

// the state of the game
enum {
	kStart = 1,
	kPickCount = 2,
	kWormsShow = 4,
	kButtonsOn = 8,
	kEating = 16,
	kWormsReact = 32,
	kAnswerTalk = 64,
	kWon = 128,
	kAlbumDone = 256,
	kLost = 512
};

// The place of a worm (sc52_Worm_getPos 4163F0)
Common::Point wormPos(int number) {
	static const int kPos[10][2] = {
		{ 85, 431 }, { 186, 470 }, { 293, 497 }, { 400, 507 }, { 487, 524 },
		{ 572, 524 }, { 670, 510 }, { 774, 484 }, { 874, 453 }, { 956, 424 }
	};

	if (number < 1 || number > 10)
		return Common::Point(0, 0);

	return Common::Point(kPos[number - 1][0], kPos[number - 1][1]);
}

// a message of a worm: the original sets +36, the wait flag, to 1
void postWormMessage(int message, int word) {
	Command *cmd = new Command();

	cmd->_cmd = kCmdMessage;
	cmd->_messageNum = message;
	cmd->_parentId = word;
	cmd->_wait = 1;
	cmd->_excFlags |= 2;
	cmd->postMessage();
}

// sc52_postButtonsEnable (416EC0)
void postButtonsEnable(bool enable) {
	postGameMessage(enable ? MSG_SC52_ENABLE_BUTTON : MSG_SC52_DISABLE_BUTTON);
}

// A number button (vtable 478574, 24 bytes)
class Sc52NumButton : public SceneObject {
public:
	// sc52_NumButton_ctor (416050)
	Sc52NumButton(int pictureId, int number) : _pictureId(pictureId), _number(number) {}

	// sub_409CC0: the picture of the button
	bool init(Scene *scene) override {
		_picture = scene->findPictureObjectById(static_cast<uint16>(_pictureId), 0);

		return true;
	}

	// sc52_NumButton_update (416080): lit while the cursor is on it and no worm is over it
	void update(int elapsed) override {
		if (!(_flags & 1) || !_picture)
			return;

		Scene *scene = g_ngi->_currentScene;

		_picture->_flags |= 4;

		if (_picture != scene->findPictureObjectAtPos(g_ngi->_mouseVirtX, g_ngi->_mouseVirtY) || scene->findAniObjectAtPos(g_ngi->_mouseVirtX, g_ngi->_mouseVirtY)) {
			_flags &= ~2;
			_picture->_flags &= ~4;
		} else {
			_flags |= 2;
		}
	}

	// sc52_NumButton_onLButtonDown (416110)
	void onLeftDown() override {
		if (_flags & 2) {
			postGameMessage(MSG_SC52_BUTTON, _number);
		} else if (!(_flags & 1) && _picture) {
			_picture->_flags |= 4;

			if (_picture == g_ngi->_currentScene->findPictureObjectAtPos(g_ngi->_mouseVirtX, g_ngi->_mouseVirtY))
				Popovich::sound_playById(SND_00_045, 0, 0, -1);

			_picture->_flags &= ~4;
		}
	}

	// sc52_NumButton_handleMessage (416210)
	bool handleMessage(Command *cmd) override {
		if (cmd->_messageNum == MSG_SC52_ENABLE_BUTTON) {
			_flags |= 1;

			return true;
		}

		if (cmd->_messageNum == MSG_SC52_DISABLE_BUTTON) {
			_flags &= ~3;

			return true;
		}

		return SceneObject::handleMessage(cmd);
	}

	int _flags = 0; // +8: 1 enabled, 2 hovered
	int _pictureId; // +12
	PictureObject *_picture = nullptr; // +16
	int _number; // +20
};

// A worm of the number n (vtable 4785A0, 32 bytes)
class Sc52Worm : public SceneObject {
public:
	// sc52_Worm_ctor (416250)
	explicit Sc52Worm(int number) : _number(number) {}

	// sc52_Worm_init (4162B0)
	bool init(Scene *scene) override {
		_ani = scene->findAniObjectById(aniId(), -1);

		// guard: the original hides the animation without a test
		if (_ani)
			_ani->hide();

		return true;
	}

	// sc52_Worm_handleMessage (416840)
	bool handleMessage(Command *cmd) override {
		switch (cmd->_messageNum) {
		case MSG_SC52_BUG_SHOW:
			if (_state == kWormIdle || _state == kWormHidden)
				onShow(static_cast<uint16>(cmd->_parentId));

			return true;
		case MSG_SC52_BUG_HIDE:
			if (_state != kWormHidden)
				hide();

			return true;
		case MSG_SC52_BUG_EAT:
			if (_state == kWormShown)
				eat(static_cast<uint16>(cmd->_parentId));

			return true;
		case MSG_SC52_BUG_OH:
			if (_state == kWormShown)
				oh(static_cast<uint16>(cmd->_parentId));

			return true;
		default:
			return SceneObject::handleMessage(cmd);
		}
	}

	// sc52_Worm_update (4166D0)
	void update(int elapsed) override {
		switch (_state) {
		case kWormDelay:
			_timer += elapsed;

			if (_delay < _timer)
				appear();

			break;
		case kWormAppearing:
			if (!_ani || !_ani->currMovement()) {
				postWormMessage(MSG_SC52_BUG_SHOWN, 0);
				_state = kWormShown;
			}

			break;
		case kWormEaten:
			if (_ani && !_ani->currMovement())
				_ani->setPos(_ani->getPosX(), _ani->getPosY());

			// falls through to the state of the "oh" worm
			if (!_ani || !_ani->currMovement())
				hide();

			break;
		case kWormOh:
			if (!_ani || !_ani->currMovement())
				hide();

			break;
		default:
			break;
		}
	}

	// sc52_Worm_getAniId (4162E0)
	int aniId() const {
		if (_number < 1 || _number > 10)
			return 0;

		return ANI_SC52_CHERV_01 + _number - 1;
	}

	// sc52_Worm_appear (416360): the worm comes out at its place, the movement 2
	void appear() {
		startAt(2, true);
		_state = kWormAppearing;
	}

	// sc52_Worm_onShow (416520): the worm waits a random time before it appears
	void onShow(int number) {
		if (_number != number)
			return;

		_timer = 0;
		_delay = gameRand() % 3000 + 50;
		_ani->_z = 0;
		_state = kWormDelay;
	}

	// sc52_Worm_eat (416560): the movement 3
	void eat(int number) {
		if (_number != number)
			return;

		startAt(3, false);
		_state = kWormEaten;
	}

	// sc52_Worm_oh (4165D0): the movement 4
	void oh(int number) {
		if (_number != number)
			return;

		startAt(4, false);
		_state = kWormOh;
	}

	// sc52_Worm_hide (416640)
	void hide() {
		if (_ani)
			_ani->hide();

		postWormMessage(MSG_SC52_BUG_HIDDEN, 0);
		_state = kWormHidden;
	}

	int _state = kWormIdle; // +8
	int _number; // +16
	int _timer = 0; // +20
	int _delay = 0; // +24: ms
	AniObject *_ani = nullptr; // +28

private:
	// the movement n of the worm from its first statics, with a queue of its own
	void startAt(int index, bool place) {
		Movement *movement = _ani ? _ani->getMovementByIndex(index) : nullptr;

		// guard: the original reads the movement and its statics without a test
		if (!movement || !movement->_prevStatic)
			return;

		if (place) {
			const Common::Point pos = wormPos(_number);

			_ani->show1(pos.x, pos.y, static_cast<uint16>(movement->_id), 0);
		}

		_ani->setStatic(movement->_prevStatic->_id & 0xFFFF);
		_ani->startMovement(static_cast<uint16>(movement->_id), g_ngi->_globalMessageQueueList->compact(), -1);
	}
};

// The game (vtable 4785CC, 52 bytes)
class Sc52Game : public LevelObject {
public:
	// sc52_Game_ctor (4168F0)
	explicit Sc52Game(Scene *scene) : LevelObject(scene) {}

	// sc52_init stores the bar at +44
	void setBar(HudBar *bar) {
		_bar = bar;
	}

	// sc52_Game_init (416940)
	bool init(Scene *scene) override {
		_mainWorm = scene->findAniObjectById(ANI_SC52_MAINCHERV, -1);

		if (isLevelDone())
			_bar->setValue(_rounds);

		return true;
	}

	// sc52_Game_update (416980)
	void update(int elapsed) override {
		switch (_state) {
		case kStart:
			if (!sceneIsTalking()) {
				luntik_say(ANI_LUNTIK, TK_SC52_LUN_003);
				_state = kPickCount;
			}
			break;
		case kPickCount:
			if (!sceneIsTalking()) {
				_count = gameRand() % 10 + 1;

				for (int i = 1; i <= _count; i++)
					postWormMessage(MSG_SC52_BUG_SHOW, i);

				_state = kWormsShow;
			}
			break;
		case kWormsShow:
			if (_messages == _count) {
				postButtonsEnable(true);
				_state = kButtonsOn;
				_messages = 0;
			}
			break;
		case kEating:
			if (_mainWorm->currMovement())
				return;

			if (_answer > _count) {
				for (int i = 1; i <= _answer; i++)
					postWormMessage(MSG_SC52_BUG_OH, i);
			} else {
				for (int i = 1; i <= _answer; i++)
					postWormMessage(MSG_SC52_BUG_EAT, i);

				for (int i = _answer; i <= _count; i++)
					postWormMessage(MSG_SC52_BUG_OH, i);
			}

			_state = kWormsReact;
			break;
		case kWormsReact:
			if (_messages == _count) {
				_messages = 0;

				if (_answer == _count)
					luntik_say(ANI_LUNTIK, TK_SC52_LUN_004);
				else
					luntik_say(ANI_LUNTIK, TK_SC52_LUN_005);

				_state = kAnswerTalk;
			}
			break;
		case kAnswerTalk:
			if (!sceneIsTalking())
				nextRound();
			break;
		case kWon:
			if (sceneIsTalking())
				return;

			levelOpenAlbum(this);
			_state = kAlbumDone;
			break;
		case kAlbumDone:
			postGameMessage(MSG_GOTO_PLAYROOM);
			break;
		default:
			break;
		}
	}

	// sc52_Game_handleMessage (416DC0)
	bool handleMessage(Command *cmd) override {
		switch (cmd->_messageNum) {
		case MSG_SC52_BUG_SHOWN:
		case MSG_SC52_BUG_HIDDEN:
			_messages++;
			return true;
		case MSG_SC52_CHEAT_WIN:
			win();
			return true;
		case MSG_SC52_BUTTON:
			onAnswer(static_cast<uint16>(cmd->_parentId));
			return true;
		default:
			return SceneObject::handleMessage(cmd);
		}
	}

	// sc52_Game_canHelpTalk: the buttons are on (vtable 4785CC slot 11, 413570)
	bool canIdleHint() override {
		return _state == kButtonsOn;
	}

	// sc52_Game_onAnswer (416E20): the big worm eats
	void onAnswer(int answer) {
		postButtonsEnable(false);

		if (_rounds > _rightAnswers) {
			_mainWorm->startMovement(MV_SC52_MAINCHERV_FOOD_4, 0, -1);
			_answer = answer;
			registerAnswer(answer == _count);
			_state = kEating;
		}
	}

	// sc52_Game_nextRound (416E70)
	void nextRound() {
		if (!isLevelDone())
			_bar->setValue(_rightAnswers);

		if (needsHelp()) {
			game_postLooseInGame();
			_state = kLost;
		} else if (_rounds <= _rightAnswers) {
			win();
		} else {
			_state = kStart;
		}
	}

	// sc52_Game_win (416F50)
	void win() {
		_state = kWon;
		settings_saveLevelFlags();
		luntik_say(ANI_LUNTIK, TK_SC52_LUN_006);
	}

	int _state = kStart; // +8
	int _rounds = 10; // +16
	int _count = 0; // +32: the worms of the round
	int _messages = 0; // +36: BUG_SHOWN and BUG_HIDDEN
	int _answer = -1; // +40
	HudBar *_bar = nullptr; // +44
	AniObject *_mainWorm = nullptr; // +48
};

} // End of anonymous namespace

// sc52_init (415BB0)
void sc52_init(Scene *scene, const Entrance &entrance) {
	for (int i = 0; i < 10; i++)
		addSceneObject(new Sc52NumButton(PIC_SC52_BTN_01 + i, i + 1));

	for (int i = 1; i <= 10; i++)
		addSceneObject(new Sc52Worm(i));

	HudBar *bar = new HudBar(ANI_SC52_BAR, 249, 33, 0);

	addSceneObject(bar);

	Sc52Game *game = new Sc52Game(scene);

	game->setBar(bar);
	addSceneObject(game);
	idleHints_createLevel(scene, game);
}

// sc52_messageHandler (415B20)
int sc52_messageHandler(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	forwardToObjects(cmd);

	switch (cmd->_messageNum) {
	case MSG_HELP_TALK:
		luntik_say(ANI_LUNTIK, TK_SC52_LUN_007);
		break;
	case MSG_GOTO_PLAYROOM:
		g_ngi->_gameLoader->preloadScene(SC_50, QU_SC50_FROMGAME);
		break;
	case MSG_LOOSE_IN_GAME:
		runQueueByIdWithAni(nullptr, QU_SC52_LOOSE, 0);
		break;
	default:
		break;
	}

	return 0;
}

} // End of namespace Luntik1

} // End of namespace Luntik

} // End of namespace NGI
