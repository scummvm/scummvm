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
	kScene = 164,
	kStage = 37,
	kHeroId = 2,
	kPlatformId = 145,
	kMusicId = 1117,
	kEntryQueue = 177,
	kBoardQueue = 163,
	kLiftQueue = 166,
	kStopQueue = 167,
	kPlatformStand = 168,
	kPlatformStopped = 173,
	kRideMovement = 174,
	kItemPicture = 165,
	kItem = 71,
	kBoardX = 696,
	kWalkY = 344,
	kHelpButton = 909,
	kRulesHit = 1329,
	kHintHit = 1332,
	kStageOwlMenu = 55,
	kStageFace = 54,
	kStageNext = 44
};

struct TowerState {
	// the phase of the platform that the ride follows (6308)
	int _frame = 0;
	AniObject *_platform = nullptr;
	// the hero rides the platform (6316), the ticks since it stopped (6320)
	int _riding = 0;
	int _ticks = 0;
	// the mouse button is down on the platform (6324)
	int _pressed = 0;
	// the view follows the platform (6328)
	int _lifted = 0;
	// the item is taken (6332), the hero walks to the platform (6336)
	int _taken = 0;
	int _boarding = 0;
	// the ticks of the lift (6344), the lift runs (6348), the ticks to the end of the ride (6352)
	int _liftTimer = 0;
	int _lifting = 0;
	int _rideTimer = 0;
	// the hero may walk (6360), the scene ends (6364)
	int _walkEnabled = 1;
	int _endTimer = 0;
};

TowerState s_state;

// Scene0164_walkTo (42D690)
MessageQueue *walkTo(Game &game, bool exact, int x, int y) {
	if (!s_state._walkEnabled || s_state._endTimer)
		return nullptr;

	s_state._boarding = 0;

	return wayWalk(game, exact, 0, x, y, -1, -1);
}

// ExCommand_ctor(2, 17, message, 0, 0, 0, 1, 0, 0, 0) at the end of the queue
void appendMessage(MessageQueue *queue, int message) {
	// crash guard: the original takes the queue without a test
	if (queue)
		queue->addCommandToEnd(new Command(2, 17, message, 0, 0, 0, 1, 0, 0, 0));
}

void sendStage(Game &game, int kind, int parentId) {
	Message message(parentId, kind, 0, 0, 0, 1, 0, 0, 0);

	game._handler(game, &message);
}

// Movement_getCurrPhase (4821F0)
Phase *currPhase(Movement *movement) {
	return movement ? movement->getPhase(movement->_curFrame) : nullptr;
}

void updateCursor(Game &game) {
	const int x = game._mouse.x + g_ngi->_sceneRect.left;
	const int y = game._mouse.y + g_ngi->_sceneRect.top;
	const int id = static_cast<uint16>(game._scene->hitTest(x, y, nullptr));
	const bool hand = id == kRulesHit || id == kPlatformId || id == kHelpButton || id == kHintHit;

	game.showCursor(true);
	game.setCursor(hand ? Barmalei::kCursorHand : Barmalei::kCursorPointer);

	if (!s_state._riding && !s_state._lifted) {
		game._frame->scrollUpdate(0, 0);
		return;
	}

	Scene *scene = game._scene;
	const int step = game._scrollStep;

	if (g_ngi->_sceneRect.left < 500)
		scene->_x = step;

	int dx = 0;
	int dy = 0;

	if (scene->_x > 0)
		dx = step;

	if (scene->_x < 0)
		dx = -step;

	if (scene->_y > 0)
		dy = step;

	if (scene->_y < 0)
		dy = -step;

	game._frame->setLocked(true);
	game._frame->scrollUpdate(0, 0);
	game._frame->setLocked(false);
	game._frame->place(dx + g_ngi->_sceneRect.left, dy + g_ngi->_sceneRect.top);
}

// Scene0164_handleMessage (42C7D0): the end of the scene, 70 ticks after it was started
void finish(Game &game) {
	Globals &globals = game._globals;

	if (s_state._taken) {
		globals._nextStage = kStageNext;
		game._help->removeAll();
		game.sceneEnd();
		return;
	}

	game.playMovie("Flic1-t4", false, false);
	globals._returnStage = kStage;
	globals._nextStage = kStageFace;
	globals._selector = 13;
	game._keepMusic = true;
	game._loadScreenOverride = 1;
	game._help->removeAll();
	game.sceneEnd();
}

// Scene0164_handleMessage (42C7D0): the platform is held, the phases of its movement stand or run
void stepLift(Game &game) {
	AniObject *platform = s_state._platform;

	// crash guard: the original takes the movement without a test
	if (!platform->currMovement())
		return;

	if (!s_state._pressed) {
		for (int i = 0; i < 2; i++) {
			Phase *phase = currPhase(platform->currMovement());

			if (phase) {
				phase->_delay = 5;
				phase->_countdown = 5;
			}
		}

		return;
	}

	s_state._liftTimer++;

	if (s_state._liftTimer != 1 && s_state._liftTimer % 14)
		return;

	platform->currMovement()->setNext(nullptr, nullptr);

	for (int i = 0; i < 2; i++) {
		Phase *phase = currPhase(platform->currMovement());

		if (phase) {
			phase->_delay = 0;
			phase->_countdown = 0;
		}
	}

	s_state._frame = phaseCount(platform->currMovement());
}

// Scene0164_handleMessage (42C7D0): the ticks since the platform stopped
void stepRide(Game &game) {
	if (s_state._ticks && s_state._ticks < 30)
		s_state._ticks++;

	AniObject *boy = game._scene->aniById(kHeroId, 0);

	// crash guard: the original takes the animation without a test
	if (!boy)
		return;

	if (s_state._ticks == 4) {
		Ani::setStaticsAt(boy, 861, 156, kRideMovement, 0);
		boy->setPos(861, 156);
		Ani::startAnim(boy, kRideMovement, 0);
		s_state._rideTimer = phaseCount(boy->getMovement(kRideMovement)) + 1;
		sendGlobal(game, 183);
	}

	if (s_state._ticks >= 5 && s_state._ticks <= 15 && s_state._riding)
		boy->setPos(boy->pivotX(), boy->pivotY() + 15 * (5 - s_state._frame));

	if (s_state._ticks - s_state._frame == 10)
		sendGlobal(game, 487);

	if (s_state._frame >= 3 && s_state._frame <= 5 && s_state._ticks == 8) {
		s_state._taken = 1;

		PictureObject *picture = game._scene->pictureById(kItemPicture, 0);

		// crash guard: the original takes the picture without a test
		if (picture)
			picture->setPos(-1000, -1000);

		game._statusBar->_inventory->addItem(kItem, true);
	}
}

// Scene0164_handleMessage (42C7D0): the message 1008
void handleTick(Game &game) {
	game._statusBar->tick(0);

	if (s_state._endTimer)
		s_state._endTimer++;

	if (s_state._endTimer == 70)
		finish(game);

	if (s_state._rideTimer)
		s_state._rideTimer--;

	if (s_state._rideTimer == 1) {
		sendStage(game, 100000, 2);
		s_state._rideTimer = 0;
	}

	if (s_state._lifting)
		stepLift(game);

	stepRide(game);
	updateCursor(game);
}

// Scene0164_handleMessage (42C7D0): the message 100000, the ride is over
void endRide(Game &game) {
	if (s_state._endTimer)
		return;

	s_state._liftTimer = 0;
	Ani::setStaticsAt(game._hero, 1500, kWalkY, 5, 0);
	s_state._riding = 0;

	if (!s_state._taken) {
		runOnObject(game._hero, walkTo(game, false, 1200, kWalkY));
		return;
	}

	s_state._lifted = 0;
	s_state._walkEnabled = 1;

	MessageQueue *queue = walkTo(game, false, 2000, kWalkY);

	game._scrollStep = 20;
	s_state._walkEnabled = 0;
	runOnObject(game._hero, queue);
	s_state._endTimer = 30;
}

// Scene0164_handleMessage (42C7D0): the message 2004
void handleStop(Game &game) {
	Scene *scene = game._scene;
	AniObject *platform = s_state._platform;

	if (s_state._riding && s_state._pressed) {
		s_state._lifting = 0;

		Movement *movement = platform->currMovement();

		if (movement)
			s_state._frame = movement->_curFrame;

		Ani::queueMessageQueue(platform, nullptr);
		Ani::setStaticsAt(platform, 644, 307, kPlatformStopped, 0);
		queueOn(platform, copyQueue(scene, kStopQueue));
		s_state._ticks = 1;
	}

	if (s_state._boarding) {
		AniObject *boy = game._hero;

		if (ABS(kBoardX - boy->pivotX()) < 50) {
			boy->setPos(-1000, -1000);

			MessageQueue *queue = copyQueue(scene, kBoardQueue);

			appendMessage(queue, 2000);
			queueOn(platform, queue);
			boy->setPos(-1000, -1000);
			s_state._boarding = 0;
			s_state._riding = 1;
			s_state._lifted = 1;
		}
	}
}

// Scene0164_handleMessage (42C7D0): the message 2000, the lift starts
void handleLift(Game &game) {
	MessageQueue *queue = copyQueue(game._scene, kLiftQueue);

	s_state._lifting = 1;
	appendMessage(queue, 2004);
	queueOn(s_state._platform, queue);
}

// Scene0164_handleMessage (42C7D0): the message 1001
void handleClick(Game &game, Message *message, bool taken) {
	const int x = g_ngi->_sceneRect.left + message->_x;
	const int y = g_ngi->_sceneRect.top + message->_y;
	const int id = static_cast<uint16>(game._scene->clickHit(x, y));

	if (taken)
		return;

	dropHeldAfterClick(game);

	if (id == kPlatformId && s_state._riding) {
		s_state._pressed = 1;
		sendGlobal(game, 1123);
	}

	if (!s_state._walkEnabled || id == kRulesHit || id == kHintHit || id == kHelpButton)
		return;

	if (id != kPlatformId) {
		if (!s_state._riding)
			runOnObject(game._hero, walkTo(game, false, x, y));

		return;
	}

	if (!s_state._riding) {
		MessageQueue *queue = walkTo(game, true, kBoardX, kWalkY);

		s_state._boarding = 1;

		if (queue) {
			appendMessage(queue, 2004);
			runOnObject(game._hero, queue);
		}
	}
}

void handleObjectClick(Game &game, Message *message) {
	switch (static_cast<uint16>(message->_parentId)) {
	case 521:
		game._statusBar->_inventory->setItemState(kItem, 0);
		game._statusBar->_inventory->addItem(kItem, true);
		break;

	case kRulesHit:
		showHelpPage(game, 9, 0);
		break;

	case kHintHit:
		showHelpPage(game, 24, 1);
		break;

	default:
		break;
	}
}

void handler(Game &game, Message *message) {
	Game::globalHandler(game, message);

	const bool taken = game._statusBar->_inventory->handleMessage(message);

	switch (message->_cmd) {
	case 130:
		if (!s_state._endTimer) {
			sendGlobal(game, 1173);
			s_state._endTimer = 20;
		}
		break;

	case 1001:
		handleClick(game, message, taken);
		break;

	case 1007:
		if (s_state._lifting && s_state._pressed)
			sendStage(game, 2004, 0);

		s_state._pressed = 0;
		break;

	case 1008:
		handleTick(game);
		break;

	case 2000:
		handleLift(game);
		break;

	case 2001:
		updateCursor(game);
		break;

	case 2004:
		handleStop(game);
		break;

	case 2100:
		if (!message->_z)
			game.setWaitCursor();
		break;

	case 2103:
		handleObjectClick(game, message);
		break;

	case 100000:
		endRide(game);
		break;

	case 111112:
		game._help->removeAll();
		game._globals._nextStage = kStageOwlMenu;
		game._loadScreenOverride = 1;
		game._globals._returnStage = kStage;
		game.sceneEnd();
		break;

	case 111126:
		showHelpPage(game, 9, 0);
		break;

	default:
		break;
	}
}

// Scene0164_init (42D7E0)
void init(Game &game) {
	Scene *scene = game._scene;

	scene->reset();
	game._hero = scene->aniById(kHeroId, 0);
	s_state = TowerState();
	s_state._platform = scene->aniById(kPlatformId, 0);
	s_state._platform->_z = 150;
	Ani::setStaticsAt(s_state._platform, 761, 268, kPlatformStand, 0);
	game._handler = handler;

	SoundList *list = game._sound.list(867);

	if (list)
		game._sound._lists.push_back(list);

	if (game._sound.list(kScene) && !game._sound._lists.empty())
		game._sound._music = game._sound._lists.back()->byId(kMusicId);

	game._entryQueue = copyQueue(scene, kEntryQueue);
	runQueue(game._entryQueue ? new MessageQueue(game._entryQueue, 0, 0) : nullptr);
	scene->update(0);
	scene->update(0);

	Inventory *inventory = game._statusBar->_inventory.get();

	inventory->dropHeld(false);
	game._statusBar->setup(261, 1, 100, 261, 261, 0, 0, 0, 0);
	inventory->hideAllIcons();
	inventory->setPage(1);
	inventory->resetPage();
	inventory->setCarryFlag(true);
	inventory->setScrollFlag(false);
	inventory->setCarryFlag(false);
	game._scrollStep = 10;
	game._frame->init(true);
	game._frame->setMargins(200, 200, 300, 300);
	game._frame->setLocked(false);
}

} // End of anonymous namespace

// Scene0164 (stage 37): the way tower with the platform
void registerScene0164(Game &game) {
	game.registerStage(kStage, init);
}

} // End of namespace Halge

} // End of namespace NGI
