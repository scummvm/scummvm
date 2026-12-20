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
	kScene = 326,
	kStage = 46,
	kMusicId = 1118,
	kBoy = 327,
	kMosquito = 141,
	kMosquitoMovement = 142,
	kMosquitoCount = 10,
	kCatchMovement = 331,
	kQueueEntry = 333,
	kQueueFew = 334,
	kQueueMany = 335,
	kStartItem = 25,
	kHelpButton = 909,
	kRulesHit = 1329,
	kHintHit = 1332,
	kStageFace = 54,
	kStageReward = 52,
	kStageOwlMenu = 55
};

// unk_4FAA60: the messages of the music
const uint16 kMusic[8] = { 1214, 1213, 1212, 1211, 1210, 1209, 1208, 1207 };

struct SwatterState {
	// the queue the boy plays when the mosquitoes bite (5212)
	int _queueId = kQueueMany;
	// a mosquito is held on the swatter (5216), and the click that took it is not used (5300)
	bool _holding = false;
	bool _justTaken = false;
	// the mosquito that is held (5304)
	int _held = 0;
	// the last catch started the end (5308)
	bool _finale = false;
	AniObject *_boy = nullptr;
	// the item that the strip shows and was clicked (5316)
	int _item = 0;
	// the shaking of the mosquito that is held (5324, 5328)
	int _shakeX = 0;
	int _shakeY = 0;
	// the mosquitoes that came out (5376)
	int _released = 0;
	// the mouse (5388, 5392)
	int _mouseX = -1000;
	int _mouseY = -1000;
	// the ticks to the next bite (5404), the mosquitoes that were caught (5408)
	int _countdown = 0;
	int _caught = 0;
	// the mosquito is out of the strip and flies (5416)
	bool _flying[kMosquitoCount] = {};
	// the drift of every mosquito (5220)
	int _driftX[kMosquitoCount] = {};
	int _driftY[kMosquitoCount] = {};
	// the input is on (5460), the ticks of the end (5464)
	int _inputEnabled = 0;
	int _endTimer = 0;
};

SwatterState s_state;

void removeMosquitoes(Game &game) {
	for (int i = 1; i < kMosquitoCount; i++) {
		AniObject *ani = game._scene->aniById(kMosquito, i);

		// crash guard: the original takes the animation without a test
		if (ani)
			game._scene->removeAni(ani);
	}
}

// Scene0326_handleMessage (425830): the menu button
void leaveToMenu(Game &game) {
	removeMosquitoes(game);
	game._help->removeAll();
	game._globals._nextStage = kStageOwlMenu;
	game._loadScreenOverride = 1;
	game._globals._returnStage = kStage;
	game.sceneEnd();
}

// the stage ends: the 50th tick of the end timer
void exitStage(Game &game) {
	Globals &globals = game._globals;

	if (s_state._caught >= 10) {
		s_state._endTimer = 0;
		globals._returnStage = kStageReward;
		globals._nextStage = kStageFace;
		globals._selector = 11;
	} else {
		game.playMovie("Flic1-t6", false, false);
		globals._returnStage = kStage;
		globals._nextStage = kStageFace;
		globals._selector = 13;
		game._keepMusic = true;
		game._loadScreenOverride = 1;
	}

	removeMosquitoes(game);
	game._help->removeAll();
	game.sceneEnd();
}

// the boy has finished the queue: the number of the mosquitoes that were caught sets the next one
void handleBoyDone(Game &game) {
	if (s_state._caught && s_state._caught < 8)
		s_state._queueId = kQueueFew;

	if (s_state._caught > 7)
		s_state._queueId = kQueueMany;

	s_state._countdown = 30 - 2 * s_state._caught;

	if (s_state._caught == 10 && !s_state._endTimer) {
		s_state._endTimer = 30;
		s_state._caught = 11;

		if (!s_state._finale) {
			// crash guard: the original takes the boy without a test
			if (s_state._boy)
				Ani::startAnim(s_state._boy, kCatchMovement, 0);

			game._shuffler->enable(false, 0);
			sendGlobal(game, 1169);
			s_state._finale = true;
		}
	}
}

// the mosquito that is held shakes around the mouse
void shakeHeld(Game &game) {
	AniObject *ani = game._scene->aniById(kMosquito, s_state._held);

	if (!ani)
		return;

	s_state._shakeX += randomNumber() % 41 - 20;
	s_state._shakeY += randomNumber() % 41 - 20;
	s_state._shakeX = static_cast<int>(s_state._shakeX * 0.9);
	s_state._shakeY = static_cast<int>(s_state._shakeY * 0.9);
	ani->setPos(s_state._mouseX + s_state._shakeX, s_state._mouseY + s_state._shakeY);
}

// the mosquitoes that fly about
void flyMosquitoes(Game &game) {
	for (int i = 0; i < kMosquitoCount; i++) {
		if (!s_state._flying[i])
			continue;

		AniObject *ani = game._scene->aniById(kMosquito, i);

		if (!ani)
			continue;

		const int x = ani->pivotX() + randomNumber() % 11 - 5;
		const int y = randomNumber() % 11 + ani->pivotY() - 5;

		if (!(randomNumber() % 30)) {
			s_state._driftY[i] = randomNumber() % 11 - 5;
			s_state._driftX[i] = randomNumber() % 11 - 5;
		}

		const int newX = x + s_state._driftX[i];
		const int newY = s_state._driftY[i] + y;

		if (newX < 50 && s_state._driftX[i] < 0)
			s_state._driftX[i] = -s_state._driftX[i];

		if (newY < 50 && s_state._driftY[i] < 0)
			s_state._driftY[i] = -s_state._driftY[i];

		if (newX > 750 && s_state._driftX[i] > 0)
			s_state._driftX[i] = -s_state._driftX[i];

		if (newY > 500 && s_state._driftY[i] > 0)
			s_state._driftY[i] = -s_state._driftY[i];

		ani->setPos(newX, newY);
	}
}

void updateCursor(Game &game) {
	const int x = game._mouse.x + g_ngi->_sceneRect.left;
	const int y = game._mouse.y + g_ngi->_sceneRect.top;
	const int id = static_cast<uint16>(game._scene->hitTest(x, y, nullptr));
	const bool hand = id == kRulesHit || id == kHintHit || id == kMosquito || id == kHelpButton;

	game.showCursor(true);

	if (s_state._holding)
		game.setCursor(Barmalei::kCursorNone);
	else
		game.setCursor(hand ? Barmalei::kCursorHand : Barmalei::kCursorPointer);
}

void handleTick(Game &game) {
	game._shuffler->tick();
	game._statusBar->tick(0);

	if (s_state._endTimer)
		s_state._endTimer++;

	if (s_state._endTimer == 50)
		exitStage(game);

	if (s_state._countdown)
		s_state._countdown--;

	if (!s_state._endTimer && s_state._caught && !s_state._countdown && !s_state._finale) {
		MessageQueue *queue = copyQueue(game.sceneById(kScene), s_state._queueId);

		// crash guard: the original appends to the queue without a test
		if (queue)
			queue->addCommandToEnd(new Command(2, 17, 2004, 0, 0, 0, 1, 0, 0, 0));

		queueOn(s_state._boy, queue);
		s_state._countdown = 10000;
	}

	if (s_state._holding)
		shakeHeld(game);

	flyMosquitoes(game);
	updateCursor(game);
}

// the swatter hits at the mouse: a mosquito that is near is taken, or the one that is held is hit
void handleClick(Game &game, Message *message, bool taken) {
	if (s_state._holding) {
		if (s_state._justTaken) {
			s_state._justTaken = false;
		} else {
			AniObject *ani = game._scene->aniById(kMosquito, s_state._held);

			// crash guard: the original takes the animation without a test
			if (!ani) {
				s_state._holding = false;
				s_state._held = 0;
			} else if ((ani->pivotY() - 133) * (ani->pivotY() - 133) + (ani->pivotX() - 314) * (ani->pivotX() - 314) >= 484) {
				if (s_state._mouseX > 0 && s_state._mouseX < 800 && s_state._mouseY > 0 && s_state._mouseY < 510) {
					s_state._holding = false;
					s_state._held = 0;
				}
			} else {
				s_state._flying[s_state._held] = false;
				s_state._caught++;
				ani->setPos(-1000, 1000);
				s_state._holding = false;
				s_state._held = 0;
				sendGlobal(game, 1127);

				const int which = randomNumber() % 6;

				game._shuffler->enable(false, 24);
				sendGlobal(game, 1356 + which);
			}
		}
	} else {
		for (int i = 0; i < kMosquitoCount; i++) {
			AniObject *ani = game._scene->aniById(kMosquito, i);

			// crash guard: the original takes the animation without a test
			if (!ani)
				continue;

			const int dx = ani->pivotX() - s_state._mouseX;
			const int dy = ani->pivotY() - s_state._mouseY;

			if (dy * dy + dx * dx < 625) {
				s_state._holding = true;
				s_state._held = i;
				s_state._shakeX = 0;
				s_state._shakeY = 0;
				break;
			}
		}
	}

	game._scene->clickHit(g_ngi->_sceneRect.left + message->_x, g_ngi->_sceneRect.top + message->_y);

	if (!taken)
		dropHeldAfterClick(game);
}

// the item that was clicked in the strip, -1 for none
int itemOfHit(int id) {
	if (id == 0x90)
		return 0;

	if (id >= 0x92 && id <= 0x9F)
		return id - 0x92 + 16;

	return -1;
}

void handleObjectClick(Game &game, Message *message) {
	const int id = static_cast<uint16>(message->_parentId);

	if (!s_state._holding) {
		const int oldItem = s_state._item;
		bool changed = false;

		if (id == kRulesHit) {
			showHelpPage(game, 14, 0);
			changed = true;
		} else if (id == kHintHit) {
			showHelpPage(game, 29, 1);
			changed = true;
		} else if (id <= 0x531 && itemOfHit(id) >= 0) {
			s_state._item = itemOfHit(id);
			changed = true;
		}

		if (changed && oldItem != s_state._item) {
			s_state._held = s_state._released;

			AniObject *ani = game._scene->aniById(kMosquito, s_state._released);

			// crash guard: the original takes the animation without a test
			if (ani)
				ani->setPos(s_state._mouseX, s_state._mouseY);

			s_state._released++;

			// crash guard: the original writes the table with any index
			if (s_state._held >= 0 && s_state._held < kMosquitoCount)
				s_state._flying[s_state._held] = true;

			s_state._holding = true;
			s_state._justTaken = true;
			s_state._shakeX = 0;
			s_state._shakeY = 0;
		}
	}

	if (s_state._item)
		game._statusBar->_inventory->addItem(s_state._item, false);
}

// Scene0326_handleMessage (425830)
void handler(Game &game, Message *message) {
	Game::globalHandler(game, message);

	const bool holding = s_state._holding;
	bool taken = false;

	if (!holding)
		taken = game._statusBar->_inventory->handleMessage(message);

	switch (message->_cmd) {
	case 130:
		if (!s_state._endTimer) {
			game._shuffler->enable(false, 0);
			sendGlobal(game, 1173);
			s_state._endTimer = 45;
		}
		break;

	case 1001:
		handleClick(game, message, taken);
		break;

	case 1006:
		s_state._mouseX = g_ngi->_sceneRect.left + message->_x;
		s_state._mouseY = g_ngi->_sceneRect.top + message->_y;
		break;

	case 1008:
		handleTick(game);
		break;

	case 2001:
		game._frame->scrollUpdate(0, 0);
		break;

	case 2004:
		handleBoyDone(game);
		break;

	case 2100:
		s_state._inputEnabled = message->_z;

		if (!s_state._inputEnabled)
			game.setWaitCursor();
		break;

	case 2103:
		handleObjectClick(game, message);
		break;

	case 111112:
		leaveToMenu(game);
		break;

	case 111126:
		showHelpPage(game, 14, 0);
		break;

	default:
		break;
	}
}

// Scene0326_init (426770)
void init(Game &game) {
	Scene *scene = game._scene;

	scene->reset();
	game.setCursor(Barmalei::kCursorPointer);
	game._handler = handler;

	SoundList *list = game._sound.list(867);

	if (list)
		game._sound._lists.push_back(list);

	if (game._sound.list(kScene) && !game._sound._lists.empty())
		game._sound._music = game._sound._lists.back()->byId(kMusicId);

	game._shuffler.reset(new MusicShuffler(game));
	game._shuffler->setTable(kMusic, ARRAYSIZE(kMusic));
	game._shuffler->enable(true, 0);
	game._hero = nullptr;
	game._entryQueue = copyQueue(scene, kQueueEntry);
	runQueue(game._entryQueue ? new MessageQueue(game._entryQueue, 0, 0) : nullptr);
	scene->update(0);
	scene->update(0);

	s_state = SwatterState();
	s_state._boy = aniOf(game, kBoy);

	Inventory *inventory = game._statusBar->_inventory.get();

	game._statusBar->setup(261, 1, 150, 261, 261, 0, 0, 0, 0);
	inventory->hideAllIcons();
	inventory->setPage(1);
	inventory->resetPage();
	inventory->setCarryFlag(false);
	inventory->setScrollFlag(true);
	inventory->addItem(kStartItem, false);
	s_state._item = kStartItem;

	for (int i = 0; i < kMosquitoCount; i++) {
		AniObject *ani;

		if (i) {
			AniObject *source = aniOf(game, kMosquito);

			// crash guard: the original copies the animation without a test
			if (!source)
				break;

			ani = new AniObject(source);
			scene->enterAni(ani, true);
		} else {
			ani = aniOf(game, kMosquito);

			// crash guard: the original takes the animation without a test
			if (!ani)
				break;
		}

		ani->setPos(-1000, -1000);
		ani->_z = 50;
		// the place of the movement is not used: the movement -1 only sets the flag
		Ani::setStaticsAt(ani, 0, 0, -1, i);
		Ani::startAnimEx(ani, kMosquitoMovement, i);
	}

	s_state._queueId = kQueueMany;
	game._frame->init(true);
	game._frame->setMargins(200, 200, 300, 300);
	game._frame->setLocked(true);
}

} // End of anonymous namespace

// Scene0326 (stage 46): the mosquitoes
void registerScene0326(Game &game) {
	game.registerStage(kStage, init);
}

} // End of namespace Halge

} // End of namespace NGI
