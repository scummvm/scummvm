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
	kScene = 427,
	kStage = 44,
	kTargets = 7,
	kMusicId = 1116,
	kCrosshair = 500,
	kHelpButton = 909,
	kRulesHit = 1329,
	kHintHit = 1332,
	kBooth = 481,
	kPrize = 485,
	kPrizeItem = 521,
	kHost = 408,
	kHostHelper = 489,
	kFirstTarget = 430,
	kItem = 71,
	kStageFace = 54,
	kStageReward = 52,
	kStageOwlMenu = 55
};

// unk_4FA920: the messages of the music
const uint16 kMusic[kTargets] = { 1184, 1189, 1190, 1191, 1192, 1193, 1194 };
// word_4FA930: the animations of the targets, word_4FA950: their first queues
const uint16 kTargetAnis[kTargets] = { 430, 438, 445, 452, 459, 467, 474 };
const uint16 kTargetQueues[kTargets] = { 493, 494, 495, 496, 497, 498, 499 };
// word_4FA960: the queues of a target that is hit, word_4FA98C: of a miss
const uint16 kHitQueues[kTargets] = { 514, 515, 516, 517, 518, 519, 520 };
const uint16 kMissQueues[kTargets] = { 522, 523, 524, 525, 526, 527, 528 };

struct RangeState {
	// the strip takes the messages (gameGlobals 4844)
	bool _stripActive = false;
	// the target that is next (4848)
	int _target = 0;
	// the last place of the mouse in the scene (4852, 4856)
	int _mouseX = 0;
	int _mouseY = 0;
	// every target was hit (4860)
	bool _finished = false;
	// the last target was hit and the prize came (4864)
	bool _won = false;
	// the ticks since the target was hit (4868)
	int _flyTicks = 0;
	// the ticks of the end (4872)
	int _endTimer = 0;
	// the crosshair (4876, 4880)
	int _crossX = 0;
	int _crossY = 0;
	// the side that the target flies to, 1 or -1 (4924)
	int _side = 0;
	// the pointer of the window shows (4928)
	bool _pointerShown = false;
	// the move of the crosshair at the last step (4932, 4936)
	int _lastDx = 0;
	int _lastDy = 0;
	// the target is flying away (4948)
	bool _flying = false;
	// the shake of the hand (4956, 4960) and the one that is chosen now and then (4988, 4992)
	int _shakeX = 0;
	int _shakeY = 0;
	int _nextShakeX = 0;
	int _nextShakeY = 0;
	// the crosshair at the step before (4964, 4968)
	int _prevX = 400;
	int _prevY = 450;
	// the host was asked for the prize (4976), the prize item was used (4980)
	bool _prizeAsked = false;
	bool _prizeUsed = false;
};

RangeState s_state;

AniObject *targetAni(Game &game) {
	return aniOf(game, kTargetAnis[s_state._target]);
}

// Scene0427_moveCrosshair (4221E0)
void moveCrosshair(Game &game, int x, int y) {
	if (s_state._flying)
		return;

	if (y < 150) {
		s_state._pointerShown = true;
		game.showCursor(true);

		return;
	}

	s_state._pointerShown = false;

	if (y < 300)
		y = 300;

	PictureObject *picture = game._scene->pictureById(kCrosshair, 0);

	s_state._crossX = static_cast<int>(x * 0.4 + s_state._crossX * 0.6);
	s_state._crossY = static_cast<int>(y * 0.4 + s_state._crossY * 0.6);

	if (!(randomNumber() % 21)) {
		s_state._nextShakeY = randomNumber() % 11 - 5;
		s_state._nextShakeX = randomNumber() % 11 - 5;
	}

	s_state._shakeY += s_state._nextShakeY;
	s_state._shakeX = static_cast<int>((s_state._shakeX + s_state._nextShakeX) * 0.9);
	s_state._shakeY = static_cast<int>(s_state._shakeY * 0.9);
	s_state._crossX += s_state._shakeX;
	s_state._crossY += s_state._shakeY;
	s_state._crossX = static_cast<int>(s_state._lastDx * 0.5 + s_state._crossX);
	s_state._crossY = static_cast<int>(s_state._lastDy * 0.5 + s_state._crossY);

	// crash guard: the original takes the picture without a test
	if (picture)
		picture->setPos(s_state._crossX, s_state._crossY);

	const int prevY = s_state._prevY;

	s_state._prevY = s_state._crossY;
	s_state._lastDx = s_state._crossX - s_state._prevX;
	s_state._lastDy = s_state._crossY - prevY;
	s_state._prevX = s_state._crossX;
}

void queueFor(Game &game, AniObject *ani, int queueId) {
	queueOn(ani, copyQueue(game.sceneById(kScene), queueId));
}

void queueAt(Game &game, AniObject *ani, int queueId, int x, int y) {
	MessageQueue *queue = copyQueue(game.sceneById(kScene), queueId);
	Command *command = queue ? queue->getCommandByIndex(0) : nullptr;

	// crash guard: the original takes the command without a test
	if (command) {
		command->_x = x;
		command->_y = y;
	}

	queueOn(ani, queue);
}

// the end of the game of the prize: the host takes it and the shots are over
void handlePrize(Game &game) {
	AniObject *helper = aniOf(game, kHostHelper);
	AniObject *booth = aniOf(game, kBooth);
	AniObject *host = aniOf(game, kHost);

	queueAt(game, helper, 505, 347, 314);

	if (booth)
		Ani::hide(booth);

	queueFor(game, host, 502);
	game._shuffler->enable(false, 0);
	sendGlobal(game, 1169);
	s_state._endTimer = 1;
	s_state._won = true;
}

// the message 2004: the helper brings the prize and the booth goes
void handleHelperDone(Game &game) {
	AniObject *helper = aniOf(game, kHostHelper);
	AniObject *booth = aniOf(game, kBooth);

	queueAt(game, helper, 505, 405, 435);

	if (booth)
		Ani::hide(booth);

	s_state._endTimer = 40;
}

void exitStage(Game &game) {
	Globals &globals = game._globals;

	if (s_state._won) {
		globals._returnStage = kStageReward;
		globals._nextStage = kStageFace;
		globals._selector = 9;
	} else {
		globals._returnStage = kStage;
		globals._nextStage = kStageFace;
		globals._selector = 13;
		game._loadScreenOverride = 1;
		game._keepMusic = true;
	}

	game._help->removeAll();
	game.sceneEnd();
}

// a target flies away after a hit: fast, then slower
void flyTarget(Game &game) {
	AniObject *ani = targetAni(game);

	// crash guard: the original takes the animation without a test
	if (!ani)
		return;

	const int x = ani->pivotX();
	const int ticks = ++s_state._flyTicks;
	int dx = 20 * s_state._side;
	int dy = 15;

	// uninitialised in the original from the 21st tick: the step of the ticks 12 to 20 goes on
	if (ticks < 12) {
		dx = 30 * s_state._side;
		dy = 7;
	}

	if (ticks < 4) {
		dx = 60 * s_state._side;
		dy = -10;
	}

	ani->setPos(x + dx, ani->pivotY() + dy);

	if (x > 900 || x < -100) {
		s_state._flying = false;

		if (!s_state._target) {
			s_state._finished = true;
			game.setCursor(Barmalei::kCursorPointer);
		}

		s_state._target--;
	}
}

void updateCursor(Game &game) {
	if (s_state._finished) {
		if (!s_state._pointerShown && game._cursors.hidden())
			return;
	} else if (!s_state._pointerShown) {
		game.setCursor(Barmalei::kCursorNone);

		return;
	}

	const int x = game._mouse.x + g_ngi->_sceneRect.left;
	const int y = game._mouse.y + g_ngi->_sceneRect.top;
	const int id = static_cast<uint16>(game._scene->hitTest(x, y, nullptr));

	if (id == kBooth && s_state._prizeAsked) {
		game.showCursor(true);

		return;
	}

	const bool hand = id == kHelpButton || id == kBooth || id == kPrize || id == kRulesHit || id == kHintHit;

	game.showCursor(true);
	game.setCursor(hand ? Barmalei::kCursorHand : Barmalei::kCursorPointer);
}

void handleTick(Game &game) {
	game._shuffler->tick();
	game._statusBar->tick(0);

	if (!s_state._finished && !s_state._endTimer)
		moveCrosshair(game, s_state._mouseX, s_state._mouseY);

	if (s_state._endTimer)
		s_state._endTimer++;

	if (s_state._endTimer == 50)
		exitStage(game);

	if (s_state._prizeUsed && s_state._stripActive) {
		AniObject *prize = game.sceneById(kScene)->aniById(kPrize, 0);

		queueFor(game, prize, 513);

		// crash guard: the original takes the animation without a test
		if (prize)
			prize->_z = 500;

		s_state._stripActive = false;
	}

	if (s_state._flying)
		flyTarget(game);

	updateCursor(game);
}

// the crosshair is on a pixel of the target that shows now
bool hitsTarget(AniObject *ani) {
	Movement *movement = ani->currMovement();
	StaticPhase *shown;
	int someX;
	int someY;

	if (movement) {
		Phase *phase = movement->getPhase(movement->_curFrame);

		// crash guard: the original takes the phase without a test
		if (!phase)
			return false;

		shown = phase;
		someX = phase->_someX;
		someY = phase->_someY;
	} else {
		Statics *statics = ani->currStatics();

		// crash guard: the original takes the statics without a test
		if (!statics)
			return false;

		shown = statics;
		someX = statics->_someX;
		someY = statics->_someY;
	}

	Texture *texture = shown->getTexture();
	const Bitmap *bitmap = texture->getPixelData();

	if (!bitmap)
		return false;

	const int left = shown->_x;
	const int top = shown->_y;
	const int x = s_state._crossX;
	const int y = s_state._crossY;

	if (x < left || y < top || x >= left + bitmap->_width || y >= top + bitmap->_height)
		return false;

	return static_cast<uint16>(objectIdAt(texture, x - (ani->pivotX() - someX), y - (ani->pivotY() - someY))) != 0;
}

// a shot that hit: the target falls off and a voice comments
void targetHit(Game &game, AniObject *ani) {
	sendGlobal(game, 470);
	s_state._flying = true;
	s_state._flyTicks = 0;

	PictureObject *picture = game._scene->pictureById(kCrosshair, 0);

	// crash guard: the original takes the picture without a test
	if (picture)
		picture->setPos(-1000, -1000);

	s_state._side = 1 - 2 * (randomNumber() % 2);
	queueAt(game, ani, kHitQueues[s_state._target], 400, 420);

	const int voice = randomNumber() % 6;

	game._shuffler->enable(false, 24);
	sendGlobal(game, 1356 + voice);
	s_state._shakeX = 0;
	s_state._shakeY = 0;
}

void handleClick(Game &game, bool taken) {
	const int id = game._scene->clickHit(s_state._mouseX, s_state._mouseY);

	if (!s_state._flying && !s_state._finished && !s_state._endTimer) {
		bool onTarget = false;
		bool hit = false;

		for (int i = 0; i <= s_state._target; i++) {
			if (id == kTargetAnis[i])
				onTarget = true;
		}

		AniObject *ani = targetAni(game);

		// crash guard: the original takes the animation without a test
		if (ani && hitsTarget(ani)) {
			hit = true;
			targetHit(game, ani);
		}

		if (onTarget && !hit) {
			MessageQueue *queue = copyQueue(game.sceneById(kScene), kMissQueues[s_state._target]);

			// crash guard: the original appends to the queue without a test
			if (queue)
				queue->addCommandToEnd(new Command(kPrize, 17, 2004, 0, 0, 0, 1, 0, 0, 0));

			queueOn(aniOf(game, kFirstTarget), queue);
			s_state._endTimer = 1;
		}
	}

	if (!taken)
		dropHeldAfterClick(game);
}

void handleObjectClick(Game &game, Message *message) {
	const int id = static_cast<uint16>(message->_parentId);

	switch (id) {
	case kHelpButton:
		if (!s_state._stripActive)
			game._statusBar->_inventory->handleMessage(message);
		break;

	case kBooth:
		if (s_state._finished && !s_state._prizeAsked) {
			queueFor(game, aniOf(game, kBooth), 512);
			s_state._stripActive = true;
			s_state._prizeAsked = true;
		}
		break;

	case kPrize:
		if (s_state._prizeUsed && !s_state._endTimer) {
			MessageQueue *queue = copyQueue(game.sceneById(kScene), 504);

			// crash guard: the original takes the queue without a test
			if (queue)
				queue->addCommandToEnd(new Command(kPrize, 17, 2000, 0, 0, 0, 1, 0, 0, 0));

			queueOn(aniOf(game, kPrize), queue);
		}
		break;

	case kPrizeItem:
		if (s_state._stripActive)
			s_state._prizeUsed = true;
		break;

	case kRulesHit:
		showHelpPage(game, 10, 0);
		break;

	case kHintHit:
		showHelpPage(game, 25, 1);
		break;

	default:
		break;
	}
}

void startEnd(Game &game) {
	if (!s_state._endTimer)
		s_state._endTimer = 1;
}

// Scene0427_handleMessage (422490)
void handler(Game &game, Message *message) {
	Game::globalHandler(game, message);

	const int x = g_ngi->_sceneRect.left + message->_x;
	const int y = g_ngi->_sceneRect.top + message->_y;
	bool taken = false;

	if (s_state._stripActive)
		taken = game._statusBar->_inventory->handleMessage(message);

	switch (message->_cmd) {
	case 130:
		startEnd(game);
		break;

	case 1001:
		handleClick(game, taken);
		break;

	case 1006:
		s_state._mouseX = x;
		s_state._mouseY = y;
		break;

	case 1008:
		handleTick(game);
		break;

	case 2000:
		handlePrize(game);
		break;

	case 2001:
		game._frame->scrollUpdate(0, 0);
		break;

	case 2004:
		handleHelperDone(game);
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
		game.showCursor(true);
		game.sceneEnd();
		startEnd(game);
		break;

	case 111126:
		showHelpPage(game, 10, 0);
		break;

	default:
		break;
	}
}

// Scene0427_init (4234E0)
void init(Game &game) {
	Scene *scene = game._scene;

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
	s_state._pointerShown = false;
	scene->update(0);
	scene->update(0);
	game._hero = nullptr;
	game.setCursor(Barmalei::kCursorNone);
	s_state._crossX = 100;
	s_state._crossY = 400;
	moveCrosshair(game, 100, 400);
	s_state._target = kTargets - 1;
	s_state._finished = false;

	for (int i = 0; i < kTargets; i++)
		queueFor(game, aniOf(game, kTargetAnis[i]), kTargetQueues[i]);

	MessageQueue *queue = copyQueue(game.sceneById(kScene), 501);
	Command *command = queue ? queue->getCommandByIndex(0) : nullptr;

	// crash guard: the original takes the command without a test
	if (command)
		command->_z = 300;

	queueOn(aniOf(game, kHost), queue);
	queue = copyQueue(game.sceneById(kScene), 503);
	command = queue ? queue->getCommandByIndex(0) : nullptr;

	// crash guard: the original takes the command without a test
	if (command)
		command->_z = 400;

	queueOn(aniOf(game, kBooth), queue);

	Inventory *inventory = game._statusBar->_inventory.get();

	inventory->hideAllIcons();
	inventory->setPage(1);
	game._statusBar->setup(261, 1, 100, 261, 261, 0, 0, 0, 0);
	inventory->resetPage();
	inventory->setCarryFlag(false);
	inventory->setScrollFlag(false);
	inventory->addItem(kItem, true);
	s_state._shakeY = 0;
	s_state._shakeX = 0;
	s_state._side = 0;
	s_state._prizeUsed = false;
	s_state._stripActive = false;
	s_state._prizeAsked = false;
	s_state._endTimer = 0;
	s_state._won = false;
	game._frame->init(true);
	game._frame->setMargins(200, 200, 300, 300);
	game._frame->setLocked(true);
}

} // End of anonymous namespace

// Scene0427 (stage 44): the shooting gallery of the fourth tower
void registerScene0427(Game &game) {
	game.registerStage(kStage, init);
}

} // End of namespace Halge

} // End of namespace NGI
