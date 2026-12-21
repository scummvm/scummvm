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

#include "graphics/managed_surface.h"

#include "ngi/ngi.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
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
	ANI_SC12_MILA = 5180,
	MV_SC12_MILA_HI_LEFT = 5181,
	MV_SC12_MILA_HI_RIGHT = 5188,
	ANI_SC12_UP = 5191,
	ANI_SC12_BACK = 5196,
	ANI_SC12_LEFT = 5201,
	ANI_SC12_DOWN = 5206,
	ANI_SC12_FRONT = 5211,
	ANI_SC12_RIGHT = 5216,
	TK_SC12_LUN_002 = 5267,
	TK_SC12_LUN_003 = 5268,
	TK_SC12_LUN_004 = 5269,
	TK_SC12_MILA_001 = 5270,
	MV_LUN_CLOSE_2 = 5276,
	MV_LUN_OPEN_2 = 5278,
	MSG_SC12_ENABLE_BUTTON = 5279,
	MSG_SC12_DISABLE_BUTTON = 5280,
	MSG_SC12_BUTTON = 5281,
	MSG_SC12_ACTIVATE_BUTTON = 5283,
	MSG_SC12_DEACTIVATE_BUTTON = 5284,
	ANI_SC12_BAR = 5285,
	TK_SC12_LUN_005 = 6916,
	TK_SC12_LUN_006 = 6950,
	TK_SC12_LUN_007 = 6951,
	TK_SC12_MILA_007 = 6952,
	TK_SC12_MILA_008 = 6953,
	MSG_SC12_DEACT_QW_BUTTON = 7044,
	TK_SC12_MILA_009 = 8101,
	TK_SC12_MILA_010 = 8102,
	QU_SC10_FROMGAME = 8103,
	SND_00_045 = 8171,
	MSG_SC12_CHEAT_WIN = 109,
	MSG_FADER_START = 200,
	MSG_FADER_FULL = 201,
	MSG_FADER_DONE = 202
};

// the directions (the index of a door and of the position of Mila)
enum {
	kRight = 0,
	kLeft = 1,
	kUp = 2,
	kDown = 3,
	kFront = 4,
	kBack = 5
};

// the state of the level
enum {
	kStart = 1,
	kHeroClosing = 2,
	kHeroClose = 4,
	kFadeStart = 8,
	kFading = 16,
	kMilaTalks = 32,
	kDoorsOn = 128,
	kWaitClick = 256,
	kWaitHero = 512,
	kAnswerTalk = 1024,
	kWon = 2048,
	kAlbumDone = 4096
};

// the state of a door
enum {
	kDoorEnabled = 1,
	kDoorHover = 2,
	kDoorClicked = 4
};

// The positions of Mila for the directions (sc12_Mila_ctor 40A9A0)
const int kMilaPos[6][2] = {
	{ 850, 170 },
	{ 180, 180 },
	{ 540, 100 },
	{ 550, 570 },
	{ 360, 370 },
	{ 640, 300 }
};

// sc12_dirIsRightOrDown (40AA60): the table 477904 holds right and down
bool dirIsRightOrDown(int direction) {
	return direction == kRight || direction == kDown;
}

// The fade of the whole screen between two rounds (vtable 477698, 24 bytes): a black picture
// whose alpha runs up and down
class Fader : public SceneObject {
public:
	// Fader_ctor (404020)
	explicit Fader(int step) : _step(step) {}

	~Fader() override {
		delete _picture;
	}

	// Fader_init (4040A0)
	bool init(Scene *scene) override {
		Bitmap *bitmap = new Bitmap();

		bitmap->_x = 0;
		bitmap->_y = 0;
		bitmap->_width = 1024;
		bitmap->_height = 768;
		bitmap->_type = MKTAG('C', 'B', 0x88, 0x88);
		bitmap->_dataSize = 4 * 1024 * 768;
		bitmap->_surface = new Graphics::ManagedSurface();
		bitmap->_surface->create(1024, 768, Graphics::PixelFormat(4, 8, 8, 8, 8, 16, 8, 0, 24));
		bitmap->_surface->fillRect(Common::Rect(0, 0, 1024, 768), 0xFF000000);

		_picture = new PictureObject(bitmap);
		_picture->_z = -1000.0f;
		_picture->setPos(0, 0);
		_picture->setHome(0, 0);
		_picture->_flags |= 4;
		_picture->_picture->setFlag1(true);
		_picture->_picture->setAlpha(_alpha);
		_picture->_flags &= ~4;

		return true;
	}

	// Fader_render (4041B0)
	void render() override {
		if (_picture->_flags & 4)
			_picture->render();
	}

	// Fader_startFadeToBlack (4041D0)
	void startFadeToBlack() {
		postFade(MSG_FADER_START);
		_state |= 1;
		_picture->_flags |= 4;
	}

	// Fader_startFadeBack (404270)
	void startFadeBack() {
		postFade(MSG_FADER_START);
		_state |= 2;
		_picture->_flags |= 4;
	}

	// Fader_update (404310): called by the level, not by the update slot
	void fade() {
		if (!(_state & 3))
			return;

		if (_state & 1)
			_alpha += _step;
		else if (_state & 2)
			_alpha -= _step;

		if ((_state & 1) && _alpha >= 255) {
			_alpha = 255;
			postFade(MSG_FADER_FULL);
			_state = (_state & 0xFC) | 2;
		} else if ((_state & 2) && _alpha <= 0) {
			_alpha = 0;
			postFade(MSG_FADER_DONE);
			_picture->_flags &= ~4;
			_state &= 0xFC;
		}

		_picture->_picture->setAlpha(_alpha);
	}

	PictureObject *_picture = nullptr; // +8
	int _step; // +12
	int _alpha = 0; // +16
	int _state = 0; // +20: 1 to black, 2 back

private:
	// Command_ctor(0, 17, number, 0, 0, 0, 1, 0, 0, 0) with flag 2, then Command_handle
	void postFade(int message) {
		Command *cmd = new Command(0, kCmdMessage, message, 0, 0, 0, 1, 0, 0, 0);

		cmd->_excFlags |= 2;
		cmd->handle();
	}
};

// Mila who says the direction (vtable 477910, 64 bytes)
class Sc12Mila : public SceneObject {
public:
	// sc12_Mila_init (40AA20)
	bool init(Scene *scene) override {
		_ani = scene->findAniObjectById(ANI_SC12_MILA, -1);

		return true;
	}

	// sc12_Mila_hide (40AA50)
	void hide() {
		// guard: the original hides without a test
		if (_ani)
			_ani->hide();
	}

	// sc12_Mila_show (40AA90): at the position of the direction, turned to the side of the door
	void show(int direction) {
		_ani->_z = -200;
		_ani->show1(kMilaPos[direction][0], kMilaPos[direction][1], dirIsRightOrDown(direction) ? MV_SC12_MILA_HI_LEFT : MV_SC12_MILA_HI_RIGHT, 0);
	}

	// sc12_Mila_sayResult (40AAD0)
	static void sayResult(int direction, bool right) {
		if (right)
			luntik_say(ANI_SC12_MILA, dirIsRightOrDown(direction) ? TK_SC12_MILA_009 : TK_SC12_MILA_007);
		else
			luntik_say(ANI_SC12_MILA, dirIsRightOrDown(direction) ? TK_SC12_MILA_010 : TK_SC12_MILA_008);
	}

	AniObject *_ani = nullptr; // +60
};

// A door (vtable 47793C, 24 bytes)
class Sc12Door : public SceneObject {
public:
	// sc12_Door_ctor (40AB50)
	Sc12Door(int aniId, int index) : _aniId(aniId), _index(index) {}

	// sub_412A80: the ani of the scene
	bool init(Scene *scene) override {
		_ani = scene->findAniObjectById(_aniId, -1);

		return true;
	}

	// sc12_Door_update (40AB80)
	void update(int elapsed) override {
		if (_flags & kDoorEnabled) {
			if (_ani && Popovich::AniObject_hitTestAlpha(_ani, g_ngi->_mouseVirtX, g_ngi->_mouseVirtY))
				_flags |= kDoorHover;
			else
				_flags &= ~kDoorHover;
		}

		if ((_flags & kDoorClicked) && !isMoving()) {
			_flags &= ~kDoorClicked;
			postGameMessage(MSG_SC12_BUTTON, _index);
		}
	}

	// sc12_Door_onLButtonDown (40AC60)
	void onLeftDown() override {
		if (_flags & kDoorHover) {
			open();
			postGameMessage(MSG_SC12_DISABLE_BUTTON);
			_flags |= kDoorClicked;
		} else if (!(_flags & kDoorEnabled)) {
			if (_ani == g_ngi->_currentScene->findAniObjectAtPos(g_ngi->_mouseVirtX, g_ngi->_mouseVirtY))
				Popovich::sound_playById(SND_00_045, 0, 0, -1);
		}
	}

	// sc12_Door_handleMessage (40ADB0)
	bool handleMessage(Command *cmd) override {
		switch (cmd->_messageNum) {
		case MSG_SC12_ACTIVATE_BUTTON:
			if (_index == static_cast<uint16>(cmd->_parentId)) {
				open();
				_flags = 0;
			}

			return true;
		case MSG_SC12_ENABLE_BUTTON:
			_flags |= kDoorEnabled;
			return true;
		case MSG_SC12_DISABLE_BUTTON:
			_flags &= ~(kDoorEnabled | kDoorHover);
			return true;
		case MSG_SC12_DEACTIVATE_BUTTON:
			if (_index == static_cast<uint16>(cmd->_parentId))
				close();

			return true;
		case MSG_SC12_DEACT_QW_BUTTON: {
			// the statics at the end of the movement 1: the closed door at once
			Movement *movement = _ani ? _ani->getMovementByIndex(1) : nullptr;

			if (movement && movement->_nextStatic)
				_ani->setStatic(movement->_nextStatic->_id & 0xFFFF);

			return true;
		}
		default:
			return SceneObject::handleMessage(cmd);
		}
	}

	// sc12_Door_open (40AD50): the movement 2
	void open() {
		startByIndex(2);
	}

	// sc12_Door_close (40AD80): the movement 1
	void close() {
		startByIndex(1);
	}

	int _flags = 0; // +8
	int _aniId; // +12
	AniObject *_ani = nullptr; // +16
	int _index; // +20

private:
	bool isMoving() const {
		return _ani && _ani->currMovement();
	}

	void startByIndex(int index) {
		Movement *movement = _ani ? _ani->getMovementByIndex(index) : nullptr;

		// guard: the original reads the movement without a test
		if (movement)
			_ani->startMovement(static_cast<uint16>(movement->_id), 0, -1);
	}
};

// The level (vtable 477968, 72 bytes)
class Sc12Level : public LevelObject {
public:
	// sc12_Level_ctor (40AE70)
	Sc12Level(Scene *scene, Sc12Mila *mila) : LevelObject(scene), _mila(mila) {}

	// sc12_Level_setBar (40B620), sc12_Level_setFader (40B630)
	void setBar(HudBar *bar) {
		_bar = bar;
	}

	void setFader(Fader *fader) {
		_fader = fader;
	}

	// sc12_Level_init (40AF10)
	bool init(Scene *scene) override {
		_state = kStart;
		_bar->setZ(-250);

		if (isLevelDone())
			_bar->setValue(_rounds);

		return true;
	}

	// sc12_Level_update (40AF60)
	void update(int elapsed) override {
		switch (_state) {
		case kStart:
			if (!sceneIsTalking()) {
				luntik_say(ANI_LUNTIK, TK_SC12_LUN_007);
				_state = kHeroClose;
			}
			break;
		case kHeroClosing:
			if (!g_heroLuntik || !g_heroLuntik->currMovement())
				_state = kFadeStart;
			break;
		case kHeroClose:
			if (!sceneIsTalking()) {
				g_heroLuntik->startMovement(MV_LUN_CLOSE_2, 0, -1);
				_state = kHeroClosing;
			}
			break;
		case kFadeStart:
			_fader->startFadeToBlack();
			_state = kFading;
			break;
		case kFading:
			_fader->fade();
			break;
		case kMilaTalks:
			if (!sceneIsTalking()) {
				_fader->startFadeBack();
				_state = kFading;
				g_heroLuntik->startMovement(MV_LUN_OPEN_2, 0, -1);
			}
			break;
		case kDoorsOn:
			if (!sceneIsTalking()) {
				_state = kWaitClick;
				postDoors(true);
			}
			break;
		case kWaitHero:
			if (!_mila->_ani || !_mila->_ani->currMovement())
				nextRound();
			break;
		case kAnswerTalk:
			if (!sceneIsTalking()) {
				Sc12Mila::sayResult(_target, _target == _answer);
				_state = kStart;
			}
			break;
		case kWon:
			if (!sceneIsTalking()) {
				levelOpenAlbum(this);
				_state = kAlbumDone;
			}
			break;
		case kAlbumDone:
			postGameMessage(MSG_GOTO_PLAYROOM);
			break;
		default:
			break;
		}
	}

	// sc12_Level_handleMessage (40B2E0)
	bool handleMessage(Command *cmd) override {
		switch (cmd->_messageNum) {
		case MSG_FADER_DONE:
			onFaderDone();
			return true;
		case MSG_SC12_CHEAT_WIN:
			win();
			return true;
		case MSG_FADER_FULL:
			newTarget();
			return true;
		case MSG_SC12_BUTTON:
			onDoor(static_cast<uint16>(cmd->_parentId));
			return true;
		default:
			return SceneObject::handleMessage(cmd);
		}
	}

	// sc12_Level_canHelpTalk (40B8B0)
	bool canIdleHint() override {
		return _state == kWaitClick;
	}

	// sc12_Level_newTarget (40B350): Mila hides and names the next direction
	void newTarget() {
		_mila->hide();
		_state = kMilaTalks;
		_target = pickDirection();

		if (_target >= 0 && _target <= 5)
			luntik_say(0, TK_SC12_MILA_001 + _target);

		postGameMessage(MSG_SC12_DEACT_QW_BUTTON);
	}

	// sc12_Level_onFaderDone (40B440)
	void onFaderDone() {
		_state = kDoorsOn;
		luntik_say(ANI_LUNTIK, TK_SC12_LUN_006);
	}

	// sc12_Level_onDoor (40B460)
	void onDoor(int door) {
		_answer = door;
		_mila->show(_target);
		registerAnswer(_target == _answer);

		if (_target != _answer)
			postGameMessage(MSG_SC12_ACTIVATE_BUTTON, _target);

		_state = kWaitHero;

		if (!isLevelDone())
			_bar->setValue(_rightAnswers);
	}

	// sc12_Level_nextRound (40B540)
	void nextRound() {
		if (_rounds <= _rightAnswers) {
			win();
			return;
		}

		_state = kAnswerTalk;

		if (_target == _answer)
			luntik_say(ANI_LUNTIK, TK_SC12_LUN_002);
		else
			luntik_say(ANI_LUNTIK, TK_SC12_LUN_003);

		postGameMessage(MSG_SC12_DEACTIVATE_BUTTON, _target == _answer ? -1 : _answer);
	}

	// sc12_Level_win (40B640)
	void win() {
		_state = kWon;
		settings_saveLevelFlags();
		luntik_say(ANI_LUNTIK, TK_SC12_LUN_004);
	}

	// sc12_postDoorsEnable (40B660)
	static void postDoors(bool enable) {
		postGameMessage(enable ? MSG_SC12_ENABLE_BUTTON : MSG_SC12_DISABLE_BUTTON);
	}

	// sc12_Level_pickDirection (40B6F0): a direction that was not asked since the last of six
	int pickDirection() {
		if (_used.size() == 6)
			_used.clear();

		int direction = gameRand() % 6;

		for (uint i = 0; i < _used.size(); i++) {
			if (direction == _used[i]) {
				direction = gameRand() % 6;
				i = static_cast<uint>(-1);
			}
		}

		_used.push_back(direction);

		return direction;
	}

	int _state = 0; // +8
	int _rounds = 10; // +16
	Sc12Mila *_mila; // +32
	HudBar *_bar = nullptr; // +36
	Fader *_fader = nullptr; // +40
	int _target = -1; // +44
	int _answer = -1; // +48
	Common::Array<int> _used; // +52
};

} // End of anonymous namespace

// sc12_init (40A600)
void sc12_init(Scene *scene, const Entrance &entrance) {
	addSceneObject(new Sc12Door(ANI_SC12_RIGHT, kRight));
	addSceneObject(new Sc12Door(ANI_SC12_LEFT, kLeft));
	addSceneObject(new Sc12Door(ANI_SC12_UP, kUp));
	addSceneObject(new Sc12Door(ANI_SC12_DOWN, kDown));
	addSceneObject(new Sc12Door(ANI_SC12_FRONT, kFront));
	addSceneObject(new Sc12Door(ANI_SC12_BACK, kBack));

	Sc12Mila *mila = new Sc12Mila();

	addSceneObject(mila);

	HudBar *bar = new HudBar(ANI_SC12_BAR, 377, 611, 0);

	addSceneObject(bar);

	Sc12Level *level = new Sc12Level(scene, mila);

	level->setBar(bar);
	addSceneObject(level);

	Fader *fader = new Fader(8);

	level->setFader(fader);
	addSceneObject(fader);

	idleHints_createLevel(scene, level);
}

// sc12_messageHandler (40A590)
int sc12_messageHandler(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	forwardToObjects(cmd);

	if (cmd->_messageNum == MSG_HELP_TALK)
		luntik_say(ANI_LUNTIK, TK_SC12_LUN_005);
	else if (cmd->_messageNum == MSG_GOTO_PLAYROOM)
		g_ngi->_gameLoader->preloadScene(SC_10, QU_SC10_FROMGAME);

	return 0;
}

} // End of namespace Luntik1

} // End of namespace Luntik

} // End of namespace NGI
