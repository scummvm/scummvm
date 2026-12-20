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
#include "ngi/adv/barmalei/cursor.h"
#include "ngi/adv/barmalei/scenetools.h"
#include "ngi/adv/halge/help.h"
#include "ngi/adv/halge/inventory.h"
#include "ngi/adv/halge/scenes.h"
#include "ngi/adv/halge/statusbar.h"
#include "ngi/adv/halge/tools.h"
#include "ngi/adv/halge/towertools.h"

namespace NGI {

namespace Halge {

namespace {

enum {
	kScene = 529,
	kStage = 45,
	kMusicId = 1118,
	kSwingAni = 530,
	kDogAni = 533,
	kCursorPicture = 548,
	kSwingHit = 551,
	kQueueDogIntro = 550,
	kQueueSwingIntro = 547,
	kQueueSwingStart = 549,
	kQueueDogWait = 552,
	kQueueDogTurn = 553,
	kQueueDogBack = 554,
	kQueueDogSwing = 555,
	kQueueSwingTop = 561,
	kQueueSwingSettle = 562,
	kHelpButton = 909,
	kRulesHit = 1329,
	kHintHit = 1332,
	kBarSteps = 80,
	kStageFace = 54,
	kStageReward = 52,
	kStageOwlMenu = 55
};

// unk_4FA9B8: the messages of the music
const uint16 kMusic[8] = { 1197, 1198, 1199, 1178, 1179, 1192, 1203, 1203 };
// dword_4FA9C8: the item that shows in the strip for the clicks that are left
const int kBarItems[31] = {
	108, 107, 106, 105, 104, 103, 102, 101, 100, 99, 98, 97, 96, 95, 94, 93, 92, 91, 90, 89, 88, 87, 86, 85,
	77, 76, 75, 74, 73, 72, 0
};

struct SwingState {
	// the push of the swing (gameGlobals 5044) and the place it has (5064)
	float _amplitude = 0.0f;
	float _position = 0.0f;
	// the phase that the swing starts with (5164): a quarter of a turn to one side or the other
	float _phase = 0.0f;
	// the ticks since the dog turned (5052)
	int _tick = 0;
	AniObject *_swing = nullptr;
	// 1 the dog sits, 2 it waits, 3 it turns (5060)
	int _dogState = 0;
	// the ticks the swing stands (5068)
	int _settle = 0;
	// the ticks of the end (5072)
	int _endTimer = 0;
	// the item of the strip that shows (5076)
	int _slot = 0;
	// the side the swing goes: 1, -1 or 0 (5124)
	int _direction = 0;
	// the last mouse place (5132, 5136)
	int _mouseX = 400;
	int _mouseY = 300;
	AniObject *_dog = nullptr;
	// the dog has pushed (5144)
	bool _pushed = false;
	// the ticks of the swing (5152) and the frame of its animation (5156)
	uint _time = 0;
	int _frame = 0;
	// the queue the dog plays when it has turned (5160)
	int _dogQueue = 0;
	// the clicks that are left (5168)
	int _clicksLeft = 0;
	// the swing went to the top (5172)
	bool _reachedTop = false;
};

SwingState s_state;

// Scene0529_getState (4251F0): the frame of the swing is the place of the swing
void swingFrame(int *frame) {
	*frame = s_state._frame;
}

// Scene0529_incrementState (424190)
void nextFrame(int *frame) {
	++*frame;
}

void queueFor(Game &game, AniObject *ani, int queueId) {
	queueOn(ani, copyQueue(game.sceneById(kScene), queueId));
}

// a queue of the dog that ends with the message 2004
void queueDogWithEnd(Game &game, int queueId) {
	MessageQueue *queue = copyQueue(game.sceneById(kScene), queueId);

	// crash guard: the original appends to the queue without a test
	if (queue)
		queue->addCommandToEnd(new Command(kDogAni, 17, 2004, 0, 0, 0, 1, 0, 0, 0));

	queueOn(s_state._dog, queue);
}

// Scene0529_updateInventoryBar (423BC0)
void updateBar(Game &game, bool click) {
	Inventory *inventory = game._statusBar->_inventory.get();
	int left = s_state._clicksLeft;

	if (left)
		left = --s_state._clicksLeft;

	const int slot = static_cast<int>(left * 0.375);

	if (!left) {
		inventory->hideAllIcons();
		inventory->setPage(1);
		inventory->resetPage();
	}

	if (slot != s_state._slot) {
		inventory->hideAllIcons();
		inventory->setPage(1);
		inventory->resetPage();
		inventory->addItem(kBarItems[slot], true);
		s_state._slot = static_cast<int>(left * 0.375);
	}

	if (click)
		sendGlobal(game, 472);
}

// the swing is stopped; the queue that is returned runs on it next
MessageQueue *swingTo(Game &game, int queueId) {
	Ani::queueMessageQueue(s_state._swing, nullptr);
	s_state._swing->_callback2 = nextFrame;
	Ani::hide(s_state._swing);

	return copyQueue(game.sceneById(kScene), queueId);
}

// Scene0529_updateSwing (423D20)
void updateSwing(Game &game) {
	const float before = s_state._position;
	bool top = false;

	s_state._position = static_cast<float>(cos(static_cast<double>(s_state._time) * 0.1666666716337204 + s_state._phase) * s_state._amplitude);

	if (before > 0.0f && s_state._position < 0.0f)
		sendGlobal(game, 1125);

	if (before < 0.0f && s_state._position > 0.0f)
		sendGlobal(game, 1126);

	if (s_state._amplitude < 1.0f)
		s_state._amplitude = 0.0f;

	if (s_state._pushed && s_state._amplitude < 1.0f) {
		if (++s_state._settle > 24) {
			queueOn(s_state._swing, swingTo(game, kQueueSwingSettle));
			s_state._endTimer = 1;
		}
	} else {
		s_state._settle = 0;
	}

	int direction = s_state._direction;
	const int previous = s_state._direction;

	if (before < s_state._position) {
		direction = 1;
		s_state._direction = 1;
	}

	if (before > s_state._position) {
		direction = -1;
		s_state._direction = -1;
	}

	if (before == s_state._position) {
		direction = s_state._amplitude == 0.0f ? 0 : -direction;
		s_state._direction = direction;
	}

	if (!s_state._endTimer) {
		if (static_cast<int>(s_state._position) <= -27) {
			s_state._reachedTop = true;
			s_state._position = -26.0f;
		}

		if (static_cast<int>(s_state._position) >= 27) {
			s_state._position = 26.0f;
			s_state._reachedTop = true;
			top = true;
		}

		s_state._frame = static_cast<int>(s_state._position) + 27;
	}

	if (previous * direction == -1)
		s_state._amplitude -= 1.5f;

	if (s_state._amplitude < 0.0f)
		s_state._amplitude = 0.0f;

	if ((s_state._reachedTop && previous == 1 && direction == -1) || top) {
		MessageQueue *queue = swingTo(game, kQueueSwingTop);

		game._shuffler->enable(false, 0);
		sendGlobal(game, 1169);
		queueOn(s_state._swing, queue);
		s_state._dogState = 1;
		queueFor(game, s_state._dog, kQueueDogSwing);
		s_state._endTimer = 26;
	}

	s_state._time++;
}

// Scene0529_dogStep (4249D0): the push of the dog, 1 to the right and 2 to the left
void dogStep(Game &game, int side) {
	s_state._pushed = true;

	if (!s_state._clicksLeft)
		return;

	const bool moving = s_state._amplitude != 0.0f;

	if (!moving) {
		if (side == 1) {
			sendGlobal(game, randomNumber() & 1 ? 476 : 477);
			s_state._direction = 1;
			s_state._phase = -1.57075f;
			s_state._amplitude += 3.0f;

			if (s_state._dogState == 1) {
				queueDogWithEnd(game, kQueueDogTurn);
				s_state._dogState = 3;
				s_state._tick = 0;
			}
		} else if (side == 2) {
			sendGlobal(game, 473);
			s_state._direction = -1;
			s_state._phase = 1.57075f;
			s_state._amplitude += 3.0f;
		}

		s_state._time = 4;
	}

	if (side == 1) {
		s_state._amplitude = static_cast<float>(s_state._direction * 3.0 + s_state._amplitude);
		sendGlobal(game, randomNumber() & 1 ? 476 : 477);
	} else if (side == 2) {
		s_state._amplitude = static_cast<float>(s_state._amplitude - s_state._direction * 3.0);
		sendGlobal(game, 473);
	}
}

// Scene0529_dogTurn (424D40)
void dogTurn(Game &game) {
	if (!s_state._dogState || s_state._dogState == 3)
		return;

	if (s_state._dogState == 1) {
		queueDogWithEnd(game, kQueueDogTurn);
	} else {
		s_state._dogQueue = kQueueDogBack;
	}

	s_state._dogState = 3;
	s_state._tick = 0;
	dogStep(game, 2);
}

// the dog finished a queue: the next one follows
void handleDogDone(Game &game) {
	if (s_state._dogQueue) {
		queueDogWithEnd(game, s_state._dogQueue);
		s_state._dogQueue = 0;
	} else {
		queueDogWithEnd(game, kQueueDogWait);
		s_state._dogState = 2;
	}
}

void exitStage(Game &game) {
	Globals &globals = game._globals;

	if (s_state._reachedTop) {
		globals._returnStage = kStageReward;
		globals._nextStage = kStageFace;
		globals._selector = 10;
	} else {
		globals._returnStage = kStage;
		globals._nextStage = kStageFace;
		globals._selector = 13;
		game._keepMusic = true;
		game._loadScreenOverride = 1;
	}

	game._help->removeAll();
	game.sceneEnd();
}

void handleTick(Game &game) {
	game._statusBar->tick(0);
	game._shuffler->tick();
	game.setCursor(Barmalei::kCursorNone);
	s_state._tick++;

	// crash guard: the original takes the dog without a test
	if (s_state._dog)
		s_state._dog->setPos(static_cast<int>(s_state._position) + 190, 377);

	if (s_state._tick >= 24 && s_state._dogState == 2 && s_state._amplitude < 1.0f) {
		s_state._dogState = 1;
		queueFor(game, s_state._dog, kQueueDogSwing);
	}

	int timer = s_state._endTimer;

	if (!timer) {
		updateSwing(game);
		timer = s_state._endTimer;
	}

	if (timer)
		timer = ++s_state._endTimer;

	if (timer > 50)
		exitStage(game);
}

void handleClick(Game &game, Message *message) {
	const int x = g_ngi->_sceneRect.left + message->_x;
	const int y = g_ngi->_sceneRect.top + message->_y;
	const int id = game._scene->clickHit(x, y);

	if (id != kRulesHit && id != kHintHit && id != 808 && id != 806)
		updateBar(game, true);
}

void handleMove(Game &game, Message *message) {
	const int x = g_ngi->_sceneRect.left + message->_x;
	const int y = g_ngi->_sceneRect.top + message->_y;
	PictureObject *picture = game._scene->pictureById(kCursorPicture, 0);

	s_state._mouseX = x;
	s_state._mouseY = y;

	// crash guard: the original takes the picture without a test
	if (picture)
		picture->setPos(x - 23, y - 23);
}

void handleObjectClick(Game &game, Message *message) {
	const int id = static_cast<uint16>(message->_parentId);

	switch (id) {
	case kRulesHit:
		showHelpPage(game, 12, 0);
		break;

	case kHintHit:
		showHelpPage(game, 27, 1);
		break;

	case kSwingAni:
		if (message->_z == kSwingHit && !s_state._endTimer)
			dogStep(game, 1);
		break;

	case kHelpButton:
		game._statusBar->_inventory->handleMessage(message);
		break;

	default:
		break;
	}
}

// Scene0529_handleMessage (4241A0)
void handler(Game &game, Message *message) {
	Game::globalHandler(game, message);

	if (!s_state._endTimer && static_cast<uint16>(message->_parentId) == kDogAni) {
		if (message->_cmd == 2004)
			handleDogDone(game);
		else if (message->_cmd == 2103)
			dogTurn(game);
	}

	switch (message->_cmd) {
	case 130:
		game._shuffler->enable(false, 0);
		sendGlobal(game, 1173);

		if (!s_state._endTimer)
			s_state._endTimer = 40;
		break;

	case 1001:
		handleClick(game, message);
		break;

	case 1006:
		handleMove(game, message);
		break;

	case 1008:
		handleTick(game);
		break;

	case 2001:
		game._frame->scrollUpdate(0, 0);
		break;

	case 2100:
		if (!message->_z)
			game.setWaitCursor();
		break;

	case 2103:
		handleObjectClick(game, message);
		break;

	case 111112:
		game._help->removeAll();
		game._globals._nextStage = kStageOwlMenu;
		game._loadScreenOverride = 1;
		game._globals._returnStage = kStage;
		game.sceneEnd();
		break;

	case 111126:
		showHelpPage(game, 12, 0);
		break;

	default:
		break;
	}
}

// Scene0529_init (424E90)
void init(Game &game) {
	Scene *scene = game._scene;

	game._hero = nullptr;
	scene->reset();
	game._handler = handler;

	SoundList *list = game._sound.list(867);

	if (list)
		game._sound._lists.push_back(list);

	if (game._sound.list(kScene) && !game._sound._lists.empty())
		game._sound._music = game._sound._lists.back()->byId(kMusicId);

	game._shuffler.reset(new MusicShuffler(game));
	game._shuffler->setTable(kMusic, ARRAYSIZE(kMusic));
	game._shuffler->enable(true, 0);
	queueFor(game, aniOf(game, kDogAni), kQueueDogIntro);
	queueFor(game, aniOf(game, kSwingAni), kQueueSwingIntro);
	s_state._swing = aniOf(game, kSwingAni);

	// crash guard: the original takes the animation without a test
	if (s_state._swing)
		s_state._swing->_callback2 = swingFrame;

	queueFor(game, s_state._swing, kQueueSwingStart);
	s_state._frame = 27;
	s_state._dogState = 1;
	s_state._tick = 0;
	s_state._dog = aniOf(game, kDogAni);
	scene->update(0);
	scene->update(0);

	Inventory *inventory = game._statusBar->_inventory.get();

	game._statusBar->setup(261, 1, 100, 261, 261, 0, 0, 0, 0);
	inventory->setCarryFlag(false);
	inventory->hideAllIcons();
	inventory->setPage(1);
	inventory->resetPage();
	s_state._endTimer = 0;
	s_state._time = 0;
	s_state._settle = 0;
	s_state._direction = 0;
	s_state._amplitude = 0.0f;
	s_state._phase = 0.0f;
	s_state._position = 0.0f;
	s_state._pushed = false;
	s_state._reachedTop = false;
	s_state._clicksLeft = kBarSteps;
	s_state._slot = 30;
	updateBar(game, false);
	game.setCursor(Barmalei::kCursorNone);

	PictureObject *picture = scene->pictureById(kCursorPicture, 0);

	// crash guard: the original takes the picture without a test
	if (picture)
		picture->setPos(377, 277);

	game._frame->init(true);
	game._frame->setMargins(200, 200, 300, 300);
	game._frame->setLocked(true);
}

} // End of anonymous namespace

// Scene0529 (stage 45): the swing with the dog
void registerScene0529(Game &game) {
	game.registerStage(kStage, init);
}

} // End of namespace Halge

} // End of namespace NGI
