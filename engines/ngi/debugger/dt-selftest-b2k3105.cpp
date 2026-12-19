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
	game.advance(20);
}

// the timers of the lions: they exist and run
int runningTimers(Game &game, int aniId, int limit) {
	int count = 0;

	for (uint i = 0; i < game._timedCommands.size(); i++) {
		TimedCommand *timer = game._timedCommands[i];

		if (timer->_message && timer->_message->_cmd == 2102 && (timer->_message->_parentId & 0xFFFF) == aniId && timer->_trigger == 1008 && timer->_limit == limit && timer->_running)
			count++;
	}

	return count;
}

// Scene3105_init (451330)
void testInit(Game &game, Check &check) {
	stageVars()._parrotX = -1;
	stageVars()._parrotY = -1;
	enter(game, 0, true, 0);

	Barmalei::Scene *scene = game._scene;

	check.expect(scene && scene->_sceneId == 3105, "the scene 3105 runs");
	check.expect(game._handler && game._handler != Game::globalHandler, "the stage has its handler");
	check.expect(game._hero == scene->aniById(430, 0) && game._hero, "the hero is the animation 430");
	check.expect(scene->aniById(560, 0) != nullptr, "the parrot joins the scene");
	check.expect(runningTimers(game, 3119, 18) == 1 && runningTimers(game, 3130, 37) == 1, "the timers of the lions run", runningTimers(game, 3119, 18), runningTimers(game, 3130, 37));
	check.expect(game._parrot.rightLimit() == 1000 && game._parrot.leftLimit() == 400, "limits of the parrot", game._parrot.leftLimit(), game._parrot.rightLimit());
	check.expect(game._parrot.rightEdgeFree() == 1 && game._parrot.leftEdgeFree() == 0 && game._parrot.hoverOffset() == 60, "edges and hover of the parrot");
	check.expect(game._cursors.current() == Barmalei::kCursorTime, "the hourglass until the entry queue ends", game._cursors.current());
	check.expect(scene->aniById(3129, 0)->_shadowsOn == 0 && scene->aniById(3121, 0)->_shadowsOn == 0, "the figures cast no shadows");

	// the stage has been entered before (by the test start): 2758 plays and not 4456, the lions wait
	check.expect(liveQueues(4456) == 0 && liveQueues(2758) >= 1, "the entry", liveQueues(4456), liveQueues(2758));
	check.expect(liveQueues(2759) >= 1, "the parrot comes with the hero", liveQueues(2759));

	// without the parrot it stands where it was left, the lions that are done do not come
	stageVars()._parrotX = 700;
	stageVars()._parrotY = 330;
	enter(game, 0, false, 0x28);
	check.expect(liveQueues(2759) == 0 && liveQueues(3134) == 0 && liveQueues(3122) == 0, "no lion queues when both are freed", liveQueues(3134), liveQueues(3122));

	AniObject *parrot = game._scene->aniById(560, 0);

	check.expect(parrot->pivotX() == 700 && parrot->pivotY() == 330, "the parrot stands where it was left", parrot->pivotX(), parrot->pivotY());
}

void testMessages(Game &game, Check &check) {
	Barmalei2000::Inventory *inventory = game._statusBar->_inventory.get();

	enter(game, 0, true, 0);
	calmHero(game, 300, 350, 77);

	send(game, 0, 2100, 0, 0, 0);
	check.expect(game._cursors.current() == Barmalei::kCursorTime, "2100 with 0 shows the hourglass");
	send(game, 0, 2100, 0, 0, 1);
	sendRecorded(game, 151, 2103, 0, 0, 0);
	check.expect(g_postedCount == 1 && g_posted[0]._cmd == 2000, "2103 of 151 posts 2000", g_postedCount);

	// 1012: the lions set the progress bits, the hero gives the item 19
	game._progressFlags = 0;
	send(game, 3119, 1012, 0, 0, 112);
	check.expect(game._progressFlags == 8, "1012 of the lion with 112", game._progressFlags);
	send(game, 3130, 1012, 0, 0, 112);
	check.expect(game._progressFlags == 0x28, "1012 of the lioness with 112", game._progressFlags);
	send(game, 3119, 1012, 0, 0, 111);
	inventory->setItemState(19, 0);
	send(game, 430, 1012, 0, 0, 3880);
	check.expect(inventory->itemState(19) == 1, "1012 with 3880 gives the item 19", inventory->itemState(19));

	// 1012 of the parrot with 2958 keeps where it stands
	AniObject *parrot = game._scene->aniById(560, 0);

	Barmalei::Ani::setStaticsAt(parrot, 640, 310, 2958, 0);
	send(game, 560, 1012, 0, 0, 2958);
	check.expect(stageVars()._parrotX == parrot->pivotX() && stageVars()._parrotY == parrot->pivotY(), "1012 of the parrot with 2958 keeps the place", stageVars()._parrotX, stageVars()._parrotY);

	// the parrot messages
	sendRecorded(game, 560, 2004, 0, 0, 3);
	check.expect(g_postedCount == 1 && g_posted[0]._cmd == 1012 && g_posted[0]._z == 1049, "2004 with 3 posts 1012 with 1049", g_postedCount);
	send(game, 560, 2004, 0, 0, 0);
	check.expect(game._parrot.followDistance() == 80 && game._parrot.speechFlags() == 2, "2004 with 0 starts the parrot", game._parrot.followDistance(), game._parrot.speechFlags());
	game._parrot.release();
	Barmalei::Ani::setStaticsAt(parrot, 500, 310, 2958, 0);
	send(game, 560, 2004, 0, 0, 6);
	Barmalei::Ani::setStaticsAt(parrot, 800, 310, 2958, 0);
	send(game, 560, 2004, 0, 0, 6);

	// the hero's 2004: with 143 the gesture, else the walk to the parrot when it is away
	enter(game, 0, false, 0);
	calmHero(game, 300, 350, 77);
	stageVars()._parrotX = 700;
	stageVars()._parrotY = 330;
	send(game, 430, 2004, 0, 0, 5);
	check.expect(liveQueues(2970) == 1, "2004 of the hero with the parrot away plays 2970", liveQueues(2970));

	// 285 of the hero ends a movement: the one with 2960 puts the parrot at the hero
	enter(game, 0, false, 0);
	calmHero(game, 300, 350, 77);
	send(game, 430, 285, 0, 0, 0);
	check.expect(liveQueues(2971) == 0, "285 without the movement 2960 plays no 2971", liveQueues(2971));

	// 1008: the exit direction 2 leaves by the exit 0
	game._exitCode = -1;
	game._keepMusic = false;
	game._advancePending = false;
	calmHero(game, 3000, 300, 77);
	send(game, 0, 1008, 0, 0, 0);
	check.expect(game._advancePending && game._exitCode == 0 && game._keepMusic, "the right edge leaves by the exit 0", game._exitCode);
	game._advancePending = false;
}

// the timers of the lions (message 2102)
void testTimers(Game &game, Check &check) {
	enter(game, 0, true, 0);
	calmHero(game, 300, 350, 77);

	AniObject *lion = game._scene->aniById(3119, 0);

	// the lion needs the statics 2163 and no busy state
	Barmalei::Ani::moveToStatic(lion, 2163);
	lion->_flags &= ~1;

	int made = 0;

	for (int i = 0; i < 40; i++)
		sendRecorded(game, 3119, 2102, 0, 0, 0);
	made = liveQueues(3127) + liveQueues(3126) + liveQueues(3128);
	check.expect(made >= 1, "the timer of the lion plays a queue", made);

	AniObject *lioness = game._scene->aniById(3130, 0);

	Barmalei::Ani::moveToStatic(lioness, 2163);
	lioness->_flags &= ~1;
	for (int i = 0; i < 40; i++)
		sendRecorded(game, 3130, 2102, 0, 0, 0);
	made = liveQueues(3137) + liveQueues(3136);
	check.expect(made >= 1, "the timer of the lioness plays a queue", made);
}

void testClicks(Game &game, Check &check) {
	int px = 0;
	int py = 0;

	enter(game, 0, true, 0);
	calmHero(game, 300, 350, 77);
	send(game, 0, 1001, 600, 350, 0);
	check.expect(game._hero->_messageQueueId != 0, "a click walks", game._hero->_messageQueueId);

	// no walk without input
	calmHero(game, 700, 350, 16461);
	send(game, 0, 2100, 0, 0, 0);
	send(game, 0, 1001, 600, 350, 0);
	check.expect(game._hero->_messageQueueId == 0, "no walk without input");
	send(game, 0, 2100, 0, 0, 1);

	// the click on the lioness with no item in hand makes no walk
	if (findHitInScene(game, 3129, px, py)) {
		calmHero(game, 300, 350, 77);
		send(game, 0, 1001, px, py, 0);
		check.expect(game._hero->_messageQueueId == 0, "the click on the lioness does not walk", game._hero->_messageQueueId);
	} else {
		debug("DT b2k3105 no hit of the lioness 3129 in the scene");
	}

	// the parrot that is away at its place: the hero is sent to it
	enter(game, 0, false, 0);
	calmHero(game, 300, 350, 77);

	AniObject *parrot = game._scene->aniById(560, 0);

	parrot->_flags &= ~1;
	Barmalei::Ani::setStaticsAt(parrot, 700, 330, 2977, 0);
	stageVars()._parrotX = 700;
	stageVars()._parrotY = 330;
	if (findHitInScene(game, 560, px, py)) {
		send(game, 0, 1001, px, py, 0);
		check.expect(game._hero->_messageQueueId != 0, "the click on the parrot away sends the hero", game._hero->_messageQueueId);
	} else {
		debug("DT b2k3105 no hit of the parrot in the scene");
	}

	// with the parrot with the hero the click does nothing
	game._parrotPresent = true;
	calmHero(game, 300, 350, 77);
	if (findHitInScene(game, 560, px, py)) {
		send(game, 0, 1001, px, py, 0);
		check.expect(game._hero->_messageQueueId == 0, "the click on the parrot with the hero does nothing", game._hero->_messageQueueId);
	}
}

} // namespace

bool selfTestB2k3105(const Common::String &tool) {
	if (!tool.hasPrefix("b2k3105"))
		return false;

	Game *game = activeGame();
	Check check(tool.c_str());

	if (!game || !game->_scene || game->_scene->_sceneId != 3105) {
		debug("DT %s FAILED the stage 20 does not run", tool.c_str());

		return true;
	}

	if (tool.hasPrefix("b2k3105play")) {
		const PlayClick clicks[] = { { 120, 600, 430 }, { 260, 300, 400 }, { 400, 700, 300 }, { 520, 150, 420 } };

		runTicks(*game, tool.size() > 11 ? atoi(tool.c_str() + 11) : 600, "b2k3105", clicks, ARRAYSIZE(clicks));
		check.expect(game->_scene != nullptr, "the stage runs");
		check.report();

		return true;
	}

	testInit(*game, check);
	testMessages(*game, check);
	testTimers(*game, check);
	testClicks(*game, check);
	check.report();

	return true;
}

} // namespace DT
} // namespace NGI
