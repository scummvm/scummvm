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
	ANI_SC32_MAINBUG = 5828,
	ANI_SC32_BUG = 5831,
	MV_SC32_BUG_IN = 5832,
	ST_SC32_BUG_4 = 5834,
	MV_SC32_BUG_UP = 5835,
	ST_SC32_BUG_DN = 5837,
	MV_SC32_BUG_DN = 5838,
	MV_SC32_BUG_OUT = 5839,
	ANI_SC32_DOOR = 5841,
	MV_SC32_DOOR = 5842,
	ST_SC32_DOOR_CLOSED = 5843,
	ANI_SC32_PICS = 5885,
	MV_SC32_PICS = 5886,
	TK_SC32_BUG_003 = 5902,
	MSG_SC32_ENABLE_BUTTON = 5913,
	MSG_SC32_DISABLE_BUTTON = 5914,
	MSG_SC32_MEDAL_SHOW = 5915,
	MSG_SC32_MEDAL_HIDE = 5916,
	MSG_SC32_BUG_GOOUT = 5917,
	ANI_SC32_ABC = 5919,
	MSG_SC32_BUG_GOIN = 5923,
	MSG_SC32_BUG_SETNUM = 5924,
	MSG_SC32_BUG_HIDE = 5925,
	SND_32_004 = 6692,
	SND_32_005 = 6693,
	SND_32_006 = 6694,
	TK_SC32_BUG_004 = 6919,
	SND_32_013 = 7362,
	SND_32_014 = 7466,
	MSG_SC32_BUG_STEP_1 = 7469,
	MSG_SC32_BUG_STEP_2 = 7470,
	MSG_SC32_SETSNDFLAGS = 7471,
	MSG_SC32_BUTTON = 8098,
	QU_SC30_FROMGAME = 8105,
	TK_SC32_BUG_005 = 8129,
	TK_SC32_BUG_006 = 8130,
	TK_SC32_BUG_009 = 8133,
	SND_00_045 = 8171,
	MSG_CHEAT_WIN = 109
};

enum {
	kLetters = 33,
	kBugs = 4,
	// the dialog parts that name a letter, TK_SC32_BUG_0xx (477D18): 7070 to 7102
	kLetterTalk = 7070
};

// the number of pictures of every letter (477C94), 81 in all
const int kPictureCounts[kLetters] = {
	3, 4, 3, 3, 3, 1, 2, 2, 2, 2, 1, 4, 3, 2, 2, 3, 2,
	3, 4, 4, 3, 2, 4, 2, 3, 3, 2, 1, 1, 1, 2, 2, 2
};

// the dialog parts that name a picture (477D9C), the pictures of the letters one after the other
const int kPictureTalks[81] = {
	7103, 7104, 7105, 7106, 7107, 7108, 7109, 7110, 7111, 7112, 7113, 7114,
	7115, 7116, 7117, 7118, 7120, 7121, 7122, 7123, 7124, 7126, 7127, 7128,
	7129, 7130, 7131, 7132, 7133, 7134, 7135, 7136, 7137, 7138, 7139, 7141,
	7142, 7143, 7144, 7145, 7146, 7148, 7149, 7150, 7151, 7152, 7153, 7154,
	7155, 7156, 7157, 7158, 7159, 7160, 7161, 7162, 7163, 7164, 7166, 7167,
	7168, 7169, 7170, 7171, 7172, 7173, 7174, 7175, 7176, 7177, 7178, 7179,
	7180, 7181, 7182, 7183, 7184, 7185, 7186, 7187, 7189
};

// the pairs of letters that are not in a group (477EE0)
const int kForbiddenPairs[22] = {
	22, 20, 6, 1, 5, 1, 9, 1, 1, 12, 7, 15, 16, 9, 16, 5, 16, 6, 13, 20, 22, 5
};

// the table is read past its end by the scan of the group (the code that follows it in the exe is
// no letter)
int forbiddenValue(int index) {
	return index < 22 ? kForbiddenPairs[index] : -1;
}

// One bug (vtable 477F38, 48 bytes): it comes in with a letter, names it and its pictures
class Sc32Bug : public SceneObject {
public:
	enum State {
		kWalkingIn = 1,
		kWaiting = 2,
		kNameLetter = 4,
		kAfterName = 8,
		kMovingDown = 16,
		kShowPicture = 32,
		kMovingUp = 64,
		kSaidAll = 1024,
		kLeaving = 512,
		kGone = 1280
	};

	// sc32_Bug_ctor (410F40)
	Sc32Bug(int letter, int number) : _letter(letter), _number(number) {}

	bool init(Scene *scene) override;
	void update(int elapsed) override;
	void onLeftDown() override;
	bool handleMessage(Command *cmd) override;

private:
	void setLetter(int letter);
	void setZ(int z);
	void goIn();
	void goOut();
	void showPicture();
	void hidePicture();
	void finishOut();
	void moveDown();
	void moveUp();
	void setPos(int x, int y);
	int getOutFrame() const;
	Common::Point getStartPos() const;

	int _state = 0; // +8
	AniObject *_ani = nullptr; // +12
	AniObject *_pics = nullptr; // +16
	AniObject *_door = nullptr; // +20
	int _letter; // +24
	int _number; // +28
	int _shown = 0; // +32: pictures shown
	HudBar *_bar = nullptr; // +36
	int _clickable = 0; // +40
	int _timer = 1000; // +44
};

// sc32_Bug_init (410F80)
bool Sc32Bug::init(Scene *scene) {
	_ani = PlayHelp::copyAni(scene, ANI_SC32_BUG);
	_pics = PlayHelp::copyAni(scene, ANI_SC32_PICS);

	// guard: the original reads the copy without a test
	const Common::Point pos = _ani ? _ani->getPos() : Common::Point();

	_bar = new HudBar(ANI_SC32_ABC, pos.x, pos.y, _letter);
	addSceneObject(_bar);
	_bar->init(scene);
	_bar->hide();

	_door = scene->findAniObjectById(ANI_SC32_DOOR, -1);
	setZ(0);
	setPos(-100, -100);

	return true;
}

// sc32_Bug_setLetter (411110)
void Sc32Bug::setLetter(int letter) {
	_letter = letter;

	if (letter >= 0)
		_bar->setValue(letter);

	_bar->hide();
}

// sc32_Bug_setZ (411140)
void Sc32Bug::setZ(int z) {
	_ani->_z = z;
	_pics->_z = z;
	_bar->setZ(z);
}

// sc32_Bug_goIn (411160)
void Sc32Bug::goIn() {
	if (_letter >= 0) {
		const Common::Point pos = getStartPos();

		_ani->show1(pos.x, pos.y, MV_SC32_BUG_IN, 0);
		_ani->startMovement(MV_SC32_BUG_IN, 0, -1);
		_state = kWalkingIn;
	}
}

// sc32_Bug_goOut (4111B0)
void Sc32Bug::goOut() {
	_clickable = 0;
	setZ(-10);
	_bar->hide();

	if (_door && _door->getStaticsId() == ST_SC32_DOOR_CLOSED) {
		Popovich::sound_playById(SND_32_006, 0, 0, -1);
		_door->startMovement(MV_SC32_DOOR, 0, -1);
	}

	hidePicture();
	_ani->setStatic(ST_SC32_BUG_4);

	const Common::Point pos = _ani->getPos();

	_ani->startMovement(MV_SC32_BUG_OUT, 0, -1);
	_ani->currMovement()->setCurFrame(getOutFrame());
	setPos(pos.x, pos.y);
	_state = kLeaving;
	_shown = 0;
}

// sc32_Bug_showPicture (411260): the next picture of the letter, its name is said
void Sc32Bug::showPicture() {
	int frame = _shown;

	for (int i = 0; i < _letter; i++)
		frame += kPictureCounts[i];

	Common::Point pos = _ani->getPos();

	_pics->show1(pos.x + 18, pos.y - 172, MV_SC32_PICS, 0);
	_pics->startMovement(MV_SC32_PICS, 0, -1);
	_pics->currMovement()->setCurFrame(frame);
	_pics->setFlags(_ani->_flags & 0xFFFE);

	pos = _ani->getPos();
	_pics->setPos(pos.x + 18, pos.y - 172);
	luntik_say(ANI_SC32_MAINBUG, kPictureTalks[frame]);
	_shown++;
}

// sc32_Bug_hidePicture (411320)
void Sc32Bug::hidePicture() {
	_pics->hide();
}

// sc32_Bug_finishOut (411330)
void Sc32Bug::finishOut() {
	_ani->hide();
	_bar->hide();
	PlayHelp::postMessage(MSG_SC32_BUG_HIDE);
	_state = kGone;
}

// sc32_Bug_moveDown (4113C0)
void Sc32Bug::moveDown() {
	_ani->startMovement(MV_SC32_BUG_DN, 0, -1);
	_state = kMovingDown;
}

// sc32_Bug_moveUp (4113E0)
void Sc32Bug::moveUp() {
	_ani->startMovement(MV_SC32_BUG_UP, 0, -1);
	_state = kMovingUp;
}

// sc32_Bug_setPos (411400)
void Sc32Bug::setPos(int x, int y) {
	_ani->setPos(x, y);
	_bar->setPos(x, y);
}

// sc32_Bug_getOutFrame (411430): the frame of the leaving movement where the bug is, by its number
int Sc32Bug::getOutFrame() const {
	switch (_number) {
	case 1:
		return 9;
	case 2:
		return 19;
	case 3:
		return 28;
	default:
		return 0;
	}
}

// sc32_Bug_getStartPos (411450): the bugs wait behind the right edge of the screen, 200 px apart
Common::Point Sc32Bug::getStartPos() const {
	int x = 1550;

	if (_number > 0)
		x = 1550 - 200 * _number;

	return Common::Point(x, 470);
}

// sc32_Bug_update (411500)
void Sc32Bug::update(int elapsed) {
	switch (_state) {
	case kWalkingIn: {
		const Common::Point pos = _ani->getPos();

		_bar->setPos(pos.x, pos.y);

		if (!_ani->currMovement()) {
			_ani->setStatic(ST_SC32_BUG_DN);
			_bar->show();
			_state = kWaiting;
			_clickable = 1;
			PlayHelp::postMessage(MSG_SC32_SETSNDFLAGS, 0);
		}
		break;
	}
	case kNameLetter:
		PlayHelp::stopTalk();
		luntik_say(ANI_SC32_MAINBUG, kLetterTalk + _letter);
		_state = kAfterName;
		break;
	case kAfterName:
		if (!PlayHelp::isTalking())
			moveDown();
		break;
	case kMovingDown:
		if (!_ani->currMovement()) {
			showPicture();
			_state = kShowPicture;
		}
		break;
	case kShowPicture:
		if (!PlayHelp::isTalking()) {
			_timer -= elapsed;

			if (_timer < 0) {
				_timer = 1000;
				hidePicture();
				moveUp();
			}
		}
		break;
	case kMovingUp:
		if (!_ani->currMovement()) {
			if (!PlayHelp::isTalking()) {
				if (_shown < kPictureCounts[_letter]) {
					moveDown();
				} else {
					PlayHelp::stopTalk();
					luntik_say(ANI_SC32_MAINBUG, TK_SC32_BUG_005);
					_state = kSaidAll;
				}
			}
		}
		break;
	case kLeaving: {
		const Common::Point pos = _ani->getPos();

		_bar->setPos(pos.x, pos.y);

		if (!_ani->currMovement())
			finishOut();
		break;
	}
	case kSaidAll:
		if (!PlayHelp::isTalking())
			goOut();
		break;
	default:
		break;
	}
}

// sc32_Bug_onLButtonDown (411750)
void Sc32Bug::onLeftDown() {
	if (!_clickable) {
		if (PlayHelp::hitCursor(_ani))
			Popovich::sound_playById(SND_00_045, 0, 0, -1);

		return;
	}

	if (_state == kWaiting) {
		if (!PlayHelp::hitCursor(_ani))
			return;

		_state = kNameLetter;
		PlayHelp::postMessage(MSG_SC32_BUTTON, _letter);
		PlayHelp::postMessage(MSG_SC32_MEDAL_HIDE, _letter);
		return;
	}

	if (_state == kShowPicture) {
		if (!PlayHelp::hitCursor(_ani))
			return;

		hidePicture();
		moveUp();
		PlayHelp::postMessage(MSG_SC32_BUTTON, _letter);
		return;
	}

	if (PlayHelp::hitCursor(_ani))
		Popovich::sound_playById(SND_00_045, 0, 0, -1);
}

// sc32_Bug_handleMessage (411930)
bool Sc32Bug::handleMessage(Command *cmd) {
	switch (cmd->_messageNum) {
	case MSG_SC32_ENABLE_BUTTON:
		if (_state != kGone)
			_clickable = 1;

		return true;
	case MSG_SC32_DISABLE_BUTTON:
		_clickable = 0;
		return true;
	case MSG_SC32_BUG_GOOUT:
		if (_clickable)
			goOut();

		return true;
	case MSG_SC32_BUG_GOIN:
		goIn();
		return true;
	case MSG_SC32_BUG_SETNUM:
		if (_number == static_cast<uint16>(cmd->_parentId))
			setLetter(cmd->_param);

		return true;
	default:
		return SceneObject::handleMessage(cmd);
	}
}

// The picture of a letter that is shown when it is learned (vtable 477F64, 16 bytes)
class Sc32LetterTile : public SceneObject {
public:
	// sc32_LetterTile_ctor (4119F0)
	explicit Sc32LetterTile(int letter) : _letter(letter) {}

	bool init(Scene *scene) override;
	bool handleMessage(Command *cmd) override;

private:
	int getPic() const;

	PictureObject *_picture = nullptr; // +8
	int _letter; // +12
};

// sc32_LetterTile_init (411A20)
bool Sc32LetterTile::init(Scene *scene) {
	_picture = scene->findPictureObjectById(getPic(), 0);

	// guard: the original sets the flag of the picture without a test
	if (_picture)
		_picture->_flags |= 4;

	return true;
}

// sc32_LetterTile_getPic (411A50): PIC_SC32_01 to PIC_SC32_33, the ids of 31 and 32 are crossed
int Sc32LetterTile::getPic() const {
	if (_letter < 0 || _letter >= kLetters)
		return 0;

	if (_letter == 30)
		return 5877;

	if (_letter == 31)
		return 5876;

	return 5846 + _letter;
}

// sc32_LetterTile_handleMessage (411BB0)
bool Sc32LetterTile::handleMessage(Command *cmd) {
	if (cmd->_messageNum == MSG_SC32_MEDAL_SHOW) {
		if (static_cast<uint16>(cmd->_parentId) == _letter && _picture)
			_picture->_flags |= 4;

		return true;
	}

	if (cmd->_messageNum != MSG_SC32_MEDAL_HIDE)
		return SceneObject::handleMessage(cmd);

	if (static_cast<uint16>(cmd->_parentId) == _letter && _picture)
		_picture->_flags &= ~4;

	return true;
}

// The game (vtable 477F90, 84 bytes): groups of four letters, learned one by one
class Sc32Game : public LevelObject {
public:
	// sc32_Game_ctor (411C10)
	explicit Sc32Game(Scene *scene) : LevelObject(scene) {}

	void update(int elapsed) override;
	bool handleMessage(Command *cmd) override;
	// sc32_Game_isWaiting (412690)
	bool canIdleHint() override { return _state == 2; }

private:
	void startGroup();
	void pickGroup();
	int pickLetter();
	void nextGroup();
	void setButtons(bool on);
	void win();

	int _state = 1; // +8
	// +12 is the count of the letters of the group (_rightAnswers of the base)
	int _bugsGone = 0; // +32
	bool _buttons = false; // +36
	Common::Array<int> _group; // +40
	Common::Array<int> _learned; // +60
	int _sndFlags = 0; // +80
};

// sc32_Game_update (411CE0)
void Sc32Game::update(int elapsed) {
	switch (_state) {
	case 1:
		if (!PlayHelp::isTalking()) {
			startGroup();
			_state = 2;
		}
		break;
	case 2:
		if (_rightAnswers == _bugsGone)
			nextGroup();
		break;
	case 16:
		if (!PlayHelp::isTalking()) {
			setButtons(true);
			_state = 2;
		}
		break;
	case 32:
		if (PlayHelp::isTalking())
			return;

		if (!isLevelDone()) {
			g_levelFlags |= 1u << _levelIndex;
			g_ngi->_modalObject = new AlbumDialog(_levelIndex);
		}

		_state = 64;
		break;
	case 64:
		PlayHelp::postMessage(MSG_GOTO_PLAYROOM);
		break;
	default:
		break;
	}
}

// sc32_Game_handleMessage (411F20)
bool Sc32Game::handleMessage(Command *cmd) {
	switch (cmd->_messageNum) {
	case MSG_SC32_BUG_STEP_2:
		if (_sndFlags & 1) {
			if (!(_sndFlags & 4)) {
				Popovich::sound_playById(SND_32_014, 0, 0, -1);
				_sndFlags = 5;
			}
		} else {
			Popovich::sound_playById(SND_32_005, 0, 0, -1);
		}

		return true;
	case MSG_SC32_SETSNDFLAGS:
		_sndFlags = static_cast<uint16>(cmd->_parentId);
		return true;
	case MSG_SC32_BUTTON:
		setButtons(false);
		return true;
	case MSG_CHEAT_WIN:
		win();
		return true;
	case MSG_SC32_MEDAL_HIDE:
		_learned.push_back(static_cast<uint16>(cmd->_parentId));
		return true;
	case MSG_SC32_BUG_GOOUT:
		if (_buttons)
			_sndFlags = 1;

		return true;
	case MSG_SC32_BUG_HIDE:
		_bugsGone++;

		if (_rightAnswers > _bugsGone && !(_sndFlags & 1)) {
			luntik_say(ANI_SC32_MAINBUG, TK_SC32_BUG_006);
			_state = 16;
		}

		return true;
	case MSG_SC32_BUG_STEP_1:
		if (!(_sndFlags & 1)) {
			Popovich::sound_playById(SND_32_004, 0, 0, -1);
			return true;
		}

		if (!(_sndFlags & 2)) {
			Popovich::sound_playById(SND_32_013, 0, 0, -1);
			_sndFlags = 3;
		}

		return true;
	default:
		return SceneObject::handleMessage(cmd);
	}
}

// sc32_Game_startGroup (412240): the letters go to the bugs, then they come in
void Sc32Game::startGroup() {
	_sndFlags = 1;
	pickGroup();

	for (int i = 0; i < kBugs; i++) {
		Command *cmd = new Command();

		cmd->_cmd = kCmdMessage;
		cmd->_messageNum = MSG_SC32_BUG_SETNUM;
		cmd->_excFlags |= 2;
		cmd->_parentId = i;
		cmd->_param = _group[i];
		cmd->postMessage();
	}

	PlayHelp::postMessage(MSG_SC32_BUG_GOIN);
}

// sc32_Game_pickGroup (412330): four letters, again when a forbidden pair is in them
void Sc32Game::pickGroup() {
	bool again;

	do {
		_rightAnswers = 0;
		_group.clear();

		for (int i = 0; i < kBugs; i++)
			pickLetter();

		int index = _group.size();
		int pair = 0;
		int matched = 0;

		again = false;

		for (;;) {
			index--;

			if (index <= 0)
				break;

			if (_group[index] == forbiddenValue(matched + pair * 2)) {
				matched++;

				if (matched == 2) {
					again = true;
					break;
				}

				continue;
			}

			pair++;

			if (matched != 0) {
				index += matched;
				matched = 0;
			} else if (pair >= 11) {
				pair = 0;
			} else {
				index++;
			}
		}
	} while (again);
}

// sc32_Game_pickLetter (4123A0): a letter not learned and not in the group, -1 when none is left
int Sc32Game::pickLetter() {
	int letter = PlayHelp::cRand() % kLetters;
	const int count = MAX(_learned.size(), _group.size());
	int i = 0;

	if (count > 0) {
		for (;;) {
			const int learned = _learned.size();
			const int grouped = _group.size();

			if (grouped + learned >= kLetters) {
				_group.push_back(-1);
				return -1;
			}

			if ((i < learned && letter == _learned[i]) || (i < grouped && letter == _group[i])) {
				letter = PlayHelp::cRand() % kLetters;
				i = -1;
			}

			if (++i >= count)
				break;
		}
	}

	_group.push_back(letter);
	_rightAnswers++;

	return letter;
}

// sc32_Game_nextGroup (412590)
void Sc32Game::nextGroup() {
	_bugsGone = 0;
	_sndFlags = 0;

	if (_learned.size() >= kLetters) {
		win();
	} else {
		luntik_say(ANI_SC32_MAINBUG, TK_SC32_BUG_003);
		_state = 1;
	}
}

// sc32_Game_setButtons (4125D0)
void Sc32Game::setButtons(bool on) {
	PlayHelp::postMessage(on ? MSG_SC32_ENABLE_BUTTON : MSG_SC32_DISABLE_BUTTON);
	_buttons = on;
}

// sc32_Game_win (412660)
void Sc32Game::win() {
	luntik_say(ANI_SC32_MAINBUG, TK_SC32_BUG_009);
	_state = 32;
	settings_saveLevelFlags();
}

} // End of anonymous namespace

// sc32_messageHandler (410C10)
int sc32_messageHandler(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	for (uint i = 0; i < sceneObjects().size(); i++)
		sceneObjects()[i]->handleMessage(cmd);

	if (cmd->_messageNum == MSG_HELP_TALK)
		luntik_say(ANI_SC32_MAINBUG, TK_SC32_BUG_004);
	else if (cmd->_messageNum == MSG_GOTO_PLAYROOM)
		PlayHelp::preloadScene(SC_30, QU_SC30_FROMGAME);

	return 0;
}

// sc32_init (410C80): the game, four bugs, the 33 letters and the hints
void sc32_init(Scene *scene, const Entrance &entrance) {
	Sc32Game *game = new Sc32Game(scene);

	addSceneObject(game);

	for (int i = 0; i < kBugs; i++)
		addSceneObject(new Sc32Bug(0, i));

	for (int i = 0; i < kLetters; i++)
		addSceneObject(new Sc32LetterTile(i));

	idleHints_createLevel(scene, game);
}

} // End of namespace Luntik1

} // End of namespace Luntik

} // End of namespace NGI
