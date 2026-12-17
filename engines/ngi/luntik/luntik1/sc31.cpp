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
	ANI_SC31_KUZA = 5624,
	ANI_SC31_ZANAVES = 5642,
	MV_SC31_ZANAVES_UP = 5643,
	MV_SC31_ZANAVES_DN = 5646,
	MV_SC31_ZANAVES_OPEN = 5647,
	MV_SC31_ZANAVES_CLOSE = 5649,
	ANI_SC31_LIGHT = 5650,
	MV_LUN_ZANAVES = 5653,
	QU_SC31_SC30 = 5880,
	ANI_SC31_PICS = 5881,
	TK_SC31_LUN_003 = 5896,
	TK_SC31_KUZA_002 = 5897,
	TK_SC31_LUN_004 = 5898,
	MSG_SC31_BUTTON = 5903,
	MSG_SC31_ENABLE_BUTTON = 5904,
	MSG_SC31_DISABLE_BUTTON = 5905,
	MSG_SC31_HIDER_HIDE = 5906,
	MSG_SC31_HIDER_SHOW = 5907,
	MSG_SC31_REMOVE_BUTTON = 5908,
	ANI_SC31_BAR = 5909,
	TK_SC31_LUN_006 = 7060,
	TK_SC31_KUZA_003 = 7061,
	TK_SC31_KUZA_004 = 7062,
	TK_SC31_KUZA_005 = 7063,
	TK_SC31_KUZA_006 = 7064,
	TK_SC31_KUZA_007 = 7065,
	TK_SC31_KUZA_008 = 7066,
	TK_SC31_KUZA_009 = 7067,
	QU_SC31_WIN = 7069,
	SND_31_045 = 7897,
	SND_31_046 = 7901,
	QU_SC30_FROMGAME = 8105,
	ANI_SC31_PICS_LET = 8110,
	MSG_SC31_SHOW_CORR_BUTTON = 8114,
	MSG_SC31_HIDE_SEL_BUTTON = 8115,
	QU_SC31_LOOSE = 8155,
	SND_00_045 = 8171,
	MSG_CHEAT_WIN = 109
};

// the number of pictures of every letter (477B00), 81 in all
const int kPictureCounts[33] = {
	3, 4, 3, 3, 3, 1, 2, 2, 2, 2, 1, 4, 3, 2, 2, 3, 2,
	3, 4, 4, 3, 2, 4, 2, 3, 3, 2, 1, 1, 1, 2, 2, 2
};

// the ani of the letter, ANI_SC31_01 to ANI_SC31_33 (477B84)
const int kLetterAnis[33] = {
	5654, 5659, 5663, 5667, 5671, 5675, 5679, 5683, 5687, 5691, 5695, 5699, 5703, 5707, 5711, 5715, 5719,
	5723, 5727, 5731, 5735, 5739, 5743, 5747, 5751, 5755, 5759, 5763, 5767, 5771, 5775, 5779, 5783
};

// sc31_getCardPos (40F800): the 2x2 grid of the cards
Common::Point cardPos(int slot) {
	switch (slot) {
	case 1:
		return Common::Point(647, 215);
	case 2:
		return Common::Point(510, 352);
	case 3:
		return Common::Point(647, 352);
	default:
		return Common::Point(510, 215);
	}
}

// sc31_getCardPhrase (40FA60): what Kuza says when the card is chosen
int cardPhrase(int slot) {
	switch (slot) {
	case 0:
		return TK_SC31_KUZA_004;
	case 1:
		return TK_SC31_KUZA_005;
	case 2:
		return TK_SC31_KUZA_006;
	case 3:
		return TK_SC31_KUZA_007;
	default:
		return 0;
	}
}

// One of the four picture cards (vtable 477C08, 44 bytes)
class Sc31PicCard : public SceneObject {
public:
	// sc31_PicCard_ctor (40F550)
	Sc31PicCard(int letter, int slot) : _letter(letter) {
		const Common::Point pos = cardPos(slot);

		_x = pos.x;
		_y = pos.y;
		_phrase = cardPhrase(slot);
	}

	bool init(Scene *scene) override;
	void update(int elapsed) override;
	void onLeftDown() override;
	bool handleMessage(Command *cmd) override;

	// sc31_PicCard_showHighlight (40F9C0)
	void showHighlight();

	int _flags = 0; // +8: 1 enabled, 2 hovered
	int _x; // +12
	int _y; // +16
	AniObject *_pics = nullptr; // +20
	AniObject *_picsLet = nullptr; // +24
	AniObject *_light = nullptr; // +28
	int _letter; // +32
	int _phrase; // +36
	int _frame = 0; // +40
};

// sc31_PicCard_init (40F5E0): one of the pictures of the letter, by chance
bool Sc31PicCard::init(Scene *scene) {
	_pics = PlayHelp::copyAni(scene, ANI_SC31_PICS);
	_picsLet = PlayHelp::copyAni(scene, ANI_SC31_PICS_LET);
	_light = PlayHelp::copyAni(scene, ANI_SC31_LIGHT);

	// guard: the original reads the copy without a test
	Movement *movement = _pics ? _pics->getMovementByIndex(1) : nullptr;

	if (movement) {
		const int id = static_cast<uint16>(movement->_id);

		_frame = 0;

		for (int i = 0; i < _letter; i++)
			_frame += kPictureCounts[i];

		_frame += PlayHelp::cRand() % kPictureCounts[_letter];

		_pics->show1(_x, _y, id, 0);
		_pics->startMovement(id, 0, -1);
		_pics->currMovement()->setCurFrame(_frame);
		_pics->setFlags(_pics->_flags & 0xFFFE);
		_pics->setPos(_x, _y);
		_pics->_z = 190;
	}

	// guard: the original reads the copy without a test
	movement = _light ? _light->getMovementByIndex(1) : nullptr;

	if (movement)
		_light->startAnimEx(static_cast<uint16>(movement->_id), 0, -1, -1);

	return true;
}

// sc31_PicCard_update (40F860): the card lights up under the cursor
void Sc31PicCard::update(int elapsed) {
	// guard: the original reads the copies without a test
	if (!(_flags & 1) || !_pics || !_light)
		return;

	if (PlayHelp::hitCursor(_pics)) {
		_flags |= 2;
		_light->show1(_x, _y, -1, 0);
	} else {
		_flags &= 0xFD;
		_light->hide();
	}
}

// sc31_PicCard_onLButtonDown (40F8C0)
void Sc31PicCard::onLeftDown() {
	if (_flags & 2) {
		PlayHelp::postMessage(MSG_SC31_BUTTON, _letter);
		luntik_say(ANI_SC31_KUZA, _phrase);
	} else if (!(_flags & 1)) {
		if (_pics == g_ngi->_currentScene->findAniObjectAtPos(g_ngi->_mouseVirtX, g_ngi->_mouseVirtY))
			Popovich::sound_playById(SND_00_045, 0, 0, -1);
	}
}

void Sc31PicCard::showHighlight() {
	Movement *movement = _picsLet ? _picsLet->getMovementByIndex(1) : nullptr;

	if (movement) {
		const int id = static_cast<uint16>(movement->_id);

		_picsLet->show1(_x, _y, id, 0);
		_picsLet->startMovement(id, 0, -1);
		_picsLet->currMovement()->setCurFrame(_frame);
		_picsLet->setFlags(_pics->_flags & 0xFFFE);
		_picsLet->setPos(_x, _y);
		_picsLet->_z = 185;
	}

	_light->show1(_x, _y, -1, 0);
}

// sc31_PicCard_handleMessage (40FAB0)
bool Sc31PicCard::handleMessage(Command *cmd) {
	switch (cmd->_messageNum) {
	case MSG_SC31_REMOVE_BUTTON:
		_pics->hide();
		_picsLet->hide();
		_light->hide();
		release(true);
		return true;
	case MSG_SC31_ENABLE_BUTTON:
		_flags |= 1;
		return true;
	case MSG_SC31_DISABLE_BUTTON:
		_flags &= 0xFC;
		return true;
	case MSG_SC31_SHOW_CORR_BUTTON:
		_light->hide();

		if (_letter == static_cast<uint16>(cmd->_parentId))
			showHighlight();

		return true;
	case MSG_SC31_HIDE_SEL_BUTTON:
		_light->hide();
		return true;
	default:
		return SceneObject::handleMessage(cmd);
	}
}

// The curtain of Kuza (vtable 477C34, 16 bytes)
class Sc31Curtain : public SceneObject {
public:
	// sc31_Curtain_init (40FB90)
	bool init(Scene *scene) override {
		_ani = scene->findAniObjectById(ANI_SC31_ZANAVES, -1);

		return true;
	}

	bool handleMessage(Command *cmd) override;
	void update(int elapsed) override;

	AniObject *_ani = nullptr; // +8
	int _state = 8; // +12: 1 going up, 2 up, 4 coming down, 8 down
};

// sc31_Curtain_handleMessage (40FBC0)
bool Sc31Curtain::handleMessage(Command *cmd) {
	if (cmd->_messageNum == MSG_SC31_HIDER_HIDE) {
		if (PlayHelp::cRand() % 2 == 0)
			_ani->startMovement(MV_SC31_ZANAVES_UP, 0, -1);
		else
			_ani->startMovement(MV_SC31_ZANAVES_OPEN, 0, -1);

		_state = 1;
		return true;
	}

	if (cmd->_messageNum == MSG_SC31_HIDER_SHOW) {
		if (PlayHelp::cRand() % 2 == 0) {
			_ani->show1(578, 142, MV_SC31_ZANAVES_DN, 0);
			_ani->startMovement(MV_SC31_ZANAVES_DN, 0, -1);
		} else {
			_ani->show1(580, 282, MV_SC31_ZANAVES_CLOSE, 0);
			_ani->startMovement(MV_SC31_ZANAVES_CLOSE, 0, -1);
		}

		_state = 4;
		return true;
	}

	return SceneObject::handleMessage(cmd);
}

// sc31_Curtain_update (40FCB0)
void Sc31Curtain::update(int elapsed) {
	if (_state == 1) {
		if (!_ani || !_ani->currMovement()) {
			// guard: the original hides the ani without a test
			if (_ani)
				_ani->hide();

			_state = 2;
		}
	} else if (_state == 4) {
		if (!_ani || !_ani->currMovement())
			_state = 8;
	}
}

// The game (vtable 477C60, 64 bytes): Kuza shows a letter, the child picks the card of its pictures
class Sc31Game : public LevelObject {
public:
	// sc31_Game_ctor (40FD00)
	explicit Sc31Game(Scene *scene) : LevelObject(scene) {}

	bool init(Scene *scene) override;
	void update(int elapsed) override;
	bool handleMessage(Command *cmd) override;
	// sc31_Game_isWaiting (40B8B0)
	bool canIdleHint() override { return _state == 256; }

	// sc31_Game_setBar (410B20)
	void setBar(HudBar *bar) { _bar = bar; }

private:
	void postShowCorrect();
	void pickLetter();
	void showLetter();
	void createCards();
	void hideSelection();
	int pickWrongLetter();
	void onAnswer(int letter);
	void nextRound();
	void win();

	int _state = 1; // +8
	int _goal = 9; // +16
	HudBar *_bar = nullptr; // +32
	AniObject *_letterAni = nullptr; // +36
	int _letter = -1; // +40
	Common::Array<int> _wrongLetters; // +44
};

// sc31_Game_init (40FD50)
bool Sc31Game::init(Scene *scene) {
	if (isLevelDone())
		_bar->hide();

	_bar->setZ(-20);

	return true;
}

// sc31_Game_update (40FD80): the bits of the state are the steps of the round
void Sc31Game::update(int elapsed) {
	switch (_state) {
	case 1:
		if (!PlayHelp::isTalking())
			_state = 2;
		break;
	case 2:
		if (!PlayHelp::isTalking())
			_state = 4;
		break;
	case 4:
		if (!PlayHelp::isTalking())
			_state = 8;
		break;
	case 8:
		if (!PlayHelp::isTalking()) {
			luntik_say(ANI_LUNTIK, TK_SC31_LUN_006);
			_state = 16;
		}
		break;
	case 16:
		if (!PlayHelp::isTalking()) {
			luntik_say(ANI_SC31_KUZA, TK_SC31_KUZA_003);
			_state = 32;
		}
		break;
	case 32:
		if (!PlayHelp::isTalking()) {
			showLetter();
			createCards();
			g_heroLuntik->startMovement(MV_LUN_ZANAVES, 0, -1);
			_state = 64;
		}
		break;
	case 64:
		if (!g_heroLuntik->currMovement()) {
			luntik_say(ANI_SC31_KUZA, TK_SC31_KUZA_002);
			_state = 128;
		}
		break;
	case 128:
		if (!PlayHelp::isTalking()) {
			PlayHelp::postMessage(MSG_SC31_ENABLE_BUTTON);
			_state = 256;
		}
		break;
	case 512:
		if (!PlayHelp::isTalking()) {
			luntik_say(ANI_LUNTIK, TK_SC31_LUN_003);
			_state = 2048;
		}
		break;
	case 1024:
		if (!PlayHelp::isTalking()) {
			luntik_say(ANI_LUNTIK, TK_SC31_LUN_004);
			_state = 4096;
		}
		break;
	case 2048:
		if (!PlayHelp::isTalking()) {
			postShowCorrect();
			luntik_say(ANI_SC31_KUZA, TK_SC31_KUZA_008);
			_state = 0x2000;
		}
		break;
	case 4096:
		if (!PlayHelp::isTalking()) {
			postShowCorrect();
			luntik_say(ANI_SC31_KUZA, TK_SC31_KUZA_009);
			_state = 0x2000;
		}
		break;
	case 0x2000:
		if (!PlayHelp::isTalking()) {
			hideSelection();
			PlayHelp::postMessage(MSG_SC31_HIDER_SHOW);
			_state = 0x4000;
		}
		break;
	case 0x4000:
		// guard: the original reads the ani without a test
		if (!_letterAni || !_letterAni->currMovement()) {
			if (_letterAni)
				_letterAni->hide();

			for (int i = 0; i < 4; i++)
				PlayHelp::postMessage(MSG_SC31_REMOVE_BUTTON);

			nextRound();
		}
		break;
	case 0x8000:
		if (PlayHelp::isTalking())
			return;

		if (!isLevelDone()) {
			g_levelFlags |= 1u << _levelIndex;
			g_ngi->_modalObject = new AlbumDialog(_levelIndex);
		}

		_state = 0x10000;
		break;
	case 0x10000:
		PlayHelp::postMessage(MSG_GOTO_PLAYROOM);
		break;
	default:
		break;
	}
}

// sc31_Game_postShowCorrect (410390)
void Sc31Game::postShowCorrect() {
	PlayHelp::postMessage(MSG_SC31_SHOW_CORR_BUTTON, _letter);
}

// sc31_Game_pickLetter (410410): never one of the three that have no pictures (letters 27 to 29)
void Sc31Game::pickLetter() {
	_letter = PlayHelp::cRand() % 33;

	while (_letter > 26 && _letter < 30)
		_letter = PlayHelp::cRand() % 33;
}

// sc31_Game_showLetter (410450)
void Sc31Game::showLetter() {
	pickLetter();

	_letterAni = g_ngi->_currentScene->findAniObjectById(kLetterAnis[_letter], -1);

	// guard: the original reads the ani without a test
	Movement *movement = _letterAni ? _letterAni->getMovementByIndex(1) : nullptr;

	if (movement) {
		const int id = static_cast<uint16>(movement->_id);

		_letterAni->show1(95, 325, id, 0);
		_letterAni->startMovement(id, 0, -1);
		_letterAni->_z = 100;
	}
}

// sc31_Game_createCards (4104D0): the card of the letter is at a random place of the four
void Sc31Game::createCards() {
	_wrongLetters.clear();

	const int right = PlayHelp::cRand() % 4;

	for (int slot = 0; slot < 4; slot++) {
		Sc31PicCard *card;

		if (slot == right)
			card = new Sc31PicCard(_letter, slot);
		else
			card = new Sc31PicCard(pickWrongLetter(), slot);

		card->init(g_ngi->_currentScene);
		addSceneObject(card);
	}
}

// sc31_Game_hideSelection (410730)
void Sc31Game::hideSelection() {
	PlayHelp::postMessage(MSG_SC31_HIDE_SEL_BUTTON, _letter);

	// guard: the original reads the ani without a test
	Movement *movement = _letterAni ? _letterAni->getMovementByIndex(2) : nullptr;

	if (movement)
		_letterAni->startMovement(static_cast<uint16>(movement->_id), 0, -1);
}

// sc31_Game_pickWrongLetter (410850): not the letter, not one that is shown already
int Sc31Game::pickWrongLetter() {
	int letter = PlayHelp::cRand() % 33;

	for (int i = -1; i < static_cast<int>(_wrongLetters.size()); i++) {
		if ((i >= 0 && letter == _wrongLetters[i]) || letter == _letter || (letter > 26 && letter < 30)) {
			letter = PlayHelp::cRand() % 33;
			i = -1;
		}
	}

	_wrongLetters.push_back(letter);

	return letter;
}

// sc31_Game_handleMessage (410A10)
bool Sc31Game::handleMessage(Command *cmd) {
	if (cmd->_messageNum == MSG_CHEAT_WIN) {
		win();
		return true;
	}

	if (cmd->_messageNum == MSG_SC31_BUTTON) {
		onAnswer(static_cast<uint16>(cmd->_parentId));
		return true;
	}

	return SceneObject::handleMessage(cmd);
}

// sc31_Game_onAnswer (410A50)
void Sc31Game::onAnswer(int letter) {
	_state = 0x2000;
	PlayHelp::postMessage(MSG_SC31_DISABLE_BUTTON);

	if (_goal > _rightAnswers) {
		registerAnswer(letter == _letter);

		if (letter == _letter) {
			_state = 512;
			Popovich::sound_playById(SND_31_045, 0, 0, -1);
		} else {
			_state = 1024;
			Popovich::sound_playById(SND_31_046, 0, 0, -1);
		}
	}
}

// sc31_Game_nextRound (410AD0)
void Sc31Game::nextRound() {
	if (!isLevelDone())
		_bar->setValue(_rightAnswers);

	if (needsHelp()) {
		game_postLooseInGame();
		_state = 0x20000;
	} else if (_goal <= _rightAnswers) {
		win();
	} else {
		_state = 8;
	}
}

// sc31_Game_win (410BC0)
void Sc31Game::win() {
	_state = 0x8000;
	settings_saveLevelFlags();
	runQueueByIdWithAni(nullptr, QU_SC31_WIN, 0);
}

} // End of anonymous namespace

// sc31_messageHandler (40F220)
int sc31_messageHandler(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	for (uint i = 0; i < sceneObjects().size(); i++)
		sceneObjects()[i]->handleMessage(cmd);

	switch (cmd->_messageNum) {
	case MSG_HELP_TALK:
		runQueueByIdWithAni(nullptr, QU_SC31_SC30, 0);
		break;
	case MSG_GOTO_PLAYROOM:
		PlayHelp::preloadScene(SC_30, QU_SC30_FROMGAME);
		break;
	case MSG_LOOSE_IN_GAME:
		runQueueByIdWithAni(nullptr, QU_SC31_LOOSE, 0);
		break;
	default:
		break;
	}

	return 0;
}

// sc31_init (40F2B0): the bar, the game and the curtain, then the hints
void sc31_init(Scene *scene, const Entrance &entrance) {
	HudBar *bar = new HudBar(ANI_SC31_BAR, 410, 30, 0);

	addSceneObject(bar);

	Sc31Game *game = new Sc31Game(scene);

	game->setBar(bar);
	addSceneObject(game);
	addSceneObject(new Sc31Curtain());
	idleHints_createLevel(scene, game);
}

} // End of namespace Luntik1

} // End of namespace Luntik

} // End of namespace NGI
