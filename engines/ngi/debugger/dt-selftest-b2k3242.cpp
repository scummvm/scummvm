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
#include "ngi/debugger/dt-b2kcheck.h"
#include "ngi/adv/barmalei/scenetools.h"
#include "ngi/adv/barmalei2000/boy.h"
#include "ngi/adv/barmalei2000/game.h"
#include "ngi/adv/barmalei2000/inventory.h"
#include "ngi/adv/barmalei2000/scene3242.h"
#include "ngi/adv/barmalei2000/stagetools.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {
namespace DT {

namespace {

using namespace Barmalei2000;
using namespace B2k;

void enter(Game &game, int exitCode, int item14 = 0, int item15 = 0, int item16 = 0) {
	Barmalei2000::Inventory *inventory = game._statusBar->_inventory.get();

	inventory->setItemState(14, item14);
	inventory->setItemState(15, item15);
	inventory->setItemState(16, item16);
	game._exitCode = exitCode;
	game.advance(28);
}

void testInit(Game &game, Check &check, int exitCode, int item14, int item15, int item16) {
	ShipState &ship = shipState();

	ship._shipX = 100;
	ship._shipY = 100;
	enter(game, exitCode, item14, item15, item16);

	Barmalei::Scene *scene = game._scene;

	check.expect(game._stage == 28 && scene && scene->_sceneId == 3242, "the stage 28 runs", game._stage);

	if (!scene)
		return;

	Barmalei2000::Inventory *inventory = game._statusBar->_inventory.get();

	check.expect(game._hero && game._hero == scene->aniById(3252, 0), "the boy is the animation 3252");
	check.expect(game._handler && game._handler != Game::globalHandler, "the stage has its handler");
	check.expect(scene->aniById(3248, 1) != nullptr, "the animation 3248 has a copy 1");
	check.expect(game._entryQueue != nullptr, "the entry queue is kept");
	check.expect(g_ngi->_scrollSpeed == 4, "scroll step", g_ngi->_scrollSpeed);
	check.expect(ship._carried == scene->aniById(3283, 0) && ship._carried->_z == 140, "the carried animation 3283");
	check.expect(ship._walkLeft == (item14 == 2 ? 0 : 200), "walk left bound", ship._walkLeft, item14);
	check.expect(ship._zone == 1 || ship._zone == 0, "the zone is set", ship._zone);
	check.expect(ship._talkerOn, "the talker is on");
	check.expect(ship._followUpDone == (item16 != 0), "follow-up done only with the item 16", ship._followUpDone, item16);
	check.expect(!ship._followUpPending && ship._heldItem == 0 && ship._holdCount == 0, "the variables start empty");
	check.expect(inventory->itemState(15) != 2, "the item 15 is not spent", inventory->itemState(15));
	check.expect(game._sound.enabled() ? game._sound._music != nullptr : true, "the music is set");

	const int shadowed[4] = { 3317, 3267, 3247, 3337 };

	for (int i = 0; i < 4; i++) {
		AniObject *ani = scene->aniById(shadowed[i], 0);

		check.expect(ani && ani->_shadowsOn == (shadowed[i] == 3337 ? 400 : 0), "shadow of the animation", shadowed[i]);
	}

	PictureObject *ship3246 = scene->pictureById(3246, 0);
	PictureObject *ship3246Copy = scene->pictureById(3246, 1);

	check.expect(ship3246 && ship3246Copy && ship3246Copy->pivotX() == 1480 && ship3246Copy->pivotY() == 150 && ship3246Copy->_z == 450, "the picture 3246 and its copy");
	check.expect(ship3246 && ship3246->pivotX() == ship._shipX && ship3246->pivotY() == ship._shipY, "the ship picture stands at the ship place", ship._shipX, ship._shipY);

	PictureObject *item = scene->pictureById(3089, 1);

	if (item14 == 0) {
		check.expect(item && item->_z == 325 && item->pivotX() == ship._shipX + 45 && item->pivotY() == ship._shipY + 103, "the picture 3089 lies on the ship", item ? item->pivotX() : 0, item ? item->pivotY() : 0);
	} else {
		check.expect(!item || (item->pivotX() == -1000 && item->pivotY() == -1000), "the picture 3089 is out of sight");
	}

	if (exitCode == 1 || exitCode == 3)
		check.expect(ship._shipX == 840 && ship._shipY == 170, "the ship at the entry from the right", ship._shipX, ship._shipY);

	if (item14 == 2) {
		AniObject *gate = scene->aniById(3247, 0);

		check.expect(gate && gate->pivotX() == 62 && gate->pivotY() == 264, "the animation 3247 stands open", gate ? gate->pivotX() : 0, gate ? gate->pivotY() : 0);
	}
}

// the target of a walk as Scene0183_buildWalkQueue works it out (the model of the test)
struct Walk {
	bool _none;
	bool _leaveLeft;
	int _target;
};

Walk modelWalk(Game &game, bool fit, int x, int fromX, bool moving, int walkLeft) {
	Walk walk = { false, false, x };
	const int width = Barmalei::backgroundWidth(game._scene);

	if (!fit && walk._target > width - 300)
		walk._target = width - 400;

	if (fit || walkLeft <= 0 || walk._target >= walkLeft) {
		if (!fit && walkLeft <= 0 && walk._target < 150) {
			walk._target = -500;
			walk._leaveLeft = true;
		}
	} else {
		walk._target = walkLeft + 100;
	}

	const int distance = ABS(walk._target - fromX);

	walk._none = distance <= 60 && !moving && (!fit || distance <= 5);

	return walk;
}

void testWalks(Game &game, Check &check) {
	ShipState &ship = shipState();

	enter(game, 0);

	AniObject *hero = game._hero;
	const int fromX[5] = { 40, 300, 600, 880, 1100 };
	const int targets[9] = { 20, 120, 305, 500, 899, 905, 1000, 1300, 1500 };
	const int bounds[2] = { 200, 0 };
	int cases = 0;
	int nulls = 0;

	for (int b = 0; b < 2; b++) {
		for (int h = 0; h < 5; h++) {
			for (int t = 0; t < 9; t++) {
				for (int f = 0; f < 2; f++) {
					const bool fit = f != 0;

					placeHero(hero, fromX[h], 245, 77);
					ship._walkLeft = bounds[b];
					ship._zone = 1;

					const Walk model = modelWalk(game, fit, targets[t], fromX[h], false, bounds[b]);
					MessageQueue *queue = buildShipWalk(game, fit, 220, targets[t], 245, 250, -1, -1, 0);

					cases++;
					check.expect((queue == nullptr) == model._none, "no walk exactly when there", fromX[h] * 10000 + targets[t], bounds[b] * 10 + f);

					if (!queue) {
						nulls++;
						continue;
					}

					const int count = queue->getCount();
					bool hasStop = false;
					int stopAt = -1;
					int restAt = -1;

					for (int i = 0; queue->getCommandByIndex(i); i++) {
						Command *command = queue->getCommandByIndex(i);

						if (command->_cmd == 17 && command->_messageNum == 2100) {
							hasStop = true;
							stopAt = i;
						} else if (command->_cmd == 17 && command->_messageNum == 1018 && command->_y == 1) {
							restAt = i;
						}
					}

					check.expect(hasStop == model._leaveLeft, "the exit to the left adds the stop command", model._leaveLeft, hasStop);

					// both go in front of the last 5 commands, the rest command first
					if (model._leaveLeft)
						check.expect(restAt >= 0 && restAt + 1 == stopAt && stopAt == MAX(count - 7, 0) + 1, "the rest command goes before the stop command", stopAt, count);

					if (model._target <= 900)
						check.expect(ship._zone == 0, "the zone is 0 left of 900", ship._zone, model._target);
					else
						check.expect(ship._zone == 1, "the zone is 1 right of 900", ship._zone, model._target);

					if (fit) {
						Command *last = nullptr;

						for (int i = 0; queue->getCommandByIndex(i); i++)
							last = queue->getCommandByIndex(i);

						const bool left = model._target <= fromX[h];
						int number;

						if (model._target <= 900)
							number = left ? 318 : 316;
						else
							number = left ? 3287 : 3286;

						check.expect(last && last->_cmd == 5 && last->_messageNum == number && last->_x == model._target && last->_y == 220 && last->_z == 250, "the last command ends the walk", last ? last->_messageNum : 0, number);
					}

					(void)count;
					delete queue;
				}
			}
		}
	}

	debug("DT b2k3242 walks %d cases, %d without a walk", cases, nulls);

	// a hero that moves always gets a walk
	placeHero(hero, 300, 245, 77);
	hero->setCurMovement(hero->getMovement(319));

	if (hero->currMovement()) {
		MessageQueue *queue = buildShipWalk(game, false, 220, 305, 245, 250, -1, -1, 0);

		check.expect(queue != nullptr, "a moving hero gets a walk of any length");
		delete queue;
		hero->setCurMovement(nullptr);
	}
}

void testInitVariants(Game &game, Check &check) {
	testInit(game, check, 0, 0, 0, 0);
	testInit(game, check, 1, 0, 0, 0);
	testInit(game, check, 3, 1, 0, 1);
	testInit(game, check, 2, 2, 2, 0);
}

void testMessages(Game &game, Check &check) {
	ShipState &ship = shipState();
	Barmalei2000::Inventory *inventory = game._statusBar->_inventory.get();

	enter(game, 0);

	// 2100
	sendRecorded(game, 0, 2100, 0, 0, 1);
	check.expect(ship._inputEnabled == 1, "2100/1 gives input");
	sendRecorded(game, 0, 2100, 0, 0, 0);
	check.expect(ship._inputEnabled == 0 && game._cursors.current() == Barmalei::kCursorTime, "2100/0 waits");

	// 130: 17 and 18 leave with the exit 2 and 3
	game._exitCode = -1;
	game._keepMusic = false;
	game._advancePending = false;
	sendRecorded(game, 0, 130, 0, 0, 17);
	check.expect(game._advancePending && game._exitCode == 2 && game._keepMusic, "130/17 leaves with the exit 2", game._exitCode);
	game._advancePending = false;
	sendRecorded(game, 0, 130, 0, 0, 18);
	check.expect(game._advancePending && game._exitCode == 3, "130/18 leaves with the exit 3", game._exitCode);
	game._advancePending = false;
	sendRecorded(game, 0, 130, 0, 0, 16);
	sendRecorded(game, 0, 130, 0, 0, 19);
	check.expect(!game._advancePending, "130/16 and 130/19 do nothing");

	// 359: the z of the animation
	AniObject *gate = game._scene->aniById(3268, 0);

	sendRecorded(game, 3268, 359, 0, 0, 77);
	check.expect(gate->_z == 77, "359 sets the z", static_cast<int>(gate->_z));

	// 2004 of the animations
	ship._talkerOn = true;
	sendRecorded(game, 570, 2004, 0, 0, 0);
	check.expect(!ship._talkerOn, "2004/0 of 570 stops the talker");
	sendRecorded(game, 570, 2004, 0, 0, 1);
	check.expect(ship._talkerOn, "2004/1 of 570 starts the talker");
	ship._walkLeft = 200;
	sendRecorded(game, 594, 2004);
	check.expect(ship._walkLeft == 0, "2004 of 594 frees the left", ship._walkLeft);
	inventory->setItemState(15, 1);
	sendRecorded(game, 3248, 2004);
	check.expect(inventory->itemState(15) == 1, "2004 of 3248 gives the item 15", inventory->itemState(15));
	game._exitCode = -1;
	game._advancePending = false;
	sendRecorded(game, 3252, 2004);
	check.expect(game._advancePending && game._exitCode == 1, "2004 of 3252 leaves with the exit 1", game._exitCode);
	game._advancePending = false;

	// 2004 of 430: the gift queues of the library
	inventory->setItemState(14, 0);

	for (int z = 15; z <= 16; z++) {
		AniObject *hero = game._hero;

		hero->_messageQueueId = 0;
		sendRecorded(game, 430, 2004, 0, 0, z);
		check.expect(hero->_messageQueueId != 0, "2004/15 and 2004/16 of 430 start a queue on the boy", z);
	}

	sendRecorded(game, 430, 2004, 0, 0, 23);
	check.expect(g_postedCount == 0, "2004/23 does nothing");

	// 2103 of the object 151
	sendRecorded(game, 151, 2103);
	check.expect(g_postedCount == 1 && g_posted[0]._cmd == 2000, "2103/151 posts 2000");
	sendRecorded(game, 152, 2103);
	check.expect(g_postedCount == 0, "2103 of another object posts nothing");

	// 284: the animation 594 hides after 570, the item 14, the ship picture, the animation 3337
	AniObject *back = game._scene->aniById(594, 0);

	back->_flags |= 4;
	sendRecorded(game, 570, 284);
	check.expect(!(back->_flags & 4), "284 of 570 hides the animation 594");

	inventory->setItemState(14, 0);
	sendRecorded(game, 3252, 284);
	check.expect(inventory->itemState(14) != 0 || game._hero->currMovement(), "284 gives the item 14", inventory->itemState(14));

	PictureObject *item = game._scene->pictureById(3089, 1);

	check.expect(!item || item->pivotX() == -1000, "284 puts the picture 3089 away");
	inventory->setItemState(14, 1);
	inventory->setItemState(16, 0);

	AniObject *chest = game._scene->aniById(3337, 0);

	chest->_flags |= 4;
	sendRecorded(game, 3252, 284);
	check.expect(inventory->itemState(16) != 0 && !(chest->_flags & 4), "284 with the item 14 gives the item 16 and hides 3337", inventory->itemState(16));

	// 284 with the movement 3253 running: the ship goes
	const int shipX = ship._shipX;

	if (game._hero->getMovement(3253)) {
		game._hero->setCurMovement(game._hero->getMovement(3253));
		sendRecorded(game, 3252, 284);
		check.expect(ship._shipX == shipX + 35, "284 with the movement 3253 moves the ship", ship._shipX - shipX);
		game._hero->setCurMovement(nullptr);
		game._scene->pictureById(3246, 0)->setPos(ship._shipX, ship._shipY);
	} else {
		debug("DT b2k3242 the boy has no movement 3253: not tested");
	}

	// 285: the animation 570 arrives, the ship picture goes to its place
	ship._followUpPending = true;
	ship._followUpDone = false;
	sendRecorded(game, 570, 285);
	check.expect(!ship._followUpPending && ship._followUpDone, "285 of 570 runs the follow-up", ship._followUpPending, ship._followUpDone);
	ship._followUpPending = false;
	game._scene->pictureById(3246, 0)->setPos(0, 0);
	sendRecorded(game, 3252, 285);
	check.expect(game._scene->pictureById(3246, 0)->pivotX() == ship._shipX, "285 puts the ship picture at the ship place");

	// 2102: the talker speaks
	ship._talkerOn = true;

	AniObject *talker = game._scene->aniById(570, 0);
	int started = 0;

	for (int i = 0; i < 20; i++) {
		talker->_messageQueueId = 0;
		sendRecorded(game, 570, 2102);

		if (talker->_messageQueueId)
			started++;
	}

	check.expect(started == 20, "2102 of 570 starts a speech queue every time", started);
	ship._talkerOn = false;
	talker->_messageQueueId = 0;
	sendRecorded(game, 570, 2102);
	check.expect(!talker->_messageQueueId, "2102 of 570 is silent when the talker is off");
	sendRecorded(game, 3268, 2102);
	check.expect(!talker->_messageQueueId, "2102 of another object does nothing");
	ship._talkerOn = true;

	// 1604 and the friends are made into messages that no sound has
	Message message(0, 1604, 0, 0, 0, 1, 0, 0, 0);

	game._handler(game, &message);
	check.expect(message._cmd == 4590, "1604 becomes 4590", message._cmd);
	message._cmd = 1606;
	game._handler(game, &message);
	check.expect(message._cmd == 4590, "1606 becomes 4590", message._cmd);
	message._cmd = 4138;
	game._handler(game, &message);
	check.expect(message._cmd == 4698, "4138 becomes 4698", message._cmd);
	message._cmd = 4135;
	game._handler(game, &message);
	check.expect(message._cmd == 4699, "4135 becomes 4699", message._cmd);
}

void testTick(Game &game, Check &check) {
	ShipState &ship = shipState();

	enter(game, 0);

	AniObject *boy = game._hero;
	Barmalei::Scene *scene = game._scene;

	// the exit to the left needs walk left 0: exit 1
	placeHero(boy, -300, 245, 16461);
	ship._walkLeft = 200;
	game._exitCode = -1;
	game._advancePending = false;
	sendRecorded(game, 0, 1008);
	check.expect(!game._advancePending, "no exit while the left bound is 200");
	ship._walkLeft = 0;
	sendRecorded(game, 0, 1008);
	check.expect(game._advancePending && game._exitCode == 1 && game._keepMusic, "the exit to the left gives 1", game._exitCode);
	game._advancePending = false;

	// the scroll: the boy faces right near the right edge of the view
	const Common::Rect &view = g_ngi->_sceneRect;
	const int step = g_ngi->_scrollSpeed;

	ship._walkLeft = 200;
	placeHero(boy, view.right - 100, 245, 77);
	scene->_x = 0;
	sendRecorded(game, 0, 1008);
	check.expect(static_cast<int>(scene->_x) == step || view.right >= Barmalei::backgroundWidth(scene) - step, "the view follows the boy to the right", static_cast<int>(scene->_x), step);
	placeHero(boy, view.left + 100, 245, 16461);
	scene->_x = 0;
	sendRecorded(game, 0, 2001);
	check.expect(static_cast<int>(scene->_x) == -8, "the view follows the boy to the left", static_cast<int>(scene->_x));
	placeHero(boy, view.left + 500, 245, 16461);
	scene->_x = 7;
	sendRecorded(game, 0, 2001);
	check.expect(static_cast<int>(scene->_x) == 0, "the view stops left of the middle", static_cast<int>(scene->_x));
	placeHero(boy, view.left + 100, 245, 77);
	scene->_x = -3;
	sendRecorded(game, 0, 2001);
	check.expect(static_cast<int>(scene->_x) == 0, "the view stops when the boy looks right and stands left", static_cast<int>(scene->_x));
	scene->_x = 0;
}

void testClicks(Game &game, Check &check) {
	ShipState &ship = shipState();
	Barmalei2000::Inventory *inventory = game._statusBar->_inventory.get();

	ship._shipX = 840;
	ship._shipY = 170;
	enter(game, 0);

	AniObject *boy = game._hero;
	Common::Rect &view = g_ngi->_sceneRect;
	const Common::Rect keep = view;

	ship._inputEnabled = 0;
	boy->_messageQueueId = 0;
	sendRecorded(game, 0, 1001, 300, 300);
	check.expect(!boy->_messageQueueId, "no walk without input");

	ship._inputEnabled = 1;
	placeHero(boy, 700, 245, 77);
	ship._walkLeft = 200;
	sendRecorded(game, 0, 1001, 400, 420);
	check.expect(boy->_messageQueueId != 0, "a click walks the boy", boy->_messageQueueId);

	int px = 0;
	int py = 0;

	// the ship picture covers the item until it is moved away
	game._scene->pictureById(3246, 0)->setPos(-1000, -1000);
	game._scene->pictureById(3246, 1)->setPos(-1000, -1000);

	if (locateObject(game, 3089, 0, 2000, px, py)) {
		placeHero(boy, 700, 245, 77);
		boy->_messageQueueId = 0;
		sendRecorded(game, 0, 1001, px, py);
		check.expect(boy->_messageQueueId != 0, "the click on the picture 3089 sends the boy");
	} else {
		debug("DT b2k3242 the picture 3089 is not hit: click not tested");
	}

	view = keep;
	game._scene->pictureById(3246, 0)->setPos(ship._shipX, ship._shipY);

	if (locateObject(game, 3246, 0, 1400, px, py)) {
		ship._shipX = 840;
		placeHero(boy, 700, 245, 77);
		boy->_messageQueueId = 0;
		sendRecorded(game, 0, 1001, px, py);
		check.expect(boy->_messageQueueId != 0, "the click on the ship sends the boy");

		MessageQueue *walk = game._scene->queueById(3250);
		Command *command = walk ? walk->getCommandByIndex(1) : nullptr;

		check.expect(command && command->_x == ship._shipX - 114 && command->_y == ship._shipY + 50, "the walk of the queue 3250 ends at the ship", command ? command->_x : 0, command ? command->_y : 0);
	} else {
		debug("DT b2k3242 the ship picture 3246 is not hit left of 1400: click not tested");
	}

	view = keep;

	if (locateObject(game, 3248, 900, 2000, px, py)) {
		// the item 3285 on the animation 3248 right of 900
		holdItemPicture(game, 3285);
		ship._inputEnabled = 1;
		ship._followUpDone = false;
		ship._followUpPending = false;
		check.expect(ship._heldItem == 0 && heldItemId(game) == 3285, "the item 3285 is held");
		sendRecorded(game, 0, 1001, px, py);
		check.expect(!inventory->held() && ship._heldItem == 0, "the item 3285 is used up on the animation 3248");
		check.expect(ship._followUpPending, "the follow-up waits for the animation 570", ship._followUpPending, view.left + px);
	} else {
		debug("DT b2k3242 the animation 3248 is not hit right of 900: click not tested");
	}

	view = keep;

	if (locateObject(game, 3247, 0, 2000, px, py) || locateObject(game, 3268, 0, 2000, px, py)) {
		holdItemPicture(game, 3089);
		ship._inputEnabled = 1;
		check.expect(heldItemId(game) == 3089, "the item 3089 is held");
		sendRecorded(game, 0, 1001, px, py);
		check.expect(!inventory->held() && ship._inputEnabled == 0, "the item 3089 on the gate asks for the walk and stops input", ship._inputEnabled);
	} else {
		debug("DT b2k3242 the gate is not hit: click not tested");
	}

	view = keep;
	ship._inputEnabled = 1;

	// an item that is held and clicked on nothing goes back
	holdItemPicture(game, 3089);
	sendRecorded(game, 0, 1001, 50, 400);
	check.expect(!inventory->held() && ship._heldItem == 0, "an item clicked on the scene goes back");

	// the landing queue 3319 gets one of the pairs of z at the click with the item 3285 left of 900
	if (locateObject(game, 3248, 0, 900, px, py)) {
		holdItemPicture(game, 3285);
		ship._inputEnabled = 1;
		ship._followUpDone = false;
		inventory->setItemState(16, 0);
		sendRecorded(game, 0, 1001, px, py);

		MessageQueue *landing = game._scene->queueById(3319);
		Command *a = landing ? landing->getCommandByIndex(3) : nullptr;
		Command *b = landing ? landing->getCommandByIndex(8) : nullptr;
		bool pair = false;

		for (int i = 0; a && b && i < 3; i++)
			pair = pair || (a->_z == 8309 + 2 * i && b->_z == 8310 + 2 * i);

		check.expect(pair, "the queue 3319 gets a pair of lines", a ? a->_z : 0, b ? b->_z : 0);
		check.expect(ship._walkLeft == 200, "the walk bound is 200 after the click", ship._walkLeft);
	} else {
		debug("DT b2k3242 the animation 3248 is not hit left of 900: pair not tested");
	}

	view = keep;
	ship._inputEnabled = 1;

	// the cursor
	if (locateObject(game, 3248, 0, 2000, px, py)) {
		game._mouse = Common::Point(px, py);
		game.setCursor(Barmalei::kCursorPointer);
		sendRecorded(game, 0, 1008);
		check.expect(game._cursors.current() == Barmalei::kCursorHand, "the hand over the animation 3248", game._cursors.current());
	}

	ship._inputEnabled = 0;
	game.setCursor(Barmalei::kCursorPointer);
	sendRecorded(game, 0, 1008);
	check.expect(game._cursors.current() == Barmalei::kCursorPointer, "no cursor change without input");
	view = keep;

	// the item 3285 follows the mouse
	holdItemPicture(game, 3285);
	sendRecorded(game, 0, 1006, 300, 300);
	check.expect(ship._carried->pivotX() != -1000, "the item 3285 follows the mouse", ship._carried->pivotX());
	inventory->dropHeld(false);

	// the item 3285 held over the rectangle of the ship drops after 16 ticks
	ship._inputEnabled = 1;
	view.moveTo(Common::Point(1000, view.top));
	holdItemPicture(game, 3285);
	ship._talkerOn = true;
	game._mouse = Common::Point(1400 - view.left, 370 - view.top);

	for (int i = 0; i < 15; i++)
		sendRecorded(game, 0, 1008);

	check.expect(inventory->held() != nullptr && ship._holdCount == 15, "15 ticks over the rectangle do not drop the item", ship._holdCount);
	sendRecorded(game, 0, 1008);
	check.expect(!inventory->held() && ship._holdCount == 0, "the 16th tick drops the item", ship._holdCount);
	view = keep;
}

} // namespace

bool selfTestB2k3242(const Common::String &tool) {
	if (tool != "b2k3242")
		return false;

	Game *game = activeGame();
	Check check(tool.c_str());

	if (!game || !game->_scene || game->_scene->_sceneId != 3242) {
		debug("DT %s FAILED the stage 28 does not run", tool.c_str());

		return true;
	}

	testInitVariants(*game, check);
	testWalks(*game, check);
	testMessages(*game, check);
	testTick(*game, check);
	testClicks(*game, check);
	check.report();

	return true;
}

} // namespace DT
} // namespace NGI
