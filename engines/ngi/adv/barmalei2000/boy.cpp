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

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/barmalei2000/boy.h"
#include "ngi/adv/barmalei2000/inventory.h"
#include "ngi/adv/barmalei2000/stagetools.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {

namespace Barmalei2000 {

namespace Ani = Barmalei::Ani;

namespace {

enum {
	kLibraryScene = 429,
	kBoyId = 430,
	kCommandKind = 5,
	kTurnLeftQueue = 3139,
	kTurnRightQueue = 3138,
	kGestureLeftQueue = 3141,
	kGestureRightQueue = 3140
};

// dword_4EF728, dword_4EF72C
int s_limitRight = 0;
int s_limitLeft = 0;

// the library queue for the object, the hero plays it
void playForObject(Game &game, int queueId, bool deep, int copyId, int commandIndex, int commandZ) {
	MessageQueue *queue = copyQueueFor(game.sceneById(kLibraryScene), queueId, deep, copyId, 0);

	if (commandIndex >= 0 && queue)
		setCommandZ(queue, commandIndex, commandZ);

	queueOn(game._hero, queue);
}

}

// Scene_setWalkLimits (42F960)
void setWalkLimits(int right, int left) {
	s_limitRight = right;
	s_limitLeft = left;
}

int walkLimitRight() {
	return s_limitRight;
}

int walkLimitLeft() {
	return s_limitLeft;
}

// Scene_buildWalkQueueLimited (42F670)
MessageQueue *buildWalkQueueLimited(Game &game, bool fit, int commandY, int x, int y, int commandZ, int startX, int startY, int startStatics) {
	AniObject *hero = game._hero;
	const int fromX = (startX == -1 && startY == -1) ? hero->pivotX() : startX;
	const int width = backgroundWidth(game._scene);
	int target = x;

	if (!fit) {
		if (s_limitRight > 0 && target > width - s_limitRight)
			target = width - 100 - s_limitRight;
		else if (s_limitRight <= 0 && target > width - 150)
			target = width + 200;

		if (s_limitLeft > 0 && target < s_limitLeft)
			target = s_limitLeft + 100;
		else if (s_limitLeft <= 0 && target < 150)
			target = -200;
	}

	const int distance = ABS(target - fromX);

	if (distance <= 60 && !hero->currMovement() && (!fit || distance <= 5))
		return nullptr;

	uint16 cycle[2] = { 0, 0 };
	int endStatics;

	if (target <= fromX) {
		cycle[0] = 321;
		endStatics = 16461;
	} else {
		cycle[0] = 319;
		endStatics = 77;
	}

	MessageQueue *queue = Ani::makeRunQueue(hero, target, y, 1, cycle, endStatics, false, startStatics, startX, startY, fit);

	// crash guard: the original adds the command to the queue without a test
	if (fit && queue) {
		const int statics = endStatics != 77 ? 318 : 316;

		queue->addCommandToEnd(new Command(hero->_id & 0xFFFF, kCommandKind, statics, target, commandY, commandZ, 1, 0, 0, 0));
	}

	return queue;
}

// Boy_turnToAni (42F980)
void turnToAni(Game &game, int aniId, int copyId) {
	AniObject *ani = aniOf(game, aniId);

	// crash guard: the original takes the animation without a test
	if (!ani)
		return;

	playForObject(game, ani->pivotX() <= game._hero->pivotX() ? kTurnLeftQueue : kTurnRightQueue, false, copyId, -1, 0);
}

// Boy_gestureAtAni (42FAE0)
void gestureAtAni(Game &game, int aniId, int copyId) {
	if (!game._statusBar->_inventory->heldFlag())
		return;

	AniObject *ani = aniOf(game, aniId);

	// crash guard: the original takes the animation without a test
	if (!ani)
		return;

	const int queueId = ani->pivotX() <= game._hero->pivotX() ? kGestureLeftQueue : kGestureRightQueue;

	playForObject(game, queueId, true, copyId, 3, randomNumber() % 3 + 8158);
}

// Boy_walkAndTurn (42FC90)
void walkAndTurn(Game &game, int commandY, int commandZ, int x, int y) {
	AniObject *hero = game._hero;
	int target = x;
	int flipped;

	if (x + 50 < hero->pivotX()) {
		target = x + 50;
		flipped = 1;
	} else if (x - 50 > hero->pivotX()) {
		target = x - 50;
		flipped = 0;
	} else {
		flipped = (hero->_flags & 8) ? 8 : 0;
	}

	MessageQueue *queue = buildWalkQueueLimited(game, true, commandY, target, y, commandZ);

	if (!queue)
		queue = new MessageQueue(0x913);

	queue->addCommandToEnd(new Command(kBoyId, 17, 2004, 0, 0, flipped + 15, 0, 0, 0, 0));
	runOnObject(hero, queue);
}

// Boy_gestureSound (42FE20)
void gestureSound(Game &game, int x, int soundId, int copyId) {
	playForObject(game, x <= game._hero->pivotX() ? kGestureLeftQueue : kGestureRightQueue, false, copyId, 3, soundId);
}

} // End of namespace Barmalei2000

} // End of namespace NGI
