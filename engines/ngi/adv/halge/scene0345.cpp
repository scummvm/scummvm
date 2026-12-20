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
#include "ngi/adv/barmalei/motion.h"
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
	kScene = 345,
	kStage = 48,
	kNextStage = 43,
	kAnimalAni = 364,
	kPointerAni = 372,
	kQueueMove = 369,
	kQueueMoveLong = 380,
	kQueueWrong = 371,
	kQueuePointer = 375,
	kQueueEntry = 370,
	kHelpButton = 909,
	kRulesHit = 1329,
	kHintHit = 1332,
	kSteps = 10,
	kDemoSteps = 4,
	kStageFace = 54,
	kStageOwlMenu = 55
};

// word_4FA850 and word_4FA84E: the pictures of the steps 1 to 10 and where they go
const int16 kStepPictures[kSteps + 1] = { 0, 346, 347, 348, 349, 351, 352, 353, 354, 355, 356 };
const int kStepPoints[kSteps + 1][2] = {
	{0, 0}, {192, 398}, {272, 351}, {196, 304}, {304, 257}, {248, 209}, {283, 162}, {202, 115}, {106, 68}, {292, 22}, {242, 0}
};
// word_4FA862: the pictures of the first steps and where they go (Scene0345_initPoints2)
const int16 kDemoPictures[kDemoSteps + 1] = { 0, 359, 358, 357, 350 };
const int kDemoPoints[kDemoSteps + 1][2] = { {0, 0}, {0, 257}, {0, 304}, {0, 351}, {0, 398} };
// word_4FA86C: the pictures that go in the first steps
const int16 kDemoHidden[kDemoSteps] = { 360, 361, 363, 362 };
// unk_4FA874: the items of the strip
const int kItems[10] = { 2, 3, 1, 6, 5, 4, 68, 7, 69, 70 };
// dword_4FA89C read backwards: the answer of a step
const int kAnswers[kSteps] = { 3, 1, 2, 1, 3, 2, 1, 3, 1, 2 };
// unk_4FA8C8: the messages of the music
const uint16 kMusic[9] = { 1209, 1214, 1163, 1169, 1170, 1174, 1175, 1177, 1178 };

struct GameState {
	// the strip takes the clicks (gameGlobals 4588)
	bool _ready = false;
	// the step of the game (4592)
	int _step = 0;
	// the ticks of the end (4596)
	int _endTimer = 0;
	// the ticks between two steps of the first part (4644) and of the second part (4704)
	int _demoDelay = 0;
	int _answerDelay = 0;
	AniObject *_pointer = nullptr;
	// the ticks until the step goes on (4652)
	int _wait = 0;
	// the colour that was chosen last (4656)
	int _answer = 0;
	AniObject *_animal = nullptr;
	// the first part shows the steps, the second one takes the answers (4700)
	bool _demo = true;
	// the ticks until the picture of the step shows (4708)
	int _showWait = 0;
};

GameState s_state;

void sendEnd(Game &game, int stage) {
	Globals &globals = game._globals;

	if (stage == kNextStage) {
		globals._nextStage = kNextStage;
		globals._rounds++;
	} else {
		globals._returnStage = kStage;
		globals._nextStage = kStageFace;
		globals._selector = 13;
		game._loadScreenOverride = 1;
	}

	game._keepMusic = true;
	game._help->removeAll();
	game.sceneEnd();
}

// the animal moves on to the next step, the end of its movement sends the message 2004
void advance(Game &game) {
	const int step = ++s_state._step;
	MessageQueue *queue = copyQueue(game.sceneById(kScene), s_state._demo && step >= 3 ? kQueueMoveLong : kQueueMove);

	// crash guard: the original appends to the queue without a test
	if (queue)
		queue->addCommandToEnd(new Command(2, 17, 2004, 0, 0, 0, 1, 0, 0, 0));

	Ani::queueMessageQueue(s_state._animal, queue);
	s_state._answer = 0;
	s_state._showWait = 4;
}

// the picture of the step shows and the pointer goes to it
void showStep(Game &game) {
	int x;
	int y;
	PictureObject *picture;

	if (s_state._demo) {
		x = kDemoPoints[s_state._step][0];
		y = kDemoPoints[s_state._step][1];
		picture = game._scene->pictureById(kDemoPictures[s_state._step], 0);
	} else {
		x = kStepPoints[s_state._step][0];
		y = kStepPoints[s_state._step][1];
		picture = game._scene->pictureById(kStepPictures[s_state._step], 0);
	}

	if (s_state._step == kSteps)
		s_state._endTimer = 36;

	// crash guard: the original takes the picture without a test
	if (picture)
		picture->setPos(x, y);

	MessageQueue *queue = copyQueue(game.sceneById(kScene), kQueuePointer);
	Command *command = queue ? queue->getCommandByIndex(0) : nullptr;

	// crash guard: the original takes the queue and the command without a test
	if (command) {
		command->_x = x + 130;
		command->_y = y - 10;
	}

	Ani::queueMessageQueue(s_state._pointer, queue);

	if (s_state._demo && s_state._step == kDemoSteps) {
		s_state._demo = false;
		s_state._step = 0;
	}
}

void handleTick(Game &game) {
	game._statusBar->tick(0);
	game._shuffler->tick();

	int timer = s_state._endTimer;

	if (timer)
		timer = ++s_state._endTimer;

	if (timer == 50)
		sendEnd(game, s_state._step == kSteps ? kNextStage : kStage);

	if (s_state._endTimer)
		return;

	int wait = s_state._wait;

	if (wait)
		wait = --s_state._wait;

	bool moved = false;

	if (wait == 1) {
		if (s_state._demo) {
			PictureObject *picture = game._scene->pictureById(kDemoHidden[s_state._step], 0);

			// crash guard: the original takes the picture without a test
			if (picture)
				picture->setPos(-1000, -1000);

			moved = true;
		} else if (s_state._answer == kAnswers[s_state._step]) {
			moved = true;
		} else {
			queueCopy(game.sceneById(kScene), s_state._animal, kQueueWrong);
			game._shuffler->enable(false, 0);
			sendGlobal(game, 1173);
			s_state._endTimer = 40;
		}
	}

	if (moved) {
		advance(game);

		return;
	}

	int show = s_state._showWait;

	if (show)
		show = --s_state._showWait;

	if (show == 1)
		showStep(game);
}

void handleClick(Game &game, Message *message, bool taken) {
	const int x = g_ngi->_sceneRect.left + message->_x;
	const int y = g_ngi->_sceneRect.top + message->_y;

	game._scene->clickHit(x, y);

	if (taken)
		return;

	dropHeldAfterClick(game);

	const uint id = static_cast<uint16>(game._scene->clickHit(x, y));

	if (id == kRulesHit)
		showHelpPage(game, 39, 0);
	else if (id == kHintHit)
		showHelpPage(game, 40, 1);
}

// the colour of the item of the strip that was clicked, 0 for none
int colourOfItem(int id) {
	switch (id) {
	case 126:
	case 128:
	case 378:
	case 379:
		return 1;

	case 127:
	case 129:
	case 130:
		return 2;

	case 81:
	case 118:
	case 377:
		return 3;

	default:
		return 0;
	}
}

void handleObjectClick(Game &game, Message *message) {
	const int id = static_cast<uint16>(message->_parentId);

	if (id == kHelpButton) {
		if (!s_state._ready)
			game._statusBar->_inventory->handleMessage(message);

		return;
	}

	const int colour = colourOfItem(id);

	if (colour) {
		s_state._ready = false;
		s_state._answer = colour;
		s_state._wait = 2;
	}
}

void updateCursor(Game &game) {
	const int x = game._mouse.x + g_ngi->_sceneRect.left;
	const int y = game._mouse.y + g_ngi->_sceneRect.top;
	const uint id = static_cast<uint16>(game._scene->hitTest(x, y, nullptr));

	game.setCursor(id == kHelpButton || id == kRulesHit || id == kHintHit ? Barmalei::kCursorHand : Barmalei::kCursorPointer);
	game._frame->scrollUpdate(0, 0);
}

void handler(Game &game, Message *message) {
	Game::globalHandler(game, message);

	bool taken = false;

	if (s_state._ready)
		taken = game._statusBar->_inventory->handleMessage(message);

	switch (message->_cmd) {
	case 1001:
		handleClick(game, message, taken);
		break;

	case 1008:
		handleTick(game);
		break;

	case 2001:
		updateCursor(game);
		break;

	case 2004:
		if (s_state._demo) {
			s_state._wait = s_state._demoDelay;
		} else {
			s_state._ready = true;
			s_state._wait = s_state._answerDelay;
		}
		break;

	case 2100:
		if (!message->_z)
			game.setWaitCursor();
		break;

	case 2103:
		handleObjectClick(game, message);
		break;

	case 111112:
		game._globals._rounds = 0;
		game._help->removeAll();
		game._globals._nextStage = kStageOwlMenu;
		game._loadScreenOverride = 1;
		game._globals._returnStage = kNextStage;
		game.sceneEnd();
		break;

	case 111126:
		showHelpPage(game, 39, 0);
		break;

	default:
		break;
	}
}

// Scene0345_init (420C30)
void init(Game &game) {
	Scene *scene = game._scene;

	game.setCursor(Barmalei::kCursorPointer);
	scene->reset();
	game._hero = scene->aniById(2, 0);
	s_state._animal = scene->aniById(kAnimalAni, 0);
	s_state._pointer = scene->aniById(kPointerAni, 0);
	game._handler = handler;

	SoundList *list = game._sound.list(867);

	if (list)
		game._sound._lists.push_back(list);

	game._shuffler.reset(new MusicShuffler(game));
	game._shuffler->setTable(kMusic, ARRAYSIZE(kMusic));
	game._shuffler->enable(true, 0);

	game._entryQueue = copyQueue(scene, kQueueEntry);

	Command *command = game._entryQueue ? game._entryQueue->getCommandByIndex(0) : nullptr;

	// crash guard: the original takes the command without a test
	if (command) {
		command->_x = 408;
		command->_y = 347;
	}

	runQueue(game._entryQueue ? new MessageQueue(game._entryQueue, 0, 0) : nullptr);

	for (int i = 0; i < kDemoSteps; i++) {
		PictureObject *picture = scene->pictureById(kDemoPictures[i + 1], 0);

		if (picture) {
			picture->setPos(-1000, -1000);
			picture->_z = 150;
		}
	}

	for (int i = 1; i <= kSteps; i++) {
		PictureObject *picture = scene->pictureById(kStepPictures[i], 0);

		if (picture) {
			picture->setPos(-1000, -1000);
			picture->_z = 150;
		}
	}

	PictureObject *top = scene->pictureById(362, 0);

	if (top)
		top->_z = 155;

	scene->update(0);
	scene->update(0);

	Inventory *inventory = game._statusBar->_inventory.get();

	game._statusBar->setup(261, 1, 100, 261, 261, 0, 0, 0, 0);
	inventory->hideAllIcons();
	inventory->setPage(1);
	inventory->resetPage();
	inventory->setCarryFlag(false);
	inventory->setScrollFlag(false);

	for (int i = 0; i < 10; i++)
		inventory->addItem(kItems[i], true);

	const int rounds = game._globals._rounds;

	s_state._answerDelay = 28 - 7 * rounds;
	s_state._demoDelay = 8 - 2 * rounds;
	s_state._wait = 8 - 2 * rounds;
	s_state._demo = true;
	s_state._ready = false;
	s_state._step = 0;
	s_state._answer = 0;
	s_state._endTimer = 0;
	s_state._showWait = 0;
	game._frame->init(true);
	game._frame->setMargins(200, 200, 300, 300);
	game._frame->setLocked(true);
}

} // End of anonymous namespace

// Scene0345 (stage 48): the pictures that are repeated
void registerScene0345(Game &game) {
	game.registerStage(kStage, init);
}

} // End of namespace Halge

} // End of namespace NGI
