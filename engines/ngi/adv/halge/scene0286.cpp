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
	kScene = 286,
	kStage = 42,
	kPieces = 16,
	kBackAni = 444,
	kAnimalAni = 287,
	kMusicId = 1115,
	kQueueDone = 291,
	kQueueIntro = 309,
	kMovementSleep = 441,
	kMovementBack = 447,
	kFirstPicture = 292,
	kLastPicture = 307,
	kFrame = 308,
	kHelpButton = 909,
	kRulesHit = 1329,
	kHintHit = 1332,
	kStageFace = 54,
	kStageReward = 52,
	kStageOwlMenu = 55
};

// dword_4FA72C: the items of the pieces
const int kItems[kPieces] = { 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67 };
// word_4FA76C: the pictures of the pieces
const int16 kPictures[kPieces] = { 292, 293, 294, 295, 296, 297, 298, 299, 300, 301, 302, 303, 304, 305, 306, 307 };
// dword_4FA78C: the kind of end that a piece goes on and the one it leaves
const int kEnds[kPieces][2] = {
	{3, 1}, {1, 3}, {3, 4}, {4, 5}, {5, 7}, {7, 8}, {8, 7}, {7, 5}, {5, 7}, {7, 7}, {7, 1}, {1, 7}, {7, 5}, {5, 7}, {7, 7}, {7, 7}
};
// the offsets of the pieces (Scene0286_initOffsetsA, Scene0286_initOffsetsB)
const int kOffsetA[kPieces][2] = {
	{76, 0}, {20, 6}, {101, 16}, {97, 88}, {0, 70}, {4, 4}, {0, 8}, {8, 23}, {0, 25}, {0, 10}, {8, 0}, {0, 8}, {8, 24}, {0, 52}, {0, 9}, {0, 8}
};
const int kOffsetB[kPieces][2] = {
	{0, 12}, {6, 50}, {0, 6}, {2, 4}, {17, 0}, {72, 11}, {74, 52}, {117, 10}, {15, 0}, {120, 7}, {93, 14}, {12, 59}, {39, 8}, {14, 0}, {47, 9}, {31, 50}
};
// unk_4FA80C: the messages of the music
const uint16 kMusic[9] = { 1198, 1199, 1202, 1203, 1203, 1203, 1206, 1207, 1208 };

// a chain of pieces: the pieces in the order they were put, the end of the chain and its kind
struct Chain {
	int _count = 0;
	int _type = 0;
	int _x = 0;
	int _y = 0;
	int _list[kPieces] = {0};
};

struct PuzzleState {
	// gameGlobals 3920 to 3924, 4196 to 4204 (the right chain) and 3992, 4172 to 4184 (the left one)
	Chain _chains[2];
	AniObject *_animal = nullptr;
	// the ticks since the end
	int _timer = 0;
	// the picture of the piece in the hand
	int _held = 0;
};

PuzzleState s_state;

int pieceOfPicture(int id) {
	for (int i = 0; i < kPieces; i++) {
		if (kPictures[i] == id)
			return i;
	}

	return kPieces;
}

bool isLastPiece(const Chain &chain, int id) {
	return chain._count && pieceOfPicture(id) == chain._list[chain._count - 1];
}

// Scene0286_undoPiece (41F9F0): the last piece of the chain goes back into the strip
void undoPiece(Game &game, int which) {
	Chain &chain = s_state._chains[which];

	if (!chain._count)
		return;

	const int piece = chain._list[chain._count - 1];
	PictureObject *picture = game._scene->pictureById(kPictures[piece], 0);

	// crash guard: the original takes the picture without a test
	if (picture)
		picture->setPos(-1000, -1000);

	game._statusBar->_inventory->addItem(kItems[piece], true);

	if (--chain._count) {
		const int(*own)[2] = which ? kOffsetA : kOffsetB;
		const int(*other)[2] = which ? kOffsetB : kOffsetA;

		chain._type = kEnds[piece][0];
		chain._x -= other[piece][0] - own[piece][0];
		chain._y -= other[piece][1] - own[piece][1];
	} else if (which) {
		chain._x = 146;
		chain._y = 410;
		chain._type = 7;
	} else {
		chain._x = 483;
		chain._y = 349;
		chain._type = 3;
	}

	chain._list[chain._count] = 0;
}

void handleQueueEnd(Game &game) {
	if (s_state._chains[0]._count + s_state._chains[1]._count < kPieces && !s_state._timer) {
		s_state._timer = 26;
		Ani::startAnim(s_state._animal, kMovementSleep, 0);
		game._shuffler->enable(false, 0);
		sendGlobal(game, 1173);
	}
}

void tickEnd(Game &game) {
	Globals &globals = game._globals;

	if (s_state._chains[0]._count + s_state._chains[1]._count == 17) {
		globals._returnStage = kStageReward;
		globals._nextStage = kStageFace;
		globals._selector = 7;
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

void handleTick(Game &game) {
	Chain &right = s_state._chains[0];
	Chain &left = s_state._chains[1];

	game._shuffler->tick();

	int timer;

	if (right._count + left._count == kPieces
			&& (left._y - right._y) * (left._y - right._y) + (left._x - right._x) * (left._x - right._x) < 100) {
		queueCopy(game.sceneById(kScene), s_state._animal, kQueueDone);
		game._shuffler->enable(false, 0);
		sendGlobal(game, 1169);
		right._count++;
		s_state._timer = 2;
		timer = 2;
	} else {
		timer = s_state._timer;

		if (timer)
			s_state._timer = ++timer;
	}

	if (timer == 50)
		tickEnd(game);

	game._statusBar->tick(0);
}

// the piece in the hand is put on the end of the chain when it is near
bool tryPlace(Game &game, int which, int piece, PictureObject *picture) {
	Chain &chain = s_state._chains[which];
	const int(*own)[2] = which ? kOffsetA : kOffsetB;
	const int(*other)[2] = which ? kOffsetB : kOffsetA;
	const int dx = chain._x - (own[piece][0] + static_cast<int>(picture->_x));
	const int dy = chain._y - (static_cast<int>(picture->_y) + own[piece][1]);

	if (dx * dx + dy * dy >= 16 || chain._type != kEnds[piece][0])
		return false;

	sendGlobal(game, 461);

	const int sound = randomNumber() % 6;

	game._shuffler->enable(false, 24);
	sendGlobal(game, 1356 + sound);

	const int x = chain._x - own[piece][0];
	const int y = chain._y - own[piece][1];

	chain._type = kEnds[piece][1];
	chain._x += other[piece][0] - own[piece][0];
	chain._y += other[piece][1] - own[piece][1];
	chain._list[chain._count++] = piece;
	game._statusBar->_inventory->dropHeld(true);
	s_state._held = 0;
	picture->setPos(x, y);
	picture->_z = 100;

	return true;
}

void handleClick(Game &game, Message *message, bool taken) {
	game._scene->clickHit(g_ngi->_sceneRect.left + message->_x, g_ngi->_sceneRect.top + message->_y);

	if (taken)
		return;

	PictureObject *held = game._statusBar->_inventory->held();

	if (!held) {
		s_state._held = 0;

		return;
	}

	s_state._held = static_cast<int16>(held->_id);

	if (!s_state._held)
		return;

	const int piece = pieceOfPicture(s_state._held);
	PictureObject *picture = game._scene->pictureById(s_state._held, 0);

	// crash guard: the original takes the piece and the picture without a test
	if (piece == kPieces || !picture)
		return;

	if (!tryPlace(game, 0, piece, picture))
		tryPlace(game, 1, piece, picture);
}

void handleCursor(Game &game) {
	game._frame->scrollUpdate(0, 0);

	if (game._statusBar->_inventory->held()) {
		game.setCursor(Barmalei::kCursorNone);

		return;
	}

	const int x = game._mouse.x + g_ngi->_sceneRect.left;
	const int y = game._mouse.y + g_ngi->_sceneRect.top;
	const uint id = static_cast<uint16>(game._scene->hitTest(x, y, nullptr));

	if (id == kRulesHit || id == kHintHit || id == kHelpButton) {
		game.setCursor(Barmalei::kCursorHand);
	} else if (id >= kFirstPicture && id <= kLastPicture) {
		// the original sets an invalid cursor for a piece that is not at the end: the cursor stays
		if (isLastPiece(s_state._chains[0], id) || isLastPiece(s_state._chains[1], id))
			game.setCursor(Barmalei::kCursorHand);
	} else {
		game.setCursor(Barmalei::kCursorPointer);
	}
}

void handleObjectClick(Game &game, Message *message) {
	const int id = static_cast<uint16>(message->_parentId);

	if (id == 151) {
		Message stage(0, 2000, 0, 0, 0, 1, 0, 0, 0);

		game._handler(game, &stage);
	} else if (id == kRulesHit) {
		if (!s_state._timer)
			showHelpPage(game, 6, 0);
	} else if (id == kHintHit && !s_state._timer) {
		showHelpPage(game, 21, 1);
	}

	if (game._statusBar->_inventory->held())
		return;

	if (isLastPiece(s_state._chains[0], id))
		undoPiece(game, 0);
	else if (isLastPiece(s_state._chains[1], id))
		undoPiece(game, 1);
}

// the message 111111: the piece that is in the hand when the pointer is over the strip goes back
void handleStrip(Game &game) {
	Inventory *inventory = game._statusBar->_inventory.get();

	if (!inventory->cursor())
		return;

	if (inventory->held())
		s_state._held = static_cast<int16>(inventory->held()->_id);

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
		if (!message->_z)
			game.setWaitCursor();
		break;

	case 2103:
		handleObjectClick(game, message);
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

	case 111126:
		if (!s_state._timer)
			showHelpPage(game, 6, 0);
		break;

	default:
		break;
	}
}

// Scene0286_init (41FBD0)
void init(Game &game) {
	Scene *scene = game._scene;

	game.setCursor(Barmalei::kCursorPointer);
	scene->reset();
	game._hero = nullptr;
	game._handler = handler;
	scene->update(0);
	scene->update(0);

	SoundList *list = game._sound.list(867);

	if (list)
		game._sound._lists.push_back(list);

	if (game._sound.list(kScene) && !game._sound._lists.empty())
		game._sound._music = game._sound._lists.back()->byId(kMusicId);

	game._shuffler.reset(new MusicShuffler(game));
	game._shuffler->setTable(kMusic, ARRAYSIZE(kMusic));
	game._shuffler->enable(true, 0);

	AniObject *back = scene->aniById(kBackAni, 0);

	// crash guard: the original takes the animation without a test
	if (back) {
		Ani::setStaticsAt(back, 400, 485, kMovementBack, 0);
		back->_z = 300;
		Ani::startAnimEx(back, kMovementBack, 0);
	}

	s_state._animal = scene->aniById(kAnimalAni, 0);
	queueCopy(scene, s_state._animal, kQueueIntro);

	PictureObject *frame = scene->pictureById(kFrame, 0);

	if (frame)
		frame->setPos(90, 400);

	Inventory *inventory = game._statusBar->_inventory.get();

	inventory->dropHeld(false);
	game._statusBar->setup(261, 1, 100, 261, 261, 0, 0, 0, 0);
	inventory->hideAllIcons();
	inventory->setPage(1);
	inventory->resetPage();
	inventory->setCarryFlag(true);
	inventory->setScrollFlag(false);

	for (int i = 0; i < kPieces; i++) {
		PictureObject *picture = scene->pictureById(kPictures[i], 0);

		if (picture) {
			picture->setPos(-1000, -1000);
			picture->_z = 50;
		}
	}

	s_state._chains[0] = Chain();
	s_state._chains[1] = Chain();

	bool taken[kPieces] = {false};

	for (int count = 0; count < kPieces;) {
		const int slot = randomNumber() % kPieces;

		if (!taken[slot]) {
			inventory->addItem(kItems[slot], false);
			taken[slot] = true;
			count++;
		}
	}

	s_state._chains[0]._x = 483;
	s_state._chains[0]._y = 349;
	s_state._chains[0]._type = 3;
	s_state._chains[1]._x = 146;
	s_state._chains[1]._y = 410;
	s_state._chains[1]._type = 7;
	s_state._held = 0;
	s_state._timer = 0;
	game._frame->init(true);
	game._frame->setMargins(200, 200, 300, 300);
	game._frame->setLocked(true);
}

} // End of anonymous namespace

// Scene0286 (stage 42): the two chains of pieces
void registerScene0286(Game &game) {
	game.registerStage(kStage, init);
}

} // End of namespace Halge

} // End of namespace NGI
