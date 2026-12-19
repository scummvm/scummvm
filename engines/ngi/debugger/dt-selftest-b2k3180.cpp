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
#include "ngi/adv/barmalei2000/boy.h"
#include "ngi/adv/barmalei2000/inventory.h"
#include "ngi/adv/barmalei2000/stagetools.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {
namespace DT {

namespace {

using namespace Barmalei2000;
using namespace B2k;

// Scene3180_init (428530): what the init builds
void testInit(Game &game, Check &check) {
	Barmalei::Scene *scene = game._scene;

	check.expect(scene && scene->_sceneId == 3180, "the scene 3180 runs");
	check.expect(game._handler && game._handler != Game::globalHandler, "the stage has its handler");
	check.expect(game._hero == scene->aniById(3181, 0) && game._hero, "the hero is the animation 3181");
	check.expect(game._entryQueue != nullptr, "the entry queue is kept");

	const uint16 heroMovements[] = { 318, 322, 1257, 2960, 3499, 4474, 4414, 813, 1000, 2057 };

	for (uint i = 0; i < ARRAYSIZE(heroMovements); i++)
		check.expect(game._hero->getMovement(heroMovements[i]) != nullptr, "the hero has the movement", heroMovements[i]);

	Barmalei2000::StatusBar *bar = game._statusBar.get();

	check.expect(bar->_iconIds[0] == 1030 && bar->_counts[0] == 6 && bar->_ticks == 100, "status bar icons", bar->_iconIds[0], bar->_counts[0]);
	check.expect(bar->_goalId == 1821, "status bar goal", bar->_goalId);
	check.expect(game._parrot.hoverOffset() == 60 && game._parrot.rightLimit() == 300 && game._parrot.leftLimit() == -200, "limits of the parrot", game._parrot.hoverOffset(), game._parrot.rightLimit());
	check.expect(game._parrot.rightEdgeFree() == 0 && game._parrot.leftEdgeFree() == 1, "edges of the parrot");
	check.expect(g_ngi->_scrollSpeed == 4, "scroll step", g_ngi->_scrollSpeed);
	check.expect(scene->aniById(3221, 0) && scene->aniById(3222, 0), "the animations 3221 and 3222");
}

// the walk of the click on the ground and the click on the rope
void testClicks(Game &game, Check &check) {
	AniObject *hero = game._hero;
	const int width = Barmalei::backgroundWidth(game._scene);
	const int xs[] = { 100, 160, 200 };

	for (uint i = 0; i < ARRAYSIZE(xs); i++) {
		const int y = 350;

		calmHero(game, 320, 330, 77);

		const int hit = static_cast<uint16>(game._scene->clickHit(xs[i], y));

		if (hit == 3193 || hit == 2018 || hit == 3181)
			continue;

		int target = xs[i];

		if (target < 150)
			target = -280;

		uint16 cycle[2] = { static_cast<uint16>(target <= 320 ? 321 : 319), 0 };
		MessageQueue *expected = Barmalei::Ani::makeRunQueue(hero, target, y, 1, cycle, target <= 320 ? 16461 : 77, 0, 0, -1, -1, false);

		send(game, 0, 1001, xs[i], y, 0);

		MessageQueue *queue = heroQueue(game);

		check.expect(queue != nullptr, "the click makes a walk queue", i);
		check.expect(sameQueues(queue, expected), "the walk queue is the computed one", i, target);
		delete expected;
	}

	(void)width;

	// the click on the rope walks to the foot of the rope and ends with the message 130
	calmHero(game, 300, 330, 77);
	send(game, 3193, 2103, 0, 0, 0);

	MessageQueue *queue = heroQueue(game);

	check.expect(queue != nullptr, "the click on the rope makes a queue");

	if (queue) {
		Command *last = queue->getCommandByIndex(queue->getCount() - 1);

		check.expect(last->_cmd == 17 && last->_messageNum == 130 && last->_z == 5, "the queue ends with the message 130", last->_messageNum, last->_z);
	}

	check.expect(game._cursors.current() == Barmalei::kCursorTime, "the hourglass after the click on the rope", game._cursors.current());

	calmHero(game, 100, 330, 77);
	send(game, 0, 2100, 0, 0, 0);
	send(game, 0, 1001, 250, 350, 0);
	check.expect(heroQueue(game) == nullptr, "no walk without input");
	send(game, 0, 2100, 0, 0, 1);
}

// the exits, the scroll and the movement ends
void testMessages(Game &game, Check &check) {
	Barmalei2000::Inventory *inventory = game._statusBar->_inventory.get();
	Barmalei::Scene *scene = game._scene;

	game._exitCode = -1;
	game._advancePending = false;
	send(game, 0, 130, 0, 0, 57);
	check.expect(game._exitCode == 1 && game._advancePending, "the message 130 with 57 leaves with 1", game._exitCode);
	game._advancePending = false;
	send(game, 0, 130, 0, 0, 5);
	check.expect(game._exitCode == 4 && game._advancePending, "the message 130 leaves with 4", game._exitCode);
	game._advancePending = false;

	calmHero(game, 700, 330, 77);
	send(game, 0, 2001, 0, 0, 0);
	check.expect(static_cast<int>(scene->_x) == 4, "scroll right", static_cast<int>(scene->_x));
	calmHero(game, 100, 330, 16461);
	send(game, 0, 2001, 0, 0, 0);
	check.expect(static_cast<int>(scene->_x) == -8, "scroll left", static_cast<int>(scene->_x));

	game._exitCode = -1;
	calmHero(game, -60, 330, 16461);
	send(game, 0, 1008, 0, 0, 0);
	check.expect(game._exitCode == 1 && game._advancePending, "the exit at the left", game._exitCode);
	game._advancePending = false;

	inventory->setItemState(19, 0);
	send(game, 3181, 1012, 0, 0, 3880);
	check.expect(inventory->itemState(19) == 1, "the movement 3880 gives the item 19", inventory->itemState(19));
	inventory->setItemState(19, 0);
	send(game, 3181, 1012, 0, 0, 3883);
	check.expect(inventory->itemState(19) == 1, "the movement 3883 gives the item 19", inventory->itemState(19));

	if (scene->aniById(560, 0)) {
		send(game, 560, 2004, 0, 0, 0);
		send(game, 560, 2004, 0, 0, 3);
		send(game, 560, 2004, 0, 0, 4);
		send(game, 560, 2004, 0, 0, 5);
		check.expect(game._parrot.ani() == scene->aniById(560, 0), "the parrot starts");
	}
}

} // End of anonymous namespace

bool selfTestB2k3180(const Common::String &tool) {
	if (tool != "b2k3180" && !tool.hasPrefix("b2k3180play"))
		return false;

	Game *game = activeGame();
	Check check(tool.c_str());

	if (!game) {
		debug("DT %s FAILED the game does not run", tool.c_str());

		return true;
	}

	game->_exitCode = 1;
	game->advance(8);
	debug("DT b2k3180 entered: stage %d scene %d exit %d", game->_stage, game->_scene ? game->_scene->_sceneId : -1, game->_exitCode);

	if (!game->_scene || game->_scene->_sceneId != 3180) {
		debug("DT %s FAILED the stage 8 does not run", tool.c_str());

		return true;
	}

	if (tool.hasPrefix("b2k3180play")) {
		static const PlayClick clicks[] = {
			{ 200, 300, 350 }, { 400, 600, 350 }, { 600, 200, 350 }
		};

		runTicks(*game, tool.size() > 11 ? atoi(tool.c_str() + 11) : 600, "b2k3180play", clicks, ARRAYSIZE(clicks));
		debug("DT %s checks %u failed %u", tool.c_str(), check._cases, check._failed);

		return true;
	}

	testInit(*game, check);
	testClicks(*game, check);
	testMessages(*game, check);
	debug("DT %s checks %u failed %u", tool.c_str(), check._cases, check._failed);

	return true;
}

} // namespace DT
} // namespace NGI
