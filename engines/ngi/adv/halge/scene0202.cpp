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
#include "ngi/adv/barmalei/picker.h"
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
	kScene = 202,
	kStage = 41,
	kPieces = 21,
	kAnimalAni = 246,
	kAnimalHit = 246,
	kHelpButton = 909,
	kRulesHit = 1329,
	kHintHit = 1332,
	kMusicId = 1115,
	kFirstItem = 31,
	kQueueIntro = 257,
	kQueueTouch = 258,
	kQueueEnd = 259,
	kQueueDone = 260,
	kMovementTickle = 440,
	kStageFace = 54,
	kStageOwlMenu = 55
};

// unk_4FA6CC: the picture of every piece that is held
const int16 kPieceIds[kPieces] = {
	205, 206, 207, 208, 209, 180, 211, 210, 212, 213, 214, 215, 216, 217, 218, 219, 220, 221, 222, 223, 224
};

// the places where the pieces go (Scene0202_initTargets 41D660)
const int16 kTargets[kPieces][2] = {
	{376, 16}, {454, 1}, {438, 89}, {376, 75}, {296, 76}, {207, 89}, {128, 160}, {221, 149}, {282, 160},
	{376, 161}, {453, 147}, {442, 234}, {376, 220}, {297, 218}, {208, 234}, {140, 219}, {127, 310},
	{221, 311}, {296, 309}, {363, 309}, {454, 294}
};

// unk_4FA6F8: the messages of the music
const uint16 kMusic[9] = {1170, 1169, 1172, 1173, 1177, 1178, 1180, 1194, 1197};

struct PuzzleState {
	// the ticks since the last piece
	int _endTimer = 0;
	// the pieces that are in place
	uint _placed = 0;
	// the picture of the piece in the hand
	int _held = 0;
	// the touches of the animal
	uint _touches = 0;
	AniObject *_animal = nullptr;
	bool _inputEnabled = true;
};

PuzzleState s_state;

void queueOnAnimal(Game &game, int queueId) {
	queueCopy(game.sceneById(kScene), s_state._animal, queueId);
}

// the message 130: the first queue is over before the puzzle goes on
void handleQueueEnd(Game &game) {
	if (s_state._placed >= 21)
		return;

	queueOnAnimal(game, kQueueEnd);
	game._shuffler->enable(false, 0);
	sendGlobal(game, 1173);
	s_state._endTimer = 1;
	s_state._placed = 100;
}

void handleTick(Game &game) {
	game._shuffler->tick();

	if (s_state._placed == 21) {
		queueOnAnimal(game, kQueueDone);
		s_state._endTimer = 1;
		game._shuffler->enable(false, 0);
		sendGlobal(game, 1169);
		s_state._placed++;
	}

	int timer = s_state._endTimer;

	if (timer)
		timer = ++s_state._endTimer;

	if (timer == 50) {
		Globals &globals = game._globals;

		globals._returnStage = kStage;
		globals._nextStage = kStageFace;

		if (s_state._placed == 22) {
			globals._returnStage = 52;
			globals._selector = 6;
		} else {
			globals._selector = 13;
			game._loadScreenOverride = 1;
			game._keepMusic = true;
		}

		game._help->removeAll();
		game.sceneEnd();
	}

	game._statusBar->tick(0);
}

// the pieces that the mouse holds: a piece near its place is put there
void putPiece(Game &game) {
	const int held = heldItemId(game);

	if (!held) {
		s_state._held = 0;

		return;
	}

	s_state._held = held;

	int index = 0;

	while (index < kPieces && kPieceIds[index] != held)
		index++;

	PictureObject *picture = game._scene->pictureById(held, 0);

	// crash guard: the original takes the picture and the place without a test
	if (index == kPieces || !picture)
		return;

	const int dx = kTargets[index][0] - static_cast<int>(picture->_x);
	const int dy = kTargets[index][1] - static_cast<int>(picture->_y);

	if (dx * dx + dy * dy >= 36)
		return;

	game._statusBar->_inventory->dropHeld(true);
	sendGlobal(game, 962);

	const int sound = randomNumber() % 6;

	game._shuffler->enable(false, 24);
	sendGlobal(game, 1356 + sound);
	s_state._placed++;
	s_state._held = 0;
	picture->setPos(kTargets[index][0], kTargets[index][1]);
	picture->_z = 50;
}

void handleClick(Game &game, Message *message, bool taken) {
	const int x = g_ngi->_sceneRect.left + message->_x;
	const int y = g_ngi->_sceneRect.top + message->_y;
	const int id = static_cast<uint16>(game._scene->clickHit(x, y));

	if (taken)
		return;

	putPiece(game);

	if (id == kAnimalHit) {
		if (!s_state._endTimer) {
			if (++s_state._touches >= 3)
				Ani::startAnim(s_state._animal, kMovementTickle, 0);
			else
				queueOnAnimal(game, kQueueTouch);
		}
	} else if (id == kRulesHit) {
		showHelpPage(game, 4, 0);
	} else if (id == kHintHit) {
		showHelpPage(game, 19, 1);
	}
}

void handleCursor(Game &game) {
	game._frame->scrollUpdate(0, 0);

	if (game._statusBar->_inventory->held()) {
		game.setCursor(Barmalei::kCursorNone);

		return;
	}

	const int x = game._mouse.x + g_ngi->_sceneRect.left;
	const int y = game._mouse.y + g_ngi->_sceneRect.top;
	const int id = static_cast<uint16>(game._scene->hitTest(x, y, nullptr));

	game.setCursor(id == kRulesHit || id == kHintHit || id == kAnimalHit || id == kHelpButton ? Barmalei::kCursorHand : Barmalei::kCursorPointer);
}

// the message 111111: the piece that is in the hand when the pointer is over the strip goes back
void handleStrip(Game &game) {
	Inventory *inventory = game._statusBar->_inventory.get();

	if (!inventory->cursor())
		return;

	if (inventory->held())
		s_state._held = heldItemId(game);

	if (!s_state._held)
		return;

	PictureObject *picture = game._scene->pictureById(s_state._held, 0);

	inventory->dropHeld(false);

	// crash guard: the original takes the picture without a test
	if (picture)
		picture->setPos(-1000, -1000);
}

void handler(Game &game, Message *message) {
	Game::globalHandler(game, message);

	const bool taken = game._statusBar->_inventory->handleMessage(message);

	switch (message->_cmd) {
	case 130:
		handleQueueEnd(game);
		break;

	case 1001:
		handleClick(game, message, taken);
		break;

	case 1008:
		handleTick(game);
		break;

	case 2001:
		handleCursor(game);
		break;

	case 2100:
		s_state._inputEnabled = message->_z != 0;

		if (!s_state._inputEnabled)
			game.setWaitCursor();
		break;

	case 111111:
		handleStrip(game);
		break;

	case 111112:
		game._help->removeAll();
		game._globals._nextStage = kStageOwlMenu;
		game._loadScreenOverride = 1;
		game._globals._returnStage = kStage;
		game.sceneEnd();
		break;

	case 111125:
		showHelpPage(game, 4, 0);
		break;

	default:
		break;
	}
}

// Scene0202_init (41E340)
void init(Game &game) {
	game.setCursor(Barmalei::kCursorPointer);
	game._scene->reset();
	game._hero = nullptr;
	game._handler = handler;

	game.sceneById(867);

	SoundList *list = game._sound.list(867);

	if (list)
		game._sound._lists.push_back(list);

	if (game._sound.list(kScene) && !game._sound._lists.empty())
		game._sound._music = game._sound._lists.back()->byId(kMusicId);

	game._scene->update(0);
	game._scene->update(0);
	s_state._animal = game._scene->aniById(kAnimalAni, 0);
	queueOnAnimal(game, kQueueIntro);

	Inventory *inventory = game._statusBar->_inventory.get();

	inventory->dropHeld(false);
	game._statusBar->setup(261, 1, 200, 261, 261, 0, 0, 0, 0);
	inventory->hideAllIcons();
	inventory->setPage(1);
	inventory->resetPage();
	inventory->setCarryFlag(true);
	inventory->setScrollFlag(false);

	for (int i = 0; i < kPieces; i++) {
		PictureObject *picture = game._scene->pictureById(kPieceIds[i], 0);

		if (picture) {
			picture->setPos(-1000, -1000);
			picture->_z = 50;
		}
	}

	bool taken[kPieces] = {false};

	for (int count = 0; count < kPieces;) {
		const int slot = randomNumber() % kPieces;

		if (!taken[slot]) {
			inventory->addItem(kFirstItem + slot, false);
			taken[slot] = true;
			count++;
		}
	}

	s_state._held = 0;
	s_state._touches = 0;
	s_state._placed = 0;
	s_state._endTimer = 0;
	game._frame->init(true);
	game._frame->setMargins(200, 200, 300, 300);
	game._frame->setLocked(true);
	game._shuffler.reset(new MusicShuffler(game));
	game._shuffler->setTable(kMusic, ARRAYSIZE(kMusic));
	game._shuffler->enable(true, 0);
}

} // End of anonymous namespace

// Scene0202 (stage 41): the first tower
void registerScene0202(Game &game) {
	game.registerStage(kStage, init);
}

} // End of namespace Halge

} // End of namespace NGI
