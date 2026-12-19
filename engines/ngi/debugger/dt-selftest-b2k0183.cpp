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

#include "ngi/debugger/dt-internal.h"
#include "ngi/debugger/dt-b2kcheck.h"
#include "ngi/adv/barmalei2000/inventory.h"
#include "ngi/adv/barmalei2000/stagetools.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {
namespace DT {

namespace {

using namespace Barmalei2000;
using namespace B2k;

// the view of the scene 183 is 800 by 480 at the height top
void setView(int top) {
	g_ngi->_sceneRect = Common::Rect(0, top, 799, top + 479);
}

// Scene0183_init (423880): what the init builds
void testInit(Game &game, Check &check) {
	Barmalei::Scene *scene = game._scene;

	check.expect(scene && scene->_sceneId == 183, "the scene 183 runs");
	check.expect(game._handler && game._handler != Game::globalHandler, "the stage has its handler");
	check.expect(game._hero == scene->aniById(184, 0) && game._hero, "the hero is the animation 184");
	check.expect(scene->aniById(560, 0) != nullptr, "the parrot is in the scene");
	check.expect(game._entryQueue != nullptr, "the entry queue is kept");

	const uint16 heroMovements[] = { 318, 322, 213, 1257, 2960, 3499, 4474, 4414, 813, 1000, 2057 };

	for (uint i = 0; i < ARRAYSIZE(heroMovements); i++)
		check.expect(game._hero->getMovement(heroMovements[i]) != nullptr, "the hero has the movement", heroMovements[i]);

	check.expect(game._hero->getStatic(814) && game._hero->getStatic(182) && game._hero->getStatic(17194), "the statics of the trip");

	Movement *back = game._hero->getMovement(813);

	check.expect(back && back->_prevStatic && static_cast<uint16>(back->_prevStatic->_id) == 77, "the movement 813 starts at 77");

	AniObject *boat = scene->aniById(185, 0);

	check.expect(boat && boat->getMovement(1766) && boat->getMovement(1067) && boat->getMovement(1842), "the movements of the animation 185");

	Barmalei2000::StatusBar *bar = game._statusBar.get();

	check.expect(bar->_iconIds[0] == 1030 && bar->_counts[0] == 6 && bar->_ticks == 100, "status bar icons", bar->_iconIds[0], bar->_counts[0]);
	check.expect(bar->_goalId == 1821, "status bar goal", bar->_goalId);
	check.expect(game._parrot.hoverOffset() == 60 && game._parrot.rightLimit() == 300 && game._parrot.leftLimit() == 200, "limits of the parrot", game._parrot.hoverOffset(), game._parrot.rightLimit());
	check.expect(game._parrot.rightEdgeFree() == 0 && game._parrot.leftEdgeFree() == 1, "edges of the parrot");
	check.expect(g_ngi->_scrollSpeed == 4, "scroll step", g_ngi->_scrollSpeed);
	check.expect(game._statusBar->_inventory->itemState(1) == 2, "the item 1 is spent after the exit 0", game._statusBar->_inventory->itemState(1));

	AniObject *rope = scene->aniById(2763, 0);

	check.expect(rope && static_cast<int>(rope->_z) == 100, "the rope 2763 is placed", rope ? static_cast<int>(rope->_z) : -1);
	check.expect(game._cursors.current() == Barmalei::kCursorTime, "the hourglass at the start", game._cursors.current());
}

// Scene0183_buildGroundWalkQueue (421770): the walk of the hero on the ground
void testWalk(Game &game, Check &check) {
	AniObject *hero = game._hero;

	setView(1100);

	struct Case {
		int _heroX;
		int _staticsId;
		int _clickX;
		int _target;
		int _cycle;
		int _end;
	} cases[] = {
		{ 300, 77, 100, 80, 321, 16461 },
		{ 300, 77, 200, 200, 321, 16461 },
		{ 100, 16461, 250, 250, 319, 77 },
		{ 100, 77, 320, 320, 319, 77 }
	};

	for (uint i = 0; i < ARRAYSIZE(cases); i++) {
		const Case &c = cases[i];
		const int y = 1550;

		calmHero(game, c._heroX, 1600, c._staticsId);
		setView(1100);

		const int hit = static_cast<uint16>(game._scene->clickHit(c._clickX, y));

		if (hit == 560 || hit == 184 || hit == 2773 || hit == 2794 || hit == 4718 || hit == 2018)
			continue;

		uint16 cycle[2] = { static_cast<uint16>(c._cycle), 0 };
		MessageQueue *expected = Barmalei::Ani::makeRunQueue(hero, c._target, y, 1, cycle, c._end, 0, 0, -1, -1, false);

		send(game, 0, 1001, c._clickX, y - 1100, 0);

		MessageQueue *queue = heroQueue(game);

		check.expect(queue != nullptr, "the click makes a walk queue", i);
		check.expect(sameQueues(queue, expected), "the walk queue goes to the computed point", i, c._target);
		delete expected;
	}

	// a click right of the rope walks to the foot of the rope
	calmHero(game, 100, 1600, 16461);
	setView(1100);
	send(game, 0, 1001, 650, 450, 0);

	MessageQueue *queue = heroQueue(game);

	check.expect(queue != nullptr, "the click right of the rope makes a queue");

	if (queue) {
		bool toFoot = false;

		for (uint i = 0; i < queue->getCount(); i++) {
			Command *command = queue->getCommandByIndex(i);

			if (command->_cmd == 5 || command->_cmd == 6 || command->_cmd == 17) {
				if (command->_x == 447 && command->_y == 1585)
					toFoot = true;
			}
		}

		check.expect(toFoot, "the walk goes to the foot of the rope");
	}

	// with the input off nothing happens, the held item is dropped
	calmHero(game, 100, 1600, 16461);
	send(game, 0, 2100, 0, 0, 0);
	send(game, 0, 1001, 200, 450, 0);
	check.expect(heroQueue(game) == nullptr, "no walk without input");
	check.expect(game._cursors.current() == Barmalei::kCursorTime, "the hourglass without input", game._cursors.current());
}

// the exit of the scene, the cursor and the scroll on the rope (message 1008)
void testTick(Game &game, Check &check) {
	Barmalei::Scene *scene = game._scene;

	setView(0);
	game._exitCode = -1;
	game._advancePending = false;
	game._keepMusic = false;
	calmHero(game, -60, 300, 16461);
	send(game, 0, 1008, 0, 0, 0);
	check.expect(game._exitCode == 0 && game._keepMusic && game._advancePending, "the exit at the left", game._exitCode, game._keepMusic);
	game._advancePending = false;
	game._exitCode = -1;

	calmHero(game, -60, 1600, 16461);
	send(game, 0, 1008, 0, 0, 0);
	check.expect(game._exitCode == -1 && !game._advancePending, "no exit on the ground", game._exitCode);

	// the view follows the hero down the rope
	setView(300);
	scene->_y = 0;
	calmHero(game, 500, 1000 - 1, 77);
	setView(300);
	game._hero->setPos(500, 600);
	send(game, 0, 1008, 0, 0, 0);
	check.expect(static_cast<int>(scene->_y) == 12, "the view goes down", static_cast<int>(scene->_y));
	game._hero->setPos(500, 400);
	scene->_y = 0;
	send(game, 0, 1008, 0, 0, 0);
	check.expect(static_cast<int>(scene->_y) == -12, "the view goes up", static_cast<int>(scene->_y));
	scene->_y = 0;
	game._hero->setPos(500, 540);
	send(game, 0, 1008, 0, 0, 0);
	check.expect(static_cast<int>(scene->_y) == 0, "the view stays near the hero", static_cast<int>(scene->_y));

	// on the rope the cursor shows where the view goes
	send(game, 184, 2004, 0, 0, 0);
	setView(300);

	struct Mouse {
		int _x;
		int _y;
		int _cursor;
	} mice[] = {
		{ 600, 30, Barmalei::kCursorUp },
		{ 600, 240, Barmalei::kCursorPointer },
		{ 600, 400, Barmalei::kCursorDown },
		{ 100, 40, Barmalei::kCursorLeft }
	};

	for (uint i = 0; i < ARRAYSIZE(mice); i++) {
		game._mouse = Common::Point(mice[i]._x, mice[i]._y);
		game._hero->setPos(500, 560);
		send(game, 0, 1008, 0, 0, 0);
		check.expect(game._cursors.current() == mice[i]._cursor, "the cursor on the rope", i, game._cursors.current());
	}

	send(game, 184, 2004, 0, 0, 1);
}

// the movement ends of the hero: the items, the music
void testMovementEnd(Game &game, Check &check) {
	Barmalei2000::Inventory *inventory = game._statusBar->_inventory.get();

	inventory->setItemState(19, 0);
	send(game, 184, 1012, 0, 0, 3880);
	check.expect(inventory->itemState(19) == 1, "the movement 3880 gives the item 19", inventory->itemState(19));
	inventory->setItemState(19, 0);
	send(game, 184, 1012, 0, 0, 3883);
	check.expect(inventory->itemState(19) == 1, "the movement 3883 gives the item 19", inventory->itemState(19));
	inventory->setItemState(7, 0);
	send(game, 184, 1012, 0, 0, 2909);
	check.expect(inventory->itemState(7) == 1, "the movement 2909 gives the item 7", inventory->itemState(7));
	send(game, 184, 1012, 0, 0, 2909);
	check.expect(inventory->itemState(7) == 1, "the movement 2909 keeps the item 7", inventory->itemState(7));
	inventory->setItemState(7, 0);
	send(game, 184, 1012, 0, 0, 2910);
	check.expect(inventory->itemState(7) == 1, "the movement 2910 gives the item 7", inventory->itemState(7));
	send(game, 184, 1012, 0, 0, 2911);
	check.expect(inventory->itemState(7) == 2, "the movement 2911 spends the item 7", inventory->itemState(7));
}

// the messages of the parrot and the click on the rope
void testParrot(Game &game, Check &check) {
	AniObject *parrot = game._scene->aniById(560, 0);

	stageVars()._houseVariant = 0;
	setView(0);
	send(game, 560, 2004, 0, 0, 0);
	check.expect(game._parrot.rightLimit() == 300, "the parrot starts with the limit 300", game._parrot.rightLimit());
	check.expect(game._parrot.leftEdgeFree() == 1, "the left edge is free");
	check.expect(stageVars()._parrotX == -1 && stageVars()._parrotY == -1, "the saved place of the parrot is cleared");
	send(game, 560, 2004, 0, 0, 3);
	send(game, 560, 2004, 0, 0, 4);
	send(game, 560, 2004, 0, 0, 5);
	check.expect(parrot != nullptr, "the parrot is there");

	// the click on the rope 2773 walks to the foot and sends the parrot and the hero away
	setView(1100);
	calmHero(game, 300, 1600, 77);
	setView(1100);
	send(game, 2773, 2103, 0, 0, 0);

	MessageQueue *queue = heroQueue(game);

	check.expect(queue != nullptr, "the click on the rope makes a queue");

	if (queue) {
		Command *last = queue->getCommandByIndex(queue->getCount() - 1);

		check.expect(last->_cmd == 17 && last->_messageNum == 130 && last->_z == 5, "the queue ends with the message 130", last->_messageNum, last->_z);
	}

	check.expect(game._cursors.current() == Barmalei::kCursorTime, "the hourglass after the click on the rope", game._cursors.current());
}

} // End of anonymous namespace

bool selfTestB2k0183(const Common::String &tool) {
	if (tool != "b2k0183" && !tool.hasPrefix("b2k0183play"))
		return false;

	Game *game = activeGame();
	Check check(tool.c_str());

	if (!game) {
		debug("DT %s FAILED the game does not run", tool.c_str());

		return true;
	}

	game->_exitCode = 0;
	game->advance(3);
	debug("DT b2k0183 entered: stage %d scene %d exit %d", game->_stage, game->_scene ? game->_scene->_sceneId : -1, game->_exitCode);

	if (!game->_scene || game->_scene->_sceneId != 183) {
		debug("DT %s FAILED the stage 3 does not run", tool.c_str());

		return true;
	}

	if (tool.hasPrefix("b2k0183play")) {
		static const PlayClick clicks[] = {
			{ 200, 300, 250 }, { 400, 650, 250 }, { 700, 100, 300 }
		};

		runTicks(*game, tool.size() > 11 ? atoi(tool.c_str() + 11) : 600, "b2k0183play", clicks, ARRAYSIZE(clicks));
		debug("DT %s checks %u failed %u", tool.c_str(), check._cases, check._failed);

		return true;
	}

	testInit(*game, check);
	testWalk(*game, check);
	testTick(*game, check);
	testMovementEnd(*game, check);
	testParrot(*game, check);
	debug("DT %s checks %u failed %u", tool.c_str(), check._cases, check._failed);

	return true;
}

} // namespace DT
} // namespace NGI
