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

#include "common/array.h"
#include "common/textconsole.h"

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/barmalei/scenetools.h"
#include "ngi/adv/barmalei2000/boy.h"
#include "ngi/adv/barmalei2000/inventory.h"
#include "ngi/adv/barmalei2000/savegame.h"
#include "ngi/adv/barmalei2000/scenes.h"
#include "ngi/adv/barmalei2000/stagetools.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {

namespace Barmalei2000 {

namespace {

enum {
	kHeroId = 430,
	kParrotId = 560,
	kLibraryScene = 429
};

// unk_4E0480, unk_4E0488: the lines of the parrot and their gates
const uint16 kSpeech[4] = { 8040, 8041, 8042, 8176 };
const int kGate[4] = { 1, 1, 1, 1 };

// word_4CD0E8: the messages that the bird of the timer sends
const uint16 kBirdMessages[4] = { 4503, 4504, 4505, 4506 };

// the variables of the stage that only its code uses
struct State {
	/** dword_4E9708: the picture of the held item, 0 without one */
	uint16 _heldItem = 0;
	/** dword_4E9714: the scene takes clicks; the message 2100 sets it */
	bool _inputEnabled = false;
	/** dword_4F0E00: the stage has been entered before */
	bool _visited = false;
};

State s_state;

// the item of the scene goes into the strip, the parrot says the line, the picture goes away
void takePicture(Game &game, int item, int pictureId, int line) {
	game._statusBar->_inventory->addItem(item, true);

	PictureObject *picture = game._scene->pictureById(pictureId, 0);

	// crash guard: the original takes the picture without a test
	if (!picture)
		return;

	game._parrot.reactQueue(picture->pivotX(), line);
	picture->setPos(-1000, -1000);
}

// Scene2917_handleMessage (407160): the click on the animation of the parrot cage 2920
void clickAni2920(Game &game) {
	Scene *scene = game._scene;
	AniObject *ani = aniOf(game, 2920);

	// crash guard: the original takes the animation without a test
	if (!ani)
		return;

	if (staticsIdOf(ani) != 2921 || (ani->_flags & 1)) {
		MessageQueue *queue = copyQueue(scene, 4479, 1);

		// crash guard: the original takes the command without a test
		if (queue && queue->getCommandByIndex(0))
			queue->getCommandByIndex(0)->_messageNum = 0;

		Ani::queueMessageQueue(ani, queue);
	} else {
		runQueue(copyQueue(scene, 2925, 0));
	}
}

// Scene2917_handleMessage (407160): the click on the animation of the bundle 3889 or 3890
void clickBundle(Game &game, int id) {
	AniObject *ani = aniOf(game, id);

	if (!ani || (ani->_flags & 1))
		return;

	int &state = id == 3889 ? stageVars()._knifeState : stageVars()._axeState;

	if (ani->pivotY() >= 200) {
		Ani::startAnim(ani, 2983, 0);
		state = 0;
	} else {
		Ani::startAnim(ani, 866, 0);
		state = 1;
	}
}

// Scene2917_handleMessage (407160): the click on the walk
void clickWalk(Game &game, int x, int y) {
	if (s_state._heldItem)
		return;

	MessageQueue *queue = buildWalkQueueLimited(game, false, 330, x, y, 50, -1, -1, 0);

	runOnObject(game._hero, queue);
}

// Scene2917_handleMessage (407160): the message 1001
void handleClick(Game &game, Message *message, bool taken) {
	State &state = s_state;
	const int x = g_ngi->_sceneRect.left + message->_x;
	const int y = g_ngi->_sceneRect.top + message->_y;
	Inventory *inventory = game._statusBar->_inventory.get();

	if (taken)
		return;

	state._heldItem = heldItemId(game);

	if (state._inputEnabled) {
		const int id = static_cast<uint16>(game._scene->clickHit(x, y));

		switch (id) {
		case 2018:
			parrotItemQueue(game, randomNumber() % 2);
			break;

		case 430:
			break;

		case 2961: {
			inventory->addItem(10, true);

			PictureObject *picture = game._scene->pictureById(id, 1);

			// crash guard: the original takes the picture without a test
			if (picture) {
				gestureSound(game, picture->pivotX(), 8036, kHeroId);
				picture->setPos(-1000, -1000);
			}

			AniObject *ani = aniOf(game, 2920);

			queueOn(ani, copyQueue(game._scene, 4479, 0));
			break;
		}

		case 2919:
			takePicture(game, 1, id, 8037);
			break;

		case 2920:
			clickAni2920(game);
			break;

		case 3492:
		case 4259:
			takePicture(game, 19, id, 8039);
			break;

		case 3394: {
			AniObject *ani = aniOf(game, 3394);

			if (ani && !(ani->_flags & 1))
				runQueue(copyQueue(game._scene, 3397, 0));
			break;
		}

		case 3909:
			if (inventory->itemState(1))
				takePicture(game, 21, id, 8038);
			break;

		case 3908:
			takePicture(game, 20, id, 8038);
			break;

		case 4258: {
			AniObject *ani = aniOf(game, 4258);

			if (ani && !(ani->_flags & 1))
				Ani::startAnim(ani, 291, 0);
			break;
		}

		case 3889:
		case 3890:
			clickBundle(game, id);
			break;

		default:
			clickWalk(game, x, y);
			break;
		}
	}

	if (state._heldItem) {
		inventory->dropHeld(false);
		state._heldItem = 0;
	}
}

// Scene2917_handleMessage (407160): the cursor over the objects of the scene (message 1008)
void updateCursor(Game &game) {
	// GetCursor is never empty here
	if (!game._active || game._menu || !s_state._inputEnabled)
		return;

	int cursor = game._statusBar->_inventory->cursor();
	const int x = game._mouse.x + g_ngi->_sceneRect.left;
	const int y = game._mouse.y + g_ngi->_sceneRect.top;
	const int id = static_cast<uint16>(game._scene->hitTest(x, y, nullptr));
	bool hand = false;

	if (id == 430) {
		game.setCursor(heldItemCursor(game));

		return;
	}

	switch (id) {
	case 2018:
	case 2961:
	case 2919:
	case 2920:
	case 3492:
	case 3394:
	case 3908:
	case 3909:
	case 3889:
	case 3890:
	case 4258:
	case 4259:
		hand = true;
		break;

	default:
		break;
	}

	if (hand) {
		game.setCursor(kCursorHand);

		return;
	}

	if (cursor == kCursorPointer)
		cursor = edgeCursor(game, x, y);

	game.setCursor(cursor);
}

// Scene2917_handleMessage (407160): the message 1012 of the hero
void handleHeroMovementEnd(Game &game, Message *message) {
	Inventory *inventory = game._statusBar->_inventory.get();
	const int movement = message->_z;

	if (movement == 2909 || movement == 2910) {
		inventory->setItemState(7, 0);
		inventory->addItem(7, true);
	} else if (movement == 3880 || movement == 3883) {
		inventory->setItemState(19, 0);
		inventory->addItem(19, true);
	} else if (movement == 4344) {
		gestureSound(game, game._hero->pivotX() + 1, 8035, kHeroId);
	} else if (movement == 4345) {
		gestureSound(game, game._hero->pivotX() - 1, 8035, kHeroId);
	}
}

// Scene2917_handleMessage (407160): the message 2004 of the parrot
void handleParrotCommand(Game &game, Message *message) {
	switch (message->_z) {
	case 0: {
		AniObject *parrot = aniOf(game, kParrotId);

		game._parrot.start(static_cast<int>(parrot->_z), kParrotId, parrot->pivotX(), parrot->pivotY());
		game._parrot.setSpeechList(4, kSpeech, kGate);
		game._parrot.setSpeechFlags(2);
		break;
	}

	case 3:
		game._parrot.attach();
		break;

	case 4:
		game._parrot.release();
		Ani::setStepMove(aniOf(game, kParrotId), 0, 0, 2, 0);
		break;

	default:
		break;
	}
}

// Scene2917_handleMessage (407160)
void handler(Game &game, Message *message) {
	State &state = s_state;

	Game::globalHandler(game, message);

	const bool taken = game._statusBar->_inventory->handleMessage(message);

	if (game._statusBar->_inventory->held())
		state._heldItem = heldItemId(game);

	switch (message->_cmd) {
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
			game._exitCode = 2;
			game.sceneEnd();
		} else {
			updateCursor(game);
		}
		break;

	case 1011:
		if (static_cast<uint16>(message->_parentId) == kHeroId && message->_z == 2783)
			game._statusBar->_inventory->clickSlot7();
		break;

	case 1012:
		if (static_cast<uint16>(message->_parentId) == kHeroId)
			handleHeroMovementEnd(game, message);
		else if (static_cast<uint16>(message->_parentId) == kParrotId)
			game._parrot.onMovementEnd(message);
		break;

	case 2004:
		if (static_cast<uint16>(message->_parentId) == kParrotId)
			handleParrotCommand(game, message);
		break;

	case 2100:
		state._inputEnabled = message->_z != 0;

		if (!state._inputEnabled)
			game.setWaitCursor();
		break;

	case 2102:
		if (static_cast<uint16>(message->_parentId) == 1747 && randomNumber() % 2)
			postMessage(game, 0, kBirdMessages[randomNumber() % 4]);
		break;

	case 2103:
		if (static_cast<uint16>(message->_parentId) == kHeroId && state._inputEnabled)
			useHeldItem(game, state._heldItem);
		break;

	case 130:
	case 1006:
	case 1007:
	case 2000:
	case 2001:
		break;

	default:
		break;
	}
}

// Scene2917_init (4080B0)
void init(Game &game) {
	Scene *scene = game._scene;
	StatusBar *bar = game._statusBar.get();
	Inventory *inventory = bar->_inventory.get();
	State &state = s_state;

	scene->reset();
	game._hero = scene->aniById(kHeroId, 0);

	if (!game._hero) {
		game._hero = game.sceneById(kLibraryScene)->aniById(kHeroId, 0);

		// crash guard: the original adds the animation without a test
		if (game._hero)
			scene->enterAni(game._hero, true);
	}

	if (!scene->aniById(kParrotId, 0)) {
		AniObject *parrot = game.sceneById(kLibraryScene)->aniById(kParrotId, 0);

		// crash guard: the original adds the animation without a test
		if (parrot)
			scene->enterAni(parrot, true);
	}

	game._handler = handler;
	game._entryQueue = copyQueue(scene, 2924, 0);

	MessageQueue *entry = game._entryQueue ? new MessageQueue(game._entryQueue, 0, 0) : nullptr;

	if (stageVars()._cutsceneSeen) {
		// crash guard: the original takes the command without a test
		if (entry && entry->getCommandByIndex(1))
			setCommandPos(entry, 1, -1000, -1000);
	}

	runQueue(entry);
	scene->update(0);
	scene->update(0);

	MessageQueue *queue;

	if (state._visited) {
		queue = libraryQueue(game, 2756, true);
		setCommandPos(queue, 1, queue && queue->getCommandByIndex(1) ? queue->getCommandByIndex(1)->_x : 0, 350);

		if (game._parrotPresent) {
			runQueue(queue);
			queue = libraryQueue(game, 2757, true);
			setCommandPos(queue, 0, queue && queue->getCommandByIndex(0) ? queue->getCommandByIndex(0)->_x : 0, 350);
		}
	} else {
		queue = copyQueue(scene, 3956, 0);
		state._visited = true;
	}

	runQueue(queue);
	game._parrot.setSpeed(5);
	game._parrot.setTalkChance(8);
	game._parrot.setRightLimit(600);
	game._parrot.setLeftLimit(-200);
	game._parrot.setLeftEdgeFree(1);
	game._parrot.setRightEdgeFree(0);
	game._parrot.setHoverOffset(60);
	game._parrot.setFollowDistance(120);
	game._scrollLimits.init(scene, false, true);
	state._inputEnabled = false;
	game.setWaitCursor();
	bar->setup(1030, 6, 100, 1821, 1029, 0, 0, 0, 0);
	inventory->setPage(0);
	inventory->resetPage();

	if (inventory->itemState(1)) {
		PictureObject *picture = scene->pictureById(2919, 0);

		// crash guard: the original takes the picture without a test
		if (picture)
			picture->setPos(-1000, -1000);
	}

	if (game._sound.list(scene->_sceneId))
		game._sound._music = sceneSound(game, scene, 4502);

	TimedCommand *timer = game.addTimedCommand(new Message(1747, 2102, 0, 0, 0, 1, 0, 0, 0), 36, 1008, false, 0);

	timer->startAt(-1);
	setupScene2917(game);

	const uint16 ids[5] = { 2920, 3394, 3889, 3890, 4258 };

	for (int i = 0; i < 5; i++) {
		AniObject *ani = aniOf(game, ids[i]);

		// crash guard: the original takes the animation without a test
		if (ani)
			ani->_shadowsOn = 0;
	}

	setWalkLimits(230, 0);
	state._heldItem = 0;
}

}

void registerScene2917(Game &game) {
	game.registerStage(5, init);
	savedSlots().bind(0x4F0E00, s_state._visited);
}

} // End of namespace Barmalei2000

} // End of namespace NGI
