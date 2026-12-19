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

// Scene2860_init (40B6D0): what the init builds
void testInit(Game &game, Check &check) {
	Barmalei::Scene *scene = game._scene;

	check.expect(scene && scene->_sceneId == 2860, "the scene 2860 runs");
	check.expect(game._handler && game._handler != Game::globalHandler, "the stage has its handler");
	check.expect(game._hero == scene->aniById(2863, 0) && game._hero, "the hero is the animation 2863");
	check.expect(game._entryQueue != nullptr, "the entry queue is kept");

	const uint16 heroMovements[] = { 318, 322, 253, 4358, 4364, 4365, 2811, 2809, 2812, 2813 };

	for (uint i = 0; i < ARRAYSIZE(heroMovements); i++)
		check.expect(game._hero->getMovement(heroMovements[i]) != nullptr, "the hero has the movement", heroMovements[i]);

	Movement *walk = game._hero->getMovement(318);

	check.expect(walk && walk->_prevStatic && static_cast<uint16>(walk->_prevStatic->_id) == 16461, "the movement 318 starts at 16461");

	Barmalei2000::StatusBar *bar = game._statusBar.get();

	check.expect(bar->_iconIds[0] == 1021 && bar->_counts[0] == 6 && bar->_ticks == 100, "status bar icons", bar->_iconIds[0], bar->_counts[0]);
	check.expect(bar->_goalId == 1821, "status bar goal", bar->_goalId);
	check.expect(stageVars()._ambientCount == 6 && stageVars()._ambientIds && stageVars()._ambientIds[0] == 4581 && stageVars()._ambientIds[5] == 4828, "ambient messages", stageVars()._ambientCount);

	const uint16 noShadow[] = { 3459, 3460, 4272, 4273 };

	for (uint i = 0; i < ARRAYSIZE(noShadow); i++)
		check.expect(scene->aniById(noShadow[i], 0) && scene->aniById(noShadow[i], 0)->_shadowsOn == 0, "no shadow", noShadow[i]);

	check.expect(scene->pictureById(game._statusBar->_inventory->itemPictureId(3), 1) != nullptr || game._statusBar->_inventory->itemState(3), "the picture of the item 3 is in the scene");
}

// the walk of the click on the ground and on the exits
void testClicks(Game &game, Check &check) {
	AniObject *hero = game._hero;
	const int width = Barmalei::backgroundWidth(game._scene);
	const int xs[] = { 200, 500, 700 };

	for (uint i = 0; i < ARRAYSIZE(xs); i++) {
		const int y = 350;

		calmHero(game, 100, 330, 77);

		const int hit = static_cast<uint16>(game._scene->clickHit(xs[i], y));

		if (hit == 2861 || hit == 2865 || hit == 2866 || hit == 2870 || hit == 3079 || hit == 151)
			continue;

		int target = xs[i];

		if (target > width - 160)
			target = width - 260;

		if (target < 160)
			target = 200;

		uint16 cycle[2] = { static_cast<uint16>(target <= 100 ? 321 : 319), 0 };
		MessageQueue *expected = Barmalei::Ani::makeRunQueue(hero, target, y, 1, cycle, target <= 100 ? 16461 : 77, 0, 0, -1, -1, false);

		send(game, 0, 1001, xs[i], y, 0);

		MessageQueue *queue = heroQueue(game);

		check.expect(queue != nullptr, "the click makes a walk queue", i);
		check.expect(sameQueues(queue, expected), "the walk queue is the computed one", i, target);
		delete expected;
	}

	// a click on an exit walks to the side and ends with the message 130
	const int exits[] = { 2861, 2865, 2866 };

	for (uint i = 0; i < ARRAYSIZE(exits); i++) {
		int px = 0;
		int py = 0;

		if (!findHit(game, exits[i], px, py))
			continue;

		calmHero(game, 400, 330, 77);
		send(game, 0, 1001, px, py, 0);

		MessageQueue *queue = heroQueue(game);

		check.expect(queue != nullptr, "the click on the exit makes a queue", exits[i]);

		if (queue) {
			Command *last = queue->getCommandByIndex(queue->getCount() - 1);

			check.expect(last->_cmd == 17 && last->_messageNum == 130 && last->_z == exits[i], "the queue ends with the message 130", last->_messageNum, last->_z);
			check.expect(last->_x == (px >= 400 ? 640 : 160), "the exit side", last->_x, px);
		}
	}

	calmHero(game, 100, 330, 77);
	send(game, 0, 2100, 0, 0, 0);
	send(game, 0, 1001, 500, 350, 0);
	check.expect(heroQueue(game) == nullptr, "no walk without input");
	check.expect(game._cursors.current() == Barmalei::kCursorTime, "the hourglass without input", game._cursors.current());
	send(game, 0, 2100, 0, 0, 1);
}

// the messages 130 of the exits, the picture and the items
void testMessages(Game &game, Check &check) {
	Barmalei2000::Inventory *inventory = game._statusBar->_inventory.get();
	int px = 0;
	int py = 0;

	// the cursor over the exit
	if (findHit(game, 2861, px, py)) {
		game._mouse = Common::Point(px, py);
		send(game, 0, 1008, 0, 0, 0);
		check.expect(game._cursors.current() == Barmalei::kCursorDown, "the cursor over an exit", game._cursors.current());
	}

	// the exit at the right
	game._exitCode = -1;
	game._advancePending = false;
	send(game, 2863, 130, 640, 330, 2861);
	check.expect(game._exitCode == 0 && game._advancePending, "the exit at the right", game._exitCode);
	game._advancePending = false;

	// the first exit at the left starts the cutscene, the second one leaves
	send(game, 2863, 130, 160, 330, 2865);

	const bool first = game._exitCode == 17 && !game._advancePending;

	game._advancePending = false;
	send(game, 2863, 130, 160, 330, 2865);
	check.expect(first || (game._exitCode == 2 && game._advancePending), "the exit at the left", game._exitCode);
	game._advancePending = false;

	// the picture 2870 gives the item 2
	inventory->setItemState(2, 0);

	if (findHit(game, 2870, px, py)) {
		send(game, 2870, 2103, 0, 0, 0);
		check.expect(inventory->itemState(2) == 1, "the picture 2870 gives the item 2", inventory->itemState(2));
		check.expect(!findHit(game, 2870, px, py), "the picture 2870 has left", 0);
	}

	// the message 284 gives the item 3
	inventory->setItemState(3, 0);
	send(game, 2863, 284, 0, 0, 0);
	check.expect(inventory->itemState(3) == 1, "the message 284 gives the item 3", inventory->itemState(3));
}

} // End of anonymous namespace

bool selfTestB2k2860(const Common::String &tool) {
	if (tool != "b2k2860" && !tool.hasPrefix("b2k2860play"))
		return false;

	Game *game = activeGame();
	Check check(tool.c_str());

	if (!game) {
		debug("DT %s FAILED the game does not run", tool.c_str());

		return true;
	}

	game->_exitCode = 1;
	game->advance(7);
	debug("DT b2k2860 entered: stage %d scene %d exit %d", game->_stage, game->_scene ? game->_scene->_sceneId : -1, game->_exitCode);

	if (!game->_scene || game->_scene->_sceneId != 2860) {
		debug("DT %s FAILED the stage 7 does not run", tool.c_str());

		return true;
	}

	if (tool.hasPrefix("b2k2860play")) {
		static const PlayClick clicks[] = {
			{ 200, 300, 350 }, { 400, 600, 350 }, { 600, 200, 350 }
		};

		runTicks(*game, tool.size() > 11 ? atoi(tool.c_str() + 11) : 600, "b2k2860play", clicks, ARRAYSIZE(clicks));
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
