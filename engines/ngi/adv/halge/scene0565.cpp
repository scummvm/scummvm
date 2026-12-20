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
	kScene = 565,
	kStage = 47,
	kMusicId = 1118,
	kBirds = 7,
	kFigures = 3,
	kHero = 660,
	kCarried = 671,
	kCarriedMovement = 672,
	kHeroStand = 661,
	kHeroRun = 662,
	kHeroRunBack = 963,
	kHeroRunBackStatics = 17046,
	kHeroRunForward = 488,
	kQueueCarry = 674,
	kLamp = 625,
	kLampPlay = 626,
	kLampPlace = 627,
	kGate = 1310,
	kGateStand = 1311,
	kQueueLamp = 1327,
	kQueueGate = 1324,
	kLever = 81,
	kLeverHit = 197,
	kFirstPickHit = 194,
	kLastPickHit = 196,
	kHelpButton = 909,
	kSideHit = 141,
	kRulesHit = 1329,
	kHintHit = 1332,
	kStageOwlMenu = 55,
	kStageFace = 54,
	kStageLever = 49,
	kDropsMessage = 1325,
	kStateNone = 3
};

// unk_4FAAA4: the messages of the music
const uint16 kMusic[10] = { 1204, 1196, 1195, 1193, 1192, 1191, 1189, 1182, 1181, 1180 };

// word_4FAAD8: the animations of the birds; word_4FAAB8, word_4FAAC8: their two movements
const uint16 kBirdAni[kBirds] = { 579, 584, 589, 593, 598, 603, 608 };
const uint16 kBirdMovement1[kBirds] = { 580, 585, 583, 594, 599, 604, 609 };
const uint16 kBirdMovement2[kBirds] = { 658, 588, 590, 597, 602, 607, 612 };
// dword_4FAAE8 and dword_4FAB04: the ticks that the movement 2 and the movement 1 of a bird last
const int kTicks1[kBirds] = { 24, 12, 12, 14, 36, 24, 20 };
const int kTicks2[kBirds] = { 18, 40, 12, 16, 30, 14, 30 };
// word_4FAB20 and word_4FAB28: the figures that wait on the ground, and their movement
const uint16 kWaitingAni[kFigures] = { 614, 619, 616 };
const uint16 kWaitingMovement[kFigures] = { 615, 620, 617 };
// word_4FAB30, word_4FAB38 and unk_4FAB40: the figures at the lamp; the first and the last movement
const uint16 kPlacedAni[kFigures] = { 643, 648, 653 };
const uint16 kFirstMovement[kFigures] = { 644, 649, 654 };
const uint16 kPlacedMovement[kFigures] = { 647, 652, 657 };
// unk_4FAB48: the items of the figures in the strip; word_4FAB54: the queues that bring one back
const int kPickItem[kFigures] = { 78, 79, 80 };
const uint16 kDropQueue[kFigures] = { 675, 676, 677 };

// the places of the birds (Scene0565_initTableSlots, 427D90)
const int kBirdPos[kBirds][2] = {
	{ 257, 400 }, { 422, 399 }, { 587, 405 }, { 718, 379 }, { 756, 437 }, { 501, 469 }, { 42, 429 }
};
// Scene0565_initTableA (427E30): at the lamp; Scene0565_initTableB (427E70): their first place
const int kPlacedPos[kFigures][2] = { { 287, 98 }, { 415, 97 }, { 549, 96 } };
const int kFirstPos[kFigures][2] = { { 285, 176 }, { 413, 175 }, { 547, 174 } };
// Scene0565_initTableC (427EB0): on the ground; initTableD (427EF0): the hero
// Scene0565_initTableE (427F30): where a figure is brought back to
const int kWaitingPos[kFigures][2] = { { 290, 366 }, { 421, 361 }, { 561, 363 } };
const int kHeroPos[kFigures][2] = { { 285, 137 }, { 415, 137 }, { 552, 137 } };
const int kDropPos[kFigures][2] = { { 291, 373 }, { 421, 370 }, { 562, 368 } };

struct BirdsState {
	// dword_4FAA9C: the game starts from the beginning
	bool _fresh = true;
	// the state of a bird, 1 or 2 for its two movements, 3 for none (5792) and its ticks (5932)
	int _bird[kBirds] = {0};
	int _birdTicks[kBirds] = {0};
	// the state of a figure: 1 free, 2 waits on the ground, 3 none, 4 at the lamp (5824)
	int _figure[kFigures] = {0};
	// the ticks it waits (5668) and the ticks it is at the lamp (5688)
	int _waitTicks[kFigures] = {0};
	int _placedTicks[kFigures] = {0};
	// the figures are all at the lamp: the ticks of the lamp that goes on (5820)
	int _lampTicks = 0;
	// the ticks of the end (5680)
	int _endTicks = 0;
	// the hero: 1 stands, 2 walks to a slot, 3 takes the figure (5684); the ticks of the drop (5996)
	int _hero = 1;
	int _dropTicks = 0;
	// the slot the hero walks to (5748)
	int _slot = 0;
	// the figures that are left in the strip (5988) and the slot that the bird gate took (5924)
	int _left = 0;
	int _chosen = 0;
	// the input is on (6004)
	int _inputEnabled = 0;
};

BirdsState s_state;

// the animation stands at the start of the movement
AniObject *place(Game &game, int id, const int *pos, int movement, int z) {
	AniObject *ani = aniOf(game, id);

	// crash guard: the original takes the animation without a test
	if (ani) {
		Ani::setStaticsAt(ani, pos[0], pos[1], movement, 0);
		ani->_z = z;
	}

	return ani;
}

// Scene0565_startSlot (428C70)
void startSlot(Game &game, int slot) {
	s_state._bird[slot] = (randomNumber() & 1) ? 2 : 1;

	const bool second = s_state._bird[slot] == 2;

	const int movement = second ? kBirdMovement1[slot] : kBirdMovement2[slot];

	place(game, kBirdAni[slot], kBirdPos[slot], movement, 250);
	s_state._birdTicks[slot] = randomNumber() % (second ? kTicks2[slot] : kTicks1[slot]);
}

// Scene0565_placeFigure (428D40)
void placeFigure(Game &game, int slot) {
	AniObject *ani = place(game, kPlacedAni[slot], kPlacedPos[slot], kPlacedMovement[slot], 300);

	// crash guard: the original takes the animation without a test
	if (ani)
		Ani::startAnimEx(ani, kPlacedMovement[slot], 0);

	int placed = 0;

	for (int i = 0; i < kFigures; i++) {
		if (s_state._figure[i] == 4)
			placed++;
	}

	if (placed == kFigures) {
		AniObject *lamp = aniOf(game, kLamp);
		static const int kLampPos[2] = { 409, 112 };

		// crash guard: the original takes the animation without a test
		if (lamp) {
			Ani::setStaticsAt(lamp, kLampPos[0], kLampPos[1], kLampPlace, 0);
			lamp->_z = 400;
			Ani::startAnim(lamp, kLampPlace, 0);
		}

		s_state._lampTicks = 1;
	}
}

// Scene0565_slotState2 (429540)
void waitOnGround(Game &game, int slot, bool show) {
	if (slot >= kFigures)
		return;

	s_state._figure[slot] = 2;
	s_state._waitTicks[slot] = 0;

	if (show) {
		AniObject *ani = place(game, kWaitingAni[slot], kWaitingPos[slot], kWaitingMovement[slot], 200);

		// crash guard: the original takes the animation without a test
		if (ani)
			Ani::startAnimEx(ani, kWaitingMovement[slot], 0);
	}
}

// Scene0565_heroWalkToSlot (428E20)
void heroWalkToSlot(Game &game, int slot) {
	s_state._hero = 2;
	s_state._slot = slot;

	AniObject *hero = aniOf(game, kHero);

	// crash guard: the original takes the animation without a test
	if (!hero)
		return;

	int targetX = kHeroPos[slot][0];
	const int targetY = kHeroPos[slot][1];
	const int fromX = hero->pivotX();
	MessageQueue *queue = nullptr;

	if (targetX < 50)
		targetX = 80;

	if (ABS(targetX - fromX) > 60 || hero->currMovement()) {
		uint16 cycle[2] = { kHeroRunForward, 0 };
		int endStatics = kHeroRun;

		if (targetX <= fromX) {
			cycle[0] = kHeroRunBack;
			endStatics = kHeroRunBackStatics;
		}

		queue = Ani::makeRunQueue(hero, targetX, targetY, 1, cycle, endStatics, false, 0, -1, -1, false);

		if ((targetX > fromX && game._scene->_x < 0) || (targetX < fromX && game._scene->_x > 0))
			game._scene->_x = 0;
	}

	if (!queue)
		queue = new MessageQueue(kHero);

	queue->addCommandToEnd(new Command(kHero, 17, 2004, 0, 0, 0, 1, 0, 0, 0));
	runOnObject(hero, queue);
}

// Scene0565_slotDrop (429000)
void slotDrop(Game &game) {
	const int slot = s_state._slot;

	s_state._hero = 1;

	AniObject *carried = aniOf(game, kCarried);

	// crash guard: the original takes the animation without a test
	if (carried)
		Ani::hide(carried);

	MessageQueue *queue = copyQueue(game._scene, kDropQueue[slot]);
	AniObject *waiting = aniOf(game, kWaitingAni[slot]);
	AniObject *placed = aniOf(game, kPlacedAni[slot]);

	queueOn(waiting, queue);

	// crash guard: the original takes the animations without a test
	if (waiting) {
		waiting->setPos(kDropPos[slot][0], kDropPos[slot][1]);
		waiting->_z = 20;
	}

	if (placed)
		Ani::hide(placed);

	s_state._figure[slot] = 1;
	s_state._waitTicks[slot] = 0;
}

void updateCursor(Game &game) {
	const int x = game._mouse.x + g_ngi->_sceneRect.left;
	const int y = game._mouse.y + g_ngi->_sceneRect.top;
	const int id = static_cast<uint16>(game._scene->hitTest(x, y, nullptr));
	const bool hand = id == kHelpButton || id == kSideHit || id == kRulesHit || id == kHintHit;

	game.showCursor(true);
	game.setCursor(hand ? Barmalei::kCursorHand : Barmalei::kCursorPointer);
}

void tickBirds(Game &game) {
	for (int i = 0; i < kBirds; i++) {
		if (s_state._bird[i] == kStateNone)
			continue;

		s_state._birdTicks[i]++;

		if (s_state._bird[i] == 2 && s_state._birdTicks[i] > kTicks2[i]) {
			s_state._birdTicks[i] = 0;
			s_state._bird[i] = 1;

			AniObject *bird = aniOf(game, kBirdAni[i]);

			// crash guard: the original takes the animation without a test
			if (bird)
				Ani::startAnim(bird, kBirdMovement1[i], 0);
		}

		if (s_state._bird[i] == 1 && s_state._birdTicks[i] > kTicks1[i]) {
			s_state._birdTicks[i] = 0;
			s_state._bird[i] = 2;

			AniObject *bird = aniOf(game, kBirdAni[i]);

			// crash guard: the original takes the animation without a test
			if (bird)
				Ani::startAnim(bird, kBirdMovement2[i], 0);
		}
	}
}

// the figures are at the lamp for some ticks: they go and the lamp burns
void tickLamp(Game &game) {
	if (s_state._lampTicks)
		s_state._lampTicks++;

	if (s_state._lampTicks != 9)
		return;

	for (int i = 0; i < kFigures; i++) {
		AniObject *ani = aniOf(game, kPlacedAni[i]);

		// crash guard: the original takes the animation without a test
		if (ani) {
			Ani::stopAnimPlain(ani);
			Ani::hide(ani);
		}
	}

	AniObject *hero = aniOf(game, kHero);

	// crash guard: the original takes the animation without a test
	if (hero) {
		Ani::deleteQueue(hero);
		Ani::queueMessageQueue(hero, nullptr);
		Ani::hide(hero);
	}

	AniObject *carried = aniOf(game, kCarried);

	// crash guard: the original takes the animation without a test
	if (carried) {
		Ani::deleteQueue(carried);
		Ani::queueMessageQueue(carried, nullptr);
		Ani::hide(carried);
	}

	AniObject *lamp = aniOf(game, kLamp);

	// crash guard: the original takes the animation without a test
	if (lamp)
		Ani::startAnimEx(lamp, kLampPlay, 0);

	s_state._endTicks = 1;
}

void tickFigures(Game &game) {
	for (int i = 0; i < kFigures; i++) {
		const int state = s_state._figure[i];

		if (state == 2)
			s_state._waitTicks[i]++;

		if (state == 4)
			s_state._placedTicks[i]++;

		if (state == 2 && s_state._waitTicks[i] > 60) {
			s_state._figure[i] = 4;

			AniObject *ani = place(game, kPlacedAni[i], kFirstPos[i], kFirstMovement[i], 250);

			// crash guard: the original takes the animation without a test
			if (ani)
				Ani::startAnim(ani, kFirstMovement[i], 0);

			s_state._placedTicks[i] = 0;
		}

		if (s_state._figure[i] == 4 && s_state._placedTicks[i] == 4)
			placeFigure(game, i);
	}
}

// the music stops and the lamp and the gate play their end
void finish(Game &game) {
	game._shuffler->enable(false, 0);
	sendGlobal(game, 1169);

	AniObject *lamp = aniOf(game, kLamp);

	// crash guard: the original takes the animation without a test
	if (lamp) {
		Ani::stopAnimPlain(lamp);
		Ani::gotoMovementEnd(lamp);
		queueOn(lamp, copyQueue(game.sceneById(kScene), kQueueLamp));
	}

	AniObject *gate = aniOf(game, kGate);
	MessageQueue *queue = copyQueue(game.sceneById(kScene), kQueueGate);

	// crash guard: the original takes the queue without a test
	if (queue)
		queue->addCommandToEnd(new Command(kGate, 17, 2000, 0, 0, 0, 1, 0, 0, 0));

	queueOn(gate, queue);
}

void handleTick(Game &game) {
	game._shuffler->tick();
	game._statusBar->tick(0);
	updateCursor(game);
	tickBirds(game);
	tickLamp(game);
	tickFigures(game);

	if (!s_state._endTicks) {
		if (s_state._dropTicks)
			s_state._dropTicks++;

		if (s_state._dropTicks == 20)
			slotDrop(game);

		for (int i = 0; i < kFigures; i++) {
			if (s_state._figure[i] == 4 && !(randomNumber() % 50) && s_state._hero == 1)
				heroWalkToSlot(game, i);
		}
	}

	if (s_state._endTicks) {
		s_state._endTicks++;

		if (s_state._endTicks == 16)
			finish(game);
	}
}

// the hero reaches the slot (2004): he takes the figure that waits
void handleArrival(Game &game, Message *message) {
	if (static_cast<uint16>(message->_parentId) != kHero || s_state._hero != 2)
		return;

	s_state._hero = 3;
	s_state._dropTicks = 1;

	AniObject *hero = aniOf(game, kHero);
	AniObject *carried = aniOf(game, kCarried);

	// crash guard: the original takes the animations without a test
	if (!hero || !carried)
		return;

	const int pos[2] = { hero->pivotX() + 2, hero->pivotY() - 41 };

	Ani::setStaticsAt(carried, pos[0], pos[1], kCarriedMovement, 0);

	MessageQueue *queue = copyQueue(game._scene, kQueueCarry);

	// crash guard: the original takes the queue without a test
	if (queue)
		queue->addCommandToEnd(new Command(kHero, 17, 2004, 0, 0, 0, 1, 0, 0, 0));

	queueOn(hero, queue);
	Ani::startAnim(carried, kCarriedMovement, 0);
	Ani::update(hero);
	carried->_z = 25;
}

void handleObjectClick(Game &game, Message *message) {
	const int id = static_cast<uint16>(message->_parentId);
	Scene *current = game._scene;

	// the click comes while the scene of the strip is the current one
	game._scene = game.sceneById(kScene);

	switch (id) {
	case kHintHit:
		showHelpPage(game, 31, 1);
		break;

	case kRulesHit:
		showHelpPage(game, 16, 0);
		break;

	case kLeverHit:
		game._statusBar->_inventory->setItemState(kLever, 0);
		game._statusBar->_inventory->addItem(kLever, true);
		break;

	default:
		if (id >= kFirstPickHit && id <= kLastPickHit) {
			const int slot = kFigures - s_state._left;

			// crash guard: the original takes the slot without a test
			if (slot >= 0 && slot < kFigures) {
				startSlot(game, slot);
				s_state._figure[slot] = 1;
				s_state._left--;
			}
		}
		break;
	}

	game._scene = current;

	int slot = 0;

	for (int i = 0; i < kFigures; i++) {
		if (id == kBirdAni[i])
			slot = i + 1;
	}

	if (!slot)
		return;

	if (s_state._bird[slot - 1] == 1 && s_state._figure[slot - 1] == 1) {
		s_state._chosen = slot - 1;
		game._globals._nextStage = kStageLever;
		s_state._fresh = false;
		game._loadScreenOverride = 1;
		game._keepMusic = true;
		game._help->removeAll();
		game.sceneEnd();
	}
}

// Scene0565_handleMessage (427F70)
void handler(Game &game, Message *message) {
	Game::globalHandler(game, message);

	const bool taken = game._statusBar->_inventory->handleMessage(message);

	switch (message->_cmd) {
	case 130:
		game._globals._returnStage = kStage;
		game._globals._nextStage = kStageFace;
		s_state._fresh = true;
		game._globals._selector = 13;
		game._loadScreenOverride = 1;
		game._keepMusic = true;
		game._help->removeAll();
		game.sceneEnd();
		break;

	case 1001:
		game._scene->clickHit(g_ngi->_sceneRect.left + message->_x, g_ngi->_sceneRect.top + message->_y);

		if (!taken)
			dropHeldAfterClick(game);
		break;

	case 1008:
		handleTick(game);
		break;

	case kDropsMessage: {
		sendGlobal(game, 1337);

		for (int i = 0; i < kFigures; i++) {
			AniObject *ani = aniOf(game, kWaitingAni[i]);

			queueOn(ani, copyQueue(game._scene, kDropQueue[i]));

			// crash guard: the original takes the animation without a test
			if (ani) {
				ani->setPos(kDropPos[i][0], kDropPos[i][1]);
				ani->_z = 20;
			}
		}
		break;
	}

	case 2000:
		game._globals._returnStage = kStageOwlMenu;
		game._globals._nextStage = kStageFace;
		s_state._fresh = true;
		game._globals._selector = 12;
		game._help->removeAll();
		game.sceneEnd();
		break;

	case 2001:
		game._frame->scrollUpdate(0, 0);
		break;

	case 2004:
		handleArrival(game, message);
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
		game._help->removeAll();
		game._globals._nextStage = kStageOwlMenu;
		s_state._fresh = true;
		game._loadScreenOverride = 1;
		game._globals._returnStage = kStage;
		game.sceneEnd();
		break;

	case 111126:
		showHelpPage(game, 16, 0);
		break;

	default:
		break;
	}
}

// Scene0565_init (429130)
void init(Game &game) {
	Scene *scene = game._scene;

	scene->reset();
	game._handler = handler;

	SoundList *list = game._sound.list(867);

	if (list)
		game._sound._lists.push_back(list);

	game._shuffler.reset(new MusicShuffler(game));
	game._shuffler->setTable(kMusic, ARRAYSIZE(kMusic));
	game._shuffler->enable(true, 0);
	game.setCursor(Barmalei::kCursorPointer);

	if (game._sound.list(kScene) && !game._sound._lists.empty())
		game._sound._music = game._sound._lists.back()->byId(kMusicId);

	game._hero = nullptr;
	scene->update(0);
	scene->update(0);

	Inventory *inventory = game._statusBar->_inventory.get();

	game._statusBar->setup(261, 1, 100, 261, 261, 0, 0, 0, 0);
	inventory->hideAllIcons();
	inventory->setCarryFlag(false);
	inventory->setScrollFlag(true);
	inventory->setPage(1);
	inventory->resetPage();

	static const int kGatePos[2] = { 414, 270 };

	place(game, kGate, kGatePos, kGateStand, 50);

	for (int i = 3; i < kBirds; i++)
		startSlot(game, i);

	s_state._lampTicks = 0;
	s_state._endTicks = 0;

	if (s_state._fresh) {
		for (int i = 0; i < kFigures; i++) {
			s_state._placedTicks[i] = 0;
			s_state._bird[i] = kStateNone;
			s_state._waitTicks[i] = 0;
			s_state._figure[i] = kStateNone;
		}

		s_state._left = kFigures;
		s_state._slot = 2;
	} else {
		for (int i = 0; i < kFigures; i++) {
			if (game._globals._leverWon && s_state._chosen == i) {
				s_state._figure[i] = 2;
				s_state._waitTicks[i] = 0;
			}

			if (s_state._figure[i] == kStateNone)
				continue;

			startSlot(game, i);

			if (s_state._figure[i] == 2 && s_state._waitTicks[i] < 2) {
				s_state._figure[i] = 2;
				s_state._waitTicks[i] = 0;

				AniObject *ani = place(game, kWaitingAni[i], kWaitingPos[i], kWaitingMovement[i], 200);

				// crash guard: the original takes the animation without a test
				if (ani)
					Ani::startAnimEx(ani, kWaitingMovement[i], 0);
			}

			if (s_state._figure[i] == 4 || (s_state._figure[i] == 2 && s_state._waitTicks[i] >= 2)) {
				waitOnGround(game, i, true);
				s_state._figure[i] = 4;
				placeFigure(game, i);
			}
		}
	}

	s_state._hero = 1;
	s_state._dropTicks = 0;
	place(game, kHero, kHeroPos[s_state._slot], kHeroStand, 200);

	for (int i = 0; i < s_state._left; i++)
		inventory->addItem(kPickItem[i], true);

	inventory->addItem(kLever, true);
	s_state._chosen = 0;
	game._globals._leverWon = false;
	game._frame->init(true);
	game._frame->setMargins(200, 200, 300, 300);
	game._frame->setLocked(true);
}

} // End of anonymous namespace

// Scene0565 (stage 47): the birds and the figures of the tower
void registerScene0565(Game &game) {
	game.registerStage(kStage, init);
}

} // End of namespace Halge

} // End of namespace NGI
