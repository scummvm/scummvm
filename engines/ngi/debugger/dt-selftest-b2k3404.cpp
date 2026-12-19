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
void enter(Game &game, int exitCode, bool parrot) {
	game._exitCode = exitCode;
	game._parrotPresent = parrot;
	game._advancePending = false;
	game.advance(17);
}

// Scene3404_init (462590): what the init builds
void testInit(Game &game, Check &check) {
	Barmalei::Scene *scene = game._scene;

	check.expect(scene && scene->_sceneId == 3404, "the scene 3404 runs");
	check.expect(game._handler && game._handler != Game::globalHandler, "the stage has its handler");
	check.expect(game._hero == scene->aniById(3439, 0) && game._hero, "the hero is the animation 3439");

	const uint16 statics[18] = { 317, 16701, 212, 16596, 215, 312, 800, 17184, 111, 16495, 986, 17370, 138, 16522, 1325, 3882, 17709, 20266 };
	const uint16 movements[55] = {
		318, 322, 309, 314, 315, 253, 259, 316, 320, 319, 321, 213, 216, 313, 625, 596, 807, 808, 1041, 3177, 3178, 3266, 109, 255,
		254, 2778, 4002, 2779, 2781, 331, 3286, 332, 3287, 1186, 1182, 1183, 3289, 3284, 3288, 345, 346, 3499, 3881, 1326, 3880, 3886,
		3884, 3885, 3883, 1988, 4474, 4411, 4413, 4412, 4414
	};

	for (int i = 0; i < 18; i++)
		check.expect(game._hero->getStatic(statics[i]) != nullptr, "borrowed statics", statics[i]);

	for (int i = 0; i < 55; i++)
		check.expect(game._hero->getMovement(movements[i]) != nullptr, "borrowed movements", movements[i]);

	// the statics at the ends: 318 starts at 16461, 322 ends at 16461, 2778 starts at 77
	Movement *movement = game._hero->getMovement(318);

	check.expect(movement && movement->_prevStatic && (movement->_prevStatic->_id & 0xFFFF) == 16461, "movement 318 starts at 16461");
	movement = game._hero->getMovement(322);
	check.expect(movement && movement->_nextStatic && (movement->_nextStatic->_id & 0xFFFF) == 16461, "movement 322 ends at 16461");
	movement = game._hero->getMovement(1041);
	check.expect(movement && movement->_prevStatic && (movement->_prevStatic->_id & 0xFFFF) == 16461 && movement->_nextStatic && (movement->_nextStatic->_id & 0xFFFF) == 16461, "movement 1041 from 16461 to 16461");
	movement = game._hero->getMovement(2778);
	check.expect(movement && movement->_prevStatic && (movement->_prevStatic->_id & 0xFFFF) == 77, "movement 2778 starts at 77");

	// the parrot is in the scene: limits 1000 and 600, right edge free, left edge not, hover 60
	check.expect(scene->aniById(560, 0) != nullptr, "the parrot 560 is in the scene");
	check.expect(game._parrot.rightLimit() == 1000 && game._parrot.leftLimit() == 600, "limits of the parrot", game._parrot.rightLimit(), game._parrot.leftLimit());
	check.expect(game._parrot.rightEdgeFree() == 1 && game._parrot.leftEdgeFree() == 0 && game._parrot.hoverOffset() == 60, "edges and hover of the parrot");

	// the status bar: StatusBar_init (1030, 6, 100, 1821, 1029, 0, 0, 0, 0)
	Barmalei2000::StatusBar *bar = game._statusBar.get();

	check.expect(bar->_iconIds[0] == 1030 && bar->_counts[0] == 6 && bar->_ticks == 100 && bar->_goalId == 1821, "status bar", bar->_goalId);

	// no shadows under the three animations
	check.expect(scene->aniById(1163, 0)->_shadowsOn == 0 && scene->aniById(3412, 0)->_shadowsOn == 0 && scene->aniById(3440, 0)->_shadowsOn == 0, "no shadows");
	check.expect(game._cursors.current() == Barmalei::kCursorTime, "the hourglass until the entry queue ends", game._cursors.current());

	// the timer of the helper: 10 ticks for the message 2102 of the animation 1163 on the tick 1008
	uint found = 0;

	for (uint i = 0; i < game._timedCommands.size(); i++) {
		TimedCommand *timer = game._timedCommands[i];

		if (timer->_message && timer->_message->_cmd == 2102 && (timer->_message->_parentId & 0xFFFF) == 1163 && timer->_trigger == 1008 && timer->_running)
			found |= timer->_limit == 10 ? 1 : (timer->_limit == 360 ? 2 : 0);
	}

	check.expect((game._progressFlags & 0x40) ? found == 0 : (found & 1) != 0, "timer of the helper", found, game._progressFlags);
}

// the messages of the stage
void testMessages(Game &game, Check &check) {
	Barmalei2000::Inventory *inventory = game._statusBar->_inventory.get();
	AniObject *hero = game._hero;

	// 130 with 12 leaves by the exit 2, another number does nothing
	game._exitCode = -1;
	game._advancePending = false;
	send(game, 0, 130, 0, 0, 3);
	check.expect(!game._advancePending && game._exitCode == -1, "130 with another number does nothing");
	send(game, 0, 130, 0, 0, 12);
	check.expect(game._advancePending && game._exitCode == 2, "130 with 12 ends the scene", game._exitCode);
	game._advancePending = false;

	// 2100 switches the input, off shows the hourglass
	game.setCursor(Barmalei::kCursorPointer);
	send(game, 0, 2100, 0, 0, 0);
	check.expect(game._cursors.current() == Barmalei::kCursorTime, "2100 with 0 shows the hourglass", game._cursors.current());

	// 2103 of the object 151 sends the message 2000 to the handler
	sendRecorded(game, 151, 2103, 0, 0, 0);
	check.expect(g_postedCount == 1 && g_posted[0]._cmd == 2000 && g_posted[0]._parent == 0, "2103 of 151 posts 2000", g_postedCount);
	sendRecorded(game, 152, 2103, 0, 0, 0);
	check.expect(g_postedCount == 0, "2103 of another object posts nothing", g_postedCount);

	// the parrot: 2004 with 3 (and 5) attaches and posts its movement end 1048
	sendRecorded(game, 560, 2004, 0, 0, 3);
	check.expect(g_postedCount == 1 && g_posted[0]._cmd == 1012 && g_posted[0]._parent == 560 && g_posted[0]._z == 1048, "2004 with 3 posts 1012 of the parrot", g_postedCount);
	sendRecorded(game, 560, 2004, 0, 0, 5);
	check.expect(g_postedCount == 1 && g_posted[0]._z == 1048, "2004 with 5 posts 1012 of the parrot", g_postedCount);
	sendRecorded(game, 560, 2004, 0, 0, 4);
	check.expect(g_postedCount == 0 && !game._parrot.ani(), "2004 with 4 releases the parrot");
	sendRecorded(game, 561, 2004, 0, 0, 3);
	check.expect(g_postedCount == 0, "2004 of another object does nothing", g_postedCount);

	// the shadow of the hero: 1011 with 2760 switches it off, 1012 with 2761 on
	hero->_shadowsOn = 1;
	send(game, 3439, 1011, 0, 0, 2760);
	check.expect(hero->_shadowsOn == 0, "1011 with 2760 puts the shadow off");
	send(game, 3439, 1012, 0, 0, 2761);
	check.expect(hero->_shadowsOn == 1, "1012 with 2761 puts the shadow on");

	// the item 19 comes with the end of the movements 3880 and 3883
	inventory->setItemState(19, 0);
	send(game, 3439, 1012, 0, 0, 3880);
	check.expect(inventory->itemState(19) == 1, "1012 with 3880 gives the item 19", inventory->itemState(19));
	inventory->setItemState(19, 0);
	send(game, 3439, 1012, 0, 0, 3883);
	check.expect(inventory->itemState(19) == 1, "1012 with 3883 gives the item 19", inventory->itemState(19));
	inventory->setItemState(19, 0);
	send(game, 3439, 1012, 0, 0, 3881);
	check.expect(inventory->itemState(19) == 0, "1012 with 3881 gives nothing", inventory->itemState(19));

	// the parrot picks up the item 5 when the animation 2018 ends its movement
	aniOrLibrary(game, 2018);
	inventory->setItemState(5, 0);
	send(game, 2018, 285, 0, 0, 0);
	check.expect(inventory->itemState(5) == 1, "285 of 2018 gives the item 5", inventory->itemState(5));
}

// the exit of the scene at the edges (message 1008)
void testExits(Game &game, Check &check) {
	const int width = Barmalei::backgroundWidth(game._scene);
	const int flags = game._progressFlags;

	game._progressFlags = 0;
	game._exitCode = -1;
	game._keepMusic = false;
	game._advancePending = false;
	calmHero(game, -80, 300, 16461);
	send(game, 0, 1008, 0, 0, 0);
	check.expect(game._advancePending && game._exitCode == 1 && game._keepMusic, "left exit keeps the music", game._exitCode, game._keepMusic);

	game._exitCode = -1;
	game._keepMusic = false;
	game._advancePending = false;
	calmHero(game, width + 80, 300, 77);
	send(game, 0, 1008, 0, 0, 0);
	check.expect(game._advancePending && game._exitCode == 3 && game._keepMusic, "right exit keeps the music before the end", game._exitCode, game._keepMusic);

	game._progressFlags = 0x40;
	game._exitCode = -1;
	game._keepMusic = false;
	game._advancePending = false;
	calmHero(game, width + 80, 300, 77);
	send(game, 0, 1008, 0, 0, 0);
	check.expect(game._advancePending && game._exitCode == 3 && !game._keepMusic, "right exit after the end does not keep the music", game._exitCode, game._keepMusic);

	// an exit without the way out looks right: no exit
	game._progressFlags = 0;
	game._exitCode = -1;
	game._advancePending = false;
	calmHero(game, -80, 300, 77);
	send(game, 0, 1008, 0, 0, 0);
	check.expect(!game._advancePending && game._exitCode == -1, "no exit when the hero looks right at the left edge");

	game._progressFlags = flags;
	game._advancePending = false;
}

// the timer of the helper animation (message 2102)
void testTimer(Game &game, Check &check) {
	game._progressFlags = 0;

	// the rope is not down: the message with 1 always makes one of the two queues
	const int before = liveQueues(3406) + liveQueues(3415);

	sendRecorded(game, 1163, 2102, 0, 0, 1, 0);

	const int after = liveQueues(3406) + liveQueues(3415);

	check.expect(after == before + 1 || game._scene->aniById(1163, 0)->_flags & 1, "2102 of 1163 plays one queue", before, after);
	sendRecorded(game, 1164, 2102, 0, 0, 1, 0);
	check.expect(liveQueues(3406) + liveQueues(3415) == after, "2102 of another animation does nothing");
}

// the speech of the parrot by the way the stage was entered
void testSpeech(Game &game, Check &check) {
	struct Case {
		int _exitCode;
		bool _parrot;
		int _count;
	// the exit 2 sets no list: the one of the stage before stays, as the variables of the original
	} cases[] = { { 0, true, 2 }, { 3, true, 1 }, { 1, true, 14 }, { 1, false, 14 }, { 2, true, 14 } };

	for (uint i = 0; i < ARRAYSIZE(cases); i++) {
		game._progressFlags = 0;
		enter(game, cases[i]._exitCode, cases[i]._parrot);
		check.expect(game._scene && game._scene->_sceneId == 3404, "the stage is entered", cases[i]._exitCode);

		sendRecorded(game, 560, 2004, 0, 0, 0);
		debug("DT b2k3404 exit %d parrot %d: speech %d flags %d", cases[i]._exitCode, cases[i]._parrot, game._parrot.speechCount(), game._parrot.speechFlags());
		check.expect(game._parrot.speechCount() == cases[i]._count, "speech list of the entry", i, game._parrot.speechCount());
		check.expect(game._parrot.speechFlags() == (cases[i]._count == 14 ? 2 : 1), "speech flags of the entry", i, game._parrot.speechFlags());

		// the message 2000 with 177 sets the long list
		sendRecorded(game, 560, 2000, 0, 0, 177);
		check.expect(game._parrot.speechCount() == 14 && game._parrot.speechFlags() == 2, "2000 with 177 sets the long list", game._parrot.speechCount());
		game._parrot.release();
	}

	// the end of the game: the lines of the parrot are chosen as the part of the game
	game._progressFlags = 0x40;
	enter(game, 0, true);
	sendRecorded(game, 560, 2004, 0, 0, 0);
	check.expect(game._parrot.speechFlags() == 2 && (game._parrot.speechCount() == 6 || game._parrot.speechCount() == 11), "the part of the game gives the lines", game._parrot.speechCount());
	game._progressFlags = 0;
}

// the entry by the exit codes: the walk limits and the scroll
void testEntries(Game &game, Check &check) {
	const int exits[4] = { 0, 1, 2, 3 };

	for (int i = 0; i < 4; i++) {
		game._progressFlags = 0;
		enter(game, exits[i], true);
		check.expect(game._scene && game._scene->_sceneId == 3404 && game._hero, "the entry works", exits[i]);
		check.expect(walkLimitLeft() == 450 && walkLimitRight() == 0, "walk limits without the ways", walkLimitLeft(), walkLimitRight());
	}

	stageVars()._leftToWays1 = true;
	enter(game, 0, true);
	check.expect(walkLimitLeft() == 0 && walkLimitRight() == 0, "walk limits after the ways", walkLimitLeft(), walkLimitRight());
	stageVars()._leftToWays1 = false;

	stageVars()._wellRopeUsed = true;
	enter(game, 1, true);
	check.expect(game._scene && game._scene->aniById(1671, 1) != nullptr, "the rope animation 1671 has a copy after the well", game._scene ? 1 : 0);
	stageVars()._wellRopeUsed = false;
}

// the clicks of the scene
void testClicks(Game &game, Check &check) {
	game._progressFlags = 0;
	enter(game, 0, false);
	calmHero(game, 300, 350, 77);

	// without the parrot a click right of 500 and a click on the object 3440 make the hero gesture
	int px = 0;
	int py = 0;
	const int before = liveQueues(3141) + liveQueues(3140);

	send(game, 0, 1001, 700, 350, 0);
	check.expect(liveQueues(3141) + liveQueues(3140) == before + 1, "a click right of 500 without the parrot gestures", before, liveQueues(3141) + liveQueues(3140));

	// a click near the hero walks: the queue of the hero
	calmHero(game, 100, 350, 77);
	send(game, 0, 1001, 400, 350, 0);
	check.expect(game._hero->_messageQueueId != 0, "a click on the scene walks", game._hero->_messageQueueId);

	// the click on the helper animation sends 2102 with 1: one of the two queues plays
	if (findHit(game, 1163, px, py)) {
		const int plays = liveQueues(3406) + liveQueues(3415);

		game._progressFlags = 0;
		game._scene->aniById(1163, 0)->_flags &= ~1;
		send(game, 0, 1001, px, py, 0);
		check.expect(liveQueues(3406) + liveQueues(3415) == plays + 1, "a click on 1163 plays a queue", plays);
	}

	// no input: no walk
	calmHero(game, 100, 350, 77);
	send(game, 0, 2100, 0, 0, 0);
	game._hero->_messageQueueId = 0;
	send(game, 0, 1001, 400, 350, 0);
	check.expect(game._hero->_messageQueueId == 0, "no walk without input");
}

} // namespace

bool selfTestB2k3404(const Common::String &tool) {
	if (!tool.hasPrefix("b2k3404"))
		return false;

	Game *game = activeGame();
	Check check(tool.c_str());

	if (!game || !game->_scene || game->_scene->_sceneId != 3404) {
		debug("DT %s FAILED the stage 17 does not run", tool.c_str());

		return true;
	}

	if (tool.hasPrefix("b2k3404play")) {
		const PlayClick clicks[] = { { 120, 600, 430 }, { 260, 300, 400 }, { 400, 700, 300 }, { 520, 150, 420 } };

		runTicks(*game, tool.size() > 11 ? atoi(tool.c_str() + 11) : 600, "b2k3404", clicks, ARRAYSIZE(clicks));
		check.expect(game->_scene != nullptr, "the stage runs");
		check.report();

		return true;
	}

	testInit(*game, check);
	testMessages(*game, check);
	testExits(*game, check);
	testTimer(*game, check);
	testSpeech(*game, check);
	testEntries(*game, check);
	testClicks(*game, check);
	check.report();

	return true;
}

} // namespace DT
} // namespace NGI
