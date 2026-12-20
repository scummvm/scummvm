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
	kScene = 337,
	kStage = 43,
	kMusicId = 1115,
	kHelpButton = 909,
	kRulesHit = 1329,
	kHintHit = 1332,
	kFirstBoard = 342,
	kLastBoard = 344,
	kStageGame = 48,
	kStageFace = 54,
	kStageReward = 52,
	kStageOwlMenu = 55
};

// unk_4FA8FC: the messages of the music
const uint16 kMusic[9] = { 1209, 1214, 1163, 1169, 1170, 1174, 1175, 1177, 1178 };

struct BoardState {
	// the ticks of the end (gameGlobals 4768)
	int _timer = 0;
	// the last round was won (4764)
	bool _won = false;
};

BoardState s_state;

void placePicture(Game &game, int id, int x, int y, int z = -1) {
	PictureObject *picture = game._scene->pictureById(id, 0);

	// crash guard: the original takes the picture without a test
	if (!picture)
		return;

	picture->setPos(x, y);

	if (z != -1)
		picture->_z = z;
}

// the message 2103 on one of the boards: the next round of the stage 48 follows
void takeBoard(Game &game) {
	Globals &globals = game._globals;

	sendGlobal(game, 464);

	const int board = globals._rounds == 0 ? 342 : globals._rounds == 1 ? 343 : 344;

	// the original takes the board of the round 3 without a test
	if (globals._rounds <= 2)
		placePicture(game, board, -1000, -1000);

	globals._nextStage = kStageGame;
	game._loadScreenOverride = 1;
	game._keepMusic = true;
	game._help->removeAll();
	game.sceneEnd();
}

void handleTick(Game &game) {
	game._statusBar->tick(0);
	game._shuffler->tick();

	int timer = s_state._timer;

	if (timer)
		timer = ++s_state._timer;

	if (s_state._won) {
		switch (timer) {
		case 1:
		case 7:
		case 13:
		case 19:
			sendGlobal(game, 1098);
			break;

		case 25:
			sendGlobal(game, 1178);
			break;

		default:
			break;
		}
	}

	if (s_state._timer != 57)
		return;

	Globals &globals = game._globals;

	if (s_state._won) {
		game.playMovie("Flc-t3", false, false);
		globals._returnStage = kStageReward;
		globals._nextStage = kStageFace;
		globals._selector = 8;
	} else {
		globals._returnStage = kStage;
		globals._nextStage = kStageFace;
		globals._selector = 13;
		globals._rounds = 0;
	}

	game._help->removeAll();
	game.sceneEnd();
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
		showHelpPage(game, 8, 0);
	else if (id == kHintHit)
		showHelpPage(game, 23, 1);
}

void handleCursor(Game &game) {
	const int x = game._mouse.x + g_ngi->_sceneRect.left;
	const int y = game._mouse.y + g_ngi->_sceneRect.top;
	const uint id = static_cast<uint16>(game._scene->hitTest(x, y, nullptr));
	const bool hand = id == kRulesHit || id == kHintHit || id == kHelpButton || (id >= kFirstBoard && id <= kLastBoard);

	game.setCursor(hand ? Barmalei::kCursorHand : Barmalei::kCursorPointer);
	game._frame->scrollUpdate(0, 0);
}

void handler(Game &game, Message *message) {
	Game::globalHandler(game, message);

	const bool taken = game._statusBar->_inventory->handleMessage(message);

	switch (message->_cmd) {
	case 130:
		game._globals._rounds = 0;

		if (!s_state._timer)
			s_state._timer = 34;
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

	case 2103: {
		const int id = static_cast<uint16>(message->_parentId);

		if (id >= kFirstBoard && id <= kLastBoard)
			takeBoard(game);
		break;
	}

	case 111112:
		game._help->removeAll();
		game._globals._nextStage = kStageOwlMenu;
		game._loadScreenOverride = 1;
		game._globals._returnStage = kStage;
		game.sceneEnd();
		game._globals._rounds = 0;

		if (!s_state._timer)
			s_state._timer = 34;
		break;

	case 111126:
		showHelpPage(game, 8, 0);
		break;

	default:
		break;
	}
}

// Scene0337_init (421AE0)
void init(Game &game) {
	game.setCursor(Barmalei::kCursorPointer);
	game._scene->reset();
	game._hero = game._scene->aniById(2, 0);
	game._handler = handler;

	SoundList *list = game._sound.list(867);

	if (list)
		game._sound._lists.push_back(list);

	if (game._sound.enabled() && !game._sound._lists.empty())
		game._sound._music = game._sound._lists.back()->byId(kMusicId);

	game._shuffler.reset(new MusicShuffler(game));
	game._shuffler->setTable(kMusic, ARRAYSIZE(kMusic));
	game._shuffler->enable(true, 0);
	placePicture(game, 342, 554, 364, 99);
	placePicture(game, 343, 545, 395, 100);
	placePicture(game, 344, 500, 416, 101);
	s_state._timer = 0;
	s_state._won = false;

	switch (game._globals._rounds) {
	case 0:
		placePicture(game, 338, 312, 214);
		break;

	case 1:
		placePicture(game, 338, -1000, -1000);
		placePicture(game, 339, 312, 214);
		placePicture(game, 342, -1000, -1000);
		break;

	case 2:
		placePicture(game, 339, -1000, -1000);
		placePicture(game, 340, 298, 214);
		placePicture(game, 342, -1000, -1000);
		placePicture(game, 343, -1000, -1000);
		break;

	case 3:
		placePicture(game, 340, -1000, -1000);
		placePicture(game, 341, 275, 214);
		placePicture(game, 344, -1000, -1000);
		placePicture(game, 343, -1000, -1000);
		placePicture(game, 342, -1000, -1000);
		placePicture(game, 1293, 0, 0, 2);
		s_state._won = true;
		s_state._timer = 1;
		game._globals._rounds = 0;
		break;

	default:
		break;
	}

	game._scene->update(0);
	game._scene->update(0);

	Inventory *inventory = game._statusBar->_inventory.get();

	game._statusBar->setup(261, 1, 100, 261, 261, 0, 0, 0, 0);
	inventory->hideAllIcons();
	inventory->setPage(1);
	inventory->resetPage();
	game._frame->init(true);
	game._frame->setMargins(200, 200, 300, 300);
	game._frame->setLocked(true);
}

} // End of anonymous namespace

// Scene0337 (stage 43): the board that grows with every round
void registerScene0337(Game &game) {
	game.registerStage(kStage, init);
}

} // End of namespace Halge

} // End of namespace NGI
