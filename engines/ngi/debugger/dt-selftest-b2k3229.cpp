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
#include "ngi/debugger/dt-internal.h"
#include "ngi/debugger/dt-b2kcheck.h"
#include "ngi/adv/barmalei/scenetools.h"
#include "ngi/adv/barmalei2000/boy.h"
#include "ngi/adv/barmalei2000/game.h"
#include "ngi/adv/barmalei2000/inventory.h"
#include "ngi/adv/barmalei2000/scene3229.h"
#include "ngi/adv/barmalei2000/stagetools.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {
namespace DT {

namespace {

using namespace Barmalei2000;
using namespace B2k;

// the stage is entered from the stage 8: the exit code selects what the init starts
void testInit(Game &game, Check &check, int exitCode) {
	game._exitCode = exitCode;
	game.advance(9);

	Barmalei::Scene *scene = game._scene;
	BridgeState &state = bridgeState();
	const int width = Barmalei::backgroundWidth(scene);

	check.expect(game._stage == 9 && scene && scene->_sceneId == 3229, "the stage 9 runs", game._stage);

	if (!scene)
		return;

	// the draw parameters of the stage: shade 0.4, reflections 40 below
	check.expect(game._shadeRatio > 0.39f && game._shadeRatio < 0.41f && game._reflectionOffset == 40, "shade and reflection", game._reflectionOffset);
	check.expect(game._hero && game._hero == scene->aniById(430, 0) && scene->aniById(560, 0), "the hero and the parrot are in the scene");
	check.expect(game._handler && game._handler != Game::globalHandler, "the stage has its handler");
	check.expect(g_ngi->_scrollSpeed == 4, "scroll step", g_ngi->_scrollSpeed);
	check.expect(game._hero && (game._hero->_flags & 0x10), "the hero casts a reflection");

	// the timers: the parrot every 13 ticks, the bird every 30
	check.expect(state._timerParrot && state._timerParrot == findTimer(game, 560, 13), "timer of the parrot");
	check.expect(state._timerBird && state._timerBird == findTimer(game, 4280, 30) && state._timerBird->_running, "timer of the bird");
	check.expect(state._timerParrot && state._timerParrot->_running == (state._introDone != 0), "the timer of the parrot runs after the first walk", state._introDone);

	// the limits of the parrot and the walk limits
	check.expect(game._parrot.rightLimit() == width + 100 && game._parrot.leftLimit() == -100, "limits of the parrot", game._parrot.rightLimit(), game._parrot.leftLimit());
	check.expect(game._parrot.rightEdgeFree() == 1 && game._parrot.leftEdgeFree() == 1 && game._parrot.hoverOffset() == 60, "edges and height of the parrot");
	check.expect(Barmalei2000::walkLimitRight() == 0 && Barmalei2000::walkLimitLeft() == 0, "no walk limits");
	check.expect(game._scrollLimits._left == -100 && game._scrollLimits._right == width + 100, "scroll limits", game._scrollLimits._left, game._scrollLimits._right);

	// the music of the stage and the state of the click
	Barmalei::Sound *music = game._sound._music;

	check.expect(!game._sound.list(3229) || (music && music->id() == 4766), "the music 4766", music ? music->id() : -1);
	// an entry queue may switch the input on at once with the message 2100
	check.expect((!state._inputEnabled || exitCode >= 0) && !state._heldItem && !state._leaving && !state._walkLeft, "the input is off", state._inputEnabled, exitCode);
	check.expect(game._cursors.current() == Barmalei::kCursorTime, "the wait cursor", game._cursors.current());

	// the picture 3083 waits at (-40, 325), z 25, as long as the item 8 is not owned
	PictureObject *picture = scene->pictureById(3083, 1);
	Barmalei2000::Inventory *inventory = game._statusBar->_inventory.get();

	if (inventory->itemState(8)) {
		check.expect(!picture || picture->pivotX() == -1000, "the picture 3083 is away");
	} else {
		check.expect(picture && picture->pivotX() == -40 && picture->pivotY() == 325 && picture->_z == 25, "the picture 3083 at (-40, 325)", picture ? picture->pivotX() : -1, picture ? picture->pivotY() : -1);
	}

	// the entry queues: the first walk in from the left, or from the right with the view moved
	if (exitCode == 0)
		check.expect(liveQueues(2756) == 1 && liveQueues(2757) == 1, "queues 2756 and 2757 run", liveQueues(2756), liveQueues(2757));
	else if (exitCode == 1)
		check.expect(liveQueues(2758) == 1 && liveQueues(3233) == 1, "queues 2758 and 3233 run", liveQueues(2758), liveQueues(3233));
	else
		check.expect(liveQueues(2756) == 0 && liveQueues(2758) == 0, "no entry queue");

	if (exitCode == 1)
		check.expect(g_ngi->_sceneRect.left >= width - 800 - 10, "the view is at the right end", g_ngi->_sceneRect.left);
}

// the state of the scene for a test of a message: the hero stands, the input is on
void calm(Game &game, int x, int y, int staticsId) {
	BridgeState &state = bridgeState();

	placeHero(game._hero, x, y, staticsId);
	state._inputEnabled = 1;
	state._leaving = 0;
	state._walkLeft = 0;
	state._introDone = 1;
	game._advancePending = false;
}

void testMessages(Game &game, Check &check) {
	BridgeState &state = bridgeState();
	const int width = Barmalei::backgroundWidth(game._scene);
	AniObject *parrot = game._scene->aniById(560, 0);

	// the message 1604 becomes 4590 while the hero is inside the scene by 200 on the left and by
	// 290 (facing right) or 210 (left) on the right
	{
		Message message(0, 1604, 0, 0, 0, 1, 0, 0, 0);

		calm(game, 500, 300, 77);
		game._handler(game, &message);
		check.expect(message._cmd == 4590, "1604 becomes 4590 inside", message._cmd);
		message._cmd = 1604;
		calm(game, width - 250, 300, 77);
		game._handler(game, &message);
		check.expect(message._cmd == 1604, "1604 stays near the right edge facing right", message._cmd);
		message._cmd = 1604;
		calm(game, width - 250, 300, 16461);
		game._handler(game, &message);
		check.expect(message._cmd == 4590, "1604 becomes 4590 facing left", message._cmd);
		message._cmd = 1604;
		calm(game, -300, 300, 16461);
		game._handler(game, &message);
		check.expect(message._cmd == 1604, "1604 stays beyond the left edge", message._cmd);
	}

	// the exit to the right: the exit code 0, the stage ends at once
	calm(game, width + 60, 300, 77);
	game._exitCode = -1;
	sendRecorded(game, 0, 1008);
	check.expect(game._exitCode == 0 && game._advancePending && !state._leaving, "the exit to the right", game._exitCode);

	// the exit to the left: the exit code 1, the parrot flies off first, the stage ends when it is out
	calm(game, -60, 300, 16461);
	game._exitCode = -1;
	game._keepMusic = false;
	placeHero(parrot, 300, 100, 212);
	sendRecorded(game, 0, 1008);
	check.expect(game._exitCode == 1 && state._leaving && !state._inputEnabled && !game._advancePending, "the exit to the left starts the leave", game._exitCode, state._leaving);
	check.expect(game._keepMusic == (game._sound._music && game._sound._music->id() == leftStagesMusicId(game)), "the music stays", game._keepMusic);
	check.expect(game._cursors.current() == Barmalei::kCursorTime, "the wait cursor at the exit");
	placeHero(parrot, 0, 100, 212);
	sendRecorded(game, 0, 1008);
	check.expect(!game._advancePending, "the parrot is still in the scene");
	placeHero(parrot, -60, 100, 212);
	sendRecorded(game, 0, 1008);
	check.expect(game._advancePending, "the stage ends when the parrot is out");
	game._advancePending = false;
	game._exitCode = -1;

	// the message 2100 sets the input, 3 starts the timer of the parrot, 0 shows the wait cursor
	state._timerParrot->_running = false;
	sendRecorded(game, 0, 2100, 0, 0, 3);
	check.expect(state._inputEnabled == 3 && state._timerParrot->_running, "2100 with 3 starts the timer", state._inputEnabled);
	game.setCursor(Barmalei::kCursorPointer);
	sendRecorded(game, 0, 2100, 0, 0, 0);
	check.expect(state._inputEnabled == 0 && game._cursors.current() == Barmalei::kCursorTime, "2100 with 0 waits", state._inputEnabled);

	// the message 2103 of the object 151 starts the message 2000, other objects do nothing
	sendRecorded(game, 151, 2103);
	check.expect(g_postedCount == 1 && g_posted[0]._cmd == 2000, "2103 of 151 posts 2000", g_postedCount);
	sendRecorded(game, 152, 2103);
	check.expect(g_postedCount == 0, "2103 of another object posts nothing", g_postedCount);

	// the commands of the parrot: 3 and 5 take it and tell the handler that its movement ended
	sendRecorded(game, 560, 2004, 0, 0, 3);
	check.expect(g_postedCount == 1 && g_posted[0]._cmd == 1012 && g_posted[0]._parent == 560 && g_posted[0]._z == 1048, "2004 with 3 posts 1012 with 1048", g_postedCount);
	sendRecorded(game, 560, 2004, 0, 0, 5);
	check.expect(g_postedCount == 1 && g_posted[0]._z == 1048, "2004 with 5 posts 1012 with 1048", g_postedCount);
	sendRecorded(game, 560, 2004, 0, 0, 4);
	check.expect(g_postedCount == 0, "2004 with 4 posts nothing", g_postedCount);
	sendRecorded(game, 561, 2004, 0, 0, 3);
	check.expect(g_postedCount == 0, "2004 of another object does nothing", g_postedCount);

	// 1012 of the boy with 3880 or 3883 gives the item 19
	Barmalei2000::Inventory *inventory = game._statusBar->_inventory.get();

	inventory->setItemState(19, 0);
	sendRecorded(game, 430, 1012, 0, 0, 3880);
	check.expect(inventory->itemState(19) == 1, "the movement 3880 gives the item 19", inventory->itemState(19));
	inventory->setItemState(19, 0);
	sendRecorded(game, 430, 1012, 0, 0, 3884);
	check.expect(inventory->itemState(19) == 0, "the movement 3884 gives nothing", inventory->itemState(19));
	inventory->setItemState(19, 0);
	sendRecorded(game, 430, 1012, 0, 0, 3883);
	check.expect(inventory->itemState(19) == 1, "the movement 3883 gives the item 19", inventory->itemState(19));
	inventory->setItemState(19, 0);

	// the parrot and the bird move on the ticks of their timers: standing at 212 the parrot starts
	// one of the queues 3231 and 3232 (more often than not), busy it does nothing
	int started = 0;
	const int before = liveQueues(3231) + liveQueues(3232);

	for (int i = 0; i < 60; i++) {
		placeHero(parrot, 300, 100, 212);
		state._leaving = 0;
		state._walkLeft = 0;
		sendRecorded(game, 560, 2102);

		if (parrot->_messageQueueId)
			started++;

		parrot->_messageQueueId = 0;
	}

	check.expect(started > 10 && started < 60 && liveQueues(3231) + liveQueues(3232) > before, "the parrot idles now and then", started);

	for (int i = 0; i < 20; i++) {
		placeHero(parrot, 300, 100, 212);
		state._leaving = 1;
		sendRecorded(game, 560, 2102);
		check.expect(!parrot->_messageQueueId, "the parrot does not idle while it leaves");
	}

	state._leaving = 0;

	// a click: no input, nothing; the input on and a point on the ground: the hero walks
	calm(game, 600, 300, 77);
	state._inputEnabled = 0;
	game._hero->_messageQueueId = 0;
	sendRecorded(game, 0, 1001, 400, 300);
	check.expect(!game._hero->_messageQueueId, "no walk without input");
	state._inputEnabled = 1;
	sendRecorded(game, 0, 1001, 400, 300);
	check.expect(game._hero->_messageQueueId != 0, "the click on the ground starts a walk", game._hero->_messageQueueId);
	check.expect(!state._walkLeft, "the walk to the right does not call the parrot");

	// a click on the left edge sends the hero left; the parrot, up high, comes
	calm(game, 600, 300, 77);
	game._hero->_messageQueueId = 0;
	placeHero(parrot, 300, 100, 212);
	sendRecorded(game, 0, 1001, 50, 300);
	check.expect(game._hero->_messageQueueId != 0 && state._walkLeft == 1 && state._inputEnabled == 0, "a click on the left edge", state._walkLeft, state._inputEnabled);
	state._walkLeft = 0;

	// a click on the picture 3083 takes the item 8 and puts the picture away
	int px = 0;
	int py = 0;
	PictureObject *picture = game._scene->pictureById(3083, 1);

	if (picture && inventory->itemState(8) == 0 && findHit(game, 3083, px, py)) {
		calm(game, 600, 300, 77);
		sendRecorded(game, 0, 1001, px, py);
		check.expect(inventory->itemState(8) == 1 && picture->pivotX() == -1000 && picture->pivotY() == -1000, "the click on the picture 3083", inventory->itemState(8), picture->pivotX());
		inventory->setItemState(8, 0);
	} else {
		debug("DT b2k3229 the picture 3083 is not in the view: click not tested");
	}

	// the first walk of the parrot (the hero stops) once the parrot is in the view
	calm(game, 300, 300, 77);
	state._introDone = 0;
	placeHero(parrot, g_ngi->_sceneRect.left + 100, 100, 212);
	sendRecorded(game, 0, 1008);
	check.expect(state._introDone == 1 && !state._inputEnabled, "the introduction starts when the parrot is in", state._introDone);
	state._introDone = 1;
}

} // namespace

bool selfTestB2k3229(const Common::String &tool) {
	if (tool != "b2k3229")
		return false;

	Game *game = activeGame();
	Check check(tool.c_str());

	if (!game || !game->_scene || game->_scene->_sceneId != 3229) {
		debug("DT %s FAILED the stage 9 does not run", tool.c_str());

		return true;
	}

	testInit(*game, check, 0);
	testMessages(*game, check);
	testInit(*game, check, 1);
	testInit(*game, check, -1);
	check.report();

	return true;
}

} // namespace DT
} // namespace NGI
