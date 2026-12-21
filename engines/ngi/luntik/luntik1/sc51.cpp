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
	ANI_SC51_FL_VIOLET = 6222,
	ANI_SC51_MILA = 6226,
	TK_SC51_LUN_004 = 6540,
	TK_SC51_MILA_002 = 6544,
	TK_SC51_MILA_004 = 6545,
	MSG_SC51_ENABLE_BUTTON = 6655,
	MSG_SC51_DISABLE_BUTTON = 6656,
	MSG_SC51_BUTTON = 6657,
	MSG_SC51_FLOWER_SHOW = 6661,
	MSG_SC51_FLOWER_HIDE = 6662,
	QU_SC51_END = 6663,
	TK_SC51_LUN_007 = 6922,
	ANI_SC51_BAR = 7191,
	QU_SC50_FROMGAME = 8107,
	QU_SC51_LOOSE = 8156,
	SND_00_045 = 8171,
	MSG_CHEAT_WIN = 109
};

enum {
	kFlowers = 16,
	kLetters = 33
};

// the picture of a letter on a flower, four variants of 33 letters (4780F4, PIC_SC51_01_1 on)
const int kLetterPictures[4 * kLetters] = {
	7211, 7212, 7213, 7214, 7215, 7216, 7217, 7218, 7219, 7220, 7221,
	7222, 7223, 7224, 7225, 7226, 7227, 7228, 7229, 7230, 7231, 7232,
	7233, 7234, 7235, 7236, 7237, 7238, 7239, 7240, 7241, 7242, 7243,
	7244, 7245, 7246, 7247, 7248, 7249, 7250, 7251, 7252, 7253, 7254,
	7255, 7256, 7257, 7290, 7258, 7259, 7260, 7261, 7262, 7263, 7264,
	7265, 7266, 7267, 7268, 7269, 7270, 7271, 7272, 7273, 7274, 7275,
	7276, 7277, 7278, 7279, 7280, 7281, 7282, 7283, 7284, 7285, 7286,
	7287, 7288, 7289, 7291, 7292, 7293, 7294, 7295, 7296, 7297, 7298,
	7299, 7300, 7301, 7302, 7303, 7304, 7305, 7306, 7307, 7308, 7309,
	7310, 7311, 7312, 7313, 7314, 7315, 7316, 7317, 7318, 7319, 7320,
	7321, 7322, 7323, 7325, 7326, 7324, 7327, 7328, 7329, 7330, 7331,
	7342, 7332, 7333, 7334, 7335, 7336, 7337, 7338, 7339, 7340, 7341
};

// what Mila says of the letter that is asked for (478304)
const int kMilaTalks[kLetters] = {
	6547, 6548, 6549, 6550, 6551, 6552, 6553, 6554, 6555, 6556, 6557,
	6558, 6559, 6560, 6561, 6562, 6563, 6564, 6565, 6556, 6567, 6568,
	6569, 6570, 6571, 6572, 6573, 6574, 6575, 6576, 6577, 6578, 6579
};

// what Mila says after a wrong flower (478388)
const int kMilaWrongTalks[kLetters] = {
	6615, 6616, 6617, 6618, 6619, 6620, 6621, 6622, 6623, 6624, 6625,
	6626, 6627, 6628, 6629, 6630, 6631, 6632, 6633, 6624, 6635, 6636,
	6637, 6638, 6639, 6640, 6641, 6642, 6643, 6644, 6645, 6646, 6647
};

// what Luntik asks after it (47840C)
const int kLuntikAskTalks[kLetters] = {
	6581, 6582, 6583, 6584, 6585, 6586, 6587, 6588, 6589, 6590, 6591,
	6592, 6593, 6594, 6595, 6596, 6597, 6598, 6599, 6590, 6601, 6602,
	6603, 6604, 6605, 6606, 6607, 6608, 6609, 6610, 6611, 6612, 6613
};

// what Luntik repeats of the letter (478490)
const int kLuntikTalks[kLetters] = {
	6507, 6508, 6509, 6510, 6511, 6512, 6513, 6514, 6515, 6516, 6517,
	6518, 6519, 6520, 6521, 6522, 6523, 6524, 6525, 6526, 6527, 6528,
	6529, 6530, 6531, 6532, 6533, 6534, 6535, 6536, 6537, 6538, 6539
};

class Sc51Game;

// One of the sixteen flowers with a letter (vtable 478514, 44 bytes)
class Sc51Flower : public SceneObject {
public:
	enum State {
		kHidden = 1,
		kWaiting = 2,
		kBlooming = 4,
		kShown = 8,
		kGone = 16,
		kHideRequest = 32
	};

	// sc51_Flower_ctor (414880)
	Sc51Flower(int color, int number) : _number(number) {
		setColor(color);
	}

	bool init(Scene *scene) override;
	void update(int elapsed) override;
	void onLeftDown() override;
	bool handleMessage(Command *cmd) override;

	void setGame(const Sc51Game *game) { _game = game; }

private:
	void setLetter(int letter, unsigned variant);
	void updatePicture(Scene *scene, unsigned variant);
	void startBloom();
	void show(int letter, unsigned variant);
	void hide();
	Common::Point getPos() const;
	void setColor(int color);

	int _state = kHidden; // +8
	int _aniId = 0; // +12
	int _letter = 0; // +16
	int _number; // +20
	int _timer = 0; // +24
	int _delay = 0; // +28
	int _clickable = 0; // +32
	AniObject *_ani = nullptr; // +36
	PictureObject *_picture = nullptr; // +40
	const Sc51Game *_game = nullptr; // object 25 of the global array in the original
};

// sc51_Flower_init (414960)
bool Sc51Flower::init(Scene *scene) {
	_ani = PlayHelp::copyAni(scene, _aniId);
	updatePicture(scene, 0xFFFFFFFF);

	return true;
}

// sc51_Flower_setLetter (414A00)
void Sc51Flower::setLetter(int letter, unsigned variant) {
	_letter = letter;
	updatePicture(g_ngi->_currentScene, variant);
}

// sc51_Flower_updatePicture (414A20): the picture of the letter, a variant of it
void Sc51Flower::updatePicture(Scene *scene, unsigned variant) {
	if (_picture) {
		scene->removePicture(_picture);
		delete _picture;
		_picture = nullptr;
	}

	if (variant >= 4)
		variant = PlayHelp::cRand() % 4;

	PictureObject *source = scene->findPictureObjectById(kLetterPictures[kLetters * variant + _letter], 0);

	if (source) {
		_picture = new PictureObject(source);
		scene->Background::addPicture(_picture);
	}
}

// sc51_Flower_startBloom (414AF0)
void Sc51Flower::startBloom() {
	// guard: the original reads the ani and its movement without a test
	Movement *movement = _ani ? _ani->getMovementByIndex(1) : nullptr;

	if (movement)
		_ani->startMovement(static_cast<uint16>(movement->_id), g_ngi->_globalMessageQueueList->compact(), -1);

	_state = kBlooming;
}

// sc51_Flower_show (414B30): the flower stands at its place of the grid, blooms after a delay
void Sc51Flower::show(int letter, unsigned variant) {
	_timer = 0;
	_delay = PlayHelp::cRand() % 3000 + 1000;
	setLetter(letter, variant);

	const Common::Point pos = getPos();
	// guard: the original reads the ani, its movement and the picture without a test
	Movement *movement = _ani ? _ani->getMovementByIndex(1) : nullptr;

	int z = 600 - pos.y;

	if (pos.y == 601 || z == -2)
		z = -3;

	if (movement) {
		_ani->show1(pos.x, pos.y, static_cast<uint16>(movement->_id), 0);
		_ani->_z = z;
	}

	if (_picture) {
		_picture->_z = z - 1;
		_picture->setPos(pos.x - 40, pos.y - 100);
	}

	_state = kWaiting;
}

// sc51_Flower_hide (414BE0)
void Sc51Flower::hide() {
	// guard: the original reads the ani and the picture without a test
	if (_ani)
		_ani->hide();

	if (_picture)
		_picture->_flags &= ~4;

	_state = kGone;
}

// sc51_Flower_getPos (414C00): the grid of four by four, with a little chance on every place
Common::Point Sc51Flower::getPos() const {
	const int x = PlayHelp::cRand() % 80 + 150 * (_number / 4) + 220;
	const int y = PlayHelp::cRand() % 10 - 40 * (_number % 4);

	return Common::Point(x, y + 640);
}

// sc51_Flower_setColor (414C80)
void Sc51Flower::setColor(int color) {
	if (color >= 0 && color < 8)
		_aniId = ANI_SC51_FL_VIOLET - 4 * color;
}

// sc51_Flower_update (414D00)
void Sc51Flower::update(int elapsed) {
	if (_state == kWaiting) {
		_timer += elapsed;

		if (_delay < _timer)
			startBloom();
	} else if (_state == kBlooming) {
		if (!_ani || !_ani->currMovement()) {
			_state = kShown;

			if (_picture)
				_picture->_flags |= 4;
		}
	} else if (_state == kHideRequest) {
		hide();
	}
}

// sc51_Flower_handleMessage (414EA0)
bool Sc51Flower::handleMessage(Command *cmd) {
	switch (cmd->_messageNum) {
	case MSG_SC51_ENABLE_BUTTON:
		_clickable = 1;
		return true;
	case MSG_SC51_DISABLE_BUTTON:
		_clickable = 0;
		return true;
	case MSG_SC51_FLOWER_SHOW:
		if ((_state == kHidden || _state == kGone) && static_cast<uint16>(cmd->_parentId) == _number)
			show(cmd->_param, cmd->_auxParam);

		return true;
	case MSG_SC51_FLOWER_HIDE:
		if (_state != kGone)
			hide();

		return true;
	default:
		return SceneObject::handleMessage(cmd);
	}
}

// The game (vtable 478540, 88 bytes): Mila asks for a letter, the child picks its flowers
class Sc51Game : public LevelObject {
public:
	// sc51_Game_ctor (414F50)
	explicit Sc51Game(Scene *scene) : LevelObject(scene) {}

	bool init(Scene *scene) override;
	void update(int elapsed) override;
	bool handleMessage(Command *cmd) override;
	// sc51_Game_isWaiting (413570), sc51_Game_getQuestionTalk (415AE0)
	bool canIdleHint() override { return _state == 8; }
	int hintId() override { return kLuntikAskTalks[_target]; }

	void setBar(HudBar *bar) { _bar = bar; }
	int targetLetter() const { return _target; }

private:
	int findTargetIndex(int flower) const;
	int pickLetterForFlower();
	void pickTargetFlowers();
	void onAnswer(int letter);
	void endRound();
	void win();

	int _state = 0x2000; // +8
	// +12 is the count of the right flowers found in the round (_rightAnswers of the base)
	int _targets = 0; // +16: how many flowers have the letter
	int _goal = 9; // +32
	int _rounds = 0; // +36
	int _target = 0; // +40: the letter that is asked for
	Common::Array<int> _usedLetters; // +44
	Common::Array<int> _targetFlowers; // +64
	HudBar *_bar = nullptr; // +84
};

// sc51_Flower_onLButtonDown (414D60)
void Sc51Flower::onLeftDown() {
	if (_clickable) {
		if (_state == kShown) {
			if (_ani == g_ngi->_currentScene->findAniObjectAtPos(g_ngi->_mouseVirtX, g_ngi->_mouseVirtY)) {
				// the original reads the game as the object 25 of the global array
				if (_letter == _game->targetLetter())
					_state = kHideRequest;

				PlayHelp::postMessage(MSG_SC51_BUTTON, _letter);
				return;
			}
		}

		return;
	}

	if (_ani == g_ngi->_currentScene->findAniObjectAtPos(g_ngi->_mouseVirtX, g_ngi->_mouseVirtY))
		Popovich::sound_playById(SND_00_045, 0, 0, -1);
}

// sc51_Game_init (415020)
bool Sc51Game::init(Scene *scene) {
	if (isLevelDone())
		_bar->setValue(_goal);

	return true;
}

// sc51_Game_update (415050)
void Sc51Game::update(int elapsed) {
	switch (_state) {
	case 0x2000:
		if (!PlayHelp::isTalking())
			_state = 0x4000;
		break;
	case 0x4000:
		if (!PlayHelp::isTalking())
			_state = 0x8000;
		break;
	case 0x8000:
		if (!PlayHelp::isTalking())
			_state = 1;
		break;
	case 1:
		if (!PlayHelp::isTalking()) {
			_target = PlayHelp::cRand() % kLetters;
			pickTargetFlowers();

			for (int i = 0; i < kFlowers; i++) {
				Command *cmd = new Command();

				cmd->_cmd = kCmdMessage;
				cmd->_messageNum = MSG_SC51_FLOWER_SHOW;
				cmd->_parentId = i;
				cmd->_param = pickLetterForFlower();
				cmd->_auxParam = findTargetIndex(i);
				cmd->_wait = 1;
				cmd->_excFlags |= 2;
				cmd->postMessage();
			}

			luntik_say(ANI_SC51_MILA, kMilaTalks[_target]);
			_state = 2;
		}
		break;
	case 2:
		if (!PlayHelp::isTalking()) {
			luntik_say(ANI_LUNTIK, kLuntikTalks[_target]);
			_state = 4;
		}
		break;
	case 4:
	case 256:
		if (!PlayHelp::isTalking()) {
			PlayHelp::postMessage(MSG_SC51_ENABLE_BUTTON);
			_state = 8;
		}
		break;
	case 16:
		if (!PlayHelp::isTalking()) {
			luntik_say(ANI_LUNTIK, TK_SC51_LUN_004);
			_state = 128;
		}
		break;
	case 32:
		if (!PlayHelp::isTalking()) {
			luntik_say(ANI_SC51_MILA, kMilaWrongTalks[_target]);
			_state = 64;
		}
		break;
	case 64:
	case 128:
		if (!PlayHelp::isTalking()) {
			if (needsHelp()) {
				game_postLooseInGame();
				_state = 4096;
			} else {
				luntik_say(ANI_LUNTIK, kLuntikAskTalks[_target]);
				_state = 256;
			}
		}
		break;
	case 512:
		if (!PlayHelp::isTalking())
			endRound();
		break;
	case 1024:
		if (!PlayHelp::isTalking()) {
			if (!isLevelDone()) {
				g_levelFlags |= 1u << _levelIndex;
				g_ngi->_modalObject = new AlbumDialog(_levelIndex);
			}

			_state = 2048;
		}
		break;
	case 2048:
		PlayHelp::postMessage(MSG_GOTO_PLAYROOM);
		break;
	default:
		break;
	}
}

// sc51_Game_handleMessage (4155D0)
bool Sc51Game::handleMessage(Command *cmd) {
	if (cmd->_messageNum == MSG_CHEAT_WIN) {
		win();
		return true;
	}

	if (cmd->_messageNum == MSG_SC51_BUTTON) {
		onAnswer(static_cast<uint16>(cmd->_parentId));
		return true;
	}

	return SceneObject::handleMessage(cmd);
}

// sc51_Game_findTargetIndex (415610): the place of the flower among the ones that have the letter
int Sc51Game::findTargetIndex(int flower) const {
	for (uint i = 0; i < _targetFlowers.size(); i++) {
		if (_targetFlowers[i] == flower)
			return i;
	}

	return -1;
}

// sc51_Game_pickLetterForFlower (415640): a target flower gets the letter, the others another one
int Sc51Game::pickLetterForFlower() {
	for (uint i = 0; i < _targetFlowers.size(); i++) {
		if (_targetFlowers[i] == static_cast<int>(_usedLetters.size())) {
			_usedLetters.push_back(_target);

			return _target;
		}
	}

	int letter = PlayHelp::cRand() % kLetters;

	for (int i = 0; i < static_cast<int>(_usedLetters.size()); i++) {
		if (letter == _usedLetters[i] || letter == _target) {
			letter = PlayHelp::cRand() % kLetters;
			i = -1;
		}
	}

	_usedLetters.push_back(letter);

	return letter;
}

// sc51_Game_pickTargetFlowers (415830): four or five different flowers of the sixteen
void Sc51Game::pickTargetFlowers() {
	_targetFlowers.clear();
	_targets = PlayHelp::cRand() % 2 + 4;

	for (;;) {
		int flower = PlayHelp::cRand() % kFlowers;

		for (int i = 0; i < static_cast<int>(_targetFlowers.size()); i++) {
			if (flower == _targetFlowers[i]) {
				flower = PlayHelp::cRand() % kFlowers;
				i = -1;
			}
		}

		_targetFlowers.push_back(flower);

		if (_targets == static_cast<int>(_targetFlowers.size()))
			break;
	}
}

// sc51_Game_onAnswer (4158D0)
void Sc51Game::onAnswer(int letter) {
	PlayHelp::postMessage(MSG_SC51_DISABLE_BUTTON);
	registerAnswer(letter % kLetters == _target);

	if (_targets <= _rightAnswers) {
		_rounds++;
		luntik_say(ANI_SC51_MILA, TK_SC51_MILA_004);
		_state = 512;
	} else if (letter % kLetters == _target) {
		luntik_say(ANI_SC51_MILA, TK_SC51_MILA_002);
		_state = 16;
	} else {
		_state = 32;
	}
}

// sc51_Game_endRound (415960)
void Sc51Game::endRound() {
	_usedLetters.clear();
	_rightAnswers = 0;
	_targets = 0;
	PlayHelp::postMessage(MSG_SC51_FLOWER_HIDE);

	if (_goal <= _rounds)
		win();
	else
		_state = 1;

	if (!isLevelDone())
		_bar->setValue(_rounds);
}

// sc51_Game_win (415AC0)
void Sc51Game::win() {
	_state = 1024;
	settings_saveLevelFlags();
	runQueueByIdWithAni(nullptr, QU_SC51_END, 0);
}

} // End of anonymous namespace

// sc51_messageHandler (414550)
int sc51_messageHandler(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	for (uint i = 0; i < sceneObjects().size(); i++)
		sceneObjects()[i]->handleMessage(cmd);

	switch (cmd->_messageNum) {
	case MSG_HELP_TALK:
		luntik_say(ANI_LUNTIK, TK_SC51_LUN_007);
		break;
	case MSG_GOTO_PLAYROOM:
		PlayHelp::preloadScene(SC_50, QU_SC50_FROMGAME);
		break;
	case MSG_LOOSE_IN_GAME:
		runQueueByIdWithAni(nullptr, QU_SC51_LOOSE, 0);
		break;
	default:
		break;
	}

	return 0;
}

// sc51_init (4145E0): sixteen flowers of random colours, the bar, the game and the hints
void sc51_init(Scene *scene, const Entrance &entrance) {
	Sc51Flower *flowers[kFlowers];

	for (int i = 0; i < kFlowers; i++) {
		const int color = PlayHelp::cRand() % 8;

		flowers[i] = new Sc51Flower(color, i);
		addSceneObject(flowers[i]);
	}

	HudBar *bar = new HudBar(ANI_SC51_BAR, 0, 0, 0);

	addSceneObject(bar);

	Sc51Game *game = new Sc51Game(scene);

	game->setBar(bar);
	addSceneObject(game);

	for (int i = 0; i < kFlowers; i++)
		flowers[i]->setGame(game);

	idleHints_createLevel(scene, game);
}

} // End of namespace Luntik1

} // End of namespace Luntik

} // End of namespace NGI
