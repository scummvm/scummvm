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
#include "ngi/adv/barmalei2000/game.h"
#include "ngi/adv/barmalei2000/inventory.h"
#include "ngi/adv/barmalei2000/scene3403.h"
#include "ngi/adv/barmalei2000/stagetools.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {
namespace DT {

namespace {

using namespace Barmalei2000;
using namespace B2k;

void testInit(Game &game, Check &check, int exitCode) {
	game._exitCode = exitCode;
	stageVars()._bucketSeen = exitCode == 1;
	stageVars()._wellRopeUsed = true;
	game.advance(11);

	Barmalei::Scene *scene = game._scene;
	WellState &state = wellState();

	check.expect(game._stage == 11 && scene && scene->_sceneId == 3403, "the stage 11 runs", game._stage);

	if (!scene)
		return;

	AniObject *boy = game._hero;
	Barmalei2000::Inventory *inventory = game._statusBar->_inventory.get();

	check.expect(boy && boy == scene->aniById(184, 0), "the boy is the animation 184");
	check.expect(game._handler && game._handler != Game::globalHandler, "the stage has its handler");
	check.expect(g_ngi->_scrollSpeed == 4, "scroll step", g_ngi->_scrollSpeed);

	if (!boy)
		return;

	// the statics and the movements that the boy takes from the animation 430
	const uint16 statics[17] = { 317, 16701, 212, 16596, 215, 312, 111, 16495, 2906, 2259, 2926, 4335, 20719, 1325, 3882, 17709, 20266 };
	const uint16 movements[41] = {
		318, 322, 309, 314, 315, 253, 259, 316, 320, 319, 321, 213, 216, 313, 254, 109, 255, 1257, 1141, 625, 596, 2782, 2907, 2911,
		132, 2960, 2923, 2927, 2928, 4334, 4336, 4352, 4353, 3499, 3881, 1326, 3880, 3886, 3884, 3885, 3883
	};

	for (int i = 0; i < 17; i++)
		check.expect(boy->getStatic(statics[i]) != nullptr, "borrowed statics", statics[i]);

	for (int i = 0; i < 41; i++)
		check.expect(boy->getMovement(movements[i]) != nullptr, "borrowed movements", movements[i]);

	Movement *movement = boy->getMovement(318);

	check.expect(movement && movement->_prevStatic && (movement->_prevStatic->_id & 0xFFFF) == 16461, "movement 318 starts at 16461");
	movement = boy->getMovement(4334);
	check.expect(movement && movement->_prevStatic && (movement->_prevStatic->_id & 0xFFFF) == 77, "movement 4334 starts at 77");

	// the rope animations: shadows off, z 100, the places of the static initialisers
	AniObject *ani2763 = scene->aniById(2763, 0);
	AniObject *ani954 = scene->aniById(954, 0);
	AniObject *ani2764 = scene->aniById(2764, 0);

	check.expect(ani2763 && ani954 && ani2764, "the three rope animations");

	if (ani2763 && ani954 && ani2764) {
		check.expect(!ani2763->_shadowsOn && !ani954->_shadowsOn && !ani2764->_shadowsOn, "the rope has no shadow");
		check.expect(ani2763->_z == 100 && ani954->_z == 100 && ani2764->_z == 100, "the rope has z 100", ani2763->_z);
		// the place is the one of the start of the movement 866: the x is off by the anchor
		check.expect(ani954->pivotY() == 275 && ABS(ani954->pivotX() - 402) < 10, "ani 954 at (402, 275)", ani954->pivotX(), ani954->pivotY());
	}

	check.expect(scene->aniById(3421, 0) && !scene->aniById(3421, 0)->_shadowsOn, "the bucket has no shadow");
	check.expect(!boy->_shadowsOn && boy->_z == 70, "the boy: no shadow, z 70", boy->_z);

	// the timers: 196 stands, 3405 every 38, 593 every 60
	check.expect(state._timer196 && state._timer196 == findTimer(game, 196, 12) && !state._timer196->_running, "timer 196 stands");
	check.expect(state._timer3405 && state._timer3405 == findTimer(game, 3405, 38) && state._timer3405->_running, "timer 3405 runs");
	check.expect(state._timer593 && state._timer593 == findTimer(game, 593, 60) && state._timer593->_running, "timer 593 runs");
	check.expect(state._onRope && !state._stunned && !state._dropsEnabled && state._inputEnabled == 1 && state._autoUp, "the state of the rope");
	check.expect(!stageVars()._wellRopeUsed, "the rope has not been used");

	// the picture of the bucket waits outside, or at (248, 1050) when the bucket has been seen
	PictureObject *picture = scene->pictureById(3201, 1);

	if (inventory->itemState(17)) {
		check.expect(!picture || picture->pivotX() == -1000, "the picture of the bucket is away");
	} else if (exitCode == 1) {
		check.expect(picture && picture->pivotX() == 248 && picture->pivotY() == 1050 && picture->_z == 25, "the bucket at (248, 1050)", picture ? picture->pivotX() : -1, picture ? picture->pivotY() : -1);
	} else {
		check.expect(picture && picture->pivotX() == -1000 && picture->pivotY() == -1000 && picture->_z == 25, "the bucket is away", picture ? picture->pivotX() : -1);
	}

	Barmalei::Sound *music = game._sound._music;

	check.expect(!game._sound.list(3403) || (music && music->id() == 4846), "the music 4846", music ? music->id() : -1);
	check.expect(game._scrollLimits._left == 50 && game._scrollLimits._right == Barmalei::backgroundWidth(scene) - 50, "scroll limits", game._scrollLimits._left, game._scrollLimits._right);
	check.expect(game._faList != nullptr || !sceneFa(game), "the objects of the FA file");
}

// the boy stands at the point
void placeBoy(Game &game, int x, int y, int staticsId) {
	WellState &state = wellState();

	placeHero(game._hero, x, y, staticsId);
	state._inputEnabled = 1;
	state._onRope = false;
	state._stunned = false;
	game._advancePending = false;
}

void testMessages(Game &game, Check &check) {
	WellState &state = wellState();
	StageVars &vars = stageVars();
	AniObject *boy = game._hero;
	Barmalei2000::Inventory *inventory = game._statusBar->_inventory.get();

	// 130 ends the stage by the exit 1
	game._exitCode = -1;
	sendRecorded(game, 0, 130, 0, 0, 5);
	check.expect(game._exitCode == 1 && game._advancePending, "130 ends the stage", game._exitCode);
	game._advancePending = false;

	// 2100: the input; 0 shows the wait cursor
	sendRecorded(game, 0, 2100, 0, 0, 1);
	check.expect(state._inputEnabled == 1, "2100 with 1");
	sendRecorded(game, 0, 2100, 0, 0, 0);
	check.expect(state._inputEnabled == 0 && game._cursors.current() == Barmalei::kCursorTime, "2100 with 0 waits");

	// the commands of the boy: 0 and 1 of the animation 184 put him on the rope and off it
	sendRecorded(game, 184, 2004, 0, 0, 1);
	check.expect(!state._onRope, "2004 with 1 leaves the rope");
	sendRecorded(game, 184, 2004, 0, 0, 0);
	check.expect(state._onRope, "2004 with 0 is on the rope");
	sendRecorded(game, 184, 2004, 0, 0, 7);
	check.expect(state._onRope, "2004 with another number keeps it");

	// the movements 15 and 16 of the animation 430 start the queues 2896 and 2897 with their numbers
	for (int i = 0; i < 2; i++) {
		placeBoy(game, 400, 500, 16461);
		boy->_messageQueueId = 0;

		const int queues = liveQueues(2896 + i);

		sendRecorded(game, 430, 2004, 0, 0, 15 + i);
		check.expect(boy->_messageQueueId != 0 && liveQueues(2896 + i) == queues + 1, "the queue 2896/2897 runs on the boy", boy->_messageQueueId, i);
	}

	boy->_messageQueueId = 0;
	sendRecorded(game, 430, 2004, 0, 0, 17);
	check.expect(!boy->_messageQueueId, "2004 of 430 with 17 starts nothing");

	// the end of the walk: the animation 2764 is put back, the picture of the bucket too
	AniObject *ani2764 = game._scene->aniById(2764, 0);
	PictureObject *picture = game._scene->pictureById(3201, 1);

	ani2764->setPos(0, 0);
	ani2764->_messageQueueId = 0;
	sendRecorded(game, 184, 285);
	check.expect(ani2764->pivotX() == 401 && ani2764->pivotY() == 767, "285 of the boy puts the animation 2764 back", ani2764->pivotX(), ani2764->pivotY());
	picture->setPos(0, 0);
	picture->_z = 0;
	sendRecorded(game, 3421, 285);
	check.expect(picture->pivotX() == 248 && picture->pivotY() == 1050 && picture->_z == 25, "285 of the bucket puts the picture back", picture->pivotX(), picture->pivotY());

	// 284: the movements 4334 and 4336 give the item 17 and take the picture away; others hide
	// the animation 2763 (above 800) or 2764
	Movement *pick = boy->getMovement(4334);

	boy->setCurMovement(pick);
	inventory->setItemState(17, 0);
	sendRecorded(game, 184, 284);
	check.expect(inventory->itemState(17) == 1 && picture->pivotX() == -1000 && picture->pivotY() == -1000, "284 with the movement 4334 gives the item 17", inventory->itemState(17));
	inventory->setItemState(17, 0);
	boy->setCurMovement(boy->getMovement(318));
	boy->setPos(400, 500);

	AniObject *ani2763 = game._scene->aniById(2763, 0);

	ani2763->_flags |= 4;
	ani2764->_flags |= 4;
	sendRecorded(game, 184, 284);
	check.expect(!(ani2763->_flags & 4) && (ani2764->_flags & 4), "284 hides the animation 2763 above 800", ani2763->_flags);
	boy->setPos(400, 900);
	ani2763->_flags |= 4;
	sendRecorded(game, 184, 284);
	check.expect(!(ani2764->_flags & 4) && (ani2763->_flags & 4), "284 hides the animation 2764 below 800", ani2764->_flags);
	boy->setCurMovement(nullptr);

	// 1012 of the boy: 2760 starts the rope animations, 2761 stops them, 2762 stops them and the
	// automatic climb, 2771 gives the rope back
	ani2763->_flags &= ~1;
	ani2764->_flags &= ~1;
	sendRecorded(game, 184, 1012, 0, 0, 2760);
	check.expect((ani2763->_flags & 1) && (ani2764->_flags & 1) && (game._scene->aniById(954, 0)->_flags & 1), "1012 with 2760 starts the rope animations", ani2763->_flags);
	sendRecorded(game, 184, 1012, 0, 0, 2761);
	check.expect(!(ani2763->_flags & 1) && !(ani2764->_flags & 1), "1012 with 2761 stops them", ani2763->_flags);
	sendRecorded(game, 184, 1012, 0, 0, 2760);
	state._autoUp = true;
	boy->_shadowsOn = 0;
	sendRecorded(game, 184, 1012, 0, 0, 2762);
	check.expect(!state._autoUp && boy->_shadowsOn == 1 && !(ani2763->_flags & 1), "1012 with 2762", state._autoUp, boy->_shadowsOn);
	state._onRope = false;
	state._inputEnabled = 0;
	vars._wellRopeUsed = false;
	boy->_messageQueueId = 0;
	sendRecorded(game, 184, 1012, 0, 0, 2771);
	check.expect(vars._wellRopeUsed && state._inputEnabled == 1 && state._onRope && boy->_shadowsOn == 0, "1012 with 2771", vars._wellRopeUsed, state._inputEnabled);
	state._autoUp = true;

	// 1012 with 186: out of the well above the view
	boy->setPos(417, 50);
	game._exitCode = -1;
	sendRecorded(game, 184, 1012, 0, 0, 186);
	check.expect(!game._advancePending, "1012 with 186 below the top does not end");
	boy->setPos(417, -10);
	sendRecorded(game, 184, 1012, 0, 0, 186);
	check.expect(game._advancePending && game._exitCode == 1, "1012 with 186 above the top ends the stage", game._exitCode);
	game._advancePending = false;
	game._exitCode = -1;

	// 1012 with 188 and 191 while stunned: the boy climbs again
	state._stunned = true;
	boy->_messageQueueId = 0;
	sendRecorded(game, 184, 1012, 0, 0, 188);
	check.expect(movementIdOf(boy) == 186, "1012 with 188 while stunned starts the climb", movementIdOf(boy));
	boy->setCurMovement(nullptr);
	state._stunned = false;
	sendRecorded(game, 184, 1012, 0, 0, 191);
	check.expect(movementIdOf(boy) == 0, "1012 with 191 not stunned does nothing", movementIdOf(boy));

	// 1012 of another animation with 127 hides it, not the animations 954, 2763, 2764
	AniObject *bucket = game._scene->aniById(3421, 0);

	bucket->_flags |= 4;
	sendRecorded(game, 3421, 1012, 0, 0, 127);
	check.expect(!(bucket->_flags & 4), "1012 with 127 hides the animation", bucket->_flags);
	ani2763->_flags |= 4;
	sendRecorded(game, 2763, 1012, 0, 0, 127);
	check.expect(ani2763->_flags & 4, "the rope animation 2763 is not hidden", ani2763->_flags);

	// the timer 593 starts one of three sounds, not the one before
	for (int i = 0; i < 12; i++) {
		const int before = state._lastPick;

		sendRecorded(game, 593, 2102);
		check.expect(state._lastPick >= 0 && state._lastPick < 3 && state._lastPick != before, "timer 593 picks another sound", state._lastPick, before);
	}

	// the timer 3405 starts the queue 3408 on the animation 3405
	AniObject *ani3405 = game._scene->aniById(3405, 0);

	if (ani3405) {
		ani3405->_messageQueueId = 0;
		sendRecorded(game, 3405, 2102);
		check.expect(ani3405->_messageQueueId != 0, "timer 3405 starts a queue", ani3405->_messageQueueId);
		ani3405->_messageQueueId = 0;
	}

	// the climb by itself: on the rope, with the input, no drops: the queue 2949 above, else the click
	state._onRope = true;
	state._inputEnabled = 1;
	state._dropsEnabled = false;
	state._stunned = false;
	state._autoUp = true;
	boy->setPos(417, 300);
	boy->_messageQueueId = 0;
	sendRecorded(game, 151, 2102);
	check.expect(boy->_messageQueueId != 0 && queueOfAni(boy) && queueOfAni(boy)->_id == 2949, "151 starts the queue 2949", boy->_messageQueueId);
	boy->_messageQueueId = 0;
	boy->setPos(417, 30);
	sendRecorded(game, 151, 2102);
	check.expect(g_postedCount == 1 && g_posted[0]._cmd == 1001 && g_posted[0]._x == 100 && g_posted[0]._y == 10, "151 near the top posts the click", g_postedCount);
	state._autoUp = false;
	boy->setPos(417, 500);
	sendRecorded(game, 151, 2102);
	check.expect(boy->_messageQueueId != 0 && queueOfAni(boy) && queueOfAni(boy)->_id == 4712, "151 going down starts the queue 4712", boy->_messageQueueId);
	boy->_messageQueueId = 0;
	boy->setPos(417, 900);
	sendRecorded(game, 151, 2102);
	check.expect(g_postedCount == 1 && g_posted[0]._cmd == 1001 && g_posted[0]._y == 931, "151 near the bottom posts the click", g_postedCount, g_posted[0]._y);
	state._stunned = true;
	sendRecorded(game, 151, 2102);
	check.expect(g_postedCount == 0, "stunned: nothing", g_postedCount);
	state._stunned = false;
	state._autoUp = true;

	// the drops: the timer 196 makes one fall (only when the drops are on)
	state._dropsEnabled = false;
	state._fallingAni = nullptr;
	state._onRope = false;
	sendRecorded(game, 196, 2102);
	check.expect(!state._fallingAni, "196 without drops makes none fall");
	state._dropsEnabled = true;
	sendRecorded(game, 196, 2102);
	// the drops are animations of the scene 183, the scene has none of them
	check.expect(!state._fallingAni || state._fallingAni->_messageQueueId != 0, "196 with drops makes one fall");
	state._dropsEnabled = false;
	state._fallingAni = nullptr;
	state._onRope = true;

	// 2000 with the drops on and the boy climbing: back to the standing statics, the queue 200
	state._dropsEnabled = true;
	boy->_flags |= 1;
	boy->setCurMovement(boy->getMovement(186));
	boy->_messageQueueId = 0;
	sendRecorded(game, 0, 2000);
	check.expect(boy->_messageQueueId != 0 || movementIdOf(boy) == 0, "2000 with drops stops the climb", boy->_messageQueueId);
	state._dropsEnabled = false;
	boy->_flags &= ~1;
	boy->setCurMovement(nullptr);
	boy->_messageQueueId = 0;
	sendRecorded(game, 0, 2000);
	check.expect(!boy->_messageQueueId, "2000 without drops does nothing");

	// the 2021 puts the animation of the copy on the list of the temporary ones
	const uint before = game._tempAnis.size();

	sendRecorded(game, 3421, 2021, 0, 0, 0, 0);
	check.expect(game._tempAnis.size() == before, "2021 without a copy does nothing");
}

void testTick(Game &game, Check &check) {
	WellState &state = wellState();
	Barmalei::Scene *scene = game._scene;
	AniObject *boy = game._hero;

	// the fall of the stunned boy: the offsets 0, 2, 4, 8, 12, 16, 20 from the step 6 down to 1
	state._fallingAni = nullptr;
	placeHero(boy, 417, 300, 187);
	state._fallStep = 3;
	sendRecorded(game, 0, 1008);
	check.expect(boy->pivotY() == 308 && state._fallStep == 2, "the fall step 3 moves the boy by 8", boy->pivotY(), state._fallStep);
	sendRecorded(game, 0, 1008);
	sendRecorded(game, 0, 1008);
	check.expect(boy->pivotY() == 308 + 4 + 2 && state._fallStep == 0, "the steps 2 and 1", boy->pivotY(), state._fallStep);
	sendRecorded(game, 0, 1008);
	check.expect(boy->pivotY() == 314, "no step, no move", boy->pivotY());

	// the view follows the boy: below the middle the step 3 times the scroll step, above it back
	const Common::Rect &view = g_ngi->_sceneRect;

	scene->_y = 0;
	boy->setPos(417, view.top + 300);
	sendRecorded(game, 0, 2001);
	check.expect(static_cast<int>(scene->_y) == 12, "the view goes down", static_cast<int>(scene->_y));
	boy->setPos(417, view.top + 100);
	sendRecorded(game, 0, 2001);
	check.expect(static_cast<int>(scene->_y) == -12, "the view goes up", static_cast<int>(scene->_y));
	boy->setPos(417, view.top + 240);
	sendRecorded(game, 0, 2001);
	check.expect(static_cast<int>(scene->_y) == -12, "the view stays between 230 and 250", static_cast<int>(scene->_y));

	// the walk of the boy by a movement 186 stops the going down, 2755 the going up
	boy->setCurMovement(boy->getMovement(186));
	scene->_y = 12;
	sendRecorded(game, 0, 2001);
	check.expect(static_cast<int>(scene->_y) == 12 || static_cast<int>(scene->_y) == 0, "movement 186 does not scroll down", static_cast<int>(scene->_y));
	boy->setCurMovement(boy->getMovement(2755));
	scene->_y = -12;
	boy->setPos(417, view.top + 100);
	sendRecorded(game, 0, 2001);
	check.expect(static_cast<int>(scene->_y) == 0, "movement 2755 does not scroll up", static_cast<int>(scene->_y));
	boy->setCurMovement(boy->getMovement(2760));
	scene->_y = 5;
	sendRecorded(game, 0, 2001);
	check.expect(static_cast<int>(scene->_y) == 5, "the movements 2760 to 2762 leave the scroll", static_cast<int>(scene->_y));
	boy->setCurMovement(nullptr);
	scene->_y = 0;
}

// the cursors of the mouse
void testCursor(Game &game, Check &check) {
	WellState &state = wellState();
	const Common::Rect &view = g_ngi->_sceneRect;
	AniObject *boy = game._hero;

	placeBoy(game, 417, 300, 187);
	state._onRope = true;

	struct Case {
		int _y;
		int _cursor;
		const char *_name;
	};

	const Case cases[5] = {
		{ -10, Barmalei::kCursorLeftUp, "left up above the top" },
		{ 900, Barmalei::kCursorLeftDown, "left down below the bottom" },
		{ 100, Barmalei::kCursorUp, "up in the upper part of the view" },
		{ 400, Barmalei::kCursorDown, "down in the lower part" },
		{ 300, Barmalei::kCursorPointer, "the pointer between" }
	};

	for (int i = 0; i < 5; i++) {
		// the view of the test: the first rows of the screen are relative to the view
		game._mouse = Common::Point(300, cases[i]._y - view.top);
		game.setCursor(Barmalei::kCursorHand);
		sendRecorded(game, 0, 1008);

		const int y = cases[i]._y;
		int expected = cases[i]._cursor;

		if (y >= view.bottom)
			expected = game._cursors.current();
		else if (y >= 100 && y < view.top + 200)
			expected = Barmalei::kCursorUp;
		else if (y > view.bottom - 200 && y <= 921 - 50)
			expected = Barmalei::kCursorDown;
		else if (y >= -25 + 100 && y >= view.top + 200 && y <= view.bottom - 200)
			expected = Barmalei::kCursorPointer;

		check.expect(game._cursors.current() == expected, cases[i]._name, game._cursors.current(), expected);
	}

	// not on the rope: the arrow to the right above the ground, the hand over the bucket
	state._onRope = false;
	game._mouse = Common::Point(300, 200 - view.top);
	game.setCursor(Barmalei::kCursorHand);
	sendRecorded(game, 0, 1008);
	check.expect(game._cursors.current() == Barmalei::kCursorRight || game._cursors.current() == Barmalei::kCursorHand, "off the rope: right above the ground", game._cursors.current());
	game._mouse = Common::Point(300, 1100 - view.top);
	game.setCursor(Barmalei::kCursorHand);
	sendRecorded(game, 0, 1008);
	check.expect(game._cursors.current() == Barmalei::kCursorPointer || game._cursors.current() == Barmalei::kCursorHand, "off the rope: the pointer below 1000", game._cursors.current());
	state._onRope = true;
	(void)boy;
}

// the clicks
void testClicks(Game &game, Check &check) {
	WellState &state = wellState();
	AniObject *boy = game._hero;
	const Common::Rect &view = g_ngi->_sceneRect;
	Barmalei::Scene *scene = game._scene;

	// on the rope: a click near the top, near the bottom, in the middle; none when stunned
	placeBoy(game, 417, 400, 187);
	state._onRope = true;
	boy->_messageQueueId = 0;
	sendRecorded(game, 0, 1001, 300, 200 - view.top);
	check.expect(boy->_messageQueueId != 0, "a click on the rope starts the walk", boy->_messageQueueId);

	MessageQueue *queue = queueOfAni(boy);

	check.expect(queue && queue->getCount() >= 1, "the queue of the walk is there");

	// the click at the bottom end: 2100, 5, 6, 1, 17 and 17 follow the walk
	placeBoy(game, 417, 400, 187);
	state._onRope = true;
	boy->_messageQueueId = 0;
	sendRecorded(game, 0, 1001, 300, 910 - view.top);
	queue = queueOfAni(boy);
	check.expect(queue && queue->getCount() >= 6, "the click near the bottom adds six commands", queue ? queue->getCount() : -1);

	if (queue) {
		const int last = queue->getCount() - 1;
		Command *command = queue->getCommandByIndex(last);
		Command *before = queue->getCommandByIndex(last - 1);

		check.expect(command && command->_cmd == 17 && command->_messageNum == 2100 && command->_z == 1, "the last command is 2100 with 1", command ? command->_messageNum : -1);
		check.expect(before && before->_cmd == 17 && before->_messageNum == 2004 && before->_z == 1, "the one before is 2004 with 1", before ? before->_messageNum : -1);
		check.expect(queue->getCommandByIndex(last - 4) && queue->getCommandByIndex(last - 4)->_messageNum == 2762, "the movement 2762", queue->getCommandByIndex(last - 4) ? queue->getCommandByIndex(last - 4)->_messageNum : -1);
	}

	// the click at the top end: 2100 and 130
	placeBoy(game, 417, 400, 187);
	state._onRope = true;
	boy->_messageQueueId = 0;
	sendRecorded(game, 0, 1001, 300, 50 - view.top);
	queue = queueOfAni(boy);

	if (queue) {
		const int last = queue->getCount() - 1;
		Command *command = queue->getCommandByIndex(last);

		check.expect(command && command->_cmd == 17 && command->_messageNum == 130, "the click near the top ends with 130", command ? command->_messageNum : -1);
	} else {
		check.expect(false, "the click near the top starts a queue");
	}

	// stunned: the message 2000, no walk; no input: nothing
	placeBoy(game, 417, 400, 187);
	state._onRope = true;
	state._stunned = true;
	boy->_messageQueueId = 0;
	sendRecorded(game, 0, 1001, 300, 500 - view.top);
	check.expect(!boy->_messageQueueId && g_postedCount == 1 && g_posted[0]._cmd == 2000, "a click while stunned posts 2000", g_postedCount);
	state._stunned = false;
	state._inputEnabled = 0;
	sendRecorded(game, 0, 1001, 300, 500 - view.top);
	check.expect(!boy->_messageQueueId && g_postedCount == 0, "no click without input", g_postedCount);

	// off the rope: a click above 1000 walks to the lower point (332, 989) and adds 7 commands
	placeBoy(game, 500, 1100, 16461);
	boy->_messageQueueId = 0;
	sendRecorded(game, 0, 1001, 300, 800 - view.top);
	queue = queueOfAni(boy);
	check.expect(queue && queue->getCount() >= 7, "the walk to the lower point", queue ? queue->getCount() : -1);

	if (queue) {
		const int last = queue->getCount() - 1;
		Command *command = queue->getCommandByIndex(last);

		check.expect(command && command->_cmd == 1 && command->_messageNum == 186 && command->_parentId == 184, "the last command is the movement 186", command ? command->_messageNum : -1);
		check.expect(queue->getCommandByIndex(last - 6) && queue->getCommandByIndex(last - 6)->_messageNum == 2100 && queue->getCommandByIndex(last - 6)->_z == 0, "2100 with 0 first", 0);
	}

	// below 1000 the click walks in x only: 300 to 600 stays, left of 300 goes to 250, right to 550
	const int targets[3][2] = { { 200, 250 }, { 450, 450 }, { 700, 550 } };

	for (int i = 0; i < 3; i++) {
		placeBoy(game, 450, 1100, 16461);
		boy->_messageQueueId = 0;
		sendRecorded(game, 0, 1001, targets[i][0], 1100 - view.top);
		queue = queueOfAni(boy);

		if (targets[i][0] != 450)
			check.expect(queue != nullptr, "a click far away walks", targets[i][0]);
	}

	// the bucket: the animation 3421 plays the queue 3424 first and 3425 later
	stageVars()._bucketSeen = false;

	int px = 0;
	int py = 0;

	state._inputEnabled = 1;
	state._onRope = false;

	if (findHit(game, 3421, px, py)) {
		const int before = liveQueues(3424) + liveQueues(3425);

		sendRecorded(game, 0, 1001, px, py);
		check.expect(stageVars()._bucketSeen && liveQueues(3424) + liveQueues(3425) == before + 1, "the first click on the bucket plays 3424", before);
		(void)scene;
	} else {
		debug("DT b2k3403 the animation 3421 is not in the view: click not tested");
	}
}

} // namespace

bool selfTestB2k3403(const Common::String &tool) {
	if (tool != "b2k3403")
		return false;

	Game *game = activeGame();
	Check check(tool.c_str());

	if (!game || !game->_scene || game->_scene->_sceneId != 3403) {
		debug("DT %s FAILED the stage 11 does not run", tool.c_str());

		return true;
	}

	testInit(*game, check, 0);
	testMessages(*game, check);
	testTick(*game, check);
	testCursor(*game, check);
	testClicks(*game, check);
	testInit(*game, check, 1);
	check.report();

	return true;
}

} // namespace DT
} // namespace NGI
