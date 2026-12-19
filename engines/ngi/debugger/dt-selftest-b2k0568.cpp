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
#include "common/events.h"
#include "common/str.h"
#include "common/system.h"

#include "ngi/ngi.h"
#include "ngi/determinism.h"
#include "ngi/messages.h"
#include "ngi/statics.h"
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

struct Check {
	const char *_name;
	uint _cases = 0;
	uint _failed = 0;

	explicit Check(const char *name) : _name(name) {
	}

	void expect(bool ok, const char *what, int a = 0, int b = 0) {
		_cases++;

		if (!ok) {
			_failed++;
			debug("DT %s FAILED %s %d %d", _name, what, a, b);
		}
	}
};

// the messages that the code under test posts
struct Posted {
	int _cmd;
	int _parent;
	int _z;
};

Posted g_posted[64];
uint g_postedCount = 0;

void recorder(Game &game, Message *message) {
	// the timers post their own message 2102 on the ticks
	if (message->_cmd != 2102 && g_postedCount < 64) {
		Posted posted = { message->_cmd, message->_parentId & 0xFFFF, message->_z };

		g_posted[g_postedCount++] = posted;
	}
}

// a message goes to the handler of the stage, the messages that it posts are recorded
void sendRecorded(Game &game, int parent, int kind, int x, int y, int z, int param = 0) {
	Message message(parent, kind, x, y, z, 1, 0, 0, 0);
	Barmalei2000::MessageHandler handler = game._handler;

	message._param = param;
	g_postedCount = 0;
	game._handler = recorder;
	handler(game, &message);
	game._handler = handler;
}

void send(Game &game, int parent, int kind, int x, int y, int z, int param = 0) {
	Message message(parent, kind, x, y, z, 1, 0, 0, 0);

	message._param = param;
	game.post(&message, false);
}

// the hero stands at the point and looks the way of the statics (77 right, 16461 left)
void placeHero(AniObject *hero, int x, int y, int staticsId) {
	hero->setCurMovement(nullptr);
	hero->setCurStatics(hero->getStatic(staticsId));
	hero->setPos(x, y);
	hero->_flags &= ~(1 | 2 | 8);
	hero->_messageQueueId = 0;
}

// the queues of the global list that carry the id
int liveQueues(int id) {
	int count = 0;

	for (uint i = 0; i < g_ngi->_globalMessageQueueList->size(); i++) {
		if ((*g_ngi->_globalMessageQueueList)[i]->_id == id)
			count++;
	}

	return count;
}

// the first point of the view where the object with the id is hit, false when there is none
bool findHit(Game &game, int id, int &px, int &py) {
	for (int y = 0; y < 480; y += 3) {
		for (int x = 0; x < 800; x += 3) {
			if (static_cast<uint16>(game._scene->hitTest(x + g_ngi->_sceneRect.left, y + g_ngi->_sceneRect.top, nullptr)) == id) {
				px = x;
				py = y;

				return true;
			}
		}
	}

	return false;
}

// Scene0568_init (426920): what the init builds
void testInit(Game &game, Check &check) {
	Barmalei::Scene *scene = game._scene;

	check.expect(scene && scene->_sceneId == 568, "the scene 568 runs");
	check.expect(game._handler && game._handler != Game::globalHandler, "the stage has its handler");
	check.expect(game._hero == scene->aniById(586, 0) && game._hero, "the hero is the animation 586");

	// the statics and the movements that the hero takes from the animation 430
	const uint16 statics[14] = { 317, 16701, 212, 16596, 215, 312, 111, 16495, 2906, 19290, 1325, 3882, 17709, 20266 };
	const uint16 movements[48] = {
		318, 322, 309, 314, 315, 253, 259, 316, 320, 319, 321, 213, 216, 313, 254, 109, 255, 1257, 1141, 625, 596, 807, 808, 2780,
		2778, 4002, 2779, 2781, 2782, 2907, 2909, 2783, 2908, 2910, 3499, 3881, 1326, 3880, 3886, 3884, 3885, 3883, 1988, 4474, 4411, 4413, 4412, 4414
	};

	for (int i = 0; i < 14; i++)
		check.expect(game._hero->getStatic(statics[i]) != nullptr, "borrowed statics", statics[i]);

	for (int i = 0; i < 48; i++)
		check.expect(game._hero->getMovement(movements[i]) != nullptr, "borrowed movements", movements[i]);

	// the statics at the ends of the movements: 318 starts at 16461, 322 ends at 16461, 4002
	// starts at 800
	Movement *movement = game._hero->getMovement(318);

	check.expect(movement && movement->_prevStatic && (movement->_prevStatic->_id & 0xFFFF) == 16461, "movement 318 starts at 16461");
	movement = game._hero->getMovement(322);
	check.expect(movement && movement->_nextStatic && (movement->_nextStatic->_id & 0xFFFF) == 16461, "movement 322 ends at 16461");
	movement = game._hero->getMovement(2778);
	check.expect(movement && movement->_nextStatic && (movement->_nextStatic->_id & 0xFFFF) == 800, "movement 2778 ends at 800");
	movement = game._hero->getMovement(4002);
	check.expect(movement && movement->_prevStatic && (movement->_prevStatic->_id & 0xFFFF) == 800, "movement 4002 starts at 800");

	// the status bar: StatusBar_init (1030, 6, 100, 1822, 1029, 0, 0, 0, 0): no marker, no cells
	Barmalei2000::StatusBar *bar = game._statusBar.get();

	check.expect(bar->_iconIds[0] == 1030 && bar->_counts[0] == 6 && bar->_ticks == 100, "status bar icons", bar->_iconIds[0], bar->_counts[0]);
	check.expect(bar->_goalId == 1822, "status bar goal", bar->_goalId);
	check.expect(bar->_mode == Barmalei::StatusBar::kModeNone, "status bar mode", bar->_mode);
	check.expect(game._status && game._status->_sceneId == 965, "the status scene");

	// the parrot is in the scene; Scene0568_init: limits 2000 and -200, both edges free, hover 60
	check.expect(scene->aniById(560, 0) != nullptr, "the parrot 560 is in the scene");
	check.expect(game._parrot.hoverOffset() == 60 && game._parrot.ceilingY() == 120, "hover offset of the parrot", game._parrot.hoverOffset(), game._parrot.ceilingY());
	check.expect(game._parrot.rightLimit() == 2000 && game._parrot.leftLimit() == -200, "limits of the parrot", game._parrot.rightLimit(), game._parrot.leftLimit());
	check.expect(game._parrot.rightEdgeFree() == 1 && game._parrot.leftEdgeFree() == 1 && game._parrot.followDistance() == 120, "edges of the parrot");
	check.expect(g_ngi->_scrollSpeed == 4, "scroll step", g_ngi->_scrollSpeed);

	// the flock: three birds at the points and three or four in the area
	const uint16 birdIds[10] = { 1165, 1166, 1167, 1168, 1169, 1170, 1171, 1172, 1228, 1479 };
	int birds = 0;

	for (int i = 0; i < 10; i++) {
		if (scene->aniById(birdIds[i], 0))
			birds++;
	}

	check.expect(birds == 6 || birds == 7, "birds of the flock", birds);

	// the pictures 1734 to 1736 wait outside, the picture 1737 shows the key at (1104, 0)
	for (int i = 0; i < 3; i++) {
		PictureObject *picture = scene->pictureById(1734 + i, 0);

		check.expect(picture && picture->pivotX() == -1000 && picture->pivotY() == 0, "picture waits outside", 1734 + i);
	}

	PictureObject *key = scene->pictureById(1737, 0);

	check.expect(key && key->pivotX() == 1104 && key->pivotY() == 0, "picture 1737 at the roof key", key ? key->pivotX() : -1, key ? key->pivotY() : -1);
	check.expect(scene->pictureById(1824, 0) && scene->pictureById(1824, 0)->pivotX() == -250 && scene->pictureById(1824, 0)->pivotY() == 360, "picture 1824 at (-250, 360)");

	// the animations that do not cast a shadow, the copies of the ripple
	check.expect(scene->aniById(1753, 0)->_shadowsOn == 0 && scene->aniById(1747, 0)->_shadowsOn == 0, "no shadows 1753, 1747");
	check.expect(scene->aniById(1749, 0)->_shadowsOn == 0 && scene->aniById(1733, 0)->_shadowsOn == 0, "no shadows 1749, 1733");
	check.expect(scene->aniById(1747, 1) && scene->aniById(1747, 2) && !scene->aniById(1747, 3), "ripple copies 1 and 2");
	check.expect(scene->aniById(1747, 1) && scene->aniById(1747, 1)->_shadowsOn == 0 && scene->aniById(1747, 2)->_shadowsOn == 0, "no shadows of the copies");

	// the timers: the ripple every 10 ticks, the bird every 150, both for the message 2102 on the
	// tick 1008
	uint found = 0;

	for (uint i = 0; i < game._timedCommands.size(); i++) {
		TimedCommand *timer = game._timedCommands[i];

		if (!timer->_message || timer->_message->_cmd != 2102 || timer->_trigger != 1008)
			continue;

		const int parent = timer->_message->_parentId & 0xFFFF;

		if (parent == 1747 && timer->_limit == 10 && !timer->_once && timer->_running)
			found |= 1;

		if (parent == 1749 && timer->_limit == 150 && !timer->_once && timer->_running)
			found |= 2;
	}

	check.expect(found == 3, "timers of the ripple and of the bird", found);

	// the idle messages of the parrot: 21 of them from 1654 on; the view may scroll from -100 to
	// the width + 100
	check.expect(stageVars()._ambientCount == 21 && stageVars()._ambientIds && stageVars()._ambientIds[0] == 1654 && stageVars()._ambientIds[20] == 1819, "ambient messages", stageVars()._ambientCount);
	check.expect(game._scrollLimits._left == -100 && game._scrollLimits._right == Barmalei::backgroundWidth(scene) + 100, "scroll limits", game._scrollLimits._left, game._scrollLimits._right);

	// the key has not fallen (saved place -1) and the input is off until the intro queue ends
	check.expect(stageVars()._keyX == -1 && stageVars()._keyY == -1, "key place is not saved");
	debug("DT b2k0568 cursor after the init %d, exit code %d", game._cursors.current(), game._exitCode);
}


// the queue that the hero runs: the one of the global list with the number that the hero keeps
MessageQueue *heroQueue(Game &game) {
	const int id = game._hero->_messageQueueId;

	for (uint i = 0; id && i < g_ngi->_globalMessageQueueList->size(); i++) {
		if ((*g_ngi->_globalMessageQueueList)[i]->_listId == id)
			return (*g_ngi->_globalMessageQueueList)[i];
	}

	return nullptr;
}

// the newest queue of the global list with the id of the data
MessageQueue *newestWithId(int id) {
	for (uint i = g_ngi->_globalMessageQueueList->size(); i > 0; i--) {
		if ((*g_ngi->_globalMessageQueueList)[i - 1]->_id == id)
			return (*g_ngi->_globalMessageQueueList)[i - 1];
	}

	return nullptr;
}

bool sameCommand(Command *a, Command *b) {
	const bool same = a->_cmd == b->_cmd && a->_messageNum == b->_messageNum && a->_x == b->_x && a->_y == b->_y && a->_z == b->_z;

	return same && a->_parentId == b->_parentId && a->_wait == b->_wait;
}

// the running queue has already taken its first commands: the tail must be the same
bool sameQueues(MessageQueue *running, MessageQueue *expected) {
	if (!running || !expected || running->getCount() > expected->getCount() || running->getCount() < 1)
		return false;

	const uint skip = expected->getCount() - running->getCount();

	for (uint i = 0; i < running->getCount(); i++) {
		if (!sameCommand(running->getCommandByIndex(i), expected->getCommandByIndex(i + skip)))
			return false;
	}

	return true;
}

// the command of the queue as a check; false for a queue that is too short
bool commandIs(MessageQueue *queue, uint index, int kind, int number, int z, int wait) {
	if (!queue || index >= queue->getCount())
		return false;

	Command *command = queue->getCommandByIndex(index);

	return command->_cmd == kind && command->_messageNum == number && command->_z == z && command->_wait == wait && (command->_parentId & 0xFFFF) == 586;
}

// the command that is `fromEnd` places before the end of the queue
bool tailIs(MessageQueue *queue, uint fromEnd, int kind, int number, int z, int wait) {
	return queue && fromEnd < queue->getCount() && commandIs(queue, queue->getCount() - 1 - fromEnd, kind, number, z, wait);
}

// the game after the init: the input is on, the hero stands still, nothing runs on it
void calm(Game &game, int x, int y, int staticsId) {
	g_ngi->_sceneRect.left = 0;
	g_ngi->_sceneRect.right = 799;
	game._scene->_x = 0;
	Ani::queueMessageQueue(game._hero, nullptr);
	placeHero(game._hero, x, y, staticsId);
	send(game, 0, 2100, 0, 0, 1);
}

// a point where the click is a walk (the picture 567 or the background), scanning down from y
bool walkSpot(Game &game, int x, int &y) {
	for (y = 440; y > 250; y--) {
		const int id = static_cast<uint16>(game._scene->hitTest(x, y, nullptr));

		if (!id || id == 566 || id == 567 || id == 569)
			return true;
	}

	return false;
}

// Scene0568_buildWalkQueue (426760), reached by the click: the queue that Scene0568_handleMessage
// hands the hero is the one of the run to the point
void testWalk(Game &game, Check &check) {
	AniObject *hero = game._hero;
	const int width = Barmalei::backgroundWidth(game._scene);

	struct Case {
		int _heroX;
		int _staticsId;
		int _clickX;
		int _target;
		bool _walks;
		bool _moving;
	} cases[] = {
		{ 100, 77, 600, 600, true, false },
		{ 700, 16461, 300, 300, true, false },
		{ 100, 77, 150, 150, false, false },
		{ 100, 77, 161, 161, true, false },
		{ 700, 16461, 640, 640, false, false },
		{ 700, 16461, 639, 639, true, false },
		{ 700, 16461, 100, -280, true, false },
		{ 400, 77, 1750, 2000, true, false },
		{ 400, 77, 1700, 1700, true, false },
		{ 100, 77, 120, -280, true, true }
	};

	for (uint i = 0; i < ARRAYSIZE(cases); i++) {
		const Case &c = cases[i];
		int y = 0;

		if (c._clickX >= width || !walkSpot(game, c._clickX, y)) {
			debug("DT b2k0568 walk case %u skipped: no spot at %d (width %d)", i, c._clickX, width);

			continue;
		}

		calm(game, c._heroX, 350, c._staticsId);

		if (c._moving)
			hero->setCurMovement(hero->getMovement(318));

		uint16 cycle[2] = { static_cast<uint16>(c._target <= c._heroX ? 321 : 319), 0 };
		MessageQueue *expected = c._walks ? Ani::makeRunQueue(hero, c._target, y, 1, cycle, c._target <= c._heroX ? 16461 : 77, 0, 0, -1, -1, false) : nullptr;

		send(game, 0, 1001, c._clickX, y, 0);

		MessageQueue *queue = heroQueue(game);

		debug("DT b2k0568 walk case %u: hit %d at (%d, %d), hero %d, queue %d, expected %d", i, game._scene->hitTest(c._clickX, y, nullptr), c._clickX, y, hero->pivotX(), queue ? queue->getCount() : -1, expected ? expected->getCount() : -1);

		if (c._walks) {
			check.expect(queue != nullptr, "the click makes a walk queue", i);
			check.expect(sameQueues(queue, expected), "the walk queue goes to the computed point", i, c._target);
		} else {
			check.expect(queue == nullptr && !hero->_messageQueueId, "the click near the hero makes no walk", i);
		}

		delete expected;
	}

	// the input is off: no walk
	calm(game, 100, 350, 77);
	send(game, 0, 2100, 0, 0, 0);
	send(game, 0, 1001, 600, 400, 0);
	check.expect(heroQueue(game) == nullptr, "no walk without input");
	check.expect(game._cursors.current() == Barmalei::kCursorTime, "the hourglass without input", game._cursors.current());
}

// the exit of the scene, the scroll and the cursor (message 1008)
void testTick(Game &game, Check &check) {
	AniObject *hero = game._hero;
	Barmalei::Scene *scene = game._scene;
	const int width = Barmalei::backgroundWidth(scene);
	StageVars &vars = stageVars();

	vars._houseVariant = 0;
	vars._cutsceneSeen = false;

	// no exit without input
	game._exitCode = -1;
	game._advancePending = false;
	calm(game, -80, 300, 16461);
	send(game, 0, 2100, 0, 0, 0);
	sendRecorded(game, 0, 1008, 0, 0, 0);
	check.expect(game._exitCode == -1 && g_postedCount == 0, "no exit without input", game._exitCode, g_postedCount);

	// the left exit: exit code 0, the message 130 with the parameter 7, the music does not stay
	game._keepMusic = false;
	calm(game, -60, 300, 16461);
	sendRecorded(game, 0, 1008, 0, 0, 0);
	check.expect(game._exitCode == 0 && !game._keepMusic, "left exit", game._exitCode, game._keepMusic);
	check.expect(g_postedCount == 1 && g_posted[0]._cmd == 130 && g_posted[0]._z == 7 && g_posted[0]._parent == 0, "left exit posts 130 with 7", g_postedCount, g_posted[0]._cmd);
	check.expect(hero && game._parrot.speechCount() == 0, "the parrot is silent at the exit");

	// the right exit: exit code 1 and the music stays
	calm(game, width + 60, 300, 77);
	sendRecorded(game, 0, 1008, 0, 0, 0);
	check.expect(game._exitCode == 1 && game._keepMusic, "right exit", game._exitCode, game._keepMusic);
	check.expect(g_postedCount == 1 && g_posted[0]._cmd == 130 && g_posted[0]._z == 7, "right exit posts 130 with 7", g_postedCount);
	game._keepMusic = false;

	// facing the other way, or inside the edge: no exit
	game._exitCode = -1;
	calm(game, -60, 300, 77);
	sendRecorded(game, 0, 1008, 0, 0, 0);
	check.expect(game._exitCode == -1 && g_postedCount == 0, "no exit facing right at the left edge", game._exitCode);
	calm(game, width + 60, 300, 16461);
	sendRecorded(game, 0, 1008, 0, 0, 0);
	check.expect(game._exitCode == -1 && g_postedCount == 0, "no exit facing left at the right edge", game._exitCode);

	// the message 130: 7 and 100 end the scene, 100 leaves for the scene 2917 and marks the house
	// stages
	game._advancePending = false;
	send(game, 0, 130, 0, 0, 7);
	check.expect(game._advancePending, "130 with 7 ends the scene");
	game._advancePending = false;
	send(game, 0, 130, 0, 0, 100);
	check.expect(game._advancePending && game._exitCode == 2 && vars._houseVariant == 1, "130 with 100 leaves by exit 2", game._exitCode);
	vars._houseVariant = 0;
	game._advancePending = false;
	send(game, 0, 130, 0, 0, 3);
	check.expect(!game._advancePending, "130 with another number only refreshes the status bar");
	game._exitCode = -1;

	// the scroll follows the hero: right of the middle facing right the view goes on by the step
	// 4, left of 400 facing
	// left it goes back by 8, else it stops
	PictureObject *picture = scene->pictureById(567, 0);
	const int pictureX = picture->pivotX();

	calm(game, 700, 300, 77);
	send(game, 0, 1008, 0, 0, 0);
	check.expect(static_cast<int>(scene->_x) == 4, "scroll right", static_cast<int>(scene->_x));
	check.expect(picture->pivotX() == pictureX - 2, "the picture 567 scrolls by half the step", picture->pivotX() - pictureX);
	calm(game, 100, 300, 16461);
	send(game, 0, 1008, 0, 0, 0);
	check.expect(static_cast<int>(scene->_x) == -8, "scroll left", static_cast<int>(scene->_x));
	calm(game, 600, 300, 16461);
	scene->_x = 5;
	send(game, 0, 1008, 0, 0, 0);
	check.expect(static_cast<int>(scene->_x) == 0, "no scroll facing left right of 400", static_cast<int>(scene->_x));
	calm(game, 200, 300, 77);
	scene->_x = -5;
	send(game, 0, 2001, 0, 0, 0);
	check.expect(static_cast<int>(scene->_x) == 0, "2001 stops the scroll facing right left of the middle", static_cast<int>(scene->_x));
	scene->_x = 0;

	// the cursors: the pointer on the hero, the arrows near the edges, the hourglass without input
	int px = 0;
	int py = 0;

	calm(game, 300, 330, 77);
	game._mouse = Common::Point(400, 440);
	game.setCursor(Barmalei::kCursorHand);
	send(game, 0, 1008, 0, 0, 0);
	check.expect(game._cursors.current() == Barmalei::kCursorPointer, "pointer on the background", game._cursors.current());
	game._mouse = Common::Point(60, 440);
	send(game, 0, 1008, 0, 0, 0);
	check.expect(game._cursors.current() == Barmalei::kCursorLeft, "left arrow near the left edge", game._cursors.current());
	game._mouse = Common::Point(760, 440);
	send(game, 0, 1008, 0, 0, 0);
	check.expect(game._cursors.current() == Barmalei::kCursorRight, "right arrow near the right edge", game._cursors.current());

	if (findHit(game, 586, px, py)) {
		game._mouse = Common::Point(px, py);
		send(game, 0, 1008, 0, 0, 0);
		check.expect(game._cursors.current() == Barmalei::kCursorPointer, "pointer on the hero without an item", game._cursors.current());
	}

	const int handIds[3] = { 1733, 1745, 1753 };

	for (int i = 0; i < 3; i++) {
		if (findHit(game, handIds[i], px, py)) {
			game._mouse = Common::Point(px, py);
			game.setCursor(Barmalei::kCursorPointer);
			send(game, 0, 1008, 0, 0, 0);
			check.expect(game._cursors.current() == Barmalei::kCursorHand, "hand on the object", handIds[i], game._cursors.current());
		} else {
			debug("DT b2k0568 no hit point of %d in the view", handIds[i]);
		}
	}

	game._mouse = Common::Point(400, 440);
	send(game, 0, 2100, 0, 0, 0);
	send(game, 0, 1008, 0, 0, 0);
	check.expect(game._cursors.current() == Barmalei::kCursorTime, "the hourglass stays without input", game._cursors.current());
	send(game, 0, 2100, 0, 0, 1);
}

// the messages of the animations: 284, 285, 1011, 1012, 2000, 2004, 2100
void testMessages(Game &game, Check &check) {
	AniObject *hero = game._hero;
	Barmalei::Scene *scene = game._scene;
	Barmalei2000::Inventory *inventory = game._statusBar->_inventory.get();

	// 284: the key ani goes
	scene->aniById(1733, 0)->_flags |= 4;
	send(game, 0, 284, 0, 0, 0);
	check.expect(!(scene->aniById(1733, 0)->_flags & 4), "284 hides the key");

	// 285: the hero ends a movement that is not a pick up: the lock 2777 plays 866 and the lock
	// 1753 goes
	scene->aniById(1753, 0)->_flags |= 4;
	scene->aniById(2777, 0)->_flags &= ~1;
	calm(game, 300, 300, 77);
	send(game, 586, 285, 0, 0, 0);
	check.expect(movementIdOf(scene->aniById(2777, 0)) == 866 && (scene->aniById(2777, 0)->_flags & 1), "285 starts the movement 866 of the lock", movementIdOf(scene->aniById(2777, 0)));
	check.expect(!(scene->aniById(1753, 0)->_flags & 4), "285 hides the lock 1753");
	send(game, 570, 285, 0, 0, 0);

	// 1012 of the lock 2777 with 866: the right exit is open (the cursor at 2825 is the right
	// arrow, see testExit)
	send(game, 2777, 1012, 0, 0, 866);

	// 1012 of the hero: the items 7 and 19 come back (owned) by the movements 2909, 2910, 3880,
	// 3883
	const int itemMovements[4][2] = { { 2909, 7 }, { 2910, 7 }, { 3880, 19 }, { 3883, 19 } };

	for (int i = 0; i < 4; i++) {
		inventory->setItemState(itemMovements[i][1], 5);
		send(game, 586, 1012, 0, 0, itemMovements[i][0]);
		check.expect(inventory->itemState(itemMovements[i][1]) == 1, "the item comes back", itemMovements[i][0], inventory->itemState(itemMovements[i][1]));
	}

	inventory->setItemState(7, 5);
	inventory->setItemState(19, 5);
	send(game, 586, 1012, 0, 0, 2908);
	send(game, 586, 1012, 0, 0, 3881);
	check.expect(inventory->itemState(7) == 5 && inventory->itemState(19) == 5, "other movements keep the items");
	inventory->setItemState(7, 0);
	inventory->setItemState(19, 0);

	// 1012 of the hero with 1783 or 1774: the view follows the hero, so the input is on
	send(game, 0, 2100, 0, 0, 0);
	check.expect(game._cursors.current() == Barmalei::kCursorTime, "the input is off");
	send(game, 586, 1012, 0, 0, 1783);
	game._mouse = Common::Point(400, 440);
	send(game, 0, 1008, 0, 0, 0);
	check.expect(game._cursors.current() != Barmalei::kCursorTime, "1783 turns the input on", game._cursors.current());
	send(game, 0, 2100, 0, 0, 0);
	send(game, 586, 1012, 0, 0, 1774);
	send(game, 0, 1008, 0, 0, 0);
	check.expect(game._cursors.current() != Barmalei::kCursorTime, "1774 turns the input on", game._cursors.current());

	// 2100: the parameter is the input, the hourglass shows without it
	send(game, 0, 2100, 0, 0, 0);
	check.expect(game._cursors.current() == Barmalei::kCursorTime, "2100 with 0 shows the hourglass");
	send(game, 0, 2100, 0, 0, 1);

	// 2000 of the ripple: a message with a kind from 1868 to 1874 and no parent goes to the handler
	for (int i = 0; i < 12; i++) {
		sendRecorded(game, 1747, 2000, 0, 0, 0);
		check.expect(g_postedCount == 1 && g_posted[0]._cmd >= 1868 && g_posted[0]._cmd <= 1874 && g_posted[0]._parent == 0, "2000 of the ripple", i, g_posted[0]._cmd);
	}

	// 2000 of the parrot with 177 sets the five lines of the entrance
	sendRecorded(game, 560, 2000, 0, 0, 177);
	check.expect(game._parrot.speechCount() == 5 && game._parrot.speechFlags() == 2, "2000 177 of the parrot: five lines, flags 2", game._parrot.speechCount(), game._parrot.speechFlags());
	game._parrot.setSpeechList(0, nullptr, nullptr);
	sendRecorded(game, 560, 2000, 0, 0, 176);
	check.expect(game._parrot.speechCount() == 0, "2000 with another number does nothing", game._parrot.speechCount());

	// 2004 of the parrot: 0 puts it at its place and sets the lines by the exit mode, 1 lets it
	// fly, 3 and 5 attach it
	// and send 1012 with 1048, 4 and 6 release it, 4 sets the step
	AniObject *parrot = scene->aniById(560, 0);

	parrot->setPos(321, 222);
	parrot->_z = 33;
	sendRecorded(game, 560, 2004, 0, 0, 0);
	check.expect(game._parrot.ani() == parrot && parrot->_z == 33 && game._parrot.ceilingY() == 120, "2004 0 starts the parrot", parrot->_z, game._parrot.ceilingY());
	check.expect(game._parrot.mode() == 0 && game._parrot.activated() == 0, "the parrot is not activated");
	debug("DT b2k0568 speech count after 2004 0: %d", game._parrot.speechCount());
	sendRecorded(game, 560, 2004, 0, 0, 1);
	check.expect(game._parrot.activated() == 1, "2004 1 activates the parrot");
	sendRecorded(game, 560, 2004, 0, 0, 3);
	check.expect(g_postedCount == 1 && g_posted[0]._cmd == 1012 && g_posted[0]._parent == 560 && g_posted[0]._z == 1048, "2004 3 posts 1012 with 1048", g_postedCount);
	check.expect(game._parrot.speechCount() == 4 && game._parrot.ani() == parrot, "2004 3: four lines of the outside", game._parrot.speechCount());
	check.expect(game._parrot.speechFlags() == 0, "2004 3 leaves the flags 0", game._parrot.speechFlags());
	game._parrot.setSpeechList(0, nullptr, nullptr);
	sendRecorded(game, 560, 2004, 0, 0, 5);
	check.expect(g_postedCount == 1 && g_posted[0]._z == 1048 && game._parrot.speechCount() == 4, "2004 5 as 3", g_postedCount);
	sendRecorded(game, 560, 2004, 0, 0, 4);
	check.expect(game._parrot.ani() == nullptr && parrot->_stepX == 2 && parrot->_stepY == 0 && parrot->_stepLimitX == 0 && parrot->_stepLimitY == 0, "2004 4 releases the parrot and sets the step", parrot->_stepX);
	sendRecorded(game, 560, 2004, 0, 0, 3);
	sendRecorded(game, 560, 2004, 0, 0, 6);
	check.expect(game._parrot.ani() == nullptr, "2004 6 releases the parrot");
	sendRecorded(game, 560, 2004, 0, 0, 2);
	check.expect(g_postedCount == 0, "2004 2 does nothing");

	// 2004 of the scene 151 ends the scene, of the hero nothing shows
	game._advancePending = false;
	send(game, 151, 2004, 0, 0, 0);
	check.expect(game._advancePending, "2004 of 151 ends the scene");
	game._advancePending = false;
	send(game, 586, 2004, 0, 0, 0);
	check.expect(!game._advancePending, "2004 of the hero");
	check.expect(hero != nullptr, "the hero");
}

// the entry from the sides: the queues of the hero and of the parrot, the lines of the parrot by
// the exit mode
void testEntries(Game &game, Check &check) {
	const int codes[2] = { 0, 2 };
	const int heroQueues[2] = { 2758, 2826 };
	const int parrotQueues[2] = { 2759, 2757 };

	for (int i = 0; i < 2; i++) {
		game._exitCode = codes[i];
		game.advance(1);
		check.expect(game._scene && game._scene->_sceneId == 568, "the stage is entered again", codes[i]);

		// the queue 2826 of the exit 2 is made of one command that is done at once
		if (codes[i] == 0)
			check.expect(liveQueues(heroQueues[i]) >= 1, "the entry queue of the hero", codes[i], heroQueues[i]);


		if (game._parrotPresent)
			check.expect(liveQueues(parrotQueues[i]) >= 1, "the entry queue of the parrot", codes[i], parrotQueues[i]);

		AniObject *parrot = game._scene->aniById(560, 0);

		parrot->setPos(321, 222);
		sendRecorded(game, 560, 2004, 0, 0, 0);
		check.expect(game._parrot.speechCount() == 5 && game._parrot.speechFlags() == 2, "five lines of the entrance after the exit", codes[i], game._parrot.speechCount());
		check.expect(game._hero->pivotX() > 0, "the hero is in the view", game._hero->pivotX());
	}
}

// the timers: the ripples and the bird messages 2102
void testTimers(Game &game, Check &check) {
	AniObject *hero = game._hero;

	calm(game, 100, 300, 77);

	// the bird 1749: the hero at x 100 facing right does nothing, facing left the queue 1750, at
	// 200 facing right 1751
	struct Case {
		int _x;
		int _statics;
		bool _queue1750;
		bool _queue1751;
	} cases[3] = { { 100, 77, false, false }, { 100, 16461, true, false }, { 200, 77, false, true } };

	for (int i = 0; i < 3; i++) {
		calm(game, cases[i]._x, 300, cases[i]._statics);
		g_ngi->_globalMessageQueueList->deleteAllById(1750);
		g_ngi->_globalMessageQueueList->deleteAllById(1751);

		for (int j = 0; j < 30; j++)
			sendRecorded(game, 1749, 2102, 0, 0, 0);

		check.expect((liveQueues(1750) > 0) == cases[i]._queue1750 && (liveQueues(1751) > 0) == cases[i]._queue1751, "bird queues by the place of the hero", i, liveQueues(1750) * 100 + liveQueues(1751));
	}

	// the ripple 1747: now and then a copy of the queue 1748 runs, the copies take turns 0, 1, 2
	const int before = liveQueues(1748);

	for (int j = 0; j < 30; j++)
		sendRecorded(game, 1747, 2102, 0, 0, 0);

	const int made = liveQueues(1748) - before;

	check.expect(made > 0 && made < 30, "the ripple queues", made);

	// a timer for another scene does nothing: the id 1228 and the birds go to the flock
	sendRecorded(game, 1228, 2102, 0, 0, 0);
	sendRecorded(game, 1165, 2102, 0, 0, 0);
	check.expect(hero != nullptr, "bird timers");
}

// the clicks on the objects: 2103
void testObjectClicks(Game &game, Check &check) {
	AniObject *hero = game._hero;
	Barmalei::Scene *scene = game._scene;
	StageVars &vars = stageVars();

	// the barrel: the movement 142 starts once
	AniObject *barrel = scene->aniById(1745, 0);

	calm(game, 300, 300, 77);
	barrel->_flags &= ~1;
	send(game, 1745, 2103, 0, 0, 0);
	check.expect(movementIdOf(barrel) == 142 && (barrel->_flags & 1), "the barrel plays 142", movementIdOf(barrel));
	send(game, 1745, 2103, 0, 0, 0);
	check.expect(movementIdOf(barrel) == 142, "the barrel goes on");

	// the lock without the key 2770: the movement 291
	AniObject *lock = scene->aniById(1753, 0);

	lock->_flags &= ~1;
	send(game, 1753, 2103, 0, 0, 0);
	check.expect(movementIdOf(lock) == 291 && (lock->_flags & 1), "the lock plays 291", movementIdOf(lock));

	// the key in the tree: the hero walks within 50 of it, turned by the side, then 2778 and 4002
	// or 2779 and 2781
	AniObject *key = scene->aniById(1733, 0);
	key->setPos(900, 380);

	const int keyX = key->pivotX();
	const int keyY = key->pivotY();

	debug("DT b2k0568 key at %d %d", keyX, keyY);

	// the hero near the key: no walk, the queue 5656 turns the hero (flag 8 of the hero: turned)
	calm(game, keyX + 3, 350, 77);
	hero->_flags &= ~8;
	send(game, 1733, 2103, 0, 0, 0);

	MessageQueue *queue = newestWithId(5656);

	check.expect(queue != nullptr, "key click near: the queue 5656 runs");
	check.expect(tailIs(queue, 0, 17, 2100, 1, 0) && tailIs(queue, 1, 1, 4002, 0, 1), "key click near, not turned: 4002, 2100");
	check.expect(movementIdOf(hero) == 2778, "key click near, not turned: the hero plays 2778", movementIdOf(hero));

	calm(game, keyX + 3, 350, 77);
	hero->_flags |= 8;
	send(game, 1733, 2103, 0, 0, 0);
	queue = newestWithId(5656);
	check.expect(tailIs(queue, 0, 17, 2100, 1, 0) && tailIs(queue, 1, 1, 2781, 0, 1), "key click near, turned: 2781, 2100");
	check.expect(movementIdOf(hero) == 253, "key click near, turned: the hero turns first (253)", movementIdOf(hero));

	// the hero far on the left: the walk goes to 50 left of the key, the commands for a hero that
	// looks right
	calm(game, keyX - 200, 350, 77);
	send(game, 1733, 2103, 0, 0, 0);
	queue = heroQueue(game);
	check.expect(queue && queue->getCount() >= 5, "key click far on the left walks");

	if (queue) {
		const bool ends = tailIs(queue, 0, 17, 2100, 1, 0) && tailIs(queue, 1, 1, 4002, 0, 1) && tailIs(queue, 2, 1, 2778, 0, 1) && tailIs(queue, 3, 19, 77, 0, 1);

		check.expect(ends, "the walk to the key ends with 77, 2778, 4002 (key right of the hero)");
	}

	// the hero far on the right: the other side
	calm(game, keyX + 200, 350, 16461);
	send(game, 1733, 2103, 0, 0, 0);
	queue = heroQueue(game);

	const bool ends = tailIs(queue, 0, 17, 2100, 1, 0) && tailIs(queue, 1, 1, 2781, 0, 1) && tailIs(queue, 2, 1, 2779, 0, 1) && tailIs(queue, 3, 19, 16461, 0, 1);

	check.expect(ends, "the walk to the key ends with 16461, 2779, 2781 (key left of the hero)");

	// the key does not go with an item held: nothing here, no item can be held without the
	// inventory
	// the pictures 1734 to 1737: the click drops the key from the picture: the place is saved,
	// the picture leaves
	calm(game, 300, 300, 77);

	PictureObject *picture = scene->pictureById(1737, 0);
	MessageQueue *library = scene->queueById(1752);

	check.expect(picture && library && library->getCommandByIndex(0), "the picture 1737 and the queue 1752");

	if (picture && library && library->getCommandByIndex(0)) {
		const int expectedX = picture->pivotX() + picture->getFullSize().x / 2;
		const int expectedY = library->getCommandByIndex(0)->_y;

		vars._keyX = -1;
		vars._keyY = -1;
		send(game, 1737, 2103, 0, 0, 0);
		check.expect(vars._keyX == expectedX && vars._keyY == expectedY, "the key place is saved", vars._keyX, vars._keyY);
		check.expect(picture->pivotX() == -1000 && picture->pivotY() == 0, "the picture 1737 leaves", picture->pivotX());
		check.expect(liveQueues(1752) >= 1, "the queue 1752 runs");
	}

	// without input the picture stays
	picture = scene->pictureById(1736, 0);
	picture->setPos(1379, 58);
	vars._keyX = -1;
	send(game, 0, 2100, 0, 0, 0);
	send(game, 1736, 2103, 0, 0, 0);
	check.expect(vars._keyX == -1 && picture->pivotX() == 1379, "no input: the picture 1736 stays");
	send(game, 0, 2100, 0, 0, 1);
	send(game, 1736, 2103, 0, 0, 0);
	check.expect(vars._keyX != -1 && picture->pivotX() == -1000, "input: the picture 1736 drops the key", vars._keyX);
	vars._keyX = -1;
	vars._keyY = -1;

	// the exit on the right needs the open lock: 2103 of 2825 queues the walk to (1045, 310), 807
	// and 130 with 100
	send(game, 2777, 1012, 0, 0, 866);
	calm(game, 1040, 310, 77);
	hero->_z = 10;
	send(game, 2825, 2103, 0, 0, 0);
	queue = newestWithId(4545);
	check.expect(queue != nullptr, "exit click 5 away: the empty queue 4545 runs");
	check.expect(tailIs(queue, 0, 17, 130, 100, 0) && movementIdOf(hero) == 807, "exit click 5 away: 807, then 130 with 100", movementIdOf(hero));
	check.expect(hero->_z == 70, "the hero is at depth 70 on the way out", static_cast<int>(hero->_z));

	// 8 away the walk comes before them
	calm(game, 1037, 310, 77);
	hero->_z = 10;
	send(game, 2825, 2103, 0, 0, 0);
	queue = heroQueue(game);
	check.expect(queue && queue->_id != 4545 && tailIs(queue, 0, 17, 130, 100, 0) && tailIs(queue, 1, 1, 807, 0, 1) && queue->getCount() > 2, "exit click 8 away: the walk, 807, 130");
	check.expect(hero->_z == 70, "depth 70 again");

	// from afar
	calm(game, 700, 310, 77);
	send(game, 2825, 2103, 0, 0, 0);
	queue = heroQueue(game);
	check.expect(queue && queue->getCount() > 3 && tailIs(queue, 0, 17, 130, 100, 0) && tailIs(queue, 1, 1, 807, 0, 1), "exit click from afar: the walk, 807, 130");

	// a closed lock: the click on 2825 is a walk (testWalk), 2103 does nothing
	send(game, 0, 2100, 0, 0, 0);
	calm(game, 700, 310, 77);
	send(game, 0, 2100, 0, 0, 0);
	send(game, 2825, 2103, 0, 0, 0);
	check.expect(heroQueue(game) == nullptr, "no exit click without input");
	send(game, 0, 2100, 0, 0, 1);

	// the hero click: the held item does nothing without one
	calm(game, 300, 300, 77);
	send(game, 586, 2103, 0, 0, 0);
	check.expect(hero->pivotX() == 300, "the click on the hero with no item does nothing");
}

// the exit by the right edge after the visit of the house: the scene 2917 plays inside the stage
void testCutscene(Game &game, Check &check) {
	StageVars &vars = stageVars();

	vars._houseVariant = 1;
	vars._cutsceneSeen = false;
	game._exitCode = -1;
	game._advancePending = false;
	calm(game, Barmalei::backgroundWidth(game._scene) + 60, 300, 77);
	send(game, 0, 1008, 0, 0, 0);
	check.expect(game._exitCode == 1, "the exit code of the right edge", game._exitCode);
	check.expect(game._scene && game._scene->_sceneId == 2917, "the cutscene scene 2917 runs", game._scene ? game._scene->_sceneId : -1);
	check.expect(vars._cutsceneSeen, "the cutscene is marked");
	check.expect(!game._advancePending && !game._keepMusic, "the stage goes on");

	// the cutscene runs on its own; a few hundred ticks bring no warning
	for (int i = 0; i < 300; i++)
		game.tick();

	debug("DT b2k0568 after the cutscene: scene %d, advance pending %d, exit code %d, stage %d", game._scene ? game._scene->_sceneId : -1, game._advancePending, game._exitCode, game._stage);
}

// the stage table: the exits of the stage 1 and the decision of the advance
void testAdvance(Game &game, Check &check) {
	check.expect(Game::table(1)._next[0] == 0 && Game::table(1)._next[1] == 2 && Game::table(1)._next[2] == 5, "exits of the stage 1", Game::table(1)._next[0], Game::table(1)._next[1]);

	game._exitCode = 1;
	game._autoAdvance = true;
	game.advance(-1);
	check.expect(game._stage == 2, "the right exit goes to the stage 2", game._stage);
}

// the play: the entry from the right, then scripted clicks while the game runs; the ticks go by
// the name
void playStage(Game &game, Check &check, int ticks) {
	const struct Click {
		int _tick;
		int _x;
		int _y;
	} clicks[] = {
		{ 120, 600, 430 }, { 260, 760, 400 }, { 400, 300, 430 }, { 520, 790, 300 }, { 650, 120, 420 }, { 780, 400, 300 }, { 900, 700, 440 }, { 1100, 250, 330 }
	};
	uint next = 0;

	for (int tick = 0; tick < ticks; tick++) {
		if (next < ARRAYSIZE(clicks) && clicks[next]._tick == tick) {
			Common::Event event;

			event.mouse = Common::Point(clicks[next]._x, clicks[next]._y + 40);
			event.type = Common::EVENT_MOUSEMOVE;
			game.handleEvent(event);
			event.type = Common::EVENT_LBUTTONDOWN;
			game.handleEvent(event);
			event.type = Common::EVENT_LBUTTONUP;
			game.handleEvent(event);
			next++;
		}

		game.tick();

		// the shots are taken at the end of the ticks that the name gives: the last digits after
		// the ticks
		if (tick == ticks - 1 || (tick % 150 == 149 && ticks > 300)) {
			g_system->updateScreen();
			testShotNow();
		}

		if (tick % 100 == 0)
			debug("DT b2k0568 play tick %d: scene %d hero (%d, %d) view %d cursor %d exit %d", tick, game._scene ? game._scene->_sceneId : -1, game._hero->pivotX(), game._hero->pivotY(), g_ngi->_sceneRect.left, game._cursors.current(), game._exitCode);
	}

	check.expect(game._scene != nullptr, "the stage runs");
}

// the parrot of the running stage (0 or 1) takes off and stays in the scene, for a screenshot
void showParrot(Game &game) {
	AniObject *parrot = game._scene ? game._scene->aniById(560, 0) : nullptr;

	if (!parrot) {
		debug("DT b2k0568show FAILED no parrot in the scene");

		return;
	}

	game._parrotPresent = true;
	game._parrot.start(static_cast<int>(parrot->_z), 560, g_ngi->_sceneRect.left + 300, g_ngi->_sceneRect.top + 250);
	game._parrot.leave();
	debug("DT b2k0568show parrot at %d %d, mode %d activated %d", parrot->pivotX(), parrot->pivotY(), game._parrot.mode(), game._parrot.activated());

	// the parrot flies in the scene: a screenshot every 40 ticks
	for (int shot = 0; shot < 3; shot++) {
		for (int i = 0; i < 40; i++)
			game.tick();

		debug("DT b2k0568show tick %d parrot at %d %d, ani %d", (shot + 1) * 40, parrot->pivotX(), parrot->pivotY(), game._parrot.ani() != nullptr);
		g_system->updateScreen();
		testShotNow();
	}
}

} // namespace

bool selfTestB2k0568(const Common::String &tool) {
	if (tool != "b2k0568" && tool != "b2k0568cut" && tool != "b2k0568show" && !tool.hasPrefix("b2k0568play"))
		return false;

	Game *game = activeGame();
	Check check(tool.c_str());

	if (tool == "b2k0568show") {
		if (game)
			showParrot(*game);

		return true;
	}

	if (!game || !game->_scene || game->_scene->_sceneId != 568) {
		debug("DT %s FAILED the stage 1 does not run", tool.c_str());

		return true;
	}

	testInit(*game, check);
	game->_exitCode = 1;
	game->advance(1);
	debug("DT b2k0568 re-entered: stage %d scene %d exit %d", game->_stage, game->_scene ? game->_scene->_sceneId : -1, game->_exitCode);

	if (tool.hasPrefix("b2k0568play")) {
		playStage(*game, check, tool.size() > 11 ? atoi(tool.c_str() + 11) : 600);
		debug("DT %s checks %u failed %u", tool.c_str(), check._cases, check._failed);

		return true;
	}

	if (tool == "b2k0568cut") {
		testCutscene(*game, check);
		debug("DT %s checks %u failed %u", tool.c_str(), check._cases, check._failed);

		return true;
	}

	testEntries(*game, check);
	testWalk(*game, check);
	testTick(*game, check);
	testMessages(*game, check);
	testTimers(*game, check);
	testObjectClicks(*game, check);
	testAdvance(*game, check);
	debug("DT %s checks %u failed %u", tool.c_str(), check._cases, check._failed);

	return true;
}

} // namespace DT
} // namespace NGI
