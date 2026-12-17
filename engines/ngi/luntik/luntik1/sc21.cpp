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
	MV_LUN_TALK_2 = 5257,
	ANI_SC21_MAINBUG = 5316,
	ANI_SC21_BUG_M = 5321,
	ST_SC21_BUG_M_SIT_1 = 5326,
	ST_SC21_BUG_M_SIT_3 = 5330,
	ST_SC21_BUG_M_SIT_4 = 5333,
	ST_SC21_BUG_M_SIT_6 = 5336,
	ANI_SC21_BUG_W = 5339,
	ST_SC21_BUG_W_SIT_1 = 5344,
	ST_SC21_BUG_W_SIT_3 = 5348,
	ST_SC21_BUG_W_SIT_2 = 5351,
	MV_LUN_VOIFLAG_TAKE = 5356,
	MV_LUN_VOIFLAG_GO = 5358,
	MV_LUN_BLUEFLAG_TAKE = 5360,
	MV_LUN_BLUEFLAG_GO = 5362,
	MV_LUN_YELFLAG_TAKE = 5364,
	MV_LUN_YELFLAG_GO = 5366,
	MV_LUN_GREENFLAG_TAKE = 5368,
	MV_LUN_GREENFLAG_GO = 5370,
	MV_LUN_REDFLAG_TAKE = 5372,
	MV_LUN_REDFLAG_GO = 5374,
	PIC_SC21_BLUE_FLAG = 5384,
	PIC_SC21_GREEN_FLAG = 5385,
	PIC_SC21_RED_FLAG = 5386,
	PIC_SC21_YELLOW_FLAG = 5387,
	PIC_SC21_VIOLET_FLAG = 5388,
	ANI_SC21_ABC = 5390,
	TK_SC21_LUN_002 = 5481,
	TK_SC21_LUN_003 = 5483,
	TK_SC21_LUN_004 = 5484,
	TK_SC21_BUG_002 = 5485,
	TK_SC21_LUN_005 = 5486,
	MSG_SC21_BUG_STAND = 5487,
	TK_SC21_LUN_006 = 6917,
	TK_SC21_LUN_008 = 7048,
	TK_SC21_LUN_009 = 7049,
	TK_SC21_BUG_003 = 7050,
	TK_SC21_LUN_010 = 7051,
	SND_21_020 = 7361,
	SND_21_037 = 7465,
	MSG_SC21_BUG_STEP_1 = 7467,
	MSG_SC21_BUG_STEP_2 = 7468,
	QU_SC20_FROMGAME = 8104,
	QU_SC21_LOOSE = 8154,
	ANI_SC21_FOOTS = 8168,
	SND_00_045 = 8171,
	SND_21_041 = 8174,
	SND_21_042 = 8175,
	MSG_SC21_CHEAT_WIN = 109
};

// the state of a beetle
enum {
	kBugIdle = 1,
	kBugPlaced = 2,
	kBugDragged = 4,
	kBugFlying = 8
};

// the state of the level
enum {
	kStart = 1,
	kPlace = 2,
	kBugTalks = 4,
	kHeroAsks = 8,
	kWaitDrop = 16,
	kShowMarkers = 32,
	kRightTalk = 64,
	kWrongTalk = 128,
	kRoundDone = 256,
	kFlagBugTalk = 512,
	kFlagTake = 1024,
	kCleanup = 2048,
	kWon = 4096,
	kAlbumDone = 0x2000,
	kLost = 0x4000
};

// A beetle with a letter card (vtable 4779B0, 40 bytes)
class Sc21Bug : public SceneObject {
public:
	// sc21_Bug_ctor (40BDE0)
	Sc21Bug(int aniId, int letter) : _aniId(aniId), _letter(letter) {}

	// sc21_Bug_dtor (40BE20): the animation and the card leave the scene
	~Sc21Bug() override {
		Scene *scene = g_ngi->_currentScene;

		// guard: the original removes the animation without a test
		if (scene && _ani) {
			scene->removeAni(_ani);
			delete _ani;
		}

		_card->hide();
		_card->release(true);
	}

	// sc21_Bug_init (40BEA0): the sex of the beetle and the variant of its movements are random
	bool init(Scene *scene) override {
		if (_aniId == 0)
			_aniId = (gameRand() % 2 != 0) ? ANI_SC21_BUG_M : ANI_SC21_BUG_W;

		if (_aniId == ANI_SC21_BUG_M)
			_variant = 2 * (gameRand() % 3) + 2;
		else
			_variant = 2 * (gameRand() % 2) + 2;

		AniObject *source = scene->findAniObjectById(_aniId, -1);

		if (source) {
			_ani = new AniObject(source);
			scene->addStaticAni(_ani, true);
		}

		Movement *movement = _ani->getMovementByIndex(_variant);

		if (movement)
			_ani->show1(0, 0, static_cast<uint16>(movement->_id), 0);

		const Common::Point pos = _ani->getPos();

		_card = new HudBar(ANI_SC21_ABC, pos.x, pos.y, _letter);
		addSceneObject(_card);
		_card->init(scene);
		setZ(250);

		return true;
	}

	// sc21_Bug_update (40C170)
	void update(int elapsed) override {
		if (_state == kBugDragged) {
			moveTo(g_ngi->_mouseVirtX, g_ngi->_mouseVirtY);
		} else if (_state == kBugFlying) {
			const Common::Point pos = _ani->getPos();

			_card->setPos(pos.x, pos.y);
		}
	}

	// sc21_Bug_onLButtonUp (40C390): the drop
	void onLeftUp() override {
		if (_state != kBugDragged)
			return;

		_state = kBugPlaced;

		Movement *movement = _ani->currMovement();

		if (movement && movement->_nextStatic)
			_ani->setStatic(movement->_nextStatic->_id & 0xFFFF);

		postGameMessage(MSG_SC21_BUG_STAND, _letter);
	}

	// sc21_Bug_onLButtonDown (40C440): the beetle is lifted when nobody talks
	void onLeftDown() override {
		Scene *scene = g_ngi->_currentScene;
		AniObject *under = scene->findAniObjectAtPos(g_ngi->_mouseVirtX, g_ngi->_mouseVirtY);

		if (_state != kBugIdle || sceneIsTalking()) {
			if (_ani == under)
				Popovich::sound_playById(SND_00_045, 0, 0, -1);
		} else if (_ani == under) {
			Movement *movement = _ani->getMovementByIndex(_variant + 1);

			if (movement)
				_ani->startMovement(static_cast<uint16>(movement->_id), 0, -1);

			_state = kBugDragged;
			setZ(220);
		}
	}

	// sc21_Bug_setZ (40C2C0)
	void setZ(int z) {
		_ani->_z = z;
		_card->setZ(z);
	}

	// sc21_Bug_setHome (40C2E0)
	void setHome(int x, int y) {
		_homeX = x;
		_homeY = y;
		moveTo(x, y);
	}

	// sc21_Bug_moveTo (40C1C0): the card sits on the back of the beetle
	void moveTo(int x, int y) {
		_ani->setPos(x, y);

		const Common::Point offset = cardOffset();

		_card->setPos(x + offset.x, y + offset.y);
	}

	// sc21_Bug_cardOffset (40C200): by the statics of the beetle
	Common::Point cardOffset() const {
		Statics *statics = _ani->currStatics();

		if (!statics)
			return Common::Point(0, 0);

		switch (static_cast<uint16>(statics->_id)) {
		case ST_SC21_BUG_M_SIT_1:
			return Common::Point(5, 5);
		case ST_SC21_BUG_M_SIT_3:
			return Common::Point(-5, 5);
		case ST_SC21_BUG_M_SIT_4:
			return Common::Point(10, 20);
		case ST_SC21_BUG_M_SIT_6:
		case ST_SC21_BUG_W_SIT_1:
		case ST_SC21_BUG_W_SIT_3:
		case ST_SC21_BUG_W_SIT_2:
			return Common::Point(0, 15);
		default:
			return Common::Point(0, 0);
		}
	}

	// sc21_Bug_returnHome (40C300): a wrong drop
	void returnHome() {
		Movement *movement = _ani->getMovementByIndex(_variant);

		if (movement && movement->_prevStatic)
			_ani->setStatic(movement->_prevStatic->_id & 0xFFFF);

		moveTo(_homeX, _homeY);
		setZ(250);
		_state = kBugIdle;
	}

	// sc21_Bug_flyAway (40C350)
	void flyAway() {
		Movement *movement = _ani->getMovementByIndex(1);

		if (movement)
			_ani->startMovement(static_cast<uint16>(movement->_id), 0, -1);

		_card->hide();
		_state = kBugFlying;
	}

	// sc21_Bug_place (40C510): a card of the run
	void place(int x, int y) {
		Movement *movement = _ani->getMovementByIndex(_variant + 1);

		if (movement && movement->_nextStatic)
			_ani->setStatic(movement->_nextStatic->_id & 0xFFFF);

		setHome(x, y);
		_state = kBugPlaced;
		setZ(220);
	}

	int _state = kBugIdle; // +8
	int _aniId; // +12: 0 picks a beetle of the sexes
	AniObject *_ani = nullptr; // +16
	HudBar *_card = nullptr; // +20: the letter
	int _letter; // +24
	int _variant = 0; // +28: the movement of the beetle (2, 4 or 6)
	int _homeX = 0; // +32
	int _homeY = 0; // +36
};

// The level (vtable 4779DC, 104 bytes)
class Sc21Level : public LevelObject {
public:
	// sc21_Level_ctor (40C560)
	explicit Sc21Level(Scene *scene) : LevelObject(scene) {}

	// sc21_Level_init (40C640): the footprints that mark the places next to the run
	bool init(Scene *scene) override {
		_foots = scene->findAniObjectById(ANI_SC21_FOOTS, -1);

		if (_foots) {
			_footsClone = new AniObject(_foots);
			scene->addStaticAni(_footsClone, true);
		}

		return true;
	}

	// sc21_Level_update (40C6D0)
	void update(int elapsed) override {
		switch (_state) {
		case kAlbumDone:
			postGameMessage(MSG_GOTO_PLAYROOM);
			break;
		case kWon:
			if (!sceneIsTalking()) {
				levelOpenAlbum(this);
				_state = kAlbumDone;
			}
			break;
		case kCleanup:
			cleanup();
			break;
		case kRoundDone:
			if (!sceneIsTalking()) {
				luntik_say(ANI_SC21_MAINBUG, TK_SC21_BUG_002);
				_state = kFlagBugTalk;
			}
			break;
		case kFlagBugTalk:
			if (!sceneIsTalking()) {
				g_heroLuntik->startMovement(flagMovement(true), 0, -1);
				_state = kFlagTake;
			}
			break;
		case kFlagTake:
			if (!g_heroLuntik->currMovement()) {
				g_heroLuntik->startMovement(flagMovement(false), 0, -1);

				for (uint i = 0; i < _bugs.size(); i++)
					_bugs[i]->flyAway();

				_state = kCleanup;
			}
			break;
		case kWrongTalk:
			if (!sceneIsTalking()) {
				if (needsHelp()) {
					game_postLooseInGame();
					_state = kLost;
				} else {
					luntik_say(ANI_LUNTIK, TK_SC21_LUN_008);
					_state = kWaitDrop;
				}
			}
			break;
		case kStart:
			if (!sceneIsTalking())
				_state = kPlace;
			break;
		case kPlace:
			if (!sceneIsTalking()) {
				newRound();
				placeStart();
				_state = kBugTalks;
			}
			break;
		case kBugTalks:
			if (!sceneIsTalking()) {
				luntik_say(ANI_SC21_MAINBUG, TK_SC21_BUG_003);
				_state = kHeroAsks;
			}
			break;
		case kHeroAsks:
			if (!sceneIsTalking()) {
				luntik_say(ANI_LUNTIK, TK_SC21_LUN_010);
				_state = kWaitDrop;
			}
			break;
		case kShowMarkers:
			if (!sceneIsTalking()) {
				showMarkers();
				_state = kWaitDrop;
			}
			break;
		case kRightTalk:
			if (!sceneIsTalking()) {
				luntik_say(ANI_LUNTIK, TK_SC21_LUN_009);
				_state = kShowMarkers;
			}
			break;
		default:
			break;
		}
	}

	// sc21_Level_handleMessage (40CCE0)
	bool handleMessage(Command *cmd) override {
		switch (cmd->_messageNum) {
		case MSG_SC21_CHEAT_WIN:
			win();
			return true;
		case MSG_SC21_BUG_STAND:
			onBugDropped(static_cast<uint16>(cmd->_parentId));
			return true;
		case MSG_SC21_BUG_STEP_1:
			if (_stepSound != 1) {
				Popovich::sound_playById(SND_21_020, 0, 0, -1);
				_stepSound = 1;
			}

			return true;
		case MSG_SC21_BUG_STEP_2:
			if (_stepSound != 2) {
				Popovich::sound_playById(SND_21_037, 0, 0, -1);
				_stepSound = 2;
			}

			return true;
		default:
			return SceneObject::handleMessage(cmd);
		}
	}

	// sc21_Level_canHelpTalk (40D580)
	bool canIdleHint() override {
		return _state == kWaitDrop;
	}

	// sc21_Level_placeStart (40CBA0): the first card of the run (sub_402040 returns 0: the first slot)
	void placeStart() {
		const int slot = common_returnFalse(nullptr);

		_bugs[slot]->place(600 * slot / _cards + 150, 450);
		_right = slot;
		_left = slot;
		registerAnswer(true);
		showMarkers();
	}

	// sc21_Level_showMarkers (40CBF0): the footprints on the places next to the run
	void showMarkers() {
		Movement *movement = _foots->getMovementByIndex(1);
		const int movementId = static_cast<uint16>(movement->_id);

		if (_left <= 0) {
			_foots->hide();
		} else {
			_foots->show1((600 * _left - 600) / _cards + 150, 565, movementId, 0);
			_foots->startAnimEx(movementId, 0, -1, -1);
			_foots->_z = 225;
		}

		const int next = _right + 1;

		if (_cards <= next) {
			_footsClone->hide();
		} else {
			_footsClone->show1(600 * next / _cards + 150, 565, movementId, 0);
			_footsClone->startAnimEx(movementId, 0, -1, -1);
			_footsClone->_z = 225;
		}
	}

	// sc21_Level_hideMarkers (40CCC0)
	void hideMarkers() {
		_foots->hide();
		_footsClone->hide();
	}

	// sc21_Level_flagMovement (40CD90): the flag of the round, taken or carried away
	int flagMovement(bool take) const {
		static const int kTake[5] = { MV_LUN_VOIFLAG_TAKE, MV_LUN_BLUEFLAG_TAKE, MV_LUN_YELFLAG_TAKE, MV_LUN_GREENFLAG_TAKE, MV_LUN_REDFLAG_TAKE };
		static const int kGo[5] = { MV_LUN_VOIFLAG_GO, MV_LUN_BLUEFLAG_GO, MV_LUN_YELFLAG_GO, MV_LUN_GREENFLAG_GO, MV_LUN_REDFLAG_GO };

		if (_round < 0 || _round > 4)
			return 0;

		return take ? kTake[_round] : kGo[_round];
	}

	// sc21_Level_onBugDropped (40CE30): the card must be next to the run
	void onBugDropped(int letter) {
		bool right = false;
		const int index = letter - _first;

		if (index < 0 || index >= static_cast<int>(_bugs.size()))
			return;

		const int dropX = _bugs[index]->_ani->getPos().x;

		if (dropX < _bugs[_left]->_ani->getPos().x || _right == _cards - 1) {
			if (index == _left - 1) {
				right = true;
				_left = index;
			}
		} else if (dropX > _bugs[_right]->_ani->getPos().x || _left == 0) {
			if (index == _right + 1) {
				right = true;
				_right = index;
			}
		}

		registerAnswer(right);

		if (right) {
			Popovich::sound_playById(SND_21_041, 0, 0, -1);
			_bugs[index]->setHome(600 * index / _cards + 150, 450);

			if (_rightAnswers == _cards) {
				hideMarkers();
				luntik_say(ANI_LUNTIK, TK_SC21_LUN_004);
				_state = kRoundDone;
			} else {
				luntik_say(ANI_LUNTIK, TK_SC21_LUN_002);
				_state = kRightTalk;
			}
		} else {
			Popovich::sound_playById(SND_21_042, 0, 0, -1);
			_bugs[index]->returnHome();
			luntik_say(ANI_LUNTIK, TK_SC21_LUN_003);
			_state = kWrongTalk;
		}
	}

	// sc21_Level_endRound (40CFF0)
	void endRound() {
		_round++;
		_wrongInRow = 0;
		_wrongTotal = 0;
		g_heroLuntik->show1(770, 500, MV_LUN_TALK_2, 0);

		if (_rounds < _round)
			win();
		else
			_state = kPlace;
	}

	// sc21_Level_freeBugs (40D040)
	void freeBugs() {
		for (uint i = 0; i < _bugs.size(); i++)
			_bugs[i]->release(true);

		_bugs.clear();
	}

	// sc21_Level_cleanup (40D080): the beetles that stand are removed, the hero goes away
	void cleanup() {
		if (!g_heroLuntik->currMovement())
			g_heroLuntik->hide();

		for (uint i = 0; i < _bugs.size(); i++) {
			Sc21Bug *bug = _bugs[i];

			if (!bug->_ani || !bug->_ani->currMovement()) {
				bug->release(true);
				_bugs.remove_at(i);
			}
		}

		if (_bugs.empty())
			endRound();
	}

	// sc21_Level_newRound (40D100): four to six cards with the letters in a row, scattered
	void newRound() {
		_rightAnswers = 0;
		_cards = gameRand() % 3 + 4;
		_first = gameRand() % (32 - _cards);
		freeBugs();
		// sc21_Level_clearUsed (40D530)
		_used.clear();

		for (int i = 0; i < _cards; i++) {
			Sc21Bug *bug = new Sc21Bug(0, i + _first);

			addSceneObject(bug);
			bug->init(g_ngi->_currentScene);

			const int y = gameRand() % 50 + 300;
			const int x = 600 * pickUnused() / _cards;

			bug->setHome(x + gameRand() % 20 + 300, y);
			_bugs.push_back(bug);
		}
	}

	// sc21_Level_pickUnused (40D390): a place that is not taken
	int pickUnused() {
		int place = gameRand() % _cards;

		for (uint i = 0; i < _used.size(); i++) {
			if (place == _used[i]) {
				place = gameRand() % _cards;
				i = static_cast<uint>(-1);
			}
		}

		_used.push_back(place);

		return place;
	}

	// sc21_Level_win (40D560)
	void win() {
		_state = kWon;
		settings_saveLevelFlags();
		luntik_say(ANI_LUNTIK, TK_SC21_LUN_005);
	}

	int _state = kStart; // +8
	int _cards = 0; // +16: the beetles of the round
	int _rounds = 4; // +32: the round counter must exceed it
	int _round = 0; // +36
	int _first = 0; // +40: the first letter
	int _left = 0; // +44: the left end of the run
	int _right = 0; // +48: the right end of the run
	Common::Array<Sc21Bug *> _bugs; // +52
	Common::Array<int> _used; // +72: the places that are taken
	int _stepSound = 0; // +92
	AniObject *_foots = nullptr; // +96
	AniObject *_footsClone = nullptr; // +100
};

} // End of anonymous namespace

// sc21_init (40BBA0): the five flags are shown
void sc21_init(Scene *scene, const Entrance &entrance) {
	static const int kFlags[5] = { PIC_SC21_YELLOW_FLAG, PIC_SC21_VIOLET_FLAG, PIC_SC21_BLUE_FLAG, PIC_SC21_GREEN_FLAG, PIC_SC21_RED_FLAG };

	for (int i = 0; i < 5; i++)
		scene->findPictureObjectById(kFlags[i], 0)->_flags |= 4;

	Sc21Level *level = new Sc21Level(scene);

	addSceneObject(level);
	idleHints_createLevel(scene, level);
}

// sc21_messageHandler (40BB10)
int sc21_messageHandler(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	forwardToObjects(cmd);

	switch (cmd->_messageNum) {
	case MSG_HELP_TALK:
		luntik_say(ANI_LUNTIK, TK_SC21_LUN_006);
		break;
	case MSG_GOTO_PLAYROOM:
		g_ngi->_gameLoader->preloadScene(SC_20, QU_SC20_FROMGAME);
		break;
	case MSG_LOOSE_IN_GAME:
		runQueueByIdWithAni(nullptr, QU_SC21_LOOSE, 0);
		break;
	default:
		break;
	}

	return 0;
}

} // End of namespace Luntik1

} // End of namespace Luntik

} // End of namespace NGI
