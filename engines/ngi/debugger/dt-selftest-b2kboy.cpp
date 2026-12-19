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

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/statics.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/barmalei/scene.h"
#include "ngi/adv/barmalei2000/boy.h"
#include "ngi/adv/barmalei2000/game.h"
#include "ngi/adv/barmalei2000/inventory.h"
#include "ngi/adv/barmalei2000/stagetools.h"
#include "ngi/adv/barmalei2000/statusbar.h"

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
			debug("DT b2kboy FAILED %s %d %d", what, a, b);
		}
	}
};

// the queues of the global list with the id
int liveQueues(int id) {
	int count = 0;

	for (uint i = 0; i < g_ngi->_globalMessageQueueList->size(); i++) {
		if ((*g_ngi->_globalMessageQueueList)[i]->_id == id)
			count++;
	}

	return count;
}

// the hero stands at the point and looks the way of the statics (77 right, 16461 left)
void placeHero(AniObject *hero, int x, int y, int staticsId) {
	Barmalei::Ani::queueMessageQueue(hero, nullptr);
	hero->_flags &= ~1;
	hero->setCurMovement(nullptr);
	hero->setCurStatics(hero->getStatic(staticsId));
	hero->setPos(x, y);
}

int s_end2004 = 0;
int s_end2004Z = 0;

// the handler of the stage sees the message 2004 of the command that ends the walk
void recordEnd(Game &game, Message *message) {
	(void)game;

	if (message->_cmd == 2004) {
		s_end2004++;
		s_end2004Z = message->_z;
	}
}

Command *lastCommand(MessageQueue *queue) {
	return queue && queue->getCount() ? queue->getCommandByIndex(queue->getCount() - 1) : nullptr;
}

// Scene_setWalkLimits (42F960), Scene_buildWalkQueueLimited (42F670): the target inside the limits
void testWalkQueue(Game &game, Check &check) {
	AniObject *hero = game._hero;
	const int width = Barmalei::backgroundWidth(game._scene);

	check.expect(width > 400, "the scene is wide", width);

	setWalkLimits(0, 0);
	check.expect(walkLimitRight() == 0 && walkLimitLeft() == 0, "no limits");

	// the target beyond width - 150 goes to width + 200, below 150 to -200
	placeHero(hero, width + 200, 300, 77);
	check.expect(buildWalkQueueLimited(game, false, 0, width - 100, 300, 0) == nullptr, "right target moves to the right of the scene");
	placeHero(hero, width + 200, 300, 77);
	check.expect(buildWalkQueueLimited(game, false, 0, width - 151, 300, 0) != nullptr, "target before the limit is kept");
	placeHero(hero, -200, 300, 16461);
	check.expect(buildWalkQueueLimited(game, false, 0, 100, 300, 0) == nullptr, "left target moves to the left of the scene");
	placeHero(hero, -200, 300, 16461);
	check.expect(buildWalkQueueLimited(game, false, 0, 150, 300, 0) != nullptr, "target at the limit is kept");

	// the limits of the stage
	setWalkLimits(230, 0);
	check.expect(walkLimitRight() == 230, "right limit");
	placeHero(hero, width - 330, 300, 77);
	check.expect(buildWalkQueueLimited(game, false, 0, width - 200, 300, 0) == nullptr, "right limit 230: width - 330");
	placeHero(hero, width - 330, 300, 77);
	check.expect(buildWalkQueueLimited(game, false, 0, width - 231, 300, 0) != nullptr, "right limit 230: width - 231 is kept", width);
	setWalkLimits(0, 200);
	check.expect(walkLimitLeft() == 200, "left limit");
	placeHero(hero, 300, 300, 77);
	check.expect(buildWalkQueueLimited(game, false, 0, 100, 300, 0) == nullptr, "left limit 200: 300");
	placeHero(hero, 300, 300, 77);
	check.expect(buildWalkQueueLimited(game, false, 0, 200, 300, 0) != nullptr, "left limit 200: 200 is kept");
	setWalkLimits(0, 0);

	// the distance: 60 or less does nothing, the fit walks up to 5
	placeHero(hero, 500, 300, 77);
	check.expect(buildWalkQueueLimited(game, false, 0, 560, 300, 0) == nullptr, "distance 60");
	placeHero(hero, 500, 300, 77);
	check.expect(buildWalkQueueLimited(game, false, 0, 561, 300, 0) != nullptr, "distance 61");
	placeHero(hero, 500, 300, 77);
	check.expect(buildWalkQueueLimited(game, true, 0, 505, 300, 0) == nullptr, "fit: distance 5");

	// fit keeps the target and ends the walk with a command: statics 316 to the right, 318 left
	placeHero(hero, 500, 300, 77);

	MessageQueue *queue = buildWalkQueueLimited(game, true, 370, 506, 300, 50);
	Command *last = lastCommand(queue);

	check.expect(last && last->_cmd == 5 && last->_messageNum == 316 && last->_x == 506 && last->_y == 370 && last->_z == 50,
		"fit to the right ends with 316", last ? last->_messageNum : -1, last ? last->_x : -1);
	check.expect(last && (last->_parentId & 0xFFFF) == (hero->_id & 0xFFFF), "the command is for the hero");

	placeHero(hero, 500, 300, 77);
	queue = buildWalkQueueLimited(game, true, 350, width + 100, 300, 40);
	last = lastCommand(queue);
	check.expect(last && last->_messageNum == 316 && last->_x == width + 100, "fit beyond the picture is kept", last ? last->_x : -1, width);

	placeHero(hero, 500, 300, 16461);
	queue = buildWalkQueueLimited(game, true, 350, 100, 300, 40);
	last = lastCommand(queue);
	check.expect(last && last->_messageNum == 318 && last->_x == 100 && last->_y == 350 && last->_z == 40, "fit to the left ends with 318", last ? last->_messageNum : -1, last ? last->_x : -1);
}

// Boy_turnToAni (42F980), Boy_gestureSound (42FE20): the queue of the side of the animation
void testTurnAndSound(Game &game, Check &check) {
	AniObject *hero = game._hero;
	AniObject *other = aniOf(game, 560);
	Barmalei::Scene *library = game.sceneById(429);

	check.expect(other && library && library->queueById(3138) && library->queueById(3139), "an animation and the queues 3138, 3139");

	if (!other || !library || !library->queueById(3138) || !library->queueById(3139))
		return;

	const int savedX = other->pivotX();
	const int savedY = other->pivotY();
	const int sides[2] = { 100, 600 };
	const int queues[2] = { 3139, 3138 };

	for (int i = 0; i < 2; i++) {
		other->setPos(sides[i], 300);
		placeHero(hero, 300, 300, 77);
		hero->_animExFlag = 99;

		const int before = liveQueues(queues[i]);

		turnToAni(game, 560, 430);
		check.expect(liveQueues(queues[i]) == before + 1, "turnToAni plays the queue of the side", i, liveQueues(queues[i]) - before);
		check.expect(hero->_animExFlag == 0, "turnToAni queue goes to the hero", i);
	}

	// the same position as the hero counts as left
	other->setPos(300, 300);
	placeHero(hero, 300, 300, 77);

	const int before = liveQueues(3139);

	turnToAni(game, 560, 430);
	check.expect(liveQueues(3139) == before + 1, "turnToAni at the same x");
	other->setPos(savedX, savedY);

	// Boy_gestureSound: x of the point, the sound is the z of the command 3
	const int gestures[2] = { 3141, 3140 };

	for (int i = 0; i < 2; i++) {
		placeHero(hero, 300, 300, 77);
		hero->_animExFlag = 99;
		library->queueById(gestures[i])->getCommandByIndex(3)->_z = 0;
		library->queueById(gestures[1 - i])->getCommandByIndex(3)->_z = 0;
		gestureSound(game, sides[i], 8100 + i, 430);
		check.expect(library->queueById(gestures[i])->getCommandByIndex(3)->_z == 8100 + i, "gestureSound sets the sound in the queue of the side", i, library->queueById(gestures[i])->getCommandByIndex(3)->_z);
		check.expect(library->queueById(gestures[1 - i])->getCommandByIndex(3)->_z == 0, "the other queue stays", i);
		check.expect(hero->_animExFlag == 0, "gestureSound queue goes to the hero", i);
	}
}

// Boy_gestureAtAni (42FAE0): only with an item in the hand that has the flag
void testGestureAtAni(Game &game, Check &check) {
	AniObject *hero = game._hero;
	AniObject *other = aniOf(game, 560);
	Barmalei2000::Inventory *inventory = game._statusBar->_inventory.get();

	if (!other || !inventory || game._scene->_pictureObjects.empty() || inventory->_page < 0)
		return;

	const int savedX = other->pivotX();
	const int savedY = other->pivotY();

	placeHero(hero, 300, 300, 77);
	hero->_animExFlag = 99;
	inventory->_held = nullptr;
	gestureAtAni(game, 560, 430);
	check.expect(hero->_animExFlag == 99, "gestureAtAni without an item does nothing");

	// item 0 has the flag 1: a picture of the scene stands in for the held one
	PictureObject *picture = game._scene->_pictureObjects[0];
	const int16 savedPicture = inventory->_heldPictures[inventory->_page][0];

	inventory->_heldPictures[inventory->_page][0] = static_cast<int16>(picture->_id);
	inventory->_held = picture;
	check.expect(inventory->heldFlag() == 1, "the held item has the flag", inventory->heldFlag());

	const int sides[2] = { 100, 600 };
	const int queues[2] = { 3141, 3140 };

	for (int i = 0; i < 2; i++) {
		other->setPos(sides[i], 300);
		hero->_animExFlag = 99;

		const int before = liveQueues(queues[i]);

		gestureAtAni(game, 560, 430);
		check.expect(liveQueues(queues[i]) == before + 1 && hero->_animExFlag == 0, "gestureAtAni plays the queue of the side", i, queues[i]);
	}

	inventory->_held = nullptr;
	inventory->_heldPictures[inventory->_page][0] = savedPicture;
	other->setPos(savedX, savedY);
}

// Boy_walkAndTurn (42FC90): the walk to within 50 of the point, then the command 2004
void testWalkAndTurn(Game &game, Check &check) {
	AniObject *hero = game._hero;
	struct Case {
		int _heroStatics;
		int _x;
		int _count;
		int _z;
	} cases[] = {
		// far to the right: the target is 50 before it, the hero is not flipped
		{ 77, 600, 0, 15 },
		// far to the left: the target is 50 after it, flipped
		{ 77, 100, 0, 16 },
		// within 50: the heading of the hero (flag 8 of the animation)
		{ 77, 320, 0, -1 },
		// the hero is there: a queue of its own with the one command
		{ 77, 302, 1, -1 }
	};

	for (uint i = 0; i < ARRAYSIZE(cases); i++) {
		placeHero(hero, 300, 300, cases[i]._heroStatics);
		hero->_animExFlag = 99;

		s_end2004 = 0;

		const Barmalei2000::MessageHandler saved = game._handler;

		game._handler = recordEnd;
		walkAndTurn(game, 989, 50, cases[i]._x, 300);
		game._handler = saved;

		// the queue of the walk is the last one of the list that ends with the command 2004
		MessageQueue *queue = nullptr;

		for (uint k = g_ngi->_globalMessageQueueList->size(); k > 0 && !queue; k--) {
			Command *end = lastCommand((*g_ngi->_globalMessageQueueList)[k - 1]);

			if (end && end->_cmd == 17 && end->_messageNum == 2004 && (end->_parentId & 0xFFFF) == 430)
				queue = (*g_ngi->_globalMessageQueueList)[k - 1];
		}

		// a queue of one command runs at once and is gone
		if (!queue && cases[i]._count) {
			check.expect(s_end2004 == 1 && (s_end2004Z == 15 || s_end2004Z == 23), "the command 2004 of the short queue ran", s_end2004, s_end2004Z);

			continue;
		}

		check.expect(queue != nullptr, "walkAndTurn makes a queue that ends with 2004", i);

		if (!queue)
			continue;

		Command *last = lastCommand(queue);

		check.expect(last->_x == 0 && last->_y == 0, "the command 2004 has no point", i);

		if (cases[i]._z >= 0)
			check.expect(last->_z == cases[i]._z, "z of 2004 by the side", i, last->_z);
		else
			check.expect(last->_z == 15 || last->_z == 23, "z of 2004 by the heading of the hero", i, last->_z);

		if (cases[i]._count)
			check.expect(queue->getCount() == 1 && queue->_id == 0x913, "an own queue with one command", i, queue->getCount());
		else
			check.expect(queue->getCount() > 1, "the walk and the command", i, queue->getCount());

		check.expect(hero->_animExFlag == 0, "the queue goes to the hero", i);
	}
}

}

// dttest=b2kboy: the walks and gestures of the hero, checked against the original
void selfTestB2kBoy() {
	Game *game = activeGame();
	Check check;

	if (!game || !game->_scene || !game->_statusBar || !game->_hero) {
		debug("DT b2kboy FAILED: the game does not run or the scene has no hero (start with -sc5)");

		return;
	}

	testWalkQueue(*game, check);
	testTurnAndSound(*game, check);
	testGestureAtAni(*game, check);
	testWalkAndTurn(*game, check);
	debug("DT b2kboy checks %u failed %u", check._cases, check._failed);
}

} // namespace DT
} // namespace NGI
