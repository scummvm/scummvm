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


#include "common/rect.h"

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/barmalei/scenetools.h"
#include "ngi/adv/barmalei2000/boy.h"
#include "ngi/adv/barmalei2000/inventory.h"
#include "ngi/adv/barmalei2000/scene3242.h"
#include "ngi/adv/barmalei2000/scenes.h"
#include "ngi/adv/barmalei2000/stagetools.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {

namespace Barmalei2000 {

namespace {

enum {
	kStage = 28,
	kItemScene = 965,
	kHeroId = 3252,
	kMapItem = 3285,
	kShipPicture = 3246
};

// unk_4E19B8: the statics that the hero takes from the animation 430
const uint16 kHeroStatics[19] = {
	317, 16701, 212, 16596, 215, 312, 4338, 20722, 111, 16495, 986, 17370, 138, 16522, 1325, 3882, 17709, 20266, 0
};
// word_4E19E0, unk_4E1A50, word_4E1AB8: the movements and the statics at their ends
const uint16 kHeroMovements[53] = {
	318, 322, 309, 314, 315, 253, 259, 316, 320, 319, 321, 213, 216, 313, 625, 596, 807, 808, 1041, 3177, 3178, 109, 255, 254, 4328, 4348, 4330, 4349, 4337, 4354,
	4368, 4355, 331, 3286, 332, 3287, 1186, 1182, 1183, 3289, 3284, 3288, 345, 346, 3499, 3881, 1326, 3880, 3886, 3884, 3885, 3883, 0
};
const uint16 kHeroPrev[52] = {
	16461, 0, 77, 77, 77, 77, 16461, 77, 0, 0, 0, 0, 0, 0, 0, 16461, 77, 77, 16461, 16461, 16461, 0, 0, 16461, 77, 4329, 16461, 20713, 77, 0,
	16461, 0, 77, 0, 16461, 0, 0, 0, 0, 0, 0, 0, 0, 0, 77, 0, 0, 0, 16461, 0, 0, 0
};
const uint16 kHeroNext[52] = {
	0, 16461, 0, 0, 0, 16461, 77, 0, 77, 0, 0, 0, 0, 0, 0, 0, 77, 77, 16461, 16461, 16461, 0, 0, 0, 4329, 77, 20713, 16461, 0, 77,
	0, 16461, 0, 77, 0, 16461, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 77, 0, 0, 0, 16461
};

// stru_4EF998 (Scene3242_staticInitRect 435180): the rectangle of the ship that takes the item 3285
bool inShipRect(int x, int y) {
	return x >= 1380 && x < 1430 && y >= 350 && y < 400;
}
// dword_4EF968, dword_4EF96C (Scene3242_staticInitPointD 435250): the walk to the ship ends here
const int kShipWalkX = -114;
const int kShipWalkY = 50;
// dword_4EF990, dword_4EF994 (Scene3242_staticInitPointA 4351C0): the walk to the animation 3247
const int kGateWalkX = 240;
const int kGateWalkY = 220;
// dword_4EF988, dword_4EF98C (Scene3242_staticInitPointB 4351F0): ship at the right entry
const int kShipEntryX = 840;
const int kShipEntryY = 170;
// word_4CDA68: the z of the commands 3 and 8 of the queue 3319, three pairs
const uint16 kLandingZ[3][2] = {
	{ 8309, 8310 }, { 8311, 8312 }, { 8313, 8314 }
};

// the variables of the stage
ShipState &room() {
	return shipState();
}

// the picture of the scene as the copy 1; it is made from a copy 0 when the scene has none yet
PictureObject *pictureCopy(Game &game, Scene *from, int pictureId) {
	Scene *scene = game._scene;
	PictureObject *picture = scene->pictureById(pictureId, 1);

	if (picture)
		return picture;

	PictureObject *source = from->pictureById(pictureId, 0);

	// crash guard: the original copies the picture without a test
	if (!source)
		return nullptr;

	picture = new PictureObject(source);
	scene->addPicture(picture);

	return picture;
}

}

// Scene0183_buildWalkQueue (435280)
MessageQueue *buildShipWalk(Game &game, bool fit, int commandY, int x, int y, int commandZ, int startX, int startY, int startStatics) {
	ShipState &ship = room();
	AniObject *hero = game._hero;
	MessageQueue *before = nullptr;
	const int fromX = (startX == -1 && startY == -1) ? hero->pivotX() : startX;
	uint16 cycle[2] = { 0, 0 };
	int endStatics = 0;
	bool leaveLeft = false;
	int target = x;

	if (!fit) {
		const int width = backgroundWidth(game._scene);

		if (target > width - 300)
			target = width - 400;
	}

	if (fit || ship._walkLeft <= 0 || target >= ship._walkLeft) {
		if (!fit && ship._walkLeft <= 0 && target < 150) {
			target = -500;
			leaveLeft = true;
		}
	} else {
		target = ship._walkLeft + 100;
	}

	const int distance = ABS(target - fromX);

	if (distance <= 60 && !hero->currMovement() && (!fit || distance <= 5))
		return nullptr;

	int originStatics = startStatics;

	if (target <= 900) {
		ship._zone = 0;

		if (target <= fromX) {
			cycle[0] = 321;
			endStatics = 16461;
		} else {
			cycle[0] = 319;
			endStatics = 77;
		}

		if (fromX > 930) {
			startX = 901;
			before = buildShipWalk(game, true, 249, 901, startY, 250, -1, -1, 0);
			ship._zone = 0;
			originStatics = 16522;
		}
	} else {
		bool pick = true;

		if (ship._zone == 0)
			ship._zone = 1;
		else if (ship._zone != 1)
			pick = false;

		if (pick) {
			if (target <= fromX) {
				cycle[0] = 3284;
				endStatics = 16522;
			} else {
				cycle[0] = 1182;
				endStatics = 138;
			}
		}

		if (fromX < 870) {
			startX = 900;
			before = buildShipWalk(game, true, 220, 900, startY, 250, -1, -1, 0);
			ship._zone = 1;
			originStatics = 77;
		}
	}

	MessageQueue *queue = Ani::makeRunQueue(hero, target, y, 1, cycle, endStatics, false, originStatics, startX, startY, fit);

	if (fit) {
		int number = cycle[0];

		if (endStatics > 138) {
			if (endStatics == 16461)
				number = 318;
			else if (endStatics == 16522)
				number = 3287;
		} else if (endStatics == 138) {
			number = 3286;
		} else if (endStatics == 77) {
			number = 316;
		}

		appendCommand(queue, hero->_id & 0xFFFF, 5, number, target, commandY, commandZ, 1);
	}

	if (before) {
		// crash guard: the original reads the commands of the queue without a test
		if (queue) {
			for (int i = 0; Command *command = queue->getCommandByIndex(i); i++)
				before->addCommandToEnd(new Command(command));

			delete queue;
		}

		queue = before;
	}

	if (leaveLeft) {
		// crash guard: the original takes the queue without a test
		if (!queue)
			return nullptr;

		int count = 0;

		while (queue->getCommandByIndex(count))
			count++;

		const int position = MAX(count - 5, 0);
		const int heroId = hero->_id & 0xFFFF;
		Command *stop = new Command(heroId, 17, 2100, 0, 0, 0, 1, 0, 0, 0);

		stop->_wait = 0;
		queue->addCommand(position, stop);

		Command *rest = new Command(heroId, 17, 1018, 0, 1, 0, 1, 0, 0, 0);

		rest->_wait = 0;
		queue->addCommand(position, rest);
	}

	return queue;
}

// Scene3242_walkBoyNear (437140)
void walkBoyNear(Game &game, int x, int y) {
	AniObject *hero = game._hero;
	int target = x;
	int mirror;

	if (x + 50 >= hero->pivotX()) {
		if (x - 50 <= hero->pivotX()) {
			mirror = hero->_flags & 8;
		} else {
			target = x - 50;
			mirror = 0;
		}
	} else {
		target = x + 50;
		mirror = 1;
	}

	MessageQueue *queue = buildShipWalk(game, true, target >= 900 ? 249 : 220, target, y, 250, -1, -1, 0);

	if (!queue)
		queue = new MessageQueue(0x913);

	appendCommand(queue, 430, 17, 2004, 0, 0, mirror + 15, 0);
	runOnObject(hero, queue);
}

namespace {

// the item 3285 follows the mouse
void carryItem(int x, int y) {
	AniObject *carried = room()._carried;

	// crash guard: the original takes the animation without a test
	if (!carried)
		return;

	const Common::Point size = Ani::currentSize(carried);

	carried->setPos(x - 6 - size.x / 2, y - 11 - size.y / 2);
}

// the item that is dropped goes out of the hand
void dropHeldItem(Game &game) {
	game._statusBar->_inventory->dropHeld(false);
	room()._heldItem = 0;

	// crash guard: the original takes the animation without a test
	if (room()._carried)
		room()._carried->setPos(-1000, -1000);
}

// Scene3242_handleMessage (435840): the scene scrolls with the hero
void updateScroll(Game &game) {
	Scene *scene = game._scene;
	const Common::Rect &view = g_ngi->_sceneRect;
	const int step = g_ngi->_scrollSpeed;
	const int x = game._hero->pivotX();

	if (heroFacesRight(game)) {
		if (x <= view.right - 400 || view.right >= backgroundWidth(scene) - step) {
			if (static_cast<int>(scene->_x) < 0)
				scene->_x = 0;
		} else {
			scene->_x = step;
		}
	} else if (x >= view.left + 400) {
		if (static_cast<int>(scene->_x) > 0)
			scene->_x = 0;
	} else {
		scene->_x = -8;
	}
}

// Scene3242_handleMessage (435840): the hand of the item 3285 over the ship, and the cursor
void updateCursor(Game &game) {
	ShipState &ship = room();
	Inventory *inventory = game._statusBar->_inventory.get();
	const int inventoryCursor = inventory->cursor();
	const int x = game._mouse.x + g_ngi->_sceneRect.left;
	const int y = game._mouse.y + g_ngi->_sceneRect.top;

	if (inShipRect(x, y) && ship._talkerOn && heldItemId(game) == kMapItem) {
		if (++ship._holdCount > 15) {
			ship._holdCount = 0;
			inventory->dropHeld(false);

			// crash guard: the original takes the animation without a test
			if (ship._carried)
				ship._carried->setPos(-1000, -1000);

			MessageQueue *queue = copyQueue(game._scene, 3311, 0);
			AniObject *talker = aniOf(game, 570);

			// crash guard: the original takes the animation without a test
			if (talker) {
				Ani::moveToStaticWait(talker, 16955);
				Ani::queueMessageQueue(talker, queue);
			}
		}
	} else {
		ship._holdCount = 0;
	}

	const int id = static_cast<uint16>(game._scene->hitTest(x, y, nullptr));
	int cursor;

	switch (id) {
	case 3089:
	case 3247:
	case 3248:
	case 3268:
	case 3337:
		cursor = kCursorHand;
		break;

	case 3246:
		cursor = (ship._shipX >= 1050 || x >= 1400) ? inventoryCursor : kCursorHand;
		break;

	case 3252:
		cursor = heldItemCursor(game);
		break;

	default:
		cursor = edgeCursor(game, x, y);
		break;
	}

	game.setCursor(cursor);
}

// Scene3242_handleMessage (435840): the click on the picture 3089
void clickItemPicture(Game &game) {
	PictureObject *picture = game._scene->pictureById(3089, 1);

	// crash guard: the original takes the picture without a test
	if (!picture)
		return;

	const Common::Point size = picture->getFullSize();

	walkBoyNear(game, picture->pivotX() + size.x / 2, picture->pivotY() + size.y / 2);
}

// Scene3242_handleMessage (435840): the click on the ship
void clickShip(Game &game, int x, int y) {
	ShipState &ship = room();

	if (ship._shipX >= 1050 || x >= 1400) {
		if (!ship._heldItem) {
			MessageQueue *queue = buildShipWalk(game, false, 220, x, y, 250, -1, -1, 0);

			runOnObject(game._hero, queue);
		}

		return;
	}

	MessageQueue *template3250 = game._scene->queueById(3250);
	const int targetX = ship._shipX + kShipWalkX;
	const int targetY = ship._shipY + kShipWalkY;

	setCommandPos(template3250, 1, targetX, targetY);

	MessageQueue *queue = buildShipWalk(game, true, 220, targetX, targetY, 250, -1, -1, 0);

	if (queue) {
		appendCommand(queue, 0, 18, 3250, 0, 0, 0, 1);
		runOnObject(game._hero, queue);
	} else {
		queueOn(game._hero, copyQueue(game._scene, 3250, 0));
	}
}

// Scene3242_handleMessage (435840): the click on the animations 3247 and 3268
void clickGate(Game &game) {
	ShipState &ship = room();
	Inventory *inventory = game._statusBar->_inventory.get();

	if (ship._heldItem == 3089) {
		inventory->dropHeld(true);

		MessageQueue *queue = buildShipWalk(game, true, 240, kGateWalkX, kGateWalkY, 250, -1, -1, 0);

		if (queue) {
			appendCommand(queue, 0, 18, 3251, 0, 0, 0, 1);
			runOnObject(game._hero, queue);
		} else {
			queueOn(game._hero, copyQueue(game._scene, 3251, 0));
		}

		ship._inputEnabled = 0;
		game.setWaitCursor();
	} else {
		AniObject *gate = aniOf(game, 3268);

		// crash guard: the original takes the animation without a test
		if (gate && inventory->itemState(14) != 2 && !(gate->_flags & 1))
			Ani::startAnim(gate, 866, 0);
	}
}

// Scene3242_handleMessage (435840): the click on the animation 3248 with the item 3285
void clickMapTarget(Game &game, int x) {
	ShipState &ship = room();
	Inventory *inventory = game._statusBar->_inventory.get();

	if (ship._heldItem != kMapItem)
		return;

	inventory->dropHeld(true);

	if (x >= 900) {
		MessageQueue *queue = copyQueue(game._scene, 3309, 0);
		Command *command = queue ? queue->getCommandByIndex(7) : nullptr;

		// crash guard: the original takes the command without a test
		if (command)
			command->_param = 1;

		if (!ship._followUpDone)
			ship._followUpPending = true;

		runQueue(queue);
		return;
	}

	MessageQueue *queue = copyQueue(game._scene, 3275, 0);

	if (ship._followUpDone || inventory->itemState(16)) {
		setCommandNumber(queue, 15, 3321);
		ship._walkLeft = 200;
		runQueue(queue);
	} else {
		setCommandNumber(queue, 15, 3319);

		MessageQueue *landing = game._scene->queueById(3319);
		const int pick = randomNumber() % 3;

		setCommandZ(landing, 3, kLandingZ[pick][0]);
		setCommandZ(landing, 8, kLandingZ[pick][1]);
		ship._walkLeft = 200;
		runQueue(queue);
	}
}

// Scene3242_handleMessage (435840): the click on the scene
void handleClick(Game &game, Message *message, bool taken) {
	ShipState &ship = room();
	const int x = g_ngi->_sceneRect.left + message->_x;
	const int y = g_ngi->_sceneRect.top + message->_y;

	if (taken)
		return;

	ship._heldItem = heldItemId(game);

	if (ship._inputEnabled) {
		switch (static_cast<uint16>(game._scene->clickHit(x, y))) {
		case 3089:
			clickItemPicture(game);
			break;

		case 3246:
			clickShip(game, x, y);
			break;

		case 3247:
		case 3268:
			clickGate(game);
			break;

		case 3248:
			clickMapTarget(game, x);
			break;

		case 3252:
			useHeldItem(game, ship._heldItem);
			break;

		case 3337: {
			AniObject *ani = aniOf(game, 3337);

			// crash guard: the original takes the animation without a test
			if (ani)
				walkBoyNear(game, ani->pivotX(), ani->pivotY());
			break;
		}

		default:
			if (!ship._heldItem) {
				MessageQueue *queue = buildShipWalk(game, false, 220, x, y, 250, -1, -1, 0);

				runOnObject(game._hero, queue);
			}
			break;
		}
	}

	if (ship._heldItem)
		dropHeldItem(game);
}

// Scene3242_handleMessage (435840): the message 285, the end of a movement started by the scene
void handleMovementDone(Game &game, Message *message) {
	ShipState &ship = room();

	if (static_cast<uint16>(message->_parentId) == 570) {
		queueOn(aniOf(game, 594), copyQueue(game._scene, 3316, 0));

		if (ship._followUpPending) {
			runQueue(copyQueue(game._scene, 3339, 0));
			ship._followUpPending = false;
			ship._followUpDone = true;
		}
	} else {
		PictureObject *picture = game._scene->pictureById(kShipPicture, 0);

		// crash guard: the original takes the picture without a test
		if (picture)
			picture->setPos(ship._shipX, ship._shipY);
	}
}

// Scene3242_handleMessage (435840): the message 284, an animation has done its part
void handleHide(Game &game, Message *message) {
	ShipState &ship = room();
	Inventory *inventory = game._statusBar->_inventory.get();
	AniObject *hidden;

	if (static_cast<uint16>(message->_parentId) == 570) {
		hidden = aniOf(game, 594);
	} else {
		if (movementIdOf(game._hero) == 3253) {
			PictureObject *picture = game._scene->pictureById(kShipPicture, 0);

			// crash guard: the original takes the picture without a test
			if (picture)
				picture->setPos(-1000, -1000);

			ship._shipX += 35;
			return;
		}

		if (!inventory->itemState(14)) {
			inventory->addItem(14, true);

			PictureObject *picture = game._scene->pictureById(3089, 1);

			// crash guard: the original takes the picture without a test
			if (picture)
				picture->setPos(-1000, -1000);

			return;
		}

		inventory->addItem(16, true);
		hidden = aniOf(game, 3337);
	}

	// crash guard: the original takes the animation without a test
	if (hidden)
		Ani::hide(hidden);
}

// Scene3242_handleMessage (435840): the message 2004 of the boy asks for the queue of the gift
void handleGift(Game &game, Message *message) {
	Inventory *inventory = game._statusBar->_inventory.get();
	const int z = message->_z;
	MessageQueue *queue;
	int numberA;
	int numberB;
	int insertStatics;

	if (z == 15) {
		queue = libraryQueue(game, 2896, true);
		numberA = inventory->itemState(14) ? 4337 : 4328;
		numberB = inventory->itemState(14) ? 4354 : 4348;
		insertStatics = 138;
	} else if (z == 16) {
		queue = libraryQueue(game, 2897, true);
		numberA = inventory->itemState(14) ? 4368 : 4330;
		numberB = inventory->itemState(14) ? 4355 : 4349;
		insertStatics = 16522;
	} else {
		return;
	}

	// crash guard: the original takes the queue without a test
	if (!queue)
		return;

	setCommandNumber(queue, 3, numberA);
	setCommandNumber(queue, 4, numberB);

	if (inventory->itemState(14))
		queue->addCommand(5, new Command(3252, 19, insertStatics, 0, 0, 0, 1, 0, 0, 0));

	setQueueObject(queue, 3252, 0);
	queueOn(game._hero, queue);
}

// Scene3242_handleMessage (435840): the message 2004
void handleCommand(Game &game, Message *message) {
	ShipState &ship = room();

	switch (static_cast<uint16>(message->_parentId)) {
	case 570:
		ship._talkerOn = message->_z != 0;

		if (!ship._talkerOn) {
			AniObject *talker = aniOf(game, 570);

			// crash guard: the original takes the animation without a test
			if (talker) {
				Ani::queueMessageQueue(talker, nullptr);
				Ani::moveToStatic(talker, 16955);
			}
		}
		break;

	case 594:
		ship._walkLeft = 0;
		break;

	case 3248:
		game._statusBar->_inventory->setItemState(15, 0);
		game._statusBar->_inventory->addItem(15, true);
		break;

	case 3252:
		game._exitCode = 1;
		game._keepMusic = true;
		game.sceneEnd();
		break;

	case 430:
		handleGift(game, message);
		break;

	default:
		break;
	}
}

// Scene3242_handleMessage (435840): the message 2102, the talker speaks
void handleTimer(Game &game, Message *message) {
	if (static_cast<uint16>(message->_parentId) != 570 || !room()._talkerOn)
		return;

	AniObject *talker = aniOf(game, 570, message->_param);
	const bool first = randomNumber() % 2 != 0;
	const int queueId = first ? 3264 : 3265;
	const int position = first ? 11 : 9;
	MessageQueue *queue = copyQueue(game._scene, queueId, 0);

	setCommandZ(queue, position, randomNumber() % 7 + 8299);

	if (!(randomNumber() % 2)) {
		// crash guard: the original takes the queue without a test
		if (queue)
			queue->addCommand(position + 1, new Command(0, 18, 4817, 0, 0, 0, 1, 0, 0, 0));
	}

	queueOn(talker, queue);
}

// Scene3242_handleMessage (435840)
void handler(Game &game, Message *message) {
	ShipState &ship = room();

	if (message->_cmd == 1604 || message->_cmd == 1606)
		message->_cmd = 4590;
	else if (message->_cmd == 4138)
		message->_cmd = 4698;
	else if (message->_cmd == 4135)
		message->_cmd = 4699;

	Game::globalHandler(game, message);

	Inventory *inventory = game._statusBar->_inventory.get();
	const bool taken = inventory->handleMessage(message);

	switch (message->_cmd) {
	case 130:
		if (message->_z > 16 && message->_z <= 18) {
			game._keepMusic = true;
			game._exitCode = message->_z - 15;
			game.sceneEnd();
		}
		break;

	case 284:
		handleHide(game, message);
		break;

	case 285:
		handleMovementDone(game, message);
		break;

	case 359: {
		AniObject *ani = aniOf(game, static_cast<uint16>(message->_parentId), message->_param);

		// crash guard: the original takes the animation without a test
		if (ani)
			ani->_z = message->_z;
		break;
	}

	case 1006:
		if (heldItemId(game) == kMapItem)
			carryItem(g_ngi->_sceneRect.left + message->_x, g_ngi->_sceneRect.top + message->_y);
		break;

	case 1001:
		handleClick(game, message, taken);
		break;

	case 1008:
		if (ship._walkLeft <= 0 && exitDirection(game) == 1) {
			game._exitCode = 1;
			game._keepMusic = true;
			game.sceneEnd();
		}

		if (game._active && !game._menu && ship._inputEnabled)
			updateCursor(game);

		updateScroll(game);
		break;

	case 2001:
		updateScroll(game);
		break;

	case 2004:
		handleCommand(game, message);
		break;

	case 2100:
		ship._inputEnabled = message->_z;

		if (!ship._inputEnabled)
			game.setWaitCursor();
		break;

	case 2102:
		handleTimer(game, message);
		break;

	case 2103:
		if (static_cast<uint16>(message->_parentId) == 151)
			postMessage(game, 0, 2000);
		break;

	default:
		break;
	}
}

// Scene3242_init (4372F0)
void init(Game &game) {
	ShipState &ship = room();
	Scene *scene = game._scene;
	StatusBar *bar = game._statusBar.get();
	Inventory *inventory = bar->_inventory.get();

	g_ngi->_scrollSpeed = 4;
	game._hero = scene->aniById(kHeroId, 0);
	game._borrow.borrowMovements(kHeroStatics, kHeroMovements, kHeroPrev, kHeroNext);
	game._handler = handler;
	game._faList = const_cast<Fa *>(sceneFa(game));
	addFaAnis(game, sceneFa(game));

	if (!aniOf(game, 3248, 1))
		scene->enterAni(new AniObject(aniOf(game, 3248, 0)), true);

	game._entryQueue = copyQueue(scene, 3249, 0);

	MessageQueue *entry = game._entryQueue ? new MessageQueue(game._entryQueue, 0, 0) : nullptr;
	MessageQueue *start = entry;

	ship._inputEnabled = 0;
	game.setWaitCursor();
	setCommandParam(entry, 4, 1);
	runQueue(entry);
	scene->update(0);
	scene->update(0);

	AniObject *talker = aniOf(game, 570);

	aniOf(game, 593)->setPos(talker->pivotX(), talker->pivotY());

	if (game._exitCode) {
		if (game._exitCode == 1 || game._exitCode == 3) {
			start = copyQueue(scene, 3282, 1);
			ship._shipX = kShipEntryX;
			ship._shipY = kShipEntryY;
		}
	} else {
		start = copyQueue(scene, 3323, 0);
	}

	runQueue(start);

	PictureObject *item = scene->pictureById(3089, 1);

	if (inventory->itemState(14)) {
		if (inventory->itemState(14) == 2) {
			Ani::setStaticsAt(aniOf(game, 3247), 62, 264, 3254, 0);
			Ani::hide(aniOf(game, 3268));
		}
	} else {
		if (!item) {
			item = new PictureObject(game.sceneById(kItemScene)->pictureById(3089, 0));
			scene->addPicture(item);
		}

		item->_z = 325;
		item->setPos(ship._shipX + 45, ship._shipY + 103);
	}

	if (item && inventory->itemState(14))
		item->setPos(-1000, -1000);

	ship._carried = aniOf(game, 3283);
	Ani::setStaticsAt(ship._carried, -1000, -1000, 866, 0);
	Ani::startAnimEx(ship._carried, 866, 0);
	ship._carried->_z = 140;

	PictureObject *shipPicture = pictureCopy(game, scene, kShipPicture);

	shipPicture->setPos(1480, 150);
	shipPicture->_z = 450;
	postMessage(game, 570, 2102);

	if (inventory->itemState(14) == 2) {
		game._scrollLimits.init(scene, false, true);
		ship._walkLeft = 0;
	} else {
		game._scrollLimits.init(scene, false, false);
		ship._walkLeft = 200;
	}

	scene->pictureById(kShipPicture, 0)->setPos(ship._shipX, ship._shipY);
	bar->setup(1030, 6, 100, 1821, 1029, 0, 0, 0, 0);
	inventory->setPage(0);
	inventory->resetPage();
	ship._zone = 1;
	aniOf(game, 3317)->_shadowsOn = 0;
	aniOf(game, 3267)->_shadowsOn = 0;
	aniOf(game, 3337)->_shadowsOn = 400;
	aniOf(game, 3247)->_shadowsOn = 0;
	inventory->setHeldPicture(0, 15, kMapItem);
	ship._followUpPending = false;
	ship._talkerOn = true;
	ship._holdCount = 0;
	ship._followUpDone = inventory->itemState(16) != 0;

	if (inventory->itemState(15) == 2) {
		inventory->setItemState(15, 0);
		inventory->addItem(15, true);
	}

	ship._heldItem = 0;

	if (game._sound.list(scene->_sceneId))
		game._sound._music = sceneSound(game, scene, 4779);
}

}

void registerScene3242(Game &game) {
	game.registerStage(kStage, init);
}

ShipState &shipState() {
	static ShipState state;

	return state;
}

} // End of namespace Barmalei2000

} // End of namespace NGI
