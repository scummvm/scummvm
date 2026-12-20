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
	kScene = 1,
	kStage = 35,
	kHeroId = 2,
	kHummockId = 15,
	kMusicId = 1116,
	kHummocks = 13,
	kStartX = 339,
	kStartY = 387,
	kStepX = 219,
	kStepY = 50,
	kUpTicks = 85,
	kDownTicks = 60,
	kHopFromX = 330,
	kRunOutX = 1750,
	kRunOutHeroX = 1800,
	kLeaveX = 2200,
	kEndTicks = 36,
	kHelpButton = 909,
	kRulesHit = 1329,
	kHintHit = 1332,
	kHummockMovement = 1314,
	kLimitMovement = 19,
	kTurnMovement = 10,
	kStageOwlMenu = 55,
	kStageFace = 54,
	kStageNext = 42
};

// the queues of the scene: a hummock at the start, rises, sinks; the hero turns right, left
const int kFirstQueue = 20;
const int kRiseQueue = 21;
const int kSinkQueue = 22;
const int kTurnRightQueue = 42;
const int kTurnLeftQueue = 41;

// dword_4E6574: where the hummocks are
const int kPlace[kHummocks][2] = {
	{ 558, 437 }, { 558, 337 }, { 777, 487 }, { 777, 387 }, { 777, 287 }, { 996, 437 }, { 996, 337 },
	{ 1215, 487 }, { 1215, 387 }, { 1215, 287 }, { 1434, 437 }, { 1434, 337 }, { 1653, 487 }
};
// dword_4E65DC: the ticks that a hummock has lived at the start, dword_4E6610: it stands up
const int kStartAge[kHummocks] = { 12, 60, 120, 48, 60, 12, 180, 24, 96, 60, 36, 0, 192 };
const int kStartUp[kHummocks] = { 1, 1, 0, 1, 0, 0, 0, 1, 1, 0, 1, 1, 0 };

struct SwampState {
	// the hummocks (3064), whether they stand up (3116) and their age in ticks (3196)
	AniObject *_hummock[kHummocks] = {nullptr};
	int _up[kHummocks] = {0};
	int _age[kHummocks] = {0};
	// the hero cannot walk before the far shore (3172), the hero may walk (3316)
	int _fixed = 0;
	int _walkEnabled = 1;
	// the hero fell (3320) and the ticks since then (3312)
	int _ended = 0;
	uint _endTimer = 0;
	// the hummock that the hero stands on (3188), the ticks that he can wait on it (3184)
	int _current = -1;
	uint _limit = 0;
	// the hero looks to the right (3252), the walk to the far shore was started (3180)
	int _facing = 1;
	int _ranOut = 0;
	TimedCommand *_timer = nullptr;
};

SwampState s_state;
// dword_4FA590: only the second message of a click makes the hero hop
bool s_hopNow = false;

// Scene0001_runHero (41AE80)
MessageQueue *runHero(Game &game, bool exact, int startStatics, int x, int y, int startX, int startY) {
	if (!s_state._walkEnabled)
		return nullptr;

	int fromX = startX;

	if (startX == -1 && startY == -1)
		fromX = game._hero->pivotX();

	if (fromX <= kRunOutX) {
		if (s_state._fixed && fromX < kRunOutX)
			return nullptr;
	} else {
		s_state._fixed = 0;
	}

	if (x < kRunOutX && fromX > kRunOutX)
		return nullptr;

	return wayWalk(game, exact, startStatics, x, y, startX, startY);
}

void removeHummocks(Game &game) {
	for (int i = 0; i < kHummocks; i++) {
		// crash guard: the original removes the animation without a test
		if (s_state._hummock[i])
			game._scene->removeAni(s_state._hummock[i]);
	}
}

void leave(Game &game, int stage) {
	game._globals._nextStage = stage;
	removeHummocks(game);
	game._help->removeAll();
	game.sceneEnd();
}

// Scene0001_hopToHummock (41AAC0)
void hopToHummock(Game &game, int copy) {
	AniObject *boy = game._hero;

	if (s_state._ended || boy->currMovement())
		return;

	if (!s_hopNow) {
		s_hopNow = true;
		return;
	}

	s_hopNow = false;

	// crash guard: the original reads the table of places outside of it
	if (copy < 1 || copy > kHummocks)
		return;

	int fromX = kStartX;
	int fromY = kStartY;

	if (s_state._current != -1) {
		fromX = kPlace[s_state._current][0];
		fromY = kPlace[s_state._current][1];
	}

	const int toX = kPlace[copy - 1][0];
	const int toY = kPlace[copy - 1][1];

	if (ABS(toX - fromX) != kStepX || ABS(toY - fromY) != kStepY)
		return;

	s_state._current = copy - 1;

	int facing;
	int queueId;
	int movementId;

	if (toX <= fromX) {
		facing = 0;

		if (toY < fromY) {
			queueId = 3;
			movementId = 27;
		} else {
			queueId = 24;
			movementId = 26;
		}
	} else {
		facing = 1;

		if (toY < fromY) {
			queueId = 35;
			movementId = 23;
		} else {
			queueId = 36;
			movementId = 25;
		}
	}

	uint phases = phaseCount(boy, movementId);

	if (facing != s_state._facing) {
		queueOn(boy, copyQueue(game._scene, s_state._facing ? kTurnRightQueue : kTurnLeftQueue));
		s_state._facing = facing;
		phases += phaseCount(boy, kTurnMovement);
	}

	const int current = s_state._current;

	if (s_state._up[current]) {
		if (phases > static_cast<uint>(kUpTicks - s_state._age[current]))
			s_state._ended = 1;
	} else if (phases < static_cast<uint>(kDownTicks - s_state._age[current])) {
		s_state._ended = 1;
	}

	if (s_state._ended) {
		switch (queueId) {
		case 3:
			queueId = 39;
			break;

		case 24:
			queueId = 40;
			break;

		case 35:
			queueId = 37;
			break;

		case 36:
			queueId = 38;
			break;

		default:
			break;
		}
	}

	queueOn(boy, copyQueue(game._scene, queueId));

	if (s_state._current == 12) {
		queueOn(boy, copyQueue(game._scene, 35));
		s_state._current = -2;
	}
}

// Scene0001_initHummocks (41B220)
void initHummocks(Game &game) {
	Scene *scene = game._scene;

	for (int i = 0; i < kHummocks; i++) {
		s_state._up[i] = 0;

		AniObject *model = scene->aniById(kHummockId, 0);

		if (!model)
			continue;

		AniObject *ani = new AniObject(model);

		scene->enterAni(ani, true);
		s_state._hummock[i] = ani;
		s_state._age[i] = kStartAge[i];
		s_state._up[i] = kStartUp[i];

		if (!s_state._up[i])
			continue;

		MessageQueue *queue = copyQueue(scene, kFirstQueue, 1);

		// crash guard: the original takes the queue without a test
		if (!queue)
			continue;

		Command *command = queue->getCommandByIndex(0);

		if (command) {
			command->_x = kPlace[i][0];
			command->_y = kPlace[i][1];
			command->_z = 150;
		}

		queue->addCommandToEnd(new Command(kHummockId, 17, 111128, 0, 0, 0, 1, 0, 0, 0));
		Ani::setQueueObject(queue, kHummockId, ani->_copyId);
		Ani::queueMessageQueue(ani, queue);
	}

	s_state._timer = game.addTimedCommand(new Message(kHummockId, 2102, 0, 0, 0, 1, 0, 0, 0), 1, 1008, false, 0);
	s_state._timer->startAt(-1);

	s_state._limit = static_cast<uint>(phaseCount(aniOf(game, kHummockId, 0), kLimitMovement) - 2);
}

// Scene0001_handleMessage (41A0D0): the message 2102 lets the hummocks rise and sink
void ageHummocks(Game &game) {
	Scene *scene = game._scene;

	for (int i = 0; i < kHummocks; i++) {
		const int limit = s_state._up[i] ? kUpTicks : kDownTicks;

		if (s_state._age[i] < limit) {
			s_state._age[i]++;
			continue;
		}

		AniObject *ani = s_state._hummock[i];

		s_state._age[i] = 0;

		// crash guard: the original takes the animation without a test
		if (!ani)
			continue;

		Ani::gotoMovementEnd(ani);
		s_state._up[i] = !s_state._up[i];

		MessageQueue *queue;

		if (s_state._up[i]) {
			queue = copyQueue(scene, kRiseQueue, 1);

			Command *command = queue ? queue->getCommandByIndex(0) : nullptr;

			// crash guard: the original takes the command without a test
			if (command) {
				command->_x = kPlace[i][0];
				command->_y = kPlace[i][1];
				command->_z = 150;
			}

			if (queue)
				queue->addCommandToEnd(new Command(kHummockId, 17, 111128, 0, 0, 0, 1, 0, 0, 0));
		} else {
			queue = copyQueue(scene, kSinkQueue, 1);
		}

		if (queue)
			Ani::setQueueObject(queue, kHummockId, ani->_copyId);

		queueOn(ani, queue);
	}
}

// Scene0001_handleMessage (41A0D0): the message 1008
void handleTick(Game &game) {
	const int x = game._mouse.x + g_ngi->_sceneRect.left;
	const int y = game._mouse.y + g_ngi->_sceneRect.top;
	const int id = static_cast<uint16>(game._scene->hitTest(x, y, nullptr));
	const bool hand = id == kHelpButton || id == kRulesHit || id == kHintHit;

	game.showCursor(true);
	game.setCursor(hand ? Barmalei::kCursorHand : Barmalei::kCursorPointer);

	AniObject *boy = game._hero;
	const int current = s_state._current;

	if (current >= 0 && !s_state._ended && !s_state._up[current] && static_cast<uint>(s_state._age[current]) > s_state._limit) {
		queueOn(boy, copyQueue(game._scene, s_state._facing ? 43 : 44));
		s_state._ended = 1;
	}

	game._statusBar->tick(0);

	if (boy->pivotX() > kRunOutHeroX && !s_state._ranOut) {
		s_state._ranOut = 1;
		runOnObject(boy, runHero(game, false, 0, 2300, 279, -1, -1));
		s_state._walkEnabled = 0;
	}

	if (boy->pivotX() > kLeaveX)
		leave(game, kStageNext);

	if (s_state._ended)
		s_state._endTimer++;

	if (s_state._endTimer > kEndTicks) {
		s_state._ended = 0;
		game.playMovie("Flic2-t2", false, false);
		game._globals._returnStage = kStage;
		game._globals._nextStage = kStageFace;
		game._globals._selector = 13;
		game._loadScreenOverride = 1;
		game._keepMusic = true;
		removeHummocks(game);
		game._help->removeAll();
		game.sceneEnd();
	}

	game._frame->scrollUpdate(0, 0);
}

// Scene0001_handleMessage (41A0D0): the scene is left or the clock runs out
void startEnd(Game &game) {
	if (s_state._ended)
		return;

	s_state._endTimer = 30;
	s_state._ended = 1;
	sendGlobal(game, 1177);
}

// Scene0001_handleMessage (41A0D0): the message 1001
void handleClick(Game &game, Message *message, bool taken) {
	const int x = g_ngi->_sceneRect.left + message->_x;
	const int y = g_ngi->_sceneRect.top + message->_y;

	game._scene->clickHit(x, y);

	if (taken)
		return;

	switch (static_cast<uint16>(game._scene->clickHit(x, y))) {
	case kRulesHit:
		showHelpPage(game, 5, 0);
		break;

	case kHintHit:
		showHelpPage(game, 20, 1);
		break;

	default:
		runOnObject(game._hero, runHero(game, false, 0, x, y, -1, -1));
		break;
	}
}

void handleObjectClick(Game &game, Message *message);

// Scene0001_handleMessage (41A0D0)
void handler(Game &game, Message *message) {
	Game::globalHandler(game, message);

	const bool taken = game._statusBar->_inventory->handleMessage(message);

	switch (message->_cmd) {
	case 130:
		startEnd(game);
		break;

	case 1001:
		handleClick(game, message, taken);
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

	case 2102:
		if (static_cast<uint16>(message->_parentId) == kHummockId)
			ageHummocks(game);
		break;

	case 2103:
		handleObjectClick(game, message);
		break;

	case 111112:
		removeHummocks(game);
		game._help->removeAll();
		game._globals._nextStage = kStageOwlMenu;
		game._loadScreenOverride = 1;
		game._globals._returnStage = kStage;
		game.sceneEnd();
		startEnd(game);
		break;

	case 111126:
		showHelpPage(game, 5, 0);
		break;

	case 111128:
		if (AniObject *ani = aniOf(game, kHummockId, message->_param))
			Ani::startAnimEx(ani, kHummockMovement, message->_param);
		break;

	default:
		break;
	}
}

// Scene0001_handleMessage (41A0D0): the message 2103
void handleObjectClick(Game &game, Message *message) {
	const int id = static_cast<uint16>(message->_parentId);

	if (id == kHummockId) {
		if (game._hero->pivotX() >= kHopFromX)
			hopToHummock(game, message->_param);
	} else if (id == 151) {
		Message stage(0, 2000, 0, 0, 0, 1, 0, 0, 0);

		handler(game, &stage);
	}
}

// Scene0001_init (41B000)
void init(Game &game) {
	Scene *scene = game._scene;

	game._hero = scene->aniById(kHeroId, 0);
	game._handler = handler;
	s_state = SwampState();
	Ani::setStaticsAt(game._hero, 0, 274, 7, 0);
	game._hero->_z = 40;
	runOnObject(game._hero, runHero(game, true, 0, 334, 279, -1, -1));
	s_state._fixed = 1;

	SoundList *list = game._sound.list(867);

	if (list)
		game._sound._lists.push_back(list);

	if (game._sound.list(kScene) && !game._sound._lists.empty())
		game._sound._music = game._sound._lists.back()->byId(kMusicId);

	scene->update(0);
	scene->update(0);
	initHummocks(game);
	scene->update(0);
	scene->update(0);

	Inventory *inventory = game._statusBar->_inventory.get();

	game._statusBar->setup(261, 1, 150, 261, 261, 0, 0, 0, 0);
	inventory->hideAllIcons();
	inventory->setPage(1);
	inventory->setCarryFlag(false);
	inventory->resetPage();
	game._scrollStep = 8;
	g_ngi->_sceneRect.left = 0;
	g_ngi->_sceneRect.right = 799;
	game._frame->init(true);
	game._frame->setMargins(200, 200, 300, 300);
	game._frame->setLocked(false);
}

} // End of anonymous namespace

// Scene0001 (stage 35): the way tower with the hummocks
void registerScene0001(Game &game) {
	game.registerStage(kStage, init);
}

} // End of namespace Halge

} // End of namespace NGI
