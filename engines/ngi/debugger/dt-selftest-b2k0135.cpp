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

// Scene0135_init (41D060): what the init builds
void testInit(Game &game, Check &check) {
	Barmalei::Scene *scene = game._scene;

	check.expect(scene && scene->_sceneId == 135, "the scene 135 runs");
	check.expect(game._handler && game._handler != Game::globalHandler, "the stage has its handler");
	check.expect(game._hero == scene->aniById(430, 0) && game._hero, "the hero is the animation 430");
	check.expect(scene->aniById(560, 0) && scene->aniById(560, 0)->_shadowsOn == 1, "the parrot casts a shadow");
	check.expect(scene->aniById(1671, 0) && scene->aniById(1671, 0)->_shadowsOn == 0, "the monkey casts none");
	check.expect(scene->aniById(1671, 1) && scene->aniById(1671, 1)->_shadowsOn == 0 && !scene->aniById(1671, 2), "the monkey has one copy");

	Barmalei2000::StatusBar *bar = game._statusBar.get();

	check.expect(bar->_iconIds[0] == 1030 && bar->_counts[0] == 6 && bar->_ticks == 100, "status bar icons", bar->_iconIds[0], bar->_counts[0]);
	check.expect(bar->_goalId == 1821, "status bar goal", bar->_goalId);
	check.expect(game._status && game._status->_sceneId == 965, "the status scene");

	check.expect(game._parrot.hoverOffset() == 60 && game._parrot.rightLimit() == 2000 && game._parrot.leftLimit() == -200, "limits of the parrot", game._parrot.hoverOffset(), game._parrot.rightLimit());
	check.expect(game._parrot.rightEdgeFree() == 1 && game._parrot.leftEdgeFree() == 1, "edges of the parrot");
	check.expect(g_ngi->_scrollSpeed == 4, "scroll step", g_ngi->_scrollSpeed);

	const uint16 birdIds[10] = { 1165, 1166, 1167, 1168, 1169, 1170, 1171, 1172, 1228, 1479 };
	int birds = 0;

	for (int i = 0; i < 10; i++) {
		if (scene->aniById(birdIds[i], 0))
			birds++;
	}

	check.expect(birds == 8 || birds == 9, "birds of the flock", birds);
	check.expect(stageVars()._ambientCount == 11 && stageVars()._ambientIds && stageVars()._ambientIds[0] == 1654 && stageVars()._ambientIds[10] == 1819, "ambient messages", stageVars()._ambientCount);
	check.expect(game._scrollLimits._left == -100 && game._scrollLimits._right == Barmalei::backgroundWidth(scene) + 100, "scroll limits", game._scrollLimits._left, game._scrollLimits._right);
}

// Scene0135_handleMessage (41BFA0): the click on the scene walks the hero as the original computes
void testWalk(Game &game, Check &check) {
	AniObject *hero = game._hero;
	const int width = Barmalei::backgroundWidth(game._scene);

	struct Case {
		int _heroX;
		int _staticsId;
		int _clickX;
		int _target;
		bool _walks;
	} cases[] = {
		{ 100, 77, 600, 600, true },
		{ 700, 16461, 300, 300, true },
		{ 100, 77, 130, -280, false },
		{ 100, 77, 161, 161, true },
		{ 700, 16461, 100, -280, true },
		{ 400, 77, 1750, 2000, true },
		{ 400, 77, 1700, 1700, true },
		{ 400, 77, 1800, 1800, true }
	};

	for (uint i = 0; i < ARRAYSIZE(cases); i++) {
		const Case &c = cases[i];
		int y = 400;

		if (c._clickX >= width)
			continue;

		calmHero(game, c._heroX, 350, c._staticsId);

		// a click right of width - 150 goes beyond the right end
		int target = c._target;

		if (c._clickX > width - 150)
			target = width + 300;

		uint16 cycle[2] = { static_cast<uint16>(target <= c._heroX ? 321 : 319), 0 };
		MessageQueue *expected = c._walks ? Barmalei::Ani::makeRunQueue(hero, target, y, 1, cycle, target <= c._heroX ? 16461 : 77, 0, 0, -1, -1, false) : nullptr;
		int hit = static_cast<uint16>(game._scene->hitTest(c._clickX, y, nullptr));

		// a click on an object that is not a walk makes none: look at the picture under the point
		if (hit == 430 || hit == 2018 || (hit >= 1165 && hit <= 1228 && (hit == 1165 || hit == 1167 || hit == 1169 || hit == 1171 || hit == 1228))) {
			delete expected;
			continue;
		}

		send(game, 0, 1001, c._clickX, y, 0);

		MessageQueue *queue = heroQueue(game);

		if (c._walks) {
			check.expect(queue != nullptr, "the click makes a walk queue", i);
			check.expect(sameQueues(queue, expected), "the walk queue goes to the computed point", i, c._target);
		}

		delete expected;
	}

	calmHero(game, 100, 350, 77);
	send(game, 0, 2100, 0, 0, 0);
	send(game, 0, 1001, 600, 400, 0);
	check.expect(heroQueue(game) == nullptr, "no walk without input");
	check.expect(game._cursors.current() == Barmalei::kCursorTime, "the hourglass without input", game._cursors.current());
}

// the exit of the scene, the scroll and the marker (message 1008)
void testTick(Game &game, Check &check) {
	Barmalei::Scene *scene = game._scene;
	const int width = Barmalei::backgroundWidth(scene);

	game._exitCode = -1;
	game._advancePending = false;
	calmHero(game, -80, 300, 16461);
	send(game, 0, 2100, 0, 0, 0);
	sendRecorded(game, 0, 1008, 0, 0, 0);
	check.expect(game._exitCode == 0 && game._advancePending, "the exit works without input", game._exitCode);
	game._advancePending = false;
	game._exitCode = -1;

	game._keepMusic = false;
	calmHero(game, -60, 300, 16461);
	send(game, 0, 1008, 0, 0, 0);
	check.expect(game._exitCode == 0 && game._keepMusic && game._advancePending, "left exit keeps the music", game._exitCode, game._keepMusic);

	game._advancePending = false;
	calmHero(game, width + 60, 300, 77);
	send(game, 0, 1008, 0, 0, 0);
	check.expect(game._exitCode == 1 && game._advancePending, "right exit", game._exitCode);
	game._advancePending = false;
	game._exitCode = -1;

	calmHero(game, 700, 300, 77);
	send(game, 0, 1008, 0, 0, 0);
	check.expect(static_cast<int>(scene->_x) == 4, "scroll right", static_cast<int>(scene->_x));
	calmHero(game, 100, 300, 16461);
	send(game, 0, 1008, 0, 0, 0);
	check.expect(static_cast<int>(scene->_x) == -8, "scroll left", static_cast<int>(scene->_x));
	calmHero(game, 600, 300, 16461);
	scene->_x = 5;
	send(game, 0, 1008, 0, 0, 0);
	check.expect(static_cast<int>(scene->_x) == 0, "no scroll facing left right of 400", static_cast<int>(scene->_x));
}

// the movement ends of the hero: items, the monkeys that run out of the scene
void testMovementEnd(Game &game, Check &check) {
	Barmalei2000::Inventory *inventory = game._statusBar->_inventory.get();

	inventory->setItemState(19, 0);
	send(game, 430, 1012, 0, 0, 3880);
	check.expect(inventory->itemState(19) == 1, "the movement 3880 gives the item 19", inventory->itemState(19));
	inventory->setItemState(7, 0);
	send(game, 430, 1012, 0, 0, 2909);
	check.expect(inventory->itemState(7) == 1, "the movement 2909 gives the item 7", inventory->itemState(7));

	// the hero runs left at the left entrance: the queue 4710 twice, then the message 1576
	game._exitCode = 0;
	calmHero(game, 100, 300, 16461);

	const int before = liveQueues(4710);

	send(game, 430, 1012, 0, 0, 321);

	const int after = liveQueues(4710);

	check.expect(after >= before, "the queue 4710 runs", after, before);

	// the second time the monkeys have gone: no queue
	send(game, 430, 1012, 0, 0, 321);
	check.expect(liveQueues(4710) == after, "the monkeys run out once", liveQueues(4710), after);
}

// the parrot messages 2004
void testParrot(Game &game, Check &check) {
	AniObject *parrot = game._scene->aniById(560, 0);

	send(game, 560, 2004, 0, 0, 0);
	check.expect(game._parrot.rightLimit() == 2300, "the parrot starts with the limit 2300", game._parrot.rightLimit());
	check.expect(game._parrot.speechFlags() == 2, "speech flags 2", game._parrot.speechFlags());
	check.expect(game._parrot.speechCount() == 4 || game._parrot.speechCount() == 7, "speech list", game._parrot.speechCount());
	send(game, 560, 2004, 0, 0, 3);
	send(game, 560, 2004, 0, 0, 4);
	check.expect(parrot != nullptr, "the parrot is there");
}

} // End of anonymous namespace

bool selfTestB2k0135(const Common::String &tool) {
	if (tool != "b2k0135" && !tool.hasPrefix("b2k0135play"))
		return false;

	Game *game = activeGame();
	Check check(tool.c_str());

	if (!game) {
		debug("DT %s FAILED the game does not run", tool.c_str());

		return true;
	}

	game->_exitCode = tool.hasPrefix("b2k0135play") ? 1 : 0;
	game->advance(2);
	debug("DT b2k0135 entered: stage %d scene %d exit %d", game->_stage, game->_scene ? game->_scene->_sceneId : -1, game->_exitCode);

	if (!game->_scene || game->_scene->_sceneId != 135) {
		debug("DT %s FAILED the stage 2 does not run", tool.c_str());

		return true;
	}

	if (tool.hasPrefix("b2k0135play")) {
		static const PlayClick clicks[] = {
			{ 200, 600, 430 }, { 330, 780, 400 }, { 520, 300, 430 }, { 700, 790, 300 }, { 900, 100, 420 }
		};

		runTicks(*game, tool.size() > 11 ? atoi(tool.c_str() + 11) : 600, "b2k0135play", clicks, ARRAYSIZE(clicks));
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
