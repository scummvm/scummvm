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
void enter(Game &game, int exitCode, bool parrot, int progress) {
	game._exitCode = exitCode;
	game._parrotPresent = parrot;
	game._progressFlags = progress;
	game._advancePending = false;
	game.advance(21);
}

// Scene3106_init (44F020)
void testInit(Game &game, Check &check) {
	enter(game, 1, true, 0);

	Barmalei::Scene *scene = game._scene;

	check.expect(scene && scene->_sceneId == 3106, "the scene 3106 runs");
	check.expect(game._handler && game._handler != Game::globalHandler, "the stage has its handler");
	check.expect(game._hero == scene->aniById(3149, 0) && game._hero, "the hero is the animation 3149");
	check.expect(scene->aniById(560, 0) != nullptr, "the parrot joins the scene");
	check.expect(g_ngi->_scrollSpeed == 4, "scroll step", g_ngi->_scrollSpeed);
	check.expect(game._parrot.rightLimit() == 1700 && game._parrot.leftLimit() == 0, "limits of the parrot", game._parrot.leftLimit(), game._parrot.rightLimit());
	check.expect(game._parrot.rightEdgeFree() == 1 && game._parrot.leftEdgeFree() == 0 && game._parrot.hoverOffset() == 60, "edges and hover of the parrot");
	check.expect(game._cursors.current() == Barmalei::kCursorTime, "the hourglass until the entry queue ends", game._cursors.current());
	check.expect(liveQueues(2758) == 1 && liveQueues(2759) >= 1 && liveQueues(3158) == 1, "the entry from the way", liveQueues(2758), liveQueues(3158));
	check.expect(scene->aniById(3157, 0)->_shadowsOn == 0 && scene->aniById(3195, 0)->_shadowsOn == 420, "the shadows of the lion and of the object", scene->aniById(3157, 0)->_shadowsOn, scene->aniById(3195, 0)->_shadowsOn);

	// the lion with 8: 3159; with 0x10: 3165; with 0x20: 3160 and the helper hint takes the bit 4 off
	enter(game, 2, true, 8);
	check.expect(liveQueues(3173) == 1 && liveQueues(3159) == 1 && liveQueues(4447) >= 1, "the entry from the stage 22", liveQueues(3173), liveQueues(3159));
	enter(game, 2, false, 0x10);
	check.expect(liveQueues(3165) == 1, "the progress bit 0x10", liveQueues(3165));
	stageVars()._helperHint = true;
	enter(game, 2, false, 0x24);
	check.expect(liveQueues(3160) == 1 && !(game._progressFlags & 4), "the progress bit 0x20 takes the bit 4 off", game._progressFlags);
	stageVars()._helperHint = false;
	enter(game, 2, false, 0x24);
	check.expect((game._progressFlags & 4) != 0, "no change without the hint", game._progressFlags);

	// the item 11 not taken and the tied one spoken to: 3196 plays
	check.expect(game._scene->pictureById(4548, 0) != nullptr, "the picture of the way out");
}

void testMessages(Game &game, Check &check) {
	Barmalei2000::Inventory *inventory = game._statusBar->_inventory.get();

	enter(game, 1, true, 0);
	calmHero(game, 300, 350, 77);

	// 130: 12 leaves by the exit 1, 13 by the exit 2, 114 by the exit 1; 111 to 113 switch
	game._exitCode = -1;
	send(game, 0, 130, 0, 0, 12);
	check.expect(game._advancePending && game._exitCode == 1, "130 with 12 leaves by the exit 1", game._exitCode);
	game._advancePending = false;
	send(game, 0, 130, 0, 0, 13);
	check.expect(game._advancePending && game._exitCode == 2, "130 with 13 leaves by the exit 2", game._exitCode);
	game._advancePending = false;
	send(game, 0, 130, 0, 0, 114);
	check.expect(game._advancePending && game._exitCode == 1, "130 with 114 leaves by the exit 1", game._exitCode);
	game._advancePending = false;

	// 2100: the parrot's own value does not change the input, the others do
	send(game, 0, 2100, 0, 0, 0);
	check.expect(game._cursors.current() == Barmalei::kCursorTime, "2100 with 0 shows the hourglass");
	send(game, 0, 2100, 0, 0, 1);
	sendRecorded(game, 151, 2103, 0, 0, 0);
	check.expect(g_postedCount == 1 && g_posted[0]._cmd == 2000, "2103 of 151 posts 2000", g_postedCount);

	// 2103 of the pictures 3452 and 4436 give the items 23 and 24
	inventory->setItemState(23, 0);
	inventory->setItemState(24, 0);
	send(game, 3452, 2103, 0, 0, 0);
	check.expect(inventory->itemState(23) != 0, "2103 of 3452 gives the item 23", inventory->itemState(23));
	send(game, 4436, 2103, 0, 0, 0);
	check.expect(inventory->itemState(24) != 0, "2103 of 4436 gives the item 24", inventory->itemState(24));

	// 284 gives the item 11
	inventory->setItemState(11, 0);
	send(game, 0, 284, 0, 0, 0);
	check.expect(inventory->itemState(11) != 0, "284 gives the item 11", inventory->itemState(11));

	// 1012 of the hero with 3883 gives the item 19
	inventory->setItemState(19, 0);
	send(game, 3149, 1012, 0, 0, 3883);
	check.expect(inventory->itemState(19) == 1, "1012 with 3883 gives the item 19", inventory->itemState(19));

	// 2004 of the hero with 15: the queue 2896 with the numbers changed
	send(game, 430, 2004, 0, 0, 15);
	check.expect(liveQueues(2896) == 1, "2004 with 15 plays 2896", liveQueues(2896));
	send(game, 430, 2004, 0, 0, 16);
	check.expect(liveQueues(2897) == 1, "2004 with 16 plays 2897", liveQueues(2897));
	send(game, 430, 2004, 0, 0, 41);
	check.expect(liveQueues(3172) == 1, "2004 with 41 plays 3172", liveQueues(3172));

	// 2000 of the parrot with 177 gives its lines by the progress
	game._progressFlags = 8;
	send(game, 560, 2000, 0, 0, 177);
	check.expect(game._parrot.speechCount() == 7 && game._parrot.speechFlags() == 2, "2000 with 177 and 8 gives 7 lines", game._parrot.speechCount());
	game._progressFlags = 0;
	send(game, 560, 2000, 0, 0, 177);
	check.expect(game._parrot.speechCount() == 6, "2000 with 177 gives 6 lines", game._parrot.speechCount());

	// the parrot movements: 1037 ends the shadow, 1038 too
	AniObject *parrot = game._scene->aniById(560, 0);

	parrot->_shadowsOn = 1;
	send(game, 560, 1012, 0, 0, 1038);
	check.expect(parrot->_shadowsOn == 0, "1012 with 1038 puts the shadow off");
	send(game, 560, 1011, 0, 0, 1040);
	check.expect(parrot->_shadowsOn == 1, "1011 with 1040 puts the shadow on");
}

void testTick(Game &game, Check &check) {
	enter(game, 1, true, 0);
	calmHero(game, 300, 350, 77);

	// the exit direction 2 leaves by the exit 0
	game._exitCode = -1;
	game._advancePending = false;
	calmHero(game, 3000, 300, 77);
	send(game, 0, 1008, 0, 0, 0);
	check.expect(game._advancePending && game._exitCode == 0, "the right edge leaves by the exit 0", game._exitCode);
	game._advancePending = false;

	// the view follows the hero to the right
	enter(game, 1, false, 0);
	calmHero(game, 700, 350, 77);
	g_ngi->_sceneRect.left = 0;
	g_ngi->_sceneRect.right = 799;
	send(game, 0, 2001, 0, 0, 0);
	check.expect(game._scene->_x == g_ngi->_scrollSpeed, "the scene scrolls right", static_cast<int>(game._scene->_x));
}

void testClicks(Game &game, Check &check) {
	enter(game, 1, false, 0);
	calmHero(game, 300, 350, 77);
	send(game, 0, 1001, 600, 350, 0);
	check.expect(game._hero->_messageQueueId != 0, "a click walks", game._hero->_messageQueueId);
	calmHero(game, 700, 350, 16461);
	send(game, 0, 2100, 0, 0, 0);
	send(game, 0, 1001, 600, 350, 0);
	check.expect(game._hero->_messageQueueId == 0, "no walk without input");
	send(game, 0, 2100, 0, 0, 1);
}

} // namespace

bool selfTestB2k3106(const Common::String &tool) {
	if (!tool.hasPrefix("b2k3106"))
		return false;

	Game *game = activeGame();
	Check check(tool.c_str());

	if (!game || !game->_scene || game->_scene->_sceneId != 3106) {
		debug("DT %s FAILED the stage 21 does not run", tool.c_str());

		return true;
	}

	if (tool.hasPrefix("b2k3106play")) {
		const PlayClick clicks[] = { { 120, 600, 430 }, { 260, 300, 400 }, { 400, 700, 300 }, { 520, 150, 420 } };

		runTicks(*game, tool.size() > 11 ? atoi(tool.c_str() + 11) : 600, "b2k3106", clicks, ARRAYSIZE(clicks));
		check.expect(game->_scene != nullptr, "the stage runs");
		check.report();

		return true;
	}

	testInit(*game, check);
	testMessages(*game, check);
	testTick(*game, check);
	testClicks(*game, check);
	check.report();

	return true;
}

} // namespace DT
} // namespace NGI
