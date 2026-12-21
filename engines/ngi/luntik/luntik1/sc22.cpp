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
	PIC_SC22_HLOP_01 = 5446,
	ANI_SC22_GUS01 = 5456,
	MV_SC22_GUS01_02 = 5457,
	MV_SC22_GUS01_03 = 5459,
	MV_SC22_GUS01_05 = 5461,
	MV_SC22_GUS01_08 = 5462,
	ANI_SC22_GUS02 = 5463,
	MV_SC22_GUS02_01 = 5464,
	MV_SC22_GUS02_04 = 5466,
	MV_SC22_GUS02_06 = 5467,
	MV_SC22_GUS02_07 = 5468,
	MV_SC22_GUS02_09 = 5470,
	MV_SC22_GUS02_10 = 5471,
	ANI_SC22_CONF = 5472,
	TK_SC22_LUN_001 = 5490,
	TK_SC22_LUN_011 = 5500,
	TK_SC22_LUN_021 = 5510,
	TK_SC22_LUN_032 = 5521,
	MSG_SC22_DISABLE_BUTTON = 5488,
	MSG_SC22_ENABLE_BUTTON = 5489,
	MSG_SC22_BUTTON = 5522,
	MSG_SC22_FLSHOW = 5523,
	MSG_SC22_FLHIDE = 5524,
	MSG_SC22_FLSHOWN = 5525,
	MSG_SC22_FLHIDDEN = 5526,
	ANI_SC22_FL01 = 5396,
	SND_20_006 = 5550,
	TK_SC22_LUN_033 = 6918,
	SND_20_017 = 7356,
	SND_20_018 = 7357,
	MSG_SC20_GUS_M_SMILE = 7358,
	QU_SC20_FROMGAME = 8104,
	PIC_SC22_CLOSE_HLOP = 8108,
	SND_00_045 = 8171,
	MSG_SC22_BUTTON_TALK = 8172,
	PIC_SC22_01 = 8177,
	MSG_SC22_CHEAT_WIN = 109
};

// the state of the level
enum {
	kStart = 1,
	kWait = 2, // a hotspot is waited for, or a flower is shown
	kNextFlower = 4,
	kHide = 8,
	kWon = 16,
	kAlbumDone = 32
};

// the state of a flower
enum {
	kFlowerHiding = 4,
	kFlowerGrown = 8,
	kFlowerFalling = 16
};

// 477A48: the z of the flowers by the value
const int kFlowerZ[11] = { 0, 60, 10, 70, 80, 80, 40, 110, 70, 120, 120 };

// the place of the goose for a digit (sc22_Hlop_goosePos 40E200)
Common::Point goosePos(int digit) {
	static const int kPos[10][2] = {
		{ 568, 226 }, { 104, 529 }, { 918, 394 }, { 581, 650 }, { 229, 258 },
		{ 878, 516 }, { 106, 344 }, { 831, 666 }, { 780, 263 }, { 280, 639 }
	};

	if (digit < 1 || digit > 10)
		return Common::Point(-1, -1);

	return Common::Point(kPos[digit - 1][0], kPos[digit - 1][1]);
}

// the place of the flower of a value (sc22_Flower_targetPos 40E900)
Common::Point flowerPos(int value) {
	static const int kPos[10][2] = {
		{ 624, 590 }, { 385, 648 }, { 267, 552 }, { 758, 524 }, { 295, 462 },
		{ 505, 576 }, { 677, 454 }, { 448, 539 }, { 550, 393 }, { 446, 340 }
	};

	if (value < 1 || value > 10)
		return Common::Point(-1, -1);

	return Common::Point(kPos[value - 1][0], kPos[value - 1][1]);
}

// sc22_postButtonsEnable (40EEE0)
void postButtonsEnable(bool enable) {
	postGameMessage(enable ? MSG_SC22_ENABLE_BUTTON : MSG_SC22_DISABLE_BUTTON);
}

// A hotspot of a digit (vtable 477A74, 44 bytes): the hero says the digit, the goose shows it
class Sc22Hlop : public SceneObject {
public:
	// sc22_Hlop_ctor (40DD20)
	Sc22Hlop(int pictureId, int gooseId, int movementId, int value) : _pictureId(pictureId), _gooseId(gooseId), _movementId(movementId), _value(value) {}

	// sc22_Hlop_dtor (40DD90)
	~Sc22Hlop() override {
		// guard: the original reads the copy without a test
		if (_closed)
			_closed->_flags &= ~4;
	}

	// sc22_Hlop_init (40DDB0)
	bool init(Scene *scene) override {
		_picture = scene->findPictureObjectById(static_cast<uint16>(_pictureId), 0);
		_goose = scene->findAniObjectById(_gooseId, -1);

		PictureObject *closed = scene->findPictureObjectById(PIC_SC22_CLOSE_HLOP, 0);

		if (closed) {
			_closed = new PictureObject(closed);
			scene->Background::addPicture(_closed);
		}

		AniObject *conf = scene->findAniObjectById(ANI_SC22_CONF, -1);

		if (conf) {
			_conf = new AniObject(conf);
			scene->addStaticAni(_conf, true);
		}

		return true;
	}

	// sc22_Hlop_update (40DEB0)
	void update(int elapsed) override {
		if (_flags & 1) {
			// guard: the original asks the picture without a test
			if (_picture && _picture->hit(g_ngi->_mouseVirtX, g_ngi->_mouseVirtY))
				_flags |= 2;
			else
				_flags &= ~2;
		}

		if (_flags & 4) {
			luntik_say(ANI_LUNTIK, digitTalk());
			_flags = (_flags & ~0xC) | 8;
		} else if (_flags & 8) {
			if (!sceneIsTalking())
				playGoose();
		}

		if ((_flags & 0x10) && (!_goose || !_goose->currMovement())) {
			const Common::Point pos(_picture->pivotX(), _picture->pivotY());

			_closed->setPos(pos.x, pos.y);
			_closed->_z = _picture->_z - 2;
			_closed->_flags |= 4;

			// the parameter tells the level that the hotspot is new
			postGameMessage(MSG_SC22_BUTTON, _value, (_flags & 0x20) == 0);
			_flags = 32;
		}
	}

	// sc22_Hlop_onLButtonDown (40E030)
	void onLeftDown() override {
		if (_flags & 2) {
			_flags |= 4;
			postGameMessage(MSG_SC22_BUTTON_TALK);
		} else if (!(_flags & 1)) {
			if (_picture == g_ngi->_currentScene->findPictureObjectAtPos(g_ngi->_mouseVirtX, g_ngi->_mouseVirtY))
				Popovich::sound_playById(SND_00_045, 0, 0, -1);
		}
	}

	// sc22_Hlop_handleMessage (40E330)
	bool handleMessage(Command *cmd) override {
		if (cmd->_messageNum == MSG_SC22_DISABLE_BUTTON) {
			_flags &= ~3;

			return true;
		}

		if (cmd->_messageNum == MSG_SC22_ENABLE_BUTTON) {
			_flags |= 1;

			return true;
		}

		return SceneObject::handleMessage(cmd);
	}

	// sc22_Hlop_playGoose (40E120)
	void playGoose() {
		const Common::Point pos = goosePos(_value);

		_goose->show1(pos.x, pos.y, _movementId, 0);
		_goose->_z = _picture->_z - 3;
		_goose->startMovement(_movementId, 0, -1);
		_flags = (_flags & 0xFFFFFFE7) | 0x10;
	}

	// sc22_Hlop_digitTalk (40E180)
	int digitTalk() const {
		if (_value < 1 || _value > 10)
			return 0;

		return TK_SC22_LUN_001 + _value - 1;
	}

	int _flags = 0; // +8: 1 enabled, 2 hovered, 4 clicked, 8 the hero talks, 0x10 the goose plays, 0x20 done
	int _pictureId; // +12
	int _gooseId; // +16
	int _movementId; // +20
	PictureObject *_picture = nullptr; // +24
	AniObject *_goose = nullptr; // +28
	PictureObject *_closed = nullptr; // +32
	AniObject *_conf = nullptr; // +36
	int _value; // +40
};

// A flower that grows when the hero counts (vtable 477AA0, 32 bytes)
class Sc22Flower : public SceneObject {
public:
	// sc22_Flower_ctor (40E370)
	explicit Sc22Flower(int value) : _value(value) {}

	// sc22_Flower_dtor (40E3D0)
	~Sc22Flower() override {
		// guard: the original reads the picture without a test
		if (_seed)
			_seed->_flags &= ~4;
	}

	// sc22_Flower_init (40E3F0): the animation of the value and a seed that falls
	bool init(Scene *scene) override {
		// sc22_Flower_findAni (40E7D0)
		_ani = scene->findAniObjectById(ANI_SC22_FL01 + _value - 1, -1);

		// sc22_randomSeedPic (40E480)
		PictureObject *source = scene->findPictureObjectById(PIC_SC22_01 + gameRand() % 6, 0);

		if (source) {
			_seed = new PictureObject(source);
			scene->Background::addPicture(_seed);
		}

		return true;
	}

	// sc22_Flower_handleMessage (40E4F0)
	bool handleMessage(Command *cmd) override {
		if (cmd->_messageNum == MSG_SC22_FLSHOW) {
			show(static_cast<uint16>(cmd->_parentId));

			return true;
		}

		if (cmd->_messageNum == MSG_SC22_FLHIDE) {
			hide();

			return true;
		}

		return SceneObject::handleMessage(cmd);
	}

	// sc22_Flower_update (40E540)
	void update(int elapsed) override {
		switch (_state) {
		case kFlowerHiding:
			if (_ani && _ani->currMovement())
				return;

			if (_ani)
				_ani->hide();

			_state = 1;
			postGameMessage(MSG_SC22_FLHIDDEN);
			break;
		case kFlowerGrown:
			if (_ani && _ani->currMovement())
				return;

			_state = 2;
			postGameMessage(MSG_SC22_FLSHOWN);
			break;
		case kFlowerFalling: {
			const Common::Point target = flowerPos(_value);

			if (_seed->pivotY() >= target.y) {
				_seed->_flags &= ~4;

				Movement *movement = _ani->getMovementByIndex(1);

				if (movement) {
					const int movementId = static_cast<uint16>(movement->_id);
					const Common::Point pos = flowerPos(_value);

					_ani->show1(pos.x, pos.y, movementId, 0);
					_ani->_z = kFlowerZ[_value];
					_ani->startMovement(movementId, 0, -1);
				}

				_state = kFlowerGrown;
			} else {
				const int y = static_cast<int>(static_cast<double>(_seed->pivotY()) + _speed);

				_seed->setPos(target.x, y);
				_speed = _accel + _speed;
			}

			break;
		}
		default:
			break;
		}
	}

	// sc22_Flower_show (40E740): the seed starts to fall above the place of the flower
	void show(int value) {
		if (value != _value)
			return;

		_seed->_flags |= 4;
		_seed->setPos(flowerPos(_value).x, -20);
		_seed->_z = kFlowerZ[_value];
		_state = kFlowerFalling;
	}

	// sc22_Flower_hide (40E7A0): the movement 2 and the state of a hiding flower
	void hide() {
		Movement *movement = _ani ? _ani->getMovementByIndex(2) : nullptr;

		if (movement)
			_ani->startMovement(static_cast<uint16>(movement->_id), 0, -1);

		_state = kFlowerHiding;
	}

	int _state = 0; // +8
	int _value; // +12
	AniObject *_ani = nullptr; // +16
	PictureObject *_seed = nullptr; // +20
	float _speed = 10.0f; // +24
	float _accel = 0.2f; // +28
};

// The level (vtable 477ACC, 52 bytes)
class Sc22Level : public LevelObject {
public:
	// sc22_Level_ctor (40EA30)
	explicit Sc22Level(Scene *scene) : LevelObject(scene) {}

	// sc22_Level_init (40EA60)
	bool init(Scene *scene) override {
		_state = kStart;

		return true;
	}

	// sc22_Level_update (40EA70)
	void update(int elapsed) override {
		switch (_state) {
		case kStart:
			if (!sceneIsTalking()) {
				postButtonsEnable(true);
				_state = kWait;
			}
			break;
		case kNextFlower:
			if (!sceneIsTalking())
				nextFlower();
			break;
		case kHide:
			// sc22_postFlowersHide (40EE30)
			if (!sceneIsTalking())
				postGameMessage(MSG_SC22_FLHIDE);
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

	// sc22_Level_handleMessage (40EC90)
	bool handleMessage(Command *cmd) override {
		switch (cmd->_messageNum) {
		case MSG_SC22_CHEAT_WIN:
			win();
			return true;
		case MSG_SC22_BUTTON:
			onButton(static_cast<uint16>(cmd->_parentId), cmd->_param);
			return true;
		case MSG_SC22_FLSHOWN:
			onFlowerShown();
			return true;
		case MSG_SC22_FLHIDDEN:
			onFlowersHidden();
			return true;
		case MSG_SC22_BUTTON_TALK:
			postButtonsEnable(false);
			return true;
		default:
			return SceneObject::handleMessage(cmd);
		}
	}

	// sc22_Level_canHelpTalk (40F0A0)
	bool canIdleHint() override {
		return _state == kWait;
	}

	// sc22_Level_onButton (40ED20): the goose has shown the digit
	void onButton(int digit, int isNew) {
		_counter = 1;
		_digit = digit;

		if (isNew != 0)
			_digitsDone++;

		_state = kNextFlower;
	}

	// sc22_Level_onFlowerShown (40ED50)
	void onFlowerShown() {
		if (_digit < _counter)
			_state = kHide;
		else
			_state = kNextFlower;
	}

	// sc22_Level_nextFlower (40ED80): the next flower falls and the hero counts
	void nextFlower() {
		postGameMessage(MSG_SC22_FLSHOW, _counter);
		luntik_say(ANI_LUNTIK, countTalk());
		_counter++;
		_state = kWait;
	}

	// sc22_Level_onFlowersHidden (40EEA0)
	void onFlowersHidden() {
		if (_state != kHide)
			return;

		if (_rounds <= _digitsDone) {
			win();
		} else {
			luntik_say(ANI_LUNTIK, TK_SC22_LUN_032);
			_state = kStart;
		}
	}

	// sc22_Level_countTalk (40EF70): the hero counts the flowers
	int countTalk() const {
		if (_state & kNextFlower) {
			if (_counter >= 1 && _counter <= 10)
				return TK_SC22_LUN_011 + _counter - 1;
		} else if (_state & kWait) {
			if (_counter >= 1 && _counter <= 10)
				return TK_SC22_LUN_021 + _counter - 1;
		}

		return 0;
	}

	// sc22_Level_win (40F090)
	void win() {
		_state = kWon;
		settings_saveLevelFlags();
	}

	int _state = 0; // +32
	int _digit = 0; // +36: the digit that was clicked
	int _counter = 0; // +40: the flower that is counted
	int _digitsDone = 0; // +44: the digits that have a goose, new ones only
	int _rounds = 10; // +48
};

} // End of anonymous namespace

// sc22_init (40D880)
void sc22_init(Scene *scene, const Entrance &entrance) {
	addSceneObject(new Sc22Hlop(PIC_SC22_HLOP_01, ANI_SC22_GUS02, MV_SC22_GUS02_01, 1));
	addSceneObject(new Sc22Hlop(PIC_SC22_HLOP_01 + 1, ANI_SC22_GUS01, MV_SC22_GUS01_02, 2));
	addSceneObject(new Sc22Hlop(PIC_SC22_HLOP_01 + 2, ANI_SC22_GUS01, MV_SC22_GUS01_03, 3));
	addSceneObject(new Sc22Hlop(PIC_SC22_HLOP_01 + 3, ANI_SC22_GUS02, MV_SC22_GUS02_04, 4));
	addSceneObject(new Sc22Hlop(PIC_SC22_HLOP_01 + 4, ANI_SC22_GUS01, MV_SC22_GUS01_05, 5));
	addSceneObject(new Sc22Hlop(PIC_SC22_HLOP_01 + 5, ANI_SC22_GUS02, MV_SC22_GUS02_06, 6));
	addSceneObject(new Sc22Hlop(PIC_SC22_HLOP_01 + 6, ANI_SC22_GUS02, MV_SC22_GUS02_07, 7));
	addSceneObject(new Sc22Hlop(PIC_SC22_HLOP_01 + 7, ANI_SC22_GUS01, MV_SC22_GUS01_08, 8));
	addSceneObject(new Sc22Hlop(PIC_SC22_HLOP_01 + 8, ANI_SC22_GUS02, MV_SC22_GUS02_09, 9));
	addSceneObject(new Sc22Hlop(PIC_SC22_HLOP_01 + 9, ANI_SC22_GUS02, MV_SC22_GUS02_10, 10));

	for (int i = 1; i <= 10; i++)
		addSceneObject(new Sc22Flower(i));

	Sc22Level *level = new Sc22Level(scene);

	addSceneObject(level);
	idleHints_createLevel(scene, level);
}

// sc22_messageHandler (40D7A0)
int sc22_messageHandler(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	forwardToObjects(cmd);

	switch (cmd->_messageNum) {
	case MSG_HELP_TALK:
		luntik_say(ANI_LUNTIK, TK_SC22_LUN_033);
		break;
	case MSG_GOTO_PLAYROOM:
		g_ngi->_gameLoader->preloadScene(SC_20, QU_SC20_FROMGAME);
		break;
	case MSG_SC20_GUS_M_SMILE:
		switch (gameRand() % 3) {
		case 0:
			Popovich::sound_playById(SND_20_006, 0, 0, -1);
			break;
		case 1:
			Popovich::sound_playById(SND_20_017, 0, 0, -1);
			break;
		default:
			Popovich::sound_playById(SND_20_018, 0, 0, -1);
			break;
		}

		break;
	default:
		break;
	}

	return 0;
}

} // End of namespace Luntik1

} // End of namespace Luntik

} // End of namespace NGI
