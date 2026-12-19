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
#include "ngi/debugger/dt-internal.h"
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/barmalei/picker.h"
#include "ngi/adv/barmalei/scene.h"
#include "ngi/adv/barmalei2000/game.h"
#include "ngi/adv/barmalei2000/inventory.h"
#include "ngi/adv/barmalei2000/scene1673.h"
#include "ngi/adv/barmalei2000/statusbar.h"
#include "ngi/adv/barmalei2000/stagetools.h"

namespace NGI {
namespace DT {

namespace {

using namespace Barmalei2000;

struct Check {
	uint _cases = 0;
	uint _failed = 0;

	void expect(bool ok, const char *what, int a = 0, int b = 0) {
		_cases++;

		if (!ok) {
			_failed++;
			debug("DT b2k1673 FAILED %s %d %d", what, a, b);
		}
	}
};

// the queues of the global list that carry the id
int liveQueues(int id) {
	int count = 0;

	for (uint i = 0; i < g_ngi->_globalMessageQueueList->size(); i++) {
		if ((*g_ngi->_globalMessageQueueList)[i]->_id == id)
			count++;
	}

	return count;
}

// the last queue of the global list that carries the id
MessageQueue *lastQueue(int id) {
	MessageQueue *found = nullptr;

	for (uint i = 0; i < g_ngi->_globalMessageQueueList->size(); i++) {
		if ((*g_ngi->_globalMessageQueueList)[i]->_id == id)
			found = (*g_ngi->_globalMessageQueueList)[i];
	}

	return found;
}

// the queue of the global list that holds a command of the kind, number and parent
MessageQueue *queueWithCommand(int kind, int number, int parent) {
	for (uint i = g_ngi->_globalMessageQueueList->size(); i > 0; i--) {
		MessageQueue *queue = (*g_ngi->_globalMessageQueueList)[i - 1];

		for (uint j = 0; j < queue->getCount(); j++) {
			Command *command = queue->getCommandByIndex(j);

			if (command->_cmd == kind && command->_messageNum == number && command->_parentId == parent)
				return queue;
		}
	}

	return nullptr;
}

// an animation stands at the point in the statics and is shown
void placeAni(AniObject *ani, int x, int y, int staticsId) {
	ani->setCurMovement(nullptr);
	ani->setCurStatics(ani->getStatic(staticsId));
	ani->setPos(x, y);
	ani->_flags |= 4;
	ani->_flags &= ~1;
}

// the message goes to the handler of the stage like a message of the window
void send(Game &game, int parent, int kind, int x = 0, int y = 0, int z = 0, int param = 0) {
	Message *message = new Message(parent, kind, x, y, z, 1, 0, 0, 0);

	message->_param = param;
	game.post(message);
}

// the point of the view where the scene finds the animation, false when there is none
bool findHit(Game &game, int id, int &x, int &y) {
	const Common::Rect &view = g_ngi->_sceneRect;

	for (int py = view.top; py < view.bottom; py += 3) {
		for (int px = view.left; px < view.right; px += 3) {
			if (static_cast<uint16>(game._scene->hitTest(px, py, nullptr)) == id) {
				x = px - view.left;
				y = py - view.top;

				return true;
			}
		}
	}

	return false;
}

// the view of the scene is at the point, 800 wide and 480 high
void setView(int left) {
	g_ngi->_sceneRect = Common::Rect(left, 0, left + 799, 479);
}

// Scene1673_init (41B740) after the start of the stage, nothing is left of an entry
void testInit(Game &game, Check &check) {
	Barmalei::Scene *scene = game._scene;
	JungleState &state = jungleState();
	StageVars &vars = stageVars();
	const int width = Barmalei::backgroundWidth(scene);

	check.expect(game._stage == 0 && scene && scene->_sceneId == 1673, "stage 0 runs scene 1673", game._stage);
	check.expect(width == 1800, "the picture is 1800 wide", width);
	check.expect(game._handler != nullptr && game._status && game._status->_sceneId == 965, "handler and status scene are set");
	check.expect(game._hero && (game._hero->_id & 0xFFFF) == 430, "the hero is the animation 430");
	check.expect(aniOf(game, 560) != nullptr && aniOf(game, 1164) != nullptr, "the parrot and the boy 1164 are in the scene");
	check.expect(aniOf(game, 560)->pivotX() == 2000 && aniOf(game, 560)->pivotY() == 0, "the parrot is at 2000, 0", aniOf(game, 560)->pivotX(), aniOf(game, 560)->pivotY());

	// StatusBar_init (1030, 6, 100, 1821, 1029, 0, 0, 0, 0): no marker, no cells
	Barmalei2000::StatusBar &bar = *game._statusBar;

	check.expect(bar._iconIds[0] == 1030 && bar._counts[0] == 6 && bar._ticks == 100 && bar._goalId == 1821, "status bar set up", bar._iconIds[0], bar._counts[0]);
	check.expect(bar._markerIds[0] == 0 && bar._markerIds[1] == 0 && bar._iconIds[1] == 0 && bar._counts[1] == 0, "status bar has no marker and no second row");
	check.expect(bar._mode == Barmalei::StatusBar::kModeNone, "status bar mode", bar._mode);

	for (int i = 0; i < 6; i++)
		check.expect(game._status->aniById(1030, i) != nullptr, "an icon of the first row", i);

	check.expect(game._status->aniById(1030, 6) == nullptr, "no seventh icon");

	// the exit -1 builds no queue and leaves the parrot with the hero
	check.expect(state._parrotFollows, "the parrot follows");
	check.expect(game._entryQueue == nullptr, "no entry queue");
	check.expect(vars._parrotX == -1 && vars._parrotY == -1, "parrot point stays -1", vars._parrotX, vars._parrotY);
	check.expect(state._meetX == 1915 && state._meetY == -65, "meeting point 85, 65 from the parrot", state._meetX, state._meetY);
	check.expect(!state._inputEnabled && !state._heldId && !state._standing && !state._chaseState, "state is clear");

	// the birds: five at the points of the table (the area flock has 3 or 4 more)
	const int ids[5] = {1228, 1169, 1167, 1171, 1165};
	const int bx[5] = {450, 710, 1150, 1450, 2150};
	const int by[5] = {400, 410, 400, 410, 370};
	int near = 0;

	for (int i = 0; i < 5; i++) {
		AniObject *bird = aniOf(game, ids[i]);

		if (bird && ABS(bird->pivotX() - bx[i]) <= 3 && ABS(bird->pivotY() - by[i]) <= 3)
			near++;
	}

	check.expect(near == 5, "the five birds stand at the points of the table", near);

	int birds = 0;
	const uint16 kBirdIds[10] = {1165, 1166, 1167, 1168, 1169, 1170, 1171, 1172, 1228, 1479};

	for (uint i = 0; i < scene->_aniObjects.size(); i++) {
		for (int j = 0; j < 10; j++)
			birds += (scene->_aniObjects[i]->_id & 0xFFFF) == kBirdIds[j];
	}

	check.expect(birds == 8 || birds == 9, "five birds and three or four of the area", birds);

	// the pictures that move with the view: six, then the copies of 1677, 1676, 1675
	check.expect(state._scrolled.size() == 9, "nine pictures move with the view", state._scrolled.size());

	PictureObject *copy1677 = scene->pictureById(1677, 1);
	PictureObject *copy1676 = scene->pictureById(1676, 1);
	PictureObject *copy1675 = scene->pictureById(1675, 1);

	check.expect(copy1677 && copy1677->pivotX() == 0 && copy1677->pivotY() == 0, "copy of 1677 at 0, 0");
	check.expect(copy1676 && copy1676->pivotX() == 1600 && copy1676->pivotY() == 0, "copy of 1676 at 1600, 0");
	check.expect(copy1675 && copy1675->pivotX() == 1750 && copy1675->pivotY() == 0 && static_cast<int>(copy1675->_z) == 52, "copy of 1675 at 1750, 0, z 52");
	check.expect(state._scrolled.size() == 9 && state._scrolled[6] == copy1677 && state._scrolled[7] == copy1676 && state._scrolled[8] == copy1675, "the copies end the list");

	for (int i = 0; i < 6; i++) {
		const int id[6] = {1675, 1676, 1677, 1713, 1714, 1715};

		check.expect(state._scrolled.size() == 9 && state._scrolled[i] == scene->pictureById(id[i], 0), "the first six pictures", id[i]);
	}

	// ambient messages, scroll step and limits, hour glass
	check.expect(vars._ambientCount == 3 && vars._ambientIds && vars._ambientIds[0] == 4573 && vars._ambientIds[1] == 4574 && vars._ambientIds[2] == 4575, "ambient messages 4573 to 4575");
	check.expect(g_ngi->_scrollSpeed == 4, "scroll step", g_ngi->_scrollSpeed);
	check.expect(game._scrollLimits._left == 50 && game._scrollLimits._right == width + 100, "scroll limits", game._scrollLimits._left, game._scrollLimits._right);
	check.expect(game._cursors.current() == Barmalei::kCursorTime, "the hour glass shows", game._cursors.current());
}

// Scene1673_buildRunQueue (41B4A0)
void testRunQueue(Game &game, Check &check) {
	JungleState &state = jungleState();
	AniObject *hero = game._hero;
	Barmalei::Scene *scene = game._scene;
	const int width = Barmalei::backgroundWidth(scene);

	placeAni(hero, 400, 350, 77);

	// a point beyond the width less 150 is for the parrot to cross: without it one command goes
	state._parrotFollows = false;

	MessageQueue *blocked = buildJungleRunQueue(game, false, 0, width - 149, 350, -1, -1);

	check.expect(blocked && blocked->_id == 0x399B && blocked->getCount() == 1, "blocked queue id and size", blocked ? blocked->_id : -1, blocked ? blocked->getCount() : -1);
	check.expect(blocked && blocked->getCommandByIndex(0) && blocked->getCommandByIndex(0)->_cmd == 18 && blocked->getCommandByIndex(0)->_messageNum == 3003 && blocked->getCommandByIndex(0)->_parentId == 0, "blocked command is 18, 3003");
	delete blocked;

	MessageQueue *open = buildJungleRunQueue(game, false, 0, width - 150, 350, -1, -1);

	check.expect(open && open->_id != 0x399B, "width less 150 is open");
	delete open;

	state._parrotFollows = true;

	MessageQueue *beyond = buildJungleRunQueue(game, false, 0, width - 149, 350, -1, -1);

	check.expect(beyond && beyond->_id != 0x399B, "the parrot crosses: a walk");
	delete beyond;

	// the hero stands at 400 and does not move: a point 60 away is the same place
	struct Case {
		bool _fit;
		int _x;
		bool _queue;
	} cases[] = {
		{false, 400, false},
		{false, 460, false},
		{false, 340, false},
		{false, 461, true},
		{false, 339, true},
		{true, 405, false},
		{true, 395, false},
		{true, 406, true},
		{true, 394, true},
		{true, 460, true},
		{true, 400, false}
	};

	for (uint i = 0; i < ARRAYSIZE(cases); i++) {
		MessageQueue *queue = buildJungleRunQueue(game, cases[i]._fit, 0, cases[i]._x, 350, -1, -1);

		check.expect((queue != nullptr) == cases[i]._queue, "queue for the distance", i, queue != nullptr);
		delete queue;
	}

	// a hero in a movement walks on whatever the distance
	Movement *walk = hero->getMovement(319);

	check.expect(walk != nullptr, "the hero has the movement 319");

	if (walk) {
		hero->setCurMovement(walk);

		MessageQueue *queue = buildJungleRunQueue(game, false, 0, 410, 350, -1, -1);

		check.expect(queue != nullptr, "a walking hero gets a queue for a short distance");
		delete queue;
		hero->setCurMovement(nullptr);
		hero->setCurStatics(hero->getStatic(77));
	}

	// a point left of 50 is 80: from 130 the distance is 50 (none), from 49 it would be 81
	placeAni(hero, 130, 350, 77);

	MessageQueue *queue = buildJungleRunQueue(game, false, 0, 49, 350, -1, -1);

	check.expect(queue == nullptr, "49 becomes 80, 50 from 130");
	delete queue;
	queue = buildJungleRunQueue(game, false, 0, 50, 350, -1, -1);
	check.expect(queue != nullptr, "50 stays, 80 from 130");
	delete queue;

	// the start point of the call is the one that counts when it is not -1, -1
	queue = buildJungleRunQueue(game, false, 0, 140, 350, 100, 350);
	check.expect(queue == nullptr, "from the point 100 the distance to 140 is 40");
	delete queue;
	queue = buildJungleRunQueue(game, false, 0, 161, 350, 100, 350);
	check.expect(queue != nullptr, "from the point 100 the distance to 161 is 61");
	delete queue;

	// the view stops moving against the new direction
	placeAni(hero, 400, 350, 77);

	struct Scroll {
		int _x;
		int _scene;
		int _expected;
	} scrolls[] = {
		{800, -5, 0},
		{800, 5, 5},
		{800, 0, 0},
		{100, 5, 0},
		{100, -5, -5},
		{420, -5, -5}
	};

	for (uint i = 0; i < ARRAYSIZE(scrolls); i++) {
		scene->_x = scrolls[i]._scene;
		delete buildJungleRunQueue(game, false, 0, scrolls[i]._x, 350, -1, -1);
		check.expect(static_cast<int>(scene->_x) == scrolls[i]._expected, "scroll of the scene after the run queue", i, static_cast<int>(scene->_x));
	}

	scene->_x = 0;
	state._parrotFollows = true;
}

// Scene1673_parrotTimer (419A90)
void testParrotTimer(Game &game, Check &check) {
	AniObject *parrot = aniOf(game, 560);

	check.expect(game._scene->queueById(2746) != nullptr, "the scene has the queue 2746");

	// no entry queue: nothing
	placeAni(parrot, 300, 0, 2977);
	setView(0);

	int before = liveQueues(2746);

	jungleParrotTimer(game);
	check.expect(liveQueues(2746) == before, "no entry queue, no timer queue", liveQueues(2746) - before);

	// the parrot left of the right edge, at the top and not moving
	MessageQueue *entry = new MessageQueue(1);

	game._entryQueue = entry;
	before = liveQueues(2746);
	jungleParrotTimer(game);
	check.expect(liveQueues(2746) == before + 1, "the queue 2746 goes to the parrot", liveQueues(2746) - before);

	// moving: nothing
	Ani::queueMessageQueue(parrot, nullptr);
	parrot->_flags |= 1;
	before = liveQueues(2746);
	jungleParrotTimer(game);
	check.expect(liveQueues(2746) == before, "a moving parrot gets no queue", liveQueues(2746) - before);
	parrot->_flags &= ~1;

	// below the top: nothing
	parrot->setPos(300, 1);
	jungleParrotTimer(game);
	check.expect(liveQueues(2746) == before, "a parrot below the top gets no queue", liveQueues(2746) - before);

	// at the right edge of the view (799) or beyond: nothing, one pixel inside: the queue
	parrot->setPos(799, 0);
	jungleParrotTimer(game);
	check.expect(liveQueues(2746) == before, "a parrot at the right edge gets no queue", liveQueues(2746) - before);

	parrot->setPos(798, 0);
	jungleParrotTimer(game);
	check.expect(liveQueues(2746) == before + 1, "a parrot inside the view gets the queue", liveQueues(2746) - before);

	game._entryQueue = nullptr;
	delete entry;
	Ani::queueMessageQueue(parrot, nullptr);
	parrot->setPos(2000, 0);
}

// 130, 284, 361, 359, 2100: the small messages
void testSmallMessages(Game &game, Check &check) {
	JungleState &state = jungleState();
	AniObject *parrot = aniOf(game, 560);

	// 2100: the scene takes clicks, the hour glass when it does not
	game.setCursor(Barmalei::kCursorPointer);
	send(game, 0, 2100, 0, 0, 1);
	check.expect(state._inputEnabled == 1 && game._cursors.current() == Barmalei::kCursorPointer, "2100 with 1 enables the input", state._inputEnabled);
	send(game, 0, 2100, 0, 0, 0);
	check.expect(state._inputEnabled == 0 && game._cursors.current() == Barmalei::kCursorTime, "2100 with 0 shows the hour glass", state._inputEnabled);

	// 284: the parrot is hidden (the animation 282 of the pid 593 is not in this scene)
	parrot->_flags |= 4;
	send(game, 0, 284);
	check.expect(!(parrot->_flags & 4), "284 hides the parrot");
	parrot->_flags |= 4;
	send(game, 593, 284);
	check.expect(parrot->_flags & 4, "284 for 593 does not touch the parrot");

	// 361: the step of the animation
	send(game, 560, 361, 3, 4);
	check.expect(parrot->_stepX == 3 && parrot->_stepY == 4 && parrot->_stepLimitX == 0 && parrot->_stepLimitY == 0, "361 sets the step", parrot->_stepX, parrot->_stepY);
	send(game, 560, 361, 0, 0);

	// 359: the global handler sets the depth, only the movement 140 makes it 60
	parrot->_z = 0;
	send(game, 560, 359, 0, 0, 7);
	check.expect(static_cast<int>(parrot->_z) == 7, "359 without the movement 140 leaves the depth of the message", static_cast<int>(parrot->_z));
	parrot->_z = 40;

	// 2004 with the parent 0 starts the fade of the music
	state._fadeMusic = false;
	send(game, 0, 2004);
	check.expect(state._fadeMusic, "2004 for 0 fades the music");
	state._fadeMusic = false;

	// 2004 of the parrot: 3 attaches it, 4 lets it go and sets the step, 1 clears the parrot point
	StageVars &vars = stageVars();

	send(game, 560, 2004, 0, 0, 3);
	check.expect(game._parrot.ani() == parrot, "2004 z 3 attaches the parrot");
	send(game, 560, 2004, 0, 0, 4);
	check.expect(game._parrot.ani() == nullptr && parrot->_stepX == 2 && parrot->_stepY == 0 && parrot->_stepLimitX == 0, "2004 z 4 releases the parrot", parrot->_stepX, parrot->_stepY);
	parrot->_stepX = 0;
	vars._parrotX = 5;
	vars._parrotY = 6;

	const int queues = liveQueues(3943);

	send(game, 560, 2004, 0, 0, 1);
	check.expect(vars._parrotX == -1 && vars._parrotY == -1, "2004 z 1 clears the parrot point", vars._parrotX, vars._parrotY);
	check.expect(liveQueues(3943) == queues + 1, "2004 z 1 starts the queue 3943", liveQueues(3943) - queues);
	send(game, 560, 2004, 0, 0, 2);
	Ani::queueMessageQueue(parrot, nullptr);
	parrot->setPos(2000, 0);

	// 130: the status bar is refreshed, with 7 the stage ends by the exit 1
	send(game, 0, 130, 0, 0, 2);
	check.expect(!game._advancePending && game._exitCode == -1, "130 with another number does not end the stage", game._exitCode);
	send(game, 0, 130, 0, 0, 7);
	check.expect(game._advancePending && game._exitCode == 1, "130 with 7 ends the stage by the exit 1", game._exitCode);
	game._advancePending = false;
	game._exitCode = -1;
}

// 285: the movement of the boy ends and the parrot comes to him
void testBoyMovementEnded(Game &game, Check &check) {
	JungleState &state = jungleState();
	StageVars &vars = stageVars();
	AniObject *hero = game._hero;
	AniObject *parrot = aniOf(game, 560);

	placeAni(hero, 600, 350, 77);
	hero->setCurMovement(hero->getMovement(319));
	check.expect(hero->currMovement() != nullptr, "the hero walks");

	// the parrot does not follow: the place is the hero plus 29, 32 and the queue 2971 runs on it
	state._parrotFollows = false;

	const int queues = liveQueues(2971);

	send(game, 430, 285);
	check.expect(parrot->pivotX() == 629 && parrot->pivotY() == 382, "the parrot comes to the hero", parrot->pivotX(), parrot->pivotY());
	check.expect(liveQueues(2971) == queues + 1, "the queue 2971 runs on the parrot", liveQueues(2971) - queues);
	Ani::queueMessageQueue(parrot, nullptr);

	// the parrot follows: started at depth 100, the parrot point is cleared
	state._parrotFollows = true;
	vars._parrotX = 3;
	vars._parrotY = 3;
	parrot->_z = 0;
	hero->setCurMovement(hero->getMovement(319));
	send(game, 430, 285);
	check.expect(ABS(parrot->pivotX() - 629) < 80 && ABS(parrot->pivotY() - 382) < 80, "the parrot starts near the hero", parrot->pivotX(), parrot->pivotY());
	check.expect(static_cast<int>(parrot->_z) == 100 && game._parrot.ani() == parrot, "the parrot is started at depth 100", static_cast<int>(parrot->_z));
	check.expect(vars._parrotX == -1 && vars._parrotY == -1, "the parrot point is cleared", vars._parrotX, vars._parrotY);

	// no movement: nothing
	Ani::queueMessageQueue(parrot, nullptr);
	state._parrotFollows = false;
	hero->setCurMovement(nullptr);
	hero->setCurStatics(hero->getStatic(77));

	const int now = liveQueues(2971);
	const int parrotX = parrot->pivotX();

	send(game, 430, 285);
	check.expect(liveQueues(2971) == now && parrot->pivotX() == parrotX, "no movement, no change");

	state._parrotFollows = true;
	parrot->setPos(2000, 0);
	game._parrot.release();
	Ani::queueMessageQueue(parrot, nullptr);
}

// 1008: the cursor over the scene
void testCursor(Game &game, Check &check) {
	JungleState &state = jungleState();
	AniObject *hero = game._hero;
	AniObject *parrot = aniOf(game, 560);
	AniObject *chaser = aniOf(game, 1164);
	Common::Point saved = game._mouse;

	const uint16 *ambientIds = stageVars()._ambientIds;
	const int ambientCount = stageVars()._ambientCount;

	setAmbientMessages(nullptr, 0);
	setView(0);
	game._scene->_x = 0;
	placeAni(hero, 300, 350, 77);
	placeAni(parrot, 600, 330, 2977);
	placeAni(chaser, 100, 400, 77);
	game.setCursor(Barmalei::kCursorExcl);

	int x = 0;
	int y = 0;

	// the input is off: the cursor stays
	state._inputEnabled = 0;

	if (findHit(game, 560, x, y)) {
		game._mouse = Common::Point(x, y);
		send(game, 0, 1008);
		check.expect(game._cursors.current() == Barmalei::kCursorExcl, "no input: the cursor stays", game._cursors.current());

		state._inputEnabled = 1;
		send(game, 0, 1008);
		check.expect(game._cursors.current() == Barmalei::kCursorHand, "over the parrot: the hand", game._cursors.current());
	} else {
		debug("DT b2k1673 skipped: no pixel of the parrot");
	}

	state._inputEnabled = 1;

	if (findHit(game, 430, x, y)) {
		game._mouse = Common::Point(x, y);
		send(game, 0, 1008);
		check.expect(game._cursors.current() == Barmalei::kCursorPointer, "over the hero without an item: the pointer", game._cursors.current());
	} else {
		debug("DT b2k1673 skipped: no pixel of the hero");
	}

	if (findHit(game, 1164, x, y)) {
		game._mouse = Common::Point(x, y);
		state._chaseState = 0;
		send(game, 0, 1008);
		check.expect(game._cursors.current() == Barmalei::kCursorPointer, "over the boy 1164 before the chase: the pointer", game._cursors.current());
		state._chaseState = 1;
		send(game, 0, 1008);
		check.expect(game._cursors.current() == Barmalei::kCursorHand, "over the boy 1164 in the chase: the hand", game._cursors.current());
		state._chaseState = 0;
	} else {
		debug("DT b2k1673 skipped: no pixel of the boy 1164");
	}

	// elsewhere: the arrows near the edges the view may scroll to
	setView(300);

	int found = 0;

	for (int px = 0; px < 800; px += 80) {
		for (int py = 20; py < 400; py += 40) {
			const int id = static_cast<uint16>(game._scene->hitTest(300 + px, py, nullptr));

			if (id == 0 || id == 1675 || id == 1676 || id == 1677 || id == 1713 || id == 1714 || id == 1715) {
				int expected = Barmalei::kCursorPointer;

				if (px < 150)
					expected = Barmalei::kCursorLeft;
				else if (px > 649)
					expected = Barmalei::kCursorRight;

				game._mouse = Common::Point(px, py);
				send(game, 0, 1008);
				check.expect(game._cursors.current() == expected, "the cursor near the edges", px, py);
				found++;
			}
		}
	}

	check.expect(found > 10, "scenery points were tested", found);

	// the mouse of a hidden window: the cursor stays
	game._active = false;
	game.setCursor(Barmalei::kCursorExcl);
	game._mouse = Common::Point(20, 100);
	send(game, 0, 1008);
	check.expect(game._cursors.current() == Barmalei::kCursorExcl, "an inactive window does not change the cursor", game._cursors.current());
	game._active = true;

	state._inputEnabled = 0;
	game._mouse = saved;
	setView(0);
	setAmbientMessages(ambientIds, ambientCount);
}


// 1008 and 2001: the view follows the hero, the pictures and the birds move
void testScroll(Game &game, Check &check) {
	JungleState &state = jungleState();
	AniObject *hero = game._hero;
	Barmalei::Scene *scene = game._scene;
	const uint16 *ambientIds = stageVars()._ambientIds;
	const int ambientCount = stageVars()._ambientCount;
	const int width = Barmalei::backgroundWidth(scene);

	setAmbientMessages(nullptr, 0);
	state._inputEnabled = 0;

	struct Case {
		int _heroX;
		int _statics;
		int _viewLeft;
		int _scene;
		int _expected;
		int _shift;
	} cases[] = {
		// facing right: beyond 948 with the view left of it the scroll jumps to the difference
		{1000, 77, 0, 0, 948, 2},
		{1000, 77, 900, 0, 48, 2},
		{1000, 77, 948, 0, 0, 0},
		// beyond the right edge less 400 (399 here) and not at the end of the picture: the step
		{500, 77, 0, 0, 4, 2},
		{500, 77, 0, -4, 4, 2},
		{600, 77, 100, 0, 4, 2},
		// short of it a scroll to the left stops, one to the right goes on
		{300, 77, 0, -4, 0, 0},
		{300, 77, 0, 3, 3, 0},
		// the end of the picture: no step
		{1700, 77, 998, 0, 0, 0},
		// facing left: within 400 of the left edge the view goes back by 8
		{450, 16461, 100, 0, -8, -2},
		{450, 16461, 0, 0, 0, 0},
		{399, 16461, 0, 0, -8, 0},
		{600, 16461, 100, -8, -8, -2},
		{600, 16461, 100, 4, 0, 0},
		{450, 16461, 100, 3, -8, -2}
	};

	for (uint i = 0; i < ARRAYSIZE(cases); i++) {
		setView(cases[i]._viewLeft);
		placeAni(hero, cases[i]._heroX, 350, cases[i]._statics);
		scene->_x = cases[i]._scene;

		const int expected = cases[i]._expected;

		// the end of the picture: the view reaches the width less 3
		if (cases[i]._viewLeft == 998)
			g_ngi->_sceneRect = Common::Rect(width - 802, 0, width - 3, 479);

		// the pictures and the birds go by the negative shift
		Common::Array<int> pictureX;

		for (uint j = 0; j < state._scrolled.size(); j++)
			pictureX.push_back(state._scrolled[j]->pivotX());

		AniObject *bird = aniOf(game, 1228);
		const int birdX = bird->pivotX();

		send(game, 0, 1008);
		check.expect(static_cast<int>(scene->_x) == expected, "scroll of the scene", i, static_cast<int>(scene->_x));

		bool moved = true;

		for (uint j = 0; j < state._scrolled.size(); j++)
			moved = moved && state._scrolled[j]->pivotX() == pictureX[j] - cases[i]._shift;

		check.expect(moved, "the pictures move by the shift", i, cases[i]._shift);
		check.expect(bird->pivotX() == birdX - cases[i]._shift, "the birds move by the shift", i, bird->pivotX() - birdX);
	}

	// 2001 is the scroll alone
	setView(0);
	placeAni(hero, 1000, 350, 77);
	scene->_x = 0;
	send(game, 0, 2001);
	check.expect(static_cast<int>(scene->_x) == 948, "2001 scrolls", static_cast<int>(scene->_x));

	scene->_x = 0;
	setView(0);
	setAmbientMessages(ambientIds, ambientCount);
}

// 1001: a click on the scene
void testClick(Game &game, Check &check) {
	JungleState &state = jungleState();
	AniObject *hero = game._hero;
	AniObject *parrot = aniOf(game, 560);
	setView(0);
	game._scene->_x = 0;
	placeAni(hero, 300, 350, 77);
	placeAni(parrot, 600, 330, 2977);
	placeAni(aniOf(game, 1164), 1500, 400, 77);

	// the click on the ground: a run queue for the hero when the scene takes clicks
	state._inputEnabled = 0;

	uint before = g_ngi->_globalMessageQueueList->size();

	send(game, 0, 1001, 150, 420);
	check.expect(g_ngi->_globalMessageQueueList->size() == before, "no input, no run queue", g_ngi->_globalMessageQueueList->size() - before);

	state._inputEnabled = 1;
	before = g_ngi->_globalMessageQueueList->size();
	send(game, 0, 1001, 150, 420);
	check.expect(g_ngi->_globalMessageQueueList->size() == before + 1, "the click makes a run queue", g_ngi->_globalMessageQueueList->size() - before);
	check.expect(!state._heldId, "nothing is held");
	hero->_flags &= ~1;
	Ani::queueMessageQueue(hero, nullptr);

	// the click near the hero: the same place, nothing
	placeAni(hero, 300, 350, 77);
	before = g_ngi->_globalMessageQueueList->size();
	send(game, 0, 1001, 330, 300);
	check.expect(g_ngi->_globalMessageQueueList->size() == before, "the click near the hero makes no queue", g_ngi->_globalMessageQueueList->size() - before);

	// the click on the parrot goes to the 2103 handler and makes no run queue
	int x = 0;
	int y = 0;

	if (findHit(game, 560, x, y)) {
		before = g_ngi->_globalMessageQueueList->size();
		send(game, 0, 1001, x, y);
		check.expect(g_ngi->_globalMessageQueueList->size() == before, "the click on the parrot makes no run queue", g_ngi->_globalMessageQueueList->size() - before);
	} else {
		debug("DT b2k1673 skipped: no pixel of the parrot");
	}

	// the click beyond the width less 150 without the parrot: the blocked queue, with it a walk
	setView(900);
	placeAni(hero, 1200, 350, 77);
	state._parrotFollows = false;
	Ani::queueMessageQueue(hero, nullptr);

	const int blocked = liveQueues(0x399B);

	send(game, 0, 1001, 780, 300);
	check.expect(liveQueues(0x399B) == blocked + 1, "the click at the end makes the blocked queue", liveQueues(0x399B) - blocked);
	state._parrotFollows = true;
	Ani::queueMessageQueue(hero, nullptr);
	setView(0);
	state._inputEnabled = 0;
}

// 2103: the click on an animation
void testAniClick(Game &game, Check &check) {
	JungleState &state = jungleState();
	AniObject *hero = game._hero;
	AniObject *parrot = aniOf(game, 560);
	AniObject *chaser = aniOf(game, 1164);
	const int width = Barmalei::backgroundWidth(game._scene);

	setView(0);
	placeAni(hero, 300, 350, 77);
	placeAni(chaser, 100, 400, 77);

	// the boy 1164 in the chase gets the queue 1684 and the statics 16461
	state._chaseState = 0;

	int queues = liveQueues(1684);

	send(game, 1164, 2103);
	check.expect(liveQueues(1684) == queues && staticsIdOf(chaser) == 77, "2103 of 1164 before the chase does nothing", liveQueues(1684) - queues);
	state._chaseState = 1;
	send(game, 1164, 2103);
	check.expect(liveQueues(1684) == queues + 1 && Barmalei::staticsIdOf(chaser) == 16461, "2103 of 1164 in the chase", liveQueues(1684) - queues, Barmalei::staticsIdOf(chaser));
	state._chaseState = 0;

	// the parrot must stand in 2977 and not move
	check.expect(parrot->getStatic(2977) != nullptr, "the parrot has the statics 2977");

	if (!parrot->getStatic(2977))
		return;

	placeAni(parrot, 800, 330, 2977);
	placeAni(hero, 300, 350, 77);
	Ani::queueMessageQueue(hero, nullptr);
	state._heldId = 0;
	state._parrotFollows = true;
	state._meetX = 1000;
	state._meetY = 350;

	uint before = g_ngi->_globalMessageQueueList->size();

	send(game, 560, 2103);
	check.expect(g_ngi->_globalMessageQueueList->size() == before, "no item, the parrot follows: nothing", g_ngi->_globalMessageQueueList->size() - before);

	parrot->_flags |= 1;
	state._parrotFollows = false;
	send(game, 560, 2103);
	check.expect(g_ngi->_globalMessageQueueList->size() == before, "a moving parrot does nothing");
	parrot->_flags &= ~1;

	// another item: nothing
	state._heldId = 1234;
	send(game, 560, 2103);
	check.expect(g_ngi->_globalMessageQueueList->size() == before && state._heldId == 1234 && !state._parrotFollows, "another item does nothing");

	// no item, the parrot alone: the hero walks to the meeting point and sends 2004
	state._heldId = 0;
	check.expect(queueWithCommand(17, 2004, 430) == nullptr, "no walk to the parrot yet");
	send(game, 560, 2103);

	MessageQueue *walk = queueWithCommand(17, 2004, 430);

	check.expect(walk != nullptr, "the hero walks to the parrot and sends 2004");
	Ani::queueMessageQueue(hero, nullptr);

	// the meeting point beyond the width less 150: the blocked queue
	state._meetX = 1915;
	state._meetY = -65;

	const int blocked = liveQueues(0x399B);

	send(game, 560, 2103);
	check.expect(liveQueues(0x399B) == blocked + 1, "the far point gives the blocked queue", liveQueues(0x399B) - blocked);
	Ani::queueMessageQueue(hero, nullptr);

	// the hero stands at the meeting point: the queue 2970 gets the point
	state._meetX = 500;
	state._meetY = 350;
	placeAni(hero, state._meetX, state._meetY, 77);
	state._inputEnabled = 1;

	MessageQueue *meeting = game.sceneById(429)->queueById(2970);

	check.expect(meeting && meeting->getCommandByIndex(3), "the library has the queue 2970 with 4 commands");

	if (meeting && meeting->getCommandByIndex(3)) {
		meeting->getCommandByIndex(3)->_x = 0;
		meeting->getCommandByIndex(3)->_y = 0;
		send(game, 560, 2103);
		check.expect(meeting->getCommandByIndex(3)->_x == 500 && meeting->getCommandByIndex(3)->_y == 350, "the command 3 of the queue 2970 holds the point", meeting->getCommandByIndex(3)->_x, meeting->getCommandByIndex(3)->_y);
	}

	// the same message without input does not touch the queue
	Ani::queueMessageQueue(hero, nullptr);
	state._inputEnabled = 0;

	if (meeting && meeting->getCommandByIndex(3)) {
		meeting->getCommandByIndex(3)->_x = 7;
		send(game, 430, 2004);
		check.expect(meeting->getCommandByIndex(3)->_x == 7, "2004 without input does nothing");
	}

	// the item 3452: the queue 3448 for the parrot, the hero walks on and stands in 16461
	placeAni(hero, 300, 350, 77);
	placeAni(parrot, 800, 330, 2977);
	state._heldId = 3452;
	state._parrotFollows = false;
	state._inputEnabled = 1;
	game._parrotPresent = false;
	state._meetX = 1915;
	state._meetY = -65;

	const int gifts = liveQueues(3448);

	send(game, 560, 2103);
	check.expect(liveQueues(3448) == gifts + 1, "the queue 3448 runs on the parrot", liveQueues(3448) - gifts);
	check.expect(!state._heldId && state._parrotFollows && game._parrotPresent && !state._inputEnabled, "the parrot comes with the hero");
	check.expect(game._cursors.current() == Barmalei::kCursorTime, "the hour glass shows after the item", game._cursors.current());

	check.expect(queueWithCommand(19, 16461, 430) != nullptr, "the walk ends with the command 19, 16461");
	Ani::queueMessageQueue(hero, nullptr);
	Ani::queueMessageQueue(parrot, nullptr);
	placeAni(parrot, 2000, 0, 2977);
	state._parrotFollows = true;
	state._inputEnabled = 0;
	state._meetX = 1915;
	state._meetY = -65;
	(void)width;
}

// 1012: the end of a movement
void testMovementEnd(Game &game, Check &check) {
	JungleState &state = jungleState();
	AniObject *parrot = aniOf(game, 560);
	AniObject *chaser = aniOf(game, 1164);

	// the parrot: the shadow with 1040
	parrot->_shadowsOn = 0;
	send(game, 560, 1012, 0, 0, 1040);
	check.expect(parrot->_shadowsOn == 1, "1012 of the parrot with 1040 sets the shadow", parrot->_shadowsOn);

	// the boy 1164 in the chase: 254 clears the flag, 256 queues 1685, 259 and 461 pause 6
	state._chaseState = 0;

	int queues = liveQueues(1685);

	send(game, 1164, 1012, 0, 0, 256);
	check.expect(liveQueues(1685) == queues, "1012 of 1164 before the chase does nothing");
	state._chaseState = 1;
	state._standing = 1;
	send(game, 1164, 1012, 0, 0, 256);
	check.expect(liveQueues(1685) == queues, "1012 256 while standing does nothing");
	send(game, 1164, 1012, 0, 0, 254);
	check.expect(state._standing == 0, "1012 254 clears the flag", state._standing);
	chaser->_flags &= ~1;
	Ani::queueMessageQueue(chaser, nullptr);
	queues = liveQueues(1685);
	send(game, 1164, 1012, 0, 0, 256);
	check.expect(liveQueues(1685) == queues + 1, "1012 256 queues 1685", liveQueues(1685) - queues);

	// the copy holds the commands of the library queue: the number is there
	MessageQueue *library = game.sceneById(429)->queueById(1685);
	int number = library->getCommandByIndex(0)->_messageNum;

	check.expect(number >= 12 && number <= 23, "the pause of 1685 after 256 is 12 to 23", number);

	const int z[2] = {259, 461};

	for (int i = 0; i < 2; i++) {
		chaser->_flags &= ~1;
		Ani::queueMessageQueue(chaser, nullptr);
		queues = liveQueues(1685);
		send(game, 1164, 1012, 0, 0, z[i]);
		check.expect(liveQueues(1685) == queues + 1, "1012 queues 1685", z[i], liveQueues(1685) - queues);
		number = library->getCommandByIndex(0)->_messageNum;
		check.expect(number == 6, "the pause of 1685 is 6", z[i], number);
	}

	state._chaseState = 0;
	Ani::queueMessageQueue(chaser, nullptr);
}

// 1008 with the hero at the first test: the music fades, the chase starts, the end of the stage
void testTick(Game &game, Check &check) {
	JungleState &state = jungleState();
	AniObject *hero = game._hero;
	Barmalei::Scene *scene = game._scene;
	const int width = Barmalei::backgroundWidth(scene);
	const uint16 *ambientIds = stageVars()._ambientIds;
	const int ambientCount = stageVars()._ambientCount;

	setAmbientMessages(nullptr, 0);
	state._inputEnabled = 0;

	// the chase starts once the view is beyond 350 and the hero looks right, with an entry queue
	MessageQueue *entry = new MessageQueue(1);
	const int queues = liveQueues(1685);
	struct Case {
		bool _entry;
		int _viewLeft;
		int _statics;
		bool _started;
	} cases[] = {
		{false, 400, 77, false},
		{true, 350, 77, false},
		{true, 400, 16461, false},
		{true, 351, 77, true}
	};

	for (uint i = 0; i < ARRAYSIZE(cases); i++) {
		state._chaseState = 0;
		game._entryQueue = cases[i]._entry ? entry : nullptr;
		setView(cases[i]._viewLeft);
		placeAni(hero, cases[i]._viewLeft + 200, 350, cases[i]._statics);
		send(game, 0, 1008);
		check.expect((state._chaseState == 1) == cases[i]._started, "the chase starts", i, state._chaseState);
	}

	check.expect(liveQueues(1685) == queues + 1 || lastQueue(1685) != nullptr, "the queue 1685 started");
	game._entryQueue = nullptr;
	delete entry;
	state._chaseState = 0;

	// the music: gets quieter by 30 up to -1000, then the second one takes its place
	Barmalei::SoundList *list = game._sound.list(scene->_sceneId);
	Barmalei::Sound *music = list ? list->byId(4571) : nullptr;

	if (music && game._sound.enabled()) {
		Barmalei::Sound *savedMusic = game._sound._music;
		Barmalei::Sound *savedSecond = game._music2;

		music->load();
		check.expect(music->buffer() != nullptr, "the music has a buffer");

		if (music->buffer()) {
			game._sound._music = music;
			game._music2 = nullptr;
			music->buffer()->setVolume(0);
			state._fadeMusic = true;
			setView(0);
			placeAni(hero, 200, 350, 77);
			send(game, 0, 1008);
			check.expect(music->buffer()->volume() == -30, "the music is 30 quieter", music->buffer()->volume());
			send(game, 0, 1008);
			check.expect(music->buffer()->volume() == -60, "and again", music->buffer()->volume());
			music->buffer()->setVolume(-970);
			send(game, 0, 1008);
			check.expect(music->buffer()->volume() == -1000 && state._fadeMusic, "-1000", music->buffer()->volume());
			send(game, 0, 1008);
			check.expect(!state._fadeMusic && game._sound._music == nullptr && music->buffer() == nullptr, "after -1000 the music is released and the second one follows");
		}

		game._sound._music = savedMusic;
		game._music2 = savedSecond;
	} else {
		debug("DT b2k1673 skipped: no sound for the fade of the music");
	}

	state._fadeMusic = false;
	setAmbientMessages(ambientIds, ambientCount);

	// the end of the stage: the hero beyond the width plus 50
	StageVars &vars = stageVars();
	AniObject *parrot = aniOf(game, 560);

	setView(width - 799);
	state._inputEnabled = 1;
	vars._jungleLeft = false;
	placeAni(hero, width + 50, 350, 77);
	send(game, 0, 1008);
	check.expect(!vars._jungleLeft && state._inputEnabled == 1, "the hero at width plus 50 does not end", state._inputEnabled);

	placeAni(hero, width + 51, 350, 77);
	placeAni(parrot, width + 50, 0, 2977);
	send(game, 0, 1008);
	check.expect(!vars._jungleLeft && state._inputEnabled == 0 && game._cursors.current() == Barmalei::kCursorTime, "the hero beyond, the parrot not: the input stops", state._inputEnabled);

	// the parrot beyond too: the last queue starts, the faList is set
	placeAni(parrot, width + 51, 0, 2977);

	const int queues3386 = liveQueues(3386);

	state._inputEnabled = 1;
	send(game, 0, 1008);
	check.expect(vars._jungleLeft && state._inputEnabled == 0, "both beyond: the end is reached", state._inputEnabled);
	check.expect(game._faList == sceneFa(game), "the list of the .FA is the one of the scene");
	check.expect(liveQueues(3386) == queues3386 + 1, "the queue 3386 runs", liveQueues(3386) - queues3386);

	// the input back on, the hero beyond: the stage ends with the exit 1
	state._inputEnabled = 1;
	send(game, 0, 1008);
	check.expect(game._exitCode == 1 && game._advancePending, "the stage ends by the exit 1", game._exitCode);
	game._advancePending = false;
	game._exitCode = -1;
	vars._jungleLeft = false;
	state._inputEnabled = 0;
	setView(0);
}

// the stage is entered from another one: the exit code of that stage selects the init
void testEntry(Game &game, Check &check, int exitCode) {
	game._exitCode = exitCode;
	game.sceneEnd();

	for (int i = 0; i < 4 && game._advancePending; i++)
		game.tick();

	JungleState &state = jungleState();
	StageVars &vars = stageVars();
	Barmalei::Scene *scene = game._scene;

	Barmalei::SoundList *list = game._sound.list(1673);
	Barmalei::SoundList *list4747 = game._sound.list(4747);
	AniObject *parrot = aniOf(game, 560);
	AniObject *hero = game._hero;
	const int width = Barmalei::backgroundWidth(scene);

	check.expect(game._stage == 0 && scene && scene->_sceneId == 1673, "the stage 0 follows", game._stage);
	check.expect(game._exitCode == exitCode, "the exit code stays", game._exitCode);
	check.expect(parrot && hero && list, "parrot, hero and sounds of the scene");

	if (!parrot || !hero || !list)
		return;

	check.expect(state._meetX == parrot->pivotX() - 85 && state._meetY == parrot->pivotY() - 65, "the meeting point is 85, 65 from the parrot", state._meetX, state._meetY);
	check.expect(!state._heldId && !state._chaseState, "held item and chase are clear", state._heldId, state._chaseState);
	// the queue 2758 switches the input on with the message 2100 when the hero has walked in
	check.expect(!state._inputEnabled || exitCode == 0, "the input is off", state._inputEnabled);

	if (exitCode == 1) {
		// the copy of the queue 1672 is the entry queue, the parrot stands at the parrot point
		check.expect(game._entryQueue && game._entryQueue->_id == 1672, "the entry queue is the queue 1672", game._entryQueue ? game._entryQueue->_id : -1);
		check.expect(!state._parrotFollows, "the parrot does not follow");
		check.expect(vars._parrotX == 1200 && vars._parrotY == 415, "the parrot point is the place of the parrot", vars._parrotX, vars._parrotY);
		check.expect(liveQueues(1672) == 2, "the entry queue and its copy", liveQueues(1672));

		// the music of the scene 4747 goes on, the one of the scene follows
		Barmalei::Sound *music = game._sound._music;
		Barmalei::Sound *second = game._music2;
		Barmalei::Sound *entered = list->byId(4571);
		Barmalei::Sound *left = list4747 ? list4747->byId(4761) : nullptr;

		check.expect(entered && left, "the sounds 4571 and 4761 exist");
		check.expect((music == left && second == entered) || (music == entered && !second), "the music of the entry from the stage 10");
	} else {
		// the queue 2758 puts the hero at the width less 800, then walks to the width plus 80
		check.expect(game._entryQueue == nullptr, "no entry queue");
		check.expect(state._parrotFollows, "the parrot follows");
		check.expect(vars._parrotX == -1 && vars._parrotY == -1, "the parrot point stays", vars._parrotX, vars._parrotY);
		check.expect(liveQueues(2758) == 1, "the queue 2758 runs", liveQueues(2758));
		check.expect(hero->pivotX() >= width - 800 && hero->pivotX() <= width + 80, "the hero walks in", hero->pivotX());
		check.expect(game._sound._music == list->byId(4571) && game._music2 == nullptr, "the music 4571");
	}

	// the stage runs on: 200 ticks without a stop
	for (int i = 0; i < 200; i++)
		game.tick();

	check.expect(game._stage == 0, "the stage 0 runs on", game._stage);
}

// the scenes of 100 ticks with clicks: nothing breaks
void testSmoke(Game &game, Check &check) {
	JungleState &state = jungleState();
	AniObject *hero = game._hero;
	const uint32 frames = game._frameCount;

	setView(0);
	placeAni(hero, 200, 350, 77);
	game._scene->_x = 0;
	state._inputEnabled = 1;

	for (int i = 0; i < 300; i++) {
		if (i % 25 == 5)
			send(game, 0, 1001, 100 + (i * 37) % 600, 250 + (i * 11) % 150);

		game.tick();
	}

	check.expect(game._frameCount == frames + 300, "300 ticks", game._frameCount - frames);
	debug("DT b2k1673 smoke hero %d %d view %d scene %d", hero->pivotX(), hero->pivotY(), g_ngi->_sceneRect.left, static_cast<int>(game._scene->_x));
	state._inputEnabled = 0;
}

} // namespace

bool selfTestB2k1673(const Common::String &tool) {
	if (tool != "b2k1673")
		return false;

	Game *game = activeGame();

	if (!game) {
		debug("DT b2k1673 FAILED no game");

		return true;
	}

	Check check;

	if (game->_stage == 0) {
		testInit(*game, check);
		testRunQueue(*game, check);
		testParrotTimer(*game, check);
		testSmallMessages(*game, check);
		testBoyMovementEnded(*game, check);
		testCursor(*game, check);
		testScroll(*game, check);
		testClick(*game, check);
		testAniClick(*game, check);
		testMovementEnd(*game, check);
		testTick(*game, check);
		testSmoke(*game, check);
	}

	if (game->_stage == 10)
		testEntry(*game, check, 1);
	else if (game->_stage == 1)
		testEntry(*game, check, 0);

	debug("DT b2k1673 stage %d checks %u failed %u", game->_stage, check._cases, check._failed);

	return true;
}

} // namespace DT
} // namespace NGI
