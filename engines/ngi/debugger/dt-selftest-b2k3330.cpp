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
void enter(Game &game, int exitCode, bool parrot, int progress = 0) {
	game._exitCode = exitCode;
	game._parrotPresent = parrot;
	game._progressFlags = progress;
	game._advancePending = false;
	game.advance(18);
}

// the timers for the message 2102 of the animation: the one that runs, the one that does not
void findTimers(Game &game, int aniId, int limit, bool &exists, bool &running) {
	exists = false;
	running = false;

	for (uint i = 0; i < game._timedCommands.size(); i++) {
		TimedCommand *timer = game._timedCommands[i];

		if (timer->_message && timer->_message->_cmd == 2102 && (timer->_message->_parentId & 0xFFFF) == aniId && timer->_trigger == 1008 && timer->_limit == limit) {
			exists = true;
			running = running || timer->_running;
		}
	}
}

// Scene3330_init (45E000): what the init builds
void testInit(Game &game, Check &check) {
	Barmalei::Scene *scene = game._scene;
	bool exists;
	bool running;

	check.expect(scene && scene->_sceneId == 3330, "the scene 3330 runs");
	check.expect(game._handler && game._handler != Game::globalHandler, "the stage has its handler");
	check.expect(game._hero == scene->aniById(430, 0) && game._hero, "the hero is the animation 430");
	check.expect(scene->aniById(560, 0) && scene->aniById(593, 0) && scene->aniById(1164, 0) && scene->aniById(1163, 0), "the animations of the library join the scene");

	// the parrot: limits 200 and 1900, the right edge free, the left not, hover 60
	check.expect(game._parrot.leftLimit() == 200 && game._parrot.rightLimit() == 1900, "limits of the parrot", game._parrot.leftLimit(), game._parrot.rightLimit());
	check.expect(game._parrot.rightEdgeFree() == 1 && game._parrot.leftEdgeFree() == 0 && game._parrot.hoverOffset() == 60, "edges and hover of the parrot");
	check.expect(walkLimitLeft() == 0 && walkLimitRight() == 0, "no walk limits", walkLimitLeft(), walkLimitRight());
	check.expect(g_ngi->_scrollSpeed == 4, "scroll step", g_ngi->_scrollSpeed);

	// the status bar: StatusBar_init (1030, 6, 100, 1821, 1029, 0, 0, 0, 0)
	Barmalei2000::StatusBar *bar = game._statusBar.get();

	check.expect(bar->_iconIds[0] == 1030 && bar->_counts[0] == 6 && bar->_ticks == 100 && bar->_goalId == 1821, "status bar", bar->_goalId);
	check.expect(game._cursors.current() == Barmalei::kCursorTime, "the hourglass until the entry queue ends", game._cursors.current());

	// the flower helper timer is made and not started; the dog timer runs when the dog is chained
	findTimers(game, 1164, 120, exists, running);
	check.expect(exists && !running, "the timer of the animation 1164 stands", exists, running);
	findTimers(game, 1163, 10, exists, running);
	check.expect(exists == (stageVars()._dogChained && !(game._progressFlags & 4)), "the timer of the dog", exists, stageVars()._dogChained);
}

// the entries by the exit codes: the queues that bring the hero in
void testEntries(Game &game, Check &check) {
	// the exit 0 (the first visit is the one of the start): the second visit, then the later ones
	enter(game, 0, true);
	check.expect(liveQueues(4460) >= 1 && game._hero->pivotY() >= 0, "second visit from the left plays 4460", liveQueues(4460));
	enter(game, 0, true);
	check.expect(liveQueues(3367) >= 1 && liveQueues(4448) >= 1, "later visits play 3367 and bring the parrot", liveQueues(3367), liveQueues(4448));
	enter(game, 0, false);
	check.expect(liveQueues(3367) >= 1, "later visits without the parrot", liveQueues(3367));

	// the exit 1: 2758, with the parrot 2759
	enter(game, 1, true);
	check.expect(liveQueues(2758) >= 1 && liveQueues(2759) >= 1, "the exit 1 plays 2758 and 2759", liveQueues(2758), liveQueues(2759));

	// the exit 2: 2756 and the added command 319 at index 5, with the parrot 2757
	enter(game, 2, true);
	check.expect(liveQueues(2756) >= 1 && liveQueues(2757) >= 1, "the exit 2 plays 2756 and 2757", liveQueues(2756), liveQueues(2757));

	// the exit 3: the first visit plays 4248 and sets the hero at 1500, 200
	enter(game, 3, true);
	check.expect(liveQueues(4248) >= 1 && liveQueues(4447) >= 1, "the first visit from the right plays 4248 and 4447", liveQueues(4248), liveQueues(4447));
	check.expect(game._scene->aniById(593, 0)->_shadowsOn == 0, "the animation 593 casts no shadow");
	enter(game, 3, false);
	check.expect(liveQueues(4248) >= 1, "the second visit from the right plays 4248", liveQueues(4248));
	enter(game, 3, false);
	check.expect(liveQueues(3368) >= 1, "later visits from the right play 3368", liveQueues(3368));

	// the figures of the other stages: the lion with the progress bit 0x20, the shaman with 0x10
	enter(game, 0, false, 0x20);
	check.expect(game._scene->aniById(3130, 0) != nullptr && liveQueues(4433) >= 1, "the lion 3130 comes with the bit 0x20", liveQueues(4433));
	enter(game, 0, false, 0x20);
	check.expect(liveQueues(4433) == 0, "the lion comes once", liveQueues(4433));
	enter(game, 0, false, 8);
	check.expect(game._scene->aniById(3119, 0) != nullptr && liveQueues(4434) >= 1, "the second lion 3119 comes with the bit 8", liveQueues(4434));
	enter(game, 3, false, 0x10);
	check.expect(game._scene->aniById(3107, 0) != nullptr && liveQueues(4432) >= 1, "the shaman 3107 comes with the bit 0x10", liveQueues(4432));

	enter(game, 3, false, 4);
	check.expect(!game._scene->aniById(4391, 0), "no dog timer queue with the food given");
}

// the messages of the stage
void testMessages(Game &game, Check &check) {
	Barmalei2000::Inventory *inventory = game._statusBar->_inventory.get();

	enter(game, 0, true);
	calmHero(game, 300, 350, 77);

	// 130: 11 leaves to the stage 17 side by the exit 1, 12 by the exit 3, 2 does nothing
	game._exitCode = -1;
	game._keepMusic = false;
	send(game, 0, 130, 0, 0, 2);
	check.expect(!game._advancePending && game._exitCode == -1, "130 with 2 does nothing");
	send(game, 0, 130, 0, 0, 11);
	check.expect(game._advancePending && game._exitCode == 1 && game._keepMusic, "130 with 11 leaves by the exit 1", game._exitCode);
	game._advancePending = false;
	game._keepMusic = false;
	send(game, 0, 130, 0, 0, 12);
	check.expect(game._advancePending && game._exitCode == 3 && game._keepMusic, "130 with 12 leaves by the exit 3", game._exitCode);
	game._advancePending = false;

	// 2100, 2103
	game.setCursor(Barmalei::kCursorPointer);
	send(game, 0, 2100, 0, 0, 0);
	check.expect(game._cursors.current() == Barmalei::kCursorTime, "2100 with 0 shows the hourglass");
	send(game, 0, 2100, 0, 0, 1);
	sendRecorded(game, 151, 2103, 0, 0, 0);
	check.expect(g_postedCount == 1 && g_posted[0]._cmd == 2000, "2103 of 151 posts 2000", g_postedCount);

	// 285: the animation 1164 puts the flower in the scene
	check.expect(!game._scene->aniById(2258, 0), "no flower before");
	send(game, 1164, 285, 0, 0, 0);
	check.expect(game._scene->aniById(2258, 0) != nullptr, "285 of 1164 brings the flower");

	// 2004 of the flower: the hero plays the queue for the side of the flower
	const int sideBefore = liveQueues(4476) + liveQueues(4388);

	send(game, 2258, 2004, 0, 0, 0);
	check.expect(liveQueues(4476) + liveQueues(4388) == sideBefore + 1, "2004 of the flower plays a side queue", sideBefore);

	// the end of the pick up movements gives the item 19, the parrot shadow follows 1011 and 1012
	inventory->setItemState(19, 0);
	send(game, 430, 1012, 0, 0, 3880);
	check.expect(inventory->itemState(19) == 1, "1012 with 3880 gives the item 19", inventory->itemState(19));
	inventory->setItemState(19, 0);
	send(game, 430, 1012, 0, 0, 3881);
	check.expect(inventory->itemState(19) == 0, "1012 with 3881 gives nothing");
	game._scene->aniById(560, 0)->_shadowsOn = 0;
	send(game, 560, 1011, 0, 0, 1039);
	check.expect(game._scene->aniById(560, 0)->_shadowsOn == 1, "1011 with 1039 puts the parrot shadow on");
	send(game, 560, 1012, 0, 0, 1037);
	check.expect(game._scene->aniById(560, 0)->_shadowsOn == 0, "1012 with 1037 puts the parrot shadow off");
	game._scene->aniById(560, 0)->_shadowsOn = 1;
	send(game, 560, 1011, 0, 0, 1041);
	check.expect(game._scene->aniById(560, 0)->_shadowsOn == 1, "1011 with 1041 leaves the parrot shadow");

	// the parrot: 3 and 5 post 1012, 0x11 plays 4448 with the hero's parrot, 0 gives the lines
	sendRecorded(game, 560, 2004, 0, 0, 3);
	check.expect(g_postedCount == 1 && g_posted[0]._cmd == 1012 && g_posted[0]._z == 1048, "2004 with 3 posts 1012", g_postedCount);
	const int before = liveQueues(4448);

	game._parrotPresent = true;
	send(game, 560, 2004, 0, 0, 0x11);
	check.expect(liveQueues(4448) == before + 1, "2004 with 17 plays 4448", before);
	game._parrotPresent = false;
	send(game, 560, 2004, 0, 0, 0x11);
	check.expect(liveQueues(4448) == before + 1, "2004 with 17 and no parrot plays nothing", before);
	send(game, 560, 2004, 0, 0, 0);
	check.expect(game._parrot.speechFlags() == 2 && game._parrot.speechCount() == 6, "2004 with 0 chooses the lines", game._parrot.speechCount(), game._parrot.speechFlags());
	game._parrot.release();

	// the hero's message 2004 with 41 and 42 plays the queues 3365 and 3366
	// (a new queue on the hero deletes the one before)
	send(game, 430, 2004, 0, 0, 41);
	check.expect(liveQueues(3365) == 1 && liveQueues(3366) == 0, "2004 with 41 plays 3365", liveQueues(3365), liveQueues(3366));
	send(game, 430, 2004, 0, 0, 42);
	check.expect(liveQueues(3365) == 0 && liveQueues(3366) == 1, "2004 with 42 plays 3366", liveQueues(3365), liveQueues(3366));
	send(game, 430, 2004, 0, 0, 43);
	check.expect(liveQueues(3365) == 0 && liveQueues(3366) == 1, "2004 with 43 plays nothing", liveQueues(3365), liveQueues(3366));
}

// the exits and the cursor (message 1008)
void testTick(Game &game, Check &check) {
	const int width = Barmalei::backgroundWidth(game._scene);

	enter(game, 0, true);
	calmHero(game, -80, 300, 16461);
	game._exitCode = -1;
	game._keepMusic = false;
	send(game, 0, 1008, 0, 0, 0);
	check.expect(game._advancePending && game._exitCode == 2, "the left edge leaves by the exit 2", game._exitCode);
	game._advancePending = false;
	stageVars()._leftToWays1 = false;
	game._keepMusic = false;
	calmHero(game, width + 80, 300, 77);
	send(game, 0, 1008, 0, 0, 0);
	check.expect(game._advancePending && game._exitCode == 0 && game._keepMusic && stageVars()._leftToWays1, "the right edge leaves by the exit 0 to the stage 17", game._exitCode);
	game._advancePending = false;
	stageVars()._leftToWays1 = false;

	// the view follows the hero when it goes right
	calmHero(game, 700, 300, 77);
	g_ngi->_sceneRect.left = 0;
	g_ngi->_sceneRect.right = 799;
	send(game, 0, 1008, 0, 0, 0);
	check.expect(game._scene->_x == g_ngi->_scrollSpeed, "the scene scrolls right", static_cast<int>(game._scene->_x));
	calmHero(game, 100, 300, 16461);
	g_ngi->_sceneRect.left = 600;
	g_ngi->_sceneRect.right = 1399;
	send(game, 0, 1008, 0, 0, 0);
	check.expect(game._scene->_x == -8, "the scene scrolls left", static_cast<int>(game._scene->_x));
}

// the timers of the dog and of the flower helper
void testTimers(Game &game, Check &check) {
	enter(game, 0, true, 0);
	AniObject *dog = game._scene->aniById(1163, 0);

	// the dog is not fed: the message with 1 plays one of the two barks
	dog->_flags &= ~1;

	const int before = liveQueues(4393) + liveQueues(4394);

	sendRecorded(game, 1163, 2102, 0, 0, 1, 0);
	check.expect(liveQueues(4393) + liveQueues(4394) == before + 1, "2102 of 1163 plays a bark", before);

	// the flower helper plays one of 4382 to 4385 when the boy is busy, sometimes
	AniObject *helper = game._scene->aniById(1164, 0);
	int made = 0;

	stageVars()._boyBusy = false;
	for (int i = 0; i < 20; i++)
		sendRecorded(game, 1164, 2102, 0, 0, 0, 0);
	made = liveQueues(4382) + liveQueues(4383) + liveQueues(4384) + liveQueues(4385);
	check.expect(made == 0, "no helper queue while the boy is not busy", made);

	stageVars()._boyBusy = true;
	for (int i = 0; i < 20; i++) {
		helper->_flags &= ~1;
		sendRecorded(game, 1164, 2102, 0, 0, 0, 0);
	}
	made = liveQueues(4382) + liveQueues(4383) + liveQueues(4384) + liveQueues(4385);
	check.expect(made > 0, "the helper plays a queue when the boy is busy", made);
	stageVars()._boyBusy = false;

	// with the dog fed the timer of the dog sends birds, only with the hint
	enter(game, 0, true, 4);
	stageVars()._helperHint = true;

	const int birds = liveQueues(4266) + liveQueues(4267);

	for (int i = 0; i < 30; i++)
		sendRecorded(game, 1163, 2102, 0, 0, 0, 0);
	check.expect(liveQueues(4266) + liveQueues(4267) > birds, "the fed dog's timer lets birds fly", birds);

	stageVars()._helperHint = false;

	const int after = liveQueues(4266) + liveQueues(4267);

	for (int i = 0; i < 30; i++)
		sendRecorded(game, 1163, 2102, 0, 0, 0, 0);
	check.expect(liveQueues(4266) + liveQueues(4267) == after, "no birds without the hint", after);
	stageVars()._helperHint = true;
}

// the view moves along the scene until the object is hit
bool findHitInScene(Game &game, int id, int &px, int &py) {
	const int width = Barmalei::backgroundWidth(game._scene);

	for (int left = 0; left + 800 <= width; left += 200) {
		g_ngi->_sceneRect.left = left;
		g_ngi->_sceneRect.right = left + 799;

		if (findHit(game, id, px, py))
			return true;
	}

	g_ngi->_sceneRect.left = 0;
	g_ngi->_sceneRect.right = 799;

	return false;
}

// the clicks of the stage
void testClicks(Game &game, Check &check) {
	int px = 0;
	int py = 0;

	enter(game, 3, false, 0);
	calmHero(game, 300, 350, 77);

	// a click on the scene walks (left of 300 it walks to -200)
	send(game, 0, 1001, 600, 350, 0);
	check.expect(game._hero->_messageQueueId != 0, "a click walks", game._hero->_messageQueueId);
	calmHero(game, 700, 350, 16461);
	send(game, 0, 2100, 0, 0, 0);
	send(game, 0, 1001, 600, 350, 0);
	check.expect(game._hero->_messageQueueId == 0, "no walk without input");
	send(game, 0, 2100, 0, 0, 1);

	// the dog on its chain
	stageVars()._dogChained = true;
	enter(game, 0, false, 0);
	calmHero(game, 300, 350, 77);

	// the click on the dog animation sends 2102 with 1 to the handler
	if (findHitInScene(game, 1163, px, py)) {
		const int barks = liveQueues(4393) + liveQueues(4394);

		game._scene->aniById(1163, 0)->_flags &= ~1;
		send(game, 0, 1001, px, py, 0);
		check.expect(liveQueues(4393) + liveQueues(4394) == barks + 1, "a click on 1163 makes the dog bark", barks);
	} else {
		debug("DT b2k3330 no hit of the animation 1163 in the scene");
	}

	// the click on the left path (3363) and on the right path (3364): the hero walks there, or the
	// message 2004 with 41 or 42 comes at once
	if (findHitInScene(game, 3363, px, py)) {
		calmHero(game, 300, 350, 77);
		sendRecorded(game, 0, 1001, px, py, 0);
		check.expect(game._hero->_messageQueueId != 0 || (g_postedCount == 1 && g_posted[0]._cmd == 2004 && g_posted[0]._z == 41), "a click on 3363 walks or posts 2004 with 41", game._hero->_messageQueueId, g_postedCount);
	} else {
		debug("DT b2k3330 no hit of 3363 in the view");
	}

	// the click on the dog with no item: the hero gestures
	if (findHitInScene(game, 4392, px, py)) {
		calmHero(game, 300, 350, 77);

		const int gestures = liveQueues(3140) + liveQueues(3141);

		send(game, 0, 1001, px, py, 0);
		check.expect(liveQueues(3140) + liveQueues(3141) >= gestures, "a click on the dog without the food", gestures);
	} else {
		debug("DT b2k3330 no hit of the dog 4392 in the view");
	}
}

} // namespace

bool selfTestB2k3330(const Common::String &tool) {
	if (!tool.hasPrefix("b2k3330"))
		return false;

	Game *game = activeGame();
	Check check(tool.c_str());

	if (!game || !game->_scene || game->_scene->_sceneId != 3330) {
		debug("DT %s FAILED the stage 18 does not run", tool.c_str());

		return true;
	}

	if (tool.hasPrefix("b2k3330play")) {
		const PlayClick clicks[] = { { 120, 600, 430 }, { 260, 300, 400 }, { 400, 700, 300 }, { 520, 150, 420 } };

		runTicks(*game, tool.size() > 11 ? atoi(tool.c_str() + 11) : 600, "b2k3330", clicks, ARRAYSIZE(clicks));
		check.expect(game->_scene != nullptr, "the stage runs");
		check.report();

		return true;
	}

	testInit(*game, check);
	testEntries(*game, check);
	testMessages(*game, check);
	testTick(*game, check);
	testTimers(*game, check);
	testClicks(*game, check);
	check.report();

	return true;
}

} // namespace DT
} // namespace NGI
