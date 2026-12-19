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

#include "common/debug.h"
#include "common/str.h"

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/statics.h"
#include "ngi/debugger/dt-b2kcheck.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/barmalei/scene.h"
#include "ngi/adv/barmalei/scenetools.h"
#include "ngi/adv/barmalei2000/game.h"
#include "ngi/adv/barmalei2000/inventory.h"
#include "ngi/adv/barmalei2000/stagetools.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {
namespace DT {

namespace {

using namespace Barmalei2000;
using namespace B2k;

// the stage is entered by the exit code of the stage before it
void enter(Game &game, int exitCode, int items) {
	game._exitCode = exitCode;
	game._advancePending = false;
	game._statusBar->_inventory->setItemState(6, items & 1);
	game._statusBar->_inventory->setItemState(25, (items >> 1) & 1);
	game.advance(23);
}

// Scene2805_init (459070)
void testInit(Game &game, Check &check) {
	enter(game, 0, 0);

	Barmalei::Scene *scene = game._scene;

	check.expect(scene && scene->_sceneId == 2805, "the scene 2805 runs");
	check.expect(game._handler && game._handler != Game::globalHandler, "the stage has its handler");
	check.expect(game._hero == scene->aniById(2807, 0) && game._hero, "the hero is the animation 2807");
	check.expect(g_ngi->_scrollSpeed == 4, "scroll step", g_ngi->_scrollSpeed);
	check.expect(game._cursors.current() == Barmalei::kCursorTime, "the hourglass until the entry queue ends", game._cursors.current());

	// the parrot without the item 6: the high place
	check.expect(game._parrot.rightLimit() == 1050 && game._parrot.leftLimit() == 1000, "limits of the parrot", game._parrot.leftLimit(), game._parrot.rightLimit());
	check.expect(game._parrot.rightEdgeFree() == 1 && game._parrot.leftEdgeFree() == 0 && game._parrot.hoverOffset() == 360, "edges and hover of the parrot");
	check.expect(game._parrot.speechFlags() == 2 && game._parrot.speechCount() == 10, "the lines of the parrot", game._parrot.speechCount(), game._parrot.speechFlags());
	check.expect(game._parrot.ani() != nullptr, "the parrot is attached");

	// exit 0: 2898, exit 1: 2810, exit 2: 2899 (4644 plays with 0 and 2 and is over at once)
	check.expect(liveQueues(2898) == 1 && liveQueues(2810) == 0, "the exit 0", liveQueues(2898), liveQueues(2810));
	enter(game, 1, 1);
	check.expect(liveQueues(2810) == 1 && liveQueues(2898) == 0, "the exit 1", liveQueues(2810), liveQueues(2898));
	check.expect(game._parrot.rightLimit() == 260 && game._parrot.leftLimit() == 320 && game._parrot.rightEdgeFree() == 0, "limits of the parrot with the item 6", game._parrot.rightLimit(), game._parrot.leftLimit());
	enter(game, 2, 0);
	check.expect(liveQueues(2899) == 1 && liveQueues(2810) == 0, "the exit 2", liveQueues(2899), liveQueues(2810));

	// the picture of the item 25 stands in the wall until the item is taken
	PictureObject *picture = scene->pictureById(4649, 0);

	check.expect(picture && picture->_x == 546 && picture->_y == 327, "the picture of the item", picture ? static_cast<int>(picture->_x) : -1, picture ? static_cast<int>(picture->_y) : -1);
	enter(game, 0, 2);
	picture = game._scene->pictureById(4649, 0);
	check.expect(!picture || picture->_x == -1000, "no picture with the item taken");
}

void testMessages(Game &game, Check &check) {
	Barmalei2000::Inventory *inventory = game._statusBar->_inventory.get();

	enter(game, 0, 0);
	calmHero(game, 300, 1164, 77);

	// 130: 16 leaves by the exit 2, 17 by the exit 3, others do nothing
	game._exitCode = -1;
	send(game, 0, 130, 0, 0, 15);
	check.expect(!game._advancePending && game._exitCode == -1, "130 with 15 does nothing");
	send(game, 0, 130, 0, 0, 16);
	check.expect(game._advancePending && game._exitCode == 2, "130 with 16 leaves by the exit 2", game._exitCode);
	game._advancePending = false;
	send(game, 0, 130, 0, 0, 17);
	check.expect(game._advancePending && game._exitCode == 3, "130 with 17 leaves by the exit 3", game._exitCode);
	game._advancePending = false;

	// 2100
	send(game, 0, 2100, 0, 0, 0);
	check.expect(game._cursors.current() == Barmalei::kCursorTime, "2100 with 0 shows the hourglass");
	send(game, 0, 2100, 0, 0, 1);

	// 284 gives the item 25 and takes the picture away
	enter(game, 0, 0);
	calmHero(game, 300, 1164, 77);
	inventory->setItemState(25, 0);
	send(game, 0, 284, 0, 0, 0);
	check.expect(inventory->itemState(25) != 0, "284 gives the item 25", inventory->itemState(25));

	// 2004 of the hero with 15: the queue 2876 (2877 when the hero is turned) with the numbers
	// of the commands changed
	enter(game, 0, 0);
	calmHero(game, 300, 1164, 77);
	game._hero->_flags &= ~8;
	send(game, 2807, 2004, 0, 0, 15);
	check.expect(liveQueues(2876) == 1, "2004 with 15 plays 2876", liveQueues(2876));
	enter(game, 0, 0);
	calmHero(game, 300, 1164, 77);
	game._hero->_flags |= 8;
	send(game, 2807, 2004, 0, 0, 15);
	check.expect(liveQueues(2877) == 1, "2004 with 15 and the hero turned plays 2877", liveQueues(2877));
	send(game, 2807, 2004, 0, 0, 14);
	check.expect(liveQueues(2877) == 1 && liveQueues(2876) == 0, "2004 with 14 does nothing");
}

void testClicks(Game &game, Check &check) {
	// the hero stands on the level 2 on the ledge (398, 518): a click above it on the wall climbs up
	enter(game, 0, 0);
	calmHero(game, 450, 1164, 77);
	game._scene->_x = 0;
	g_ngi->_sceneRect.top = 0;
	send(game, 0, 2100, 0, 0, 1);
	send(game, 0, 1001, 450, 100, 0);
	check.expect(game._hero->_messageQueueId != 0, "a click above the hero on the ledge climbs", game._hero->_messageQueueId);

	// no click without input
	calmHero(game, 450, 1164, 77);
	send(game, 0, 2100, 0, 0, 0);
	send(game, 0, 1001, 450, 100, 0);
	check.expect(game._hero->_messageQueueId == 0, "no walk without input", game._hero->_messageQueueId);
	send(game, 0, 2100, 0, 0, 1);

	// the click on the niche of the level 2 walks to its point and leaves by the exit 2
	enter(game, 0, 0);
	calmHero(game, 910, 1164, 77);
	game._scene->_x = 0;
	g_ngi->_sceneRect.left = 0;
	g_ngi->_sceneRect.top = 0;
	game._exitCode = -1;
	send(game, 0, 2100, 0, 0, 1);
	send(game, 0, 1001, 930, 1164, 0);
	check.expect(game._hero->_messageQueueId != 0, "a click on the niche starts the queue", game._hero->_messageQueueId);
	runTicks(game, 300, "b2k2805");
	check.expect(game._exitCode == 2 && game._scene && game._scene->_sceneId == 2887, "a click on the niche leaves by the exit 2", game._exitCode);
}

} // namespace

bool selfTestB2k2805(const Common::String &tool) {
	if (!tool.hasPrefix("b2k2805"))
		return false;

	Game *game = activeGame();
	Check check(tool.c_str());

	if (!game || !game->_scene || game->_scene->_sceneId != 2805) {
		debug("DT %s FAILED the stage 23 does not run", tool.c_str());

		return true;
	}

	if (tool.hasPrefix("b2k2805play")) {
		const PlayClick clicks[] = { { 120, 600, 300 }, { 260, 300, 100 }, { 400, 700, 100 }, { 520, 150, 420 } };

		runTicks(*game, tool.size() > 11 ? atoi(tool.c_str() + 11) : 600, "b2k2805", clicks, ARRAYSIZE(clicks));
		check.expect(game->_scene != nullptr, "the stage runs");
		check.report();

		return true;
	}

	testInit(*game, check);
	testMessages(*game, check);
	testClicks(*game, check);
	check.report();

	return true;
}

} // namespace DT
} // namespace NGI
