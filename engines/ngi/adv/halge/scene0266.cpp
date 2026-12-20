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
#include "ngi/adv/halge/inventory.h"
#include "ngi/adv/halge/scenes.h"
#include "ngi/adv/halge/statusbar.h"
#include "ngi/adv/halge/tools.h"

namespace NGI {

namespace Halge {

namespace {

// the objects of the map and the stage each leads to
struct MapExit {
	int _id;
	int _stage;
};

const MapExit kMapExits[] = {
	{269, 52}, {270, 34}, {271, 41}, {272, 35}, {273, 42}, {274, 36}, {275, 43}, {276, 37},
	{277, 44}, {278, 38}, {279, 45}, {280, 39}, {281, 46}, {282, 40}, {283, 47}
};

// Scene0266_handleMessage (41CFF0): the click in the corner of the map opens the stage 54
void handleClick(Game &game, Message *message) {
	const int x = g_ngi->_sceneRect.left + message->_x;
	const int y = g_ngi->_sceneRect.top + message->_y;

	if (x < 10 && y < 10) {
		game._globals._nextStage = 54;
		game._globals._selector = 11;
		game._globals._returnStage = 32;
		game._loadScreenOverride = 1;
		game.sceneEnd();
	}

	game._scene->clickHit(x, y);
	dropHeldAfterClick(game);
}

// the cursor over the map: the edges that scroll, else the pointer
void handleTick(Game &game) {
	if (!game._active)
		return;

	const int x = game._mouse.x + g_ngi->_sceneRect.left;
	const int y = game._mouse.y + g_ngi->_sceneRect.top;

	game.setCursor(edgeCursor(game, x, y));
}

// the message 2103 of an object of the map: the stage of the tower
void handleObject(Game &game, Message *message) {
	Globals &globals = game._globals;
	const int before = globals._nextStage;
	const int id = static_cast<uint16>(message->_parentId);

	for (uint i = 0; i < ARRAYSIZE(kMapExits); i++) {
		if (kMapExits[i]._id == id)
			globals._nextStage = kMapExits[i]._stage;
	}

	if (before != globals._nextStage) {
		game._loadScreenOverride = 2;
		game.sceneEnd();
	}
}

void handler(Game &game, Message *message) {
	Game::globalHandler(game, message);

	switch (message->_cmd) {
	case 1001:
		handleClick(game, message);
		break;

	case 1008:
		handleTick(game);
		break;

	case 2100:
		if (!message->_z)
			game.setWaitCursor();
		break;

	case 2103:
		handleObject(game, message);
		break;

	default:
		break;
	}
}

// Scene0266_init (41D480)
void init(Game &game) {
	game._globals._nextStage = 0;
	game._scene->reset();
	game._handler = handler;
	game.setCursor(Barmalei::kCursorPointer);
	game.showCursor(true);
	game._scene->update(0);
	game._scene->update(0);
	game._statusBar->_inventory->hideAllIcons();
	game._statusBar->_inventory->setPage(1);
	game._hero = nullptr;
}

} // End of anonymous namespace

// Scene0266 (stage 32): the map of the towers
void registerScene0266(Game &game) {
	game.registerStage(32, init);
}

} // End of namespace Halge

} // End of namespace NGI
