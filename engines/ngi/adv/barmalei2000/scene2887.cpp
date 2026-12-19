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


#include "common/textconsole.h"

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/barmalei/picker.h"
#include "ngi/adv/barmalei/scenetools.h"
#include "ngi/adv/barmalei2000/boy.h"
#include "ngi/adv/barmalei2000/inventory.h"
#include "ngi/adv/barmalei2000/savegame.h"
#include "ngi/adv/barmalei2000/scene2887.h"
#include "ngi/adv/barmalei2000/scenes.h"
#include "ngi/adv/barmalei2000/stagetools.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {

namespace Barmalei2000 {

namespace {

enum {
	kHeroId = 430,
	kParrotId = 560,
	kLibraryScene = 429,
	kItemScene = 965,
	kStage = 25
};

// word_4CD088: the animations of the three items
const uint16 kItemAnis[CaveState::kItems] = { 4464, 4465, 4466 };
// word_4CD090: the pictures the items have in the cave
const uint16 kItemPictures[CaveState::kItems] = { 3098, 3077, 3092 };
// dword_4CD098: the numbers of the items in the inventory
const int kItemNumbers[CaveState::kItems] = { 6, 3, 25 };
// dword_4CD0A8: the movements that the hero plays when he takes the item, two for each way (15, 16)
const int kTakeMovements[CaveState::kItems][4] = {
	{ 4350, 4331, 4351, 4333 }, { 4364, 4358, 4365, 4360 }, { 4366, 4361, 4367, 4363 }
};
// dword_4E9678 to dword_4E9690: where the item stands in the hole of the wall and on the floor,
// for each of the items: the places for the movements 2238, 116 and for the pictures
const int kPlaces[CaveState::kItems][4][2] = {
	{ { 113, 207 }, { 686, 207 }, { 156, 438 }, { 557, 438 } },
	{ { 111, 199 }, { 688, 199 }, { 158, 442 }, { 574, 442 } },
	{ { 112, 197 }, { 687, 197 }, { 156, 441 }, { 574, 441 } }
};

// the lines of the parrot: aVWXYZ_0 (4E03F0) and the gates unk_4E0408
const uint16 kSpeech[10] = { 8278, 8279, 8280, 8281, 8282, 8283, 8284, 8285, 8286, 8287 };
const int kSpeechGate[10] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 };

// the variables of the stage
CaveRoomState &room() {
	return caveRoomState();
}

// the index of the picture in the table of the items, -1 for none
int indexOfPicture(int pictureId) {
	for (int i = 0; i < CaveState::kItems; i++) {
		if (kItemPictures[i] == pictureId)
			return i;
	}

	return -1;
}

// the index of the animation in the table of the items, -1 for none
int indexOfAni(int aniId) {
	for (int i = 0; i < CaveState::kItems; i++) {
		if (kItemAnis[i] == aniId)
			return i;
	}

	return -1;
}

// the picture of the item in the scene, a copy of the one of the status scene when it is not there
PictureObject *itemPicture(Game &game, int pictureId) {
	PictureObject *picture = game._scene->pictureById(pictureId, 1);

	if (picture)
		return picture;

	PictureObject *source = game.sceneById(kItemScene)->pictureById(pictureId, 0);

	// crash guard: the original copies the picture without a test
	if (!source)
		return nullptr;

	picture = new PictureObject(source);
	game._scene->addPicture(picture);

	return picture;
}

// Scene2887_setRandomSpeech (4065E0)
void setRandomSpeech(Game &game) {
	const int line = randomNumber() % 4 + 8349;
	Scene *scene = game._scene;
	MessageQueue *queue = copyQueue(scene, 4658, 0);

	setCommandZ(queue, 0, line);
	queueOn(aniOf(game, 4445), queue);

	queue = copyQueue(scene, 4659, 0);
	setCommandZ(queue, 1, line);
	setQueueObject(queue, 4445, 1);
	queueOn(aniOf(game, 4445, 1), queue);
}

// Scene2887_handleMessage (405290): the item that is taken goes into the inventory
void takeItem(Game &game) {
	const int index = indexOfPicture(room()._clickedItem);

	// crash guard: the original takes the item of the table without a test
	if (index < 0)
		return;

	Inventory *inventory = game._statusBar->_inventory.get();

	inventory->setItemState(kItemNumbers[index], 0);
	inventory->addItem(kItemNumbers[index], true);

	PictureObject *picture = game._scene->pictureById(room()._clickedItem, 1);

	// crash guard: the original takes the picture without a test
	if (picture)
		picture->setPos(-1000, -1000);

	caveState()._places[index][0] = -1000;
	caveState()._places[index][1] = -1000;
}

// Scene2887_handleMessage (405290): the cursor of the object under the mouse
void updateCursor(Game &game) {
	if (!game._active || game._menu || !room()._inputEnabled)
		return;

	const int inventoryCursor = game._statusBar->_inventory->cursor();
	const int x = game._mouse.x + g_ngi->_sceneRect.left;
	const int y = game._mouse.y + g_ngi->_sceneRect.top;
	const int id = static_cast<uint16>(game._scene->hitTest(x, y, nullptr));
	int cursor = inventoryCursor;

	if (id == kHeroId) {
		cursor = heldItemCursor(game);
	} else if (id == 2018 || id == 3092 || id == 3077 || id == 3098 || (id > 4463 && id <= 4468)) {
		cursor = kCursorHand;
	} else if (inventoryCursor == kCursorPointer) {
		cursor = edgeCursor(game, x, y);
	}

	game.setCursor(cursor);
}

// Scene2887_handleMessage (405290): the click on an item animation
void clickItemAni(Game &game, int id) {
	AniObject *ani = aniOf(game, id);
	CaveState &cave = caveState();

	// crash guard: the original takes the animation without a test
	if (!ani)
		return;

	if (!(ani->_flags & 1)) {
		if (ani->_flags & 8)
			Ani::setStaticsAt(ani, kPlaces[cave._keyIndex][1][0], kPlaces[cave._keyIndex][1][1], 116, 0);
		else
			Ani::setStaticsAt(ani, kPlaces[cave._keyIndex][0][0], kPlaces[cave._keyIndex][0][1], 2238, 0);

		sendGlobal(game, 0, 4669);
	}

	setRandomSpeech(game);
}

// Scene2887_handleMessage (405290): the click on the hole of the wall (4467, 4468) with an item
void clickHole(Game &game, int id) {
	CaveState &cave = caveState();
	const int index = indexOfPicture(room()._heldItem);

	if (index <= -1) {
		setRandomSpeech(game);

		return;
	}

	AniObject *key = aniOf(game, kItemAnis[cave._keyIndex]);
	bool changed = false;

	// crash guard: the original takes the animation without a test
	if (!key) {
		setRandomSpeech(game);

		return;
	}

	if ((key->_flags & 8) || id != 4468) {
		if ((key->_flags & 8) && id == 4467) {
			Ani::startAnim(key, 2238, 0);
			changed = true;
		}
	} else {
		Ani::startAnim(key, 116, 0);
		changed = true;
	}

	if (changed) {
		key->_z = 30;
		game._statusBar->_inventory->dropHeld(true);
		cave._keyIndex = index;
		aniOf(game, kItemAnis[cave._keyIndex])->_z = 100;

		if (id == 4468)
			Ani::setStaticsAt(aniOf(game, kItemAnis[cave._keyIndex]), kPlaces[cave._keyIndex][0][0], kPlaces[cave._keyIndex][0][1], 2238, 0);
		else
			Ani::setStaticsAt(aniOf(game, kItemAnis[cave._keyIndex]), kPlaces[cave._keyIndex][1][0], kPlaces[cave._keyIndex][1][1], 116, 0);
	}

	setRandomSpeech(game);
}

// Scene2887_handleMessage (405290): the click on an item picture, the hero walks to it
void clickItemPicture(Game &game, int id) {
	PictureObject *picture = game._scene->pictureById(id, 1);

	// crash guard: the original takes the picture without a test
	if (!picture)
		return;

	const int x = static_cast<int>(picture->_x) + picture->getFullSize().x / 2;
	const int y = static_cast<int>(picture->_y);

	walkAndTurn(game, 370, 50, x, y);
	room()._clickedItem = id;
}

// Scene2887_handleMessage (405290): the click on the scene
void handleClick(Game &game, Message *message, bool taken) {
	const int x = g_ngi->_sceneRect.left + message->_x;
	const int y = g_ngi->_sceneRect.top + message->_y;

	if (taken)
		return;

	room()._heldItem = heldItemId(game);

	if (room()._inputEnabled) {
		const int id = static_cast<uint16>(game._scene->clickHit(x, y));

		if (id == 2018) {
			parrotItemQueue(game, false);
		} else if (id == kHeroId) {
			useHeldItem(game, room()._heldItem);
		} else if (id == 3092 || id == 3077 || id == 3098) {
			if (!room()._heldItem)
				clickItemPicture(game, id);
		} else if (id >= 4464 && id <= 4466) {
			clickItemAni(game, id);
		} else if (id == 4467 || id == 4468) {
			clickHole(game, id);
		} else if (!room()._heldItem) {
			MessageQueue *queue = buildWalkQueueLimited(game, false, 330, x, y, 50);

			runOnObject(game._hero, queue);
		}
	}

	if (room()._heldItem) {
		game._statusBar->_inventory->dropHeld(false);
		room()._heldItem = 0;
	}
}

// Scene2887_handleMessage (405290): the message 2004 of the hero, the item is taken
void handleHeroCommand(Game &game, Message *message) {
	if (message->_z != 15 && message->_z != 16)
		return;

	const bool second = message->_z == 16;
	MessageQueue *queue = libraryQueue(game, second ? 2897 : 2896, false);
	const int index = indexOfPicture(room()._clickedItem);

	// crash guard: the original reads the table at the index without a test
	if (index >= 0) {
		setCommandNumber(queue, 3, kTakeMovements[index][second ? 3 : 1]);
		setCommandNumber(queue, 4, kTakeMovements[index][second ? 2 : 0]);
	}

	queueOn(game._hero, queue);
}

// Scene2887_handleMessage (405290): the message 2004 of the parrot
void handleParrotCommand(Game &game, Message *message) {
	switch (message->_z) {
	case 0: {
		AniObject *parrot = aniOf(game, kParrotId);

		game._parrot.start(static_cast<int>(parrot->_z), kParrotId, parrot->pivotX(), parrot->pivotY());
		game._parrot.setSpeechList(10, kSpeech, kSpeechGate);
		game._parrot.setSpeechFlags(2);
		room()._parrotFollows = true;
		break;
	}

	case 1:
		game._parrot.attach();
		game._parrot.leave();
		break;

	case 3:
	case 5:
		game._parrot.attach();
		game.post(new Message(kParrotId, 1012, 0, 0, 1048, 1, 0, 0, 0));
		break;

	case 4:
		game._parrot.release();
		Ani::setStepMove(aniOf(game, kParrotId), 0, 0, 2, 0);
		break;

	case 6:
		game._parrot.release();
		break;

	default:
		break;
	}
}

// Scene2887_handleMessage (405290): the end of a movement of the hero
void handleHeroMovementEnd(Game &game, Message *message) {
	const int movement = message->_z;

	if (movement > 3880) {
		if (movement != 3883)
			return;
	} else if (movement != 3880) {
		if ((movement == 320 || movement == 322) && room()._parrotFollows) {
			game._parrot.release();

			AniObject *parrot = aniOf(game, kParrotId);

			if (parrot->pivotX() >= game._hero->pivotX()) {
				Ani::moveToStatic(parrot, 16596);
				room()._parrotMovement = 596;
			} else {
				Ani::moveToStatic(parrot, 212);
				room()._parrotMovement = 309;
			}
		}

		return;
	}

	game._statusBar->_inventory->setItemState(19, 0);
	game._statusBar->_inventory->addItem(19, true);
}

// Scene2887_handleMessage (405290): the end of the movement of an item that is put in the cave
void handleItemMovementEnd(Game &game, Message *message) {
	const int id = static_cast<uint16>(message->_parentId);
	const int movement = message->_z;

	if (id == 4464)
		turnToAni(game, 4464, kHeroId);
	else if (id <= 4464 || id > 4466)
		return;

	if (movement != 116 && movement != 2238)
		return;

	const int index = indexOfAni(id);

	// crash guard: the original takes the item of the table without a test
	if (index < 0)
		return;

	PictureObject *picture = itemPicture(game, kItemPictures[index]);

	// crash guard: the original takes the picture without a test
	if (!picture)
		return;

	picture->_z = 30;

	const int *place = kPlaces[index][movement == 2238 ? 2 : 3];

	caveState()._places[index][0] = place[0];
	caveState()._places[index][1] = place[1];
	picture->setPos(place[0], place[1]);
	Ani::hide(aniOf(game, id));
}

// Scene2887_handleMessage (405290): the message 1012
void handleMovementEnd(Game &game, Message *message) {
	const int id = static_cast<uint16>(message->_parentId);

	if (id == kParrotId)
		game._parrot.onMovementEnd(message);
	else if (id == kHeroId)
		handleHeroMovementEnd(game, message);
	else
		handleItemMovementEnd(game, message);
}

// Scene2887_handleMessage (405290): the message 2102 of a timer
void handleTimer(Game &game, Message *message) {
	const int id = static_cast<uint16>(message->_parentId);

	if (id == 4445)
		sendGlobal(game, 0, 4671);
	else if (id == 4509)
		startQueue(game._scene, 4511, 0);
}

// Scene2887_handleMessage (405290)
void handler(Game &game, Message *message) {
	Game::globalHandler(game, message);

	const bool taken = game._statusBar->_inventory->handleMessage(message);

	switch (message->_cmd) {
	case 284:
		takeItem(game);
		break;

	case 285:
		if (static_cast<uint16>(message->_parentId) == kHeroId)
			boyMovementEnd(game);
		else if (static_cast<uint16>(message->_parentId) == 2018)
			parrotPickup(game);
		break;

	case 1001:
		handleClick(game, message, taken);
		break;

	case 1008:
		if (exitDirection(game) == 1) {
			game._exitCode = 0;
			game.sceneEnd();
		} else {
			updateCursor(game);
		}
		break;

	case 1011:
		if (static_cast<uint16>(message->_parentId) == kHeroId && (message->_z == 316 || message->_z == 318)) {
			game._parrot.attach();
			game.post(new Message(kParrotId, 1012, 0, 0, room()._parrotMovement, 1, 0, 0, 0));
		}
		break;

	case 1012:
		handleMovementEnd(game, message);
		break;

	case 2004:
		if (static_cast<uint16>(message->_parentId) == kHeroId)
			handleHeroCommand(game, message);
		else if (static_cast<uint16>(message->_parentId) == kParrotId)
			handleParrotCommand(game, message);
		break;

	case 2100:
		room()._inputEnabled = message->_z;

		if (!room()._inputEnabled)
			game.setWaitCursor();
		break;

	case 2102:
		handleTimer(game, message);
		break;

	case 2103:
		if (static_cast<uint16>(message->_parentId) == 151)
			game.post(new Message(0, 2000, 0, 0, 0, 1, 0, 0, 0));
		break;

	default:
		break;
	}
}

// the picture of every item that was put down in the cave comes back to its place
void placeItemPictures(Game &game) {
	for (int i = 0; i < CaveState::kItems; i++) {
		const int *place = caveState()._places[i];

		if (place[0] > 0) {
			PictureObject *picture = itemPicture(game, kItemPictures[i]);

			// crash guard: the original takes the picture without a test
			if (picture)
				picture->setPos(place[0], place[1]);
		}
	}
}

// Scene2887_init (406760)
void init(Game &game) {
	Scene *scene = game._scene;
	StatusBar *bar = game._statusBar.get();
	CaveState &cave = caveState();

	game._hero = aniOrLibrary(game, kHeroId);
	aniOrLibrary(game, kParrotId);
	game._handler = handler;

	if (!aniOf(game, 4445, 1)) {
		AniObject *copy = new AniObject(aniOf(game, 4445, 0));

		scene->enterAni(copy, true);
	}

	MessageQueue *queue = copyQueue(scene, 4510, 0);

	// crash guard: the original takes the command without a test
	if (queue && queue->getCommandByIndex(1))
		queue->getCommandByIndex(1)->_param = 1;

	runQueue(queue);

	queue = libraryQueue(game, 2756, true);
	setCommandY(queue, 1, 370);
	runQueue(queue);

	queue = libraryQueue(game, 2757, true);
	setCommandY(queue, 0, 390);
	runQueue(queue);

	bar->setup(1030, 6, 100, 1821, 1029, 0, 0, 0, 0);
	bar->_inventory->setPage(0);
	bar->_inventory->resetPage();
	placeItemPictures(game);

	if (cave._places[cave._keyIndex][0] < 0) {
		AniObject *key = aniOf(game, kItemAnis[cave._keyIndex]);

		// crash guard: the original takes the animation without a test
		if (key) {
			Ani::setStaticsAt(key, kPlaces[cave._keyIndex][1][0], kPlaces[cave._keyIndex][1][1], 116, 0);
			key->_z = 100;
		}
	}

	for (int i = 0; i < CaveState::kItems; i++)
		aniOf(game, kItemAnis[i])->_shadowsOn = 0;

	aniOf(game, 4509)->_shadowsOn = 0;
	room()._timerA = game.addTimedCommand(new Message(4509, 2102, 0, 0, 0, 1, 0, 0, 0), 36, 1008, false, 0);
	room()._timerA->startAt(-1);
	room()._timerB = game.addTimedCommand(new Message(4445, 2102, 0, 0, 0, 1, 0, 0, 0), 240, 1008, false, 0);
	room()._timerB->startAt(-1);

	if (game._sound.list(scene->_sceneId))
		game._sound._music = sceneSound(game, scene, 4595);

	game._parrot.setRightLimit(600);
	game._parrot.setLeftLimit(-200);
	game._parrot.setLeftEdgeFree(1);
	game._parrot.setRightEdgeFree(0);
	game._parrot.setHoverOffset(60);
	room()._parrotMovement = 0;
	game._scrollLimits.init(scene, false, true);
	room()._inputEnabled = 0;
	game.setWaitCursor();
	setWalkLimits(0, 0);
	room()._heldItem = 0;
	room()._parrotFollows = false;
	cave._visited = true;
}

}

void registerScene2887(Game &game) {
	CaveState &cave = caveState();

	game.registerStage(kStage, init);
	savedSlots().bind(0x4F0DF4, cave._keyIndex);
	savedSlots().bind(0x4F0DE0, cave._visited);

	// dword_4F0D88 to dword_4F0D9C: x and y of the three items
	for (int i = 0; i < CaveState::kItems; i++) {
		savedSlots().bind(0x4F0D88 + 8 * i, cave._places[i][0]);
		savedSlots().bind(0x4F0D8C + 8 * i, cave._places[i][1]);
	}
}

CaveState &caveState() {
	static CaveState state;

	return state;
}

CaveRoomState &caveRoomState() {
	static CaveRoomState state;

	return state;
}

} // End of namespace Barmalei2000

} // End of namespace NGI
