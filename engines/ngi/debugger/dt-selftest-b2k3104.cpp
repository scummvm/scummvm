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
#include "ngi/adv/barmalei2000/boy.h"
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
void enter(Game &game, int exitCode, bool parrot, int progress) {
	game._exitCode = exitCode;
	game._parrotPresent = parrot;
	game._progressFlags = progress;
	game._advancePending = false;
	game.advance(19);
}

// Scene3104_init (453850)
void testInit(Game &game, Check &check) {
	enter(game, 3, true, 0);

	Barmalei::Scene *scene = game._scene;

	check.expect(scene && scene->_sceneId == 3104, "the scene 3104 runs");
	check.expect(game._handler && game._handler != Game::globalHandler, "the stage has its handler");
	check.expect(game._hero == scene->aniById(430, 0) && game._hero, "the hero is the animation 430");
	check.expect(scene->aniById(560, 0) != nullptr, "the parrot joins the scene");
	check.expect(game._parrot.rightLimit() == 500 && game._parrot.leftLimit() == -200, "limits of the parrot", game._parrot.leftLimit(), game._parrot.rightLimit());
	check.expect(game._parrot.leftEdgeFree() == 1 && game._parrot.rightEdgeFree() == 0 && game._parrot.hoverOffset() == 60, "edges and hover of the parrot");
	check.expect(g_ngi->_scrollSpeed == 4, "scroll step", g_ngi->_scrollSpeed);
	check.expect(game._cursors.current() == Barmalei::kCursorTime, "the hourglass until the entry queue ends", game._cursors.current());
	check.expect(liveQueues(2756) >= 1 && liveQueues(4453) >= 1 && liveQueues(3114) >= 1 && liveQueues(3220) >= 1, "the entry queues", liveQueues(2756), liveQueues(4453));
	check.expect(scene->aniById(3115, 0)->_shadowsOn == 0 && scene->aniById(3108, 0)->_shadowsOn == 0 && scene->aniById(3107, 0)->_shadowsOn == 0, "the figures cast no shadows");

	// the shaman has been freed: the other entry queue and no 3114
	enter(game, 3, true, 0x10);
	check.expect(liveQueues(2757) >= 1 && liveQueues(4453) == 0 && liveQueues(3114) == 0, "the freed shaman", liveQueues(2757), liveQueues(3114));
	enter(game, 3, false, 0);
	check.expect(liveQueues(4453) == 0 && liveQueues(2757) == 0, "no parrot, no parrot queue");
}

void testMessages(Game &game, Check &check) {
	Barmalei2000::Inventory *inventory = game._statusBar->_inventory.get();

	enter(game, 3, true, 0);
	calmHero(game, 300, 350, 77);

	// 2100 and 2103
	send(game, 0, 2100, 0, 0, 0);
	check.expect(game._cursors.current() == Barmalei::kCursorTime, "2100 with 0 shows the hourglass");
	send(game, 0, 2100, 0, 0, 1);
	sendRecorded(game, 151, 2103, 0, 0, 0);
	check.expect(g_postedCount == 1 && g_posted[0]._cmd == 2000, "2103 of 151 posts 2000", g_postedCount);

	// 2103 of the figure 3115: its queue 3120 (once, the animation is busy then)
	AniObject *figure = game._scene->aniById(3115, 0);

	figure->_flags &= ~1;
	send(game, 3115, 2103, 0, 0, 0);
	check.expect(liveQueues(3120) == 1, "2103 of 3115 plays 3120", liveQueues(3120));

	// 2103 of the picture 4427: the item 13, once
	inventory->setItemState(13, 0);
	send(game, 4427, 2103, 0, 0, 0);
	check.expect(inventory->itemState(13) != 0, "2103 of 4427 gives the item 13", inventory->itemState(13));

	// 1012 of the hero: 3880 and 3883 give the item 19, 319 starts 4452 once the view is far right
	inventory->setItemState(19, 0);
	send(game, 430, 1012, 0, 0, 3883);
	check.expect(inventory->itemState(19) == 1, "1012 with 3883 gives the item 19", inventory->itemState(19));
	g_ngi->_sceneRect.left = 100;
	send(game, 430, 1012, 0, 0, 319);
	check.expect(liveQueues(4452) == 0, "1012 with 319 and the view near the left does nothing", liveQueues(4452));
	g_ngi->_sceneRect.left = 200;
	send(game, 430, 1012, 0, 0, 319);
	check.expect(liveQueues(4452) == 1, "1012 with 319 plays 4452", liveQueues(4452));
	send(game, 430, 1012, 0, 0, 319);
	check.expect(liveQueues(4452) == 1, "1012 with 319 plays 4452 once", liveQueues(4452));
	game._progressFlags = 0;
	send(game, 3107, 1012, 0, 0, 112);
	check.expect((game._progressFlags & 0x10) != 0, "1012 of the shaman with 112 frees it", game._progressFlags);

	// the parrot messages
	sendRecorded(game, 560, 2004, 0, 0, 3);
	check.expect(g_postedCount == 1 && g_posted[0]._cmd == 1012 && g_posted[0]._z == 1048, "2004 with 3 posts 1012", g_postedCount);
	send(game, 560, 2004, 0, 0, 0);
	check.expect(game._parrot.speechFlags() == 2, "2004 with 0 chooses the lines", game._parrot.speechCount(), game._parrot.speechFlags());
	game._parrot.release();
	send(game, 560, 2004, 0, 0, 8);
	send(game, 560, 2004, 0, 0, 7);

	// 1008: the exit direction 1 leaves by the exit 3
	game._exitCode = -1;
	game._keepMusic = false;
	game._advancePending = false;
	calmHero(game, 300, 300, 77);
	send(game, 0, 1008, 0, 0, 0);
	check.expect(!game._advancePending, "no exit inside the scene");
	calmHero(game, -80, 300, 16461);
	send(game, 0, 1008, 0, 0, 0);
	check.expect(game._advancePending && game._exitCode == 3 && game._keepMusic, "the left edge leaves by the exit 3", game._exitCode);
	game._advancePending = false;

	// the view follows the hero
	enter(game, 3, false, 0);
	calmHero(game, 700, 300, 77);
	g_ngi->_sceneRect.left = 0;
	g_ngi->_sceneRect.right = 799;
	send(game, 0, 2001, 0, 0, 0);
	check.expect(game._scene->_x == g_ngi->_scrollSpeed, "the scene scrolls right", static_cast<int>(game._scene->_x));
	calmHero(game, 100, 300, 16461);
	g_ngi->_sceneRect.left = 600;
	g_ngi->_sceneRect.right = 1399;
	send(game, 0, 2001, 0, 0, 0);
	check.expect(game._scene->_x == -8, "the scene scrolls left", static_cast<int>(game._scene->_x));
}

void testClicks(Game &game, Check &check) {
	int px = 0;
	int py = 0;

	enter(game, 3, false, 0);
	calmHero(game, 300, 350, 77);
	send(game, 0, 1001, 600, 350, 0);
	check.expect(game._hero->_messageQueueId != 0, "a click walks", game._hero->_messageQueueId);

	// a click at the left edge walks and sends the parrot away: the input goes off
	enter(game, 3, true, 0);
	calmHero(game, 300, 350, 77);
	send(game, 0, 2100, 0, 0, 1);
	send(game, 0, 1001, 50, 350, 0);
	check.expect(game._cursors.current() == Barmalei::kCursorTime && liveQueues(0x1166) == 1, "a click at the left edge sends the parrot away", game._cursors.current(), liveQueues(0x1166));

	enter(game, 3, true, 0x10);
	calmHero(game, 300, 350, 77);
	send(game, 0, 2100, 0, 0, 1);
	send(game, 0, 1001, 50, 350, 0);
	check.expect(liveQueues(0x1167) == 1, "the other queue with the shaman freed", liveQueues(0x1167));

	// no walk without input
	enter(game, 3, false, 0);
	calmHero(game, 700, 350, 16461);
	send(game, 0, 2100, 0, 0, 0);
	send(game, 0, 1001, 600, 350, 0);
	check.expect(game._hero->_messageQueueId == 0, "no walk without input");

	// the head of the shaman: nothing before the hero has seen it, the gesture after
	send(game, 0, 2100, 0, 0, 1);
	if (findHitInScene(game, 3108, px, py)) {
		calmHero(game, 700, 350, 16461);
		send(game, 0, 1001, px, py, 0);
		check.expect(game._hero->_messageQueueId == 0, "the click on the head does nothing at first");
	} else {
		debug("DT b2k3104 no hit of the shaman head in the scene");
	}
}

} // namespace

bool selfTestB2k3104(const Common::String &tool) {
	if (!tool.hasPrefix("b2k3104"))
		return false;

	Game *game = activeGame();
	Check check(tool.c_str());

	if (!game || !game->_scene || game->_scene->_sceneId != 3104) {
		debug("DT %s FAILED the stage 19 does not run", tool.c_str());

		return true;
	}

	if (tool.hasPrefix("b2k3104play")) {
		const PlayClick clicks[] = { { 120, 600, 430 }, { 260, 300, 400 }, { 400, 700, 300 }, { 520, 150, 420 } };

		runTicks(*game, tool.size() > 11 ? atoi(tool.c_str() + 11) : 600, "b2k3104", clicks, ARRAYSIZE(clicks));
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
