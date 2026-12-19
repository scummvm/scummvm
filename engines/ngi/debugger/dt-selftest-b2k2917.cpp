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

// Scene2917_init (4080B0): what the init builds
void testInit(Game &game, Check &check) {
	Barmalei::Scene *scene = game._scene;

	check.expect(scene && scene->_sceneId == 2917, "the scene 2917 runs");
	check.expect(game._handler && game._handler != Game::globalHandler, "the stage has its handler");
	check.expect(game._hero == scene->aniById(430, 0) && game._hero, "the hero is the animation 430");
	check.expect(scene->aniById(560, 0) != nullptr, "the parrot is in the scene");
	check.expect(game._entryQueue != nullptr, "the entry queue is kept");

	Barmalei2000::StatusBar *bar = game._statusBar.get();

	check.expect(bar->_iconIds[0] == 1030 && bar->_counts[0] == 6 && bar->_ticks == 100, "status bar icons", bar->_iconIds[0], bar->_counts[0]);
	check.expect(bar->_goalId == 1821, "status bar goal", bar->_goalId);
	check.expect(game._parrot.hoverOffset() == 60 && game._parrot.rightLimit() == 600 && game._parrot.leftLimit() == -200, "limits of the parrot", game._parrot.hoverOffset(), game._parrot.rightLimit());
	check.expect(game._parrot.rightEdgeFree() == 0 && game._parrot.leftEdgeFree() == 1, "edges of the parrot");
	check.expect(game._parrot.followDistance() == 120, "follow distance", game._parrot.followDistance());
	check.expect(walkLimitRight() == 230 && walkLimitLeft() == 0, "walk limits", walkLimitRight(), walkLimitLeft());

	const uint16 shadowless[5] = { 2920, 3394, 3889, 3890, 4258 };

	for (int i = 0; i < 5; i++)
		check.expect(scene->aniById(shadowless[i], 0) && scene->aniById(shadowless[i], 0)->_shadowsOn == 0, "no shadow", shadowless[i]);

	check.expect(game._cursors.current() == Barmalei::kCursorTime, "the hourglass at the start", game._cursors.current());
}

// the click on a picture of the scene takes the item
void testPictures(Game &game, Check &check) {
	Barmalei2000::Inventory *inventory = game._statusBar->_inventory.get();

	struct Pick {
		int _picture;
		int _item;
	} picks[] = {
		{ 2919, 1 },
		{ 3909, 21 },
		{ 3908, 20 },
		{ 3492, 19 },
		{ 4259, 19 },
		{ 2961, 10 }
	};

	for (uint i = 0; i < ARRAYSIZE(picks); i++) {
		int px = 0;
		int py = 0;

		if (!findHit(game, picks[i]._picture, px, py)) {
			debug("DT b2k2917 the picture %d is not in the view", picks[i]._picture);
			continue;
		}

		calmHero(game, 100, 300, 77);
		inventory->setItemState(picks[i]._item, 0);
		send(game, 0, 1001, px, py, 0);
		check.expect(inventory->itemState(picks[i]._item) == 1, "the click takes the item", picks[i]._picture, inventory->itemState(picks[i]._item));
		check.expect(!findHit(game, picks[i]._picture, px, py), "the picture has left the view", picks[i]._picture);
	}
}

// the walk of the click on the ground
void testWalk(Game &game, Check &check) {
	AniObject *hero = game._hero;
	const int xs[] = { 200, 500, 700 };

	for (uint i = 0; i < ARRAYSIZE(xs); i++) {
		const int y = 350;

		calmHero(game, 100, 300, 77);

		const int hit = static_cast<uint16>(game._scene->clickHit(xs[i], y));

		if (hit == 2018 || hit == 430 || (hit >= 2919 && hit <= 4259))
			continue;

		MessageQueue *expected = buildWalkQueueLimited(game, false, 330, xs[i], y, 50, -1, -1, 0);

		send(game, 0, 1001, xs[i], y, 0);

		MessageQueue *queue = heroQueue(game);

		check.expect(expected == nullptr || queue != nullptr, "the click makes a walk queue", i);
		check.expect(expected == nullptr || sameQueues(queue, expected), "the walk queue is the computed one", i);
		delete expected;
		(void)hero;
	}

	calmHero(game, 100, 300, 77);
	send(game, 0, 2100, 0, 0, 0);
	send(game, 0, 1001, 500, 350, 0);
	check.expect(heroQueue(game) == nullptr, "no walk without input");
	check.expect(game._cursors.current() == Barmalei::kCursorTime, "the hourglass without input", game._cursors.current());
}

// the exit, the movement ends, the parrot
void testMessages(Game &game, Check &check) {
	Barmalei2000::Inventory *inventory = game._statusBar->_inventory.get();

	game._exitCode = -1;
	game._advancePending = false;
	calmHero(game, -60, 300, 16461);
	send(game, 0, 1008, 0, 0, 0);
	check.expect(game._exitCode == 2 && game._advancePending, "the exit at the left", game._exitCode);
	game._advancePending = false;
	game._exitCode = -1;

	inventory->setItemState(19, 0);
	send(game, 430, 1012, 0, 0, 3880);
	check.expect(inventory->itemState(19) == 1, "the movement 3880 gives the item 19", inventory->itemState(19));
	inventory->setItemState(19, 0);
	send(game, 430, 1012, 0, 0, 3883);
	check.expect(inventory->itemState(19) == 1, "the movement 3883 gives the item 19", inventory->itemState(19));
	inventory->setItemState(7, 0);
	send(game, 430, 1012, 0, 0, 2909);
	check.expect(inventory->itemState(7) == 1, "the movement 2909 gives the item 7", inventory->itemState(7));

	send(game, 560, 2004, 0, 0, 0);
	check.expect(game._parrot.speechCount() == 4 && game._parrot.speechFlags() == 2, "the parrot starts with 4 lines", game._parrot.speechCount(), game._parrot.speechFlags());
	send(game, 560, 2004, 0, 0, 3);
	send(game, 560, 2004, 0, 0, 4);
	check.expect(game._scene->aniById(560, 0) != nullptr, "the parrot is there");
}

} // End of anonymous namespace

bool selfTestB2k2917(const Common::String &tool) {
	if (tool != "b2k2917" && !tool.hasPrefix("b2k2917play"))
		return false;

	Game *game = activeGame();
	Check check(tool.c_str());

	if (!game) {
		debug("DT %s FAILED the game does not run", tool.c_str());

		return true;
	}

	game->_exitCode = 0;
	game->advance(5);
	debug("DT b2k2917 entered: stage %d scene %d exit %d", game->_stage, game->_scene ? game->_scene->_sceneId : -1, game->_exitCode);

	if (!game->_scene || game->_scene->_sceneId != 2917) {
		debug("DT %s FAILED the stage 5 does not run", tool.c_str());

		return true;
	}

	if (tool.hasPrefix("b2k2917play")) {
		static const PlayClick clicks[] = {
			{ 200, 300, 350 }, { 400, 600, 350 }, { 600, 200, 350 }
		};

		runTicks(*game, tool.size() > 11 ? atoi(tool.c_str() + 11) : 600, "b2k2917play", clicks, ARRAYSIZE(clicks));
		debug("DT %s checks %u failed %u", tool.c_str(), check._cases, check._failed);

		return true;
	}

	testInit(*game, check);
	testPictures(*game, check);
	testWalk(*game, check);
	testMessages(*game, check);
	debug("DT %s checks %u failed %u", tool.c_str(), check._cases, check._failed);

	return true;
}

} // namespace DT
} // namespace NGI
