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
	kHeroId = 2863,
	kLibraryScene = 429,
	kSourceScene = 2805,
	kShipScene = 3242
};

// unk_4E04E8, word_4E04F8, unk_4E0528, word_4E0550: the statics and the movements that the hero
// takes from the animation 2807 of the scene 2805 and the statics at the ends of the movements
const uint16 kHeroStatics[8] = { 317, 16701, 212, 16596, 4359, 20743, 0, 0 };
const uint16 kHeroMovements[24] = {
	318, 322, 253, 259, 316, 320, 319, 321, 309, 213, 596, 625, 4358, 4360, 4364, 4365, 2811, 2809, 2812, 2813, 0, 0, 0, 0
};
const uint16 kHeroPrev[24] = {
	16461, 0, 77, 16461, 77, 0, 0, 0, 77, 0, 16461, 0, 77, 16461, 0, 0, 77, 77, 16461, 16461, 0, 0, 0, 0
};
const uint16 kHeroNext[24] = {
	0, 16461, 16461, 77, 0, 77, 0, 0, 0, 0, 0, 0, 0, 0, 77, 16461, 16461, 16461, 77, 77, 0, 0, 0, 0
};

// unk_4E04D8: the messages that the idle parrot sends at random
const uint16 kAmbientMessages[6] = { 4581, 4582, 4583, 4584, 4827, 4828 };

// unk_4CD118: the animations that cast no shadow
const uint16 kNoShadow[8] = { 3459, 3460, 3460, 3460, 4272, 4273, 4273, 4273 };

// word_4CD0F8: the queues that the animation 3459 runs at random
const uint16 kRandomQueues[8] = { 3461, 4274, 3462, 4275, 4278, 4279, 4276, 4277 };

// the variables of the stage that only its code uses
struct State {
	/** dword_4E9778: the scene takes clicks; the message 2100 sets it */
	bool _inputEnabled = false;
	/** byte_4E977C: the cutscene of the scene 3242 starts at the next tick */
	bool _cutsceneNext = false;
	/** dword_4F0E10: the cutscene has played */
	bool _cutsceneDone = false;
	/** dword_4F0E14: the movie flic8 has played */
	bool _movieDone = false;
};

State s_state;

// the music is the sound: it loads, and it plays in a loop with the volume of the music
void playMusic(Game &game, Sound *sound) {
	// crash guard: the original takes the sound without a test
	if (!sound)
		return;

	game._sound._music = sound;
	sound->load();

	if (sound->buffer()) {
		sound->buffer()->setVolume(game._sound._musicVolume);
		sound->play(1);
	}
}

// Scene2860_walkToX (40B4B0): the walk of the hero to x, none when it stands there
MessageQueue *walkToX(Game &game, bool fit, int startStatics, int x, int y, int startX, int startY) {
	AniObject *hero = game._hero;
	int fromX = startX;

	if (startX == -1 && startY == -1)
		fromX = hero->pivotX();

	const int width = backgroundWidth(game._scene);

	if (x > width - 160)
		x = width - 260;

	if (x < 160)
		x = 200;

	const int distance = ABS(x - fromX);

	if (distance <= 60 && !hero->currMovement() && (!fit || distance <= 5))
		return nullptr;

	uint16 cycle[2] = { 0, 0 };
	int endStatics;

	if (x <= fromX) {
		cycle[0] = 321;
		endStatics = 16461;
	} else {
		cycle[0] = 319;
		endStatics = 77;
	}

	MessageQueue *queue = Ani::makeRunQueue(hero, x, y, 1, cycle, endStatics, 0, startStatics, startX, startY, fit);

	if (fit)
		appendCommand(queue, kHeroId, 5, endStatics != 77 ? 318 : 316, x, 330, 70, 1);

	return queue;
}

// Scene2860_handleMessage (40A390): the click on an exit (2861, 2865, 2866)
void clickExit(Game &game, int clickX, int clickY, int id) {
	const int x = clickX >= 400 ? 640 : 160;
	MessageQueue *queue = walkToX(game, true, 0, x, clickY, -1, -1);

	if (!queue)
		queue = new MessageQueue(0x1D65);

	g_ngi->_globalMessageQueueList->addMessageQueue(queue);
	appendCommand(queue, kHeroId, 17, 2100, 0, 0, 0, 0);
	appendCommand(queue, kHeroId, 1, 2809, 0, 0, 0, 1);
	appendCommand(queue, kHeroId, 6, 2100, 0, 0, 0, 0);
	appendCommand(queue, kHeroId, 17, 130, x, clickY, id, 0);
	Ani::queueMessageQueue(game._hero, queue);
}

// Scene2860_handleMessage (40A390): the click on the passage 3079
void clickPassage(Game &game, int clickY) {
	AniObject *hero = game._hero;
	const int heroX = hero->pivotX();
	int x = 330;
	bool facing;

	if (heroX >= 280) {
		if (heroX <= 380) {
			facing = !(hero->_flags & 8);
		} else {
			x = 380;
			facing = false;
		}
	} else {
		facing = true;
		x = 280;
	}

	MessageQueue *queue = walkToX(game, true, 0, x, clickY, -1, -1);

	if (!queue)
		queue = new MessageQueue(0x1D65);

	g_ngi->_globalMessageQueueList->addMessageQueue(queue);

	Command *command = new Command(kHeroId, 17, 2000, 0, 0, 0, 1, 0, 0, 0);

	command->_wait = 0;
	command->_z = facing ? 15 : 16;
	queue->addCommandToEnd(command);
	Ani::queueMessageQueue(hero, queue);
}

// Scene2860_handleMessage (40A390): the message 1001
void handleClick(Game &game, Message *message, bool taken) {
	const int x = g_ngi->_sceneRect.left + message->_x;
	const int y = g_ngi->_sceneRect.top + message->_y;
	Inventory *inventory = game._statusBar->_inventory.get();

	if (taken)
		return;

	if (heldItemId(game))
		inventory->dropHeld(false);

	if (!s_state._inputEnabled)
		return;

	const int id = static_cast<uint16>(game._scene->clickHit(x, y));

	switch (id) {
	case 2861:
	case 2865:
	case 2866:
		clickExit(game, x, y, id);
		break;

	case 2870:
		break;

	case 3079:
		clickPassage(game, y);
		break;

	default:
		runOnObject(game._hero, walkToX(game, false, 0, x, y, -1, -1));
		break;
	}
}

// Scene2860_handleMessage (40A390): the cursor over the objects, the idle parrot, the cutscene
void handleTick(Game &game) {
	State &state = s_state;

	if (game._scene->_sceneId != 2860)
		return;

	// GetCursor is never empty here
	if (game._active && !game._menu && state._inputEnabled) {
		const int x = game._mouse.x + g_ngi->_sceneRect.left;
		const int y = game._mouse.y + g_ngi->_sceneRect.top;
		int cursor;

		if (y >= g_ngi->_sceneRect.bottom) {
			cursor = game._statusBar->_inventory->cursor();
		} else {
			switch (static_cast<uint16>(game._scene->hitTest(x, y, nullptr))) {
			case 2861:
			case 2865:
			case 2866:
				cursor = kCursorDown;
				break;

			case 2863:
				cursor = heldItemCursor(game);
				break;

			case 2870:
			case 3079:
				cursor = kCursorHand;
				break;

			default:
				cursor = kCursorPointer;
				break;
			}
		}

		game.setCursor(cursor);
	}

	playAmbientMessage(game);

	if (state._cutsceneNext) {
		state._cutsceneNext = false;
		game.dropMenu();
		game._scene = game.sceneById(kShipScene);

		Scene *scene = game._scene;

		scene->reset();

		AniObject *item = game.sceneById(kLibraryScene)->aniById(593, 0);

		// crash guard: the original takes the animation without a test
		if (item)
			scene->enterAni(item, true);

		runQueue(copyQueue(scene, 3477, 0));
		game._status = nullptr;
		game.setScenePalette(scene, false, true);
	}
}

// Scene2860_handleMessage (40A390): the message 130, the end of a part of the stage
void handleStageCommand(Game &game, Message *message) {
	State &state = s_state;
	const int z = message->_z;

	if (z <= 57) {
		if (z != 57)
			return;

		if (!state._movieDone) {
			Scene *scene = game._scene;

			if (game._sound.list(scene->_sceneId)) {
				// crash guard: the original takes the buffer without a test
				if (game._sound._music && game._sound._music->buffer())
					game._sound._music->buffer()->stop();

				playMusic(game, sceneSound(game, scene, 4782));
			}
		}

		if (state._movieDone || !game.playMovie("flic8", false, true)) {
			state._movieDone = true;
			game._exitCode = 2;
			game.sceneEnd();
		}

		return;
	}

	if (z != 2861 && (z <= 2864 || z > 2866))
		return;

	int exitCode = 17;

	game._exitCode = 17;

	if (message->_x >= 400) {
		exitCode = 0;
	} else if (!state._cutsceneDone) {
		state._cutsceneDone = true;
		state._cutsceneNext = true;
	} else {
		exitCode = 2;
	}

	if (exitCode != 17)
		game._exitCode = exitCode;

	if (exitCode < 17)
		game.sceneEnd();
}

// Scene2860_handleMessage (40A390): the message 2000 of the hero
void handleHeroCommand(Game &game, Message *message) {
	if (static_cast<uint16>(message->_parentId) != kHeroId)
		return;

	int queueId;

	if (message->_z == 15)
		queueId = 2876;
	else if (message->_z == 16)
		queueId = 2877;
	else
		return;

	MessageQueue *queue = copyQueue(game.sceneById(kSourceScene), queueId, 0);

	if (!queue)
		return;

	Ani::setQueueObject(queue, kHeroId, 0);
	Ani::queueMessageQueue(game._hero, queue);
}

// Scene2860_handleMessage (40A390): the message 2103, the click on an object
void handleObjectClick(Game &game, Message *message) {
	const int id = static_cast<uint16>(message->_parentId);

	if (id == 151) {
		postMessage(game, 0, 2000);
	} else if (id == 2870) {
		PictureObject *picture = game._scene->pictureById(id, 0);

		game._statusBar->_inventory->addItem(2, true);

		// crash guard: the original takes the picture without a test
		if (picture) {
			gestureSound(game, picture->pivotX(), 8080, kHeroId);
			picture->setPos(-1000, -1000);
		}
	}
}

// Scene2860_handleMessage (40A390)
void handler(Game &game, Message *message) {
	State &state = s_state;

	Game::globalHandler(game, message);

	const bool taken = game._statusBar->_inventory->handleMessage(message);

	switch (message->_cmd) {
	case 284: {
		Inventory *inventory = game._statusBar->_inventory.get();

		inventory->addItem(3, true);

		PictureObject *picture = game._scene->pictureById(inventory->itemPictureId(3), 1);

		// crash guard: the original takes the picture without a test
		if (picture)
			picture->setPos(-1000, -1000);
		break;
	}

	case 130:
		handleStageCommand(game, message);
		break;

	case 1001:
		handleClick(game, message, taken);
		break;

	case 1008:
	case 2001:
		handleTick(game);
		break;

	case 1012:
		if (static_cast<uint16>(message->_parentId) == kHeroId) {
			if (message->_z == 4364)
				gestureSound(game, game._hero->pivotX() + 1, 8079, kHeroId);
			else if (message->_z == 4365)
				gestureSound(game, game._hero->pivotX() - 1, 8079, kHeroId);
		}
		break;

	case 2000:
		handleHeroCommand(game, message);
		break;

	case 2100:
		state._inputEnabled = message->_z != 0;

		if (!state._inputEnabled)
			game.setWaitCursor();
		break;

	case 2102:
		if (static_cast<uint16>(message->_parentId) == 3459 && aniOf(game, 3459, message->_param))
			runQueue(copyQueue(game._scene, kRandomQueues[randomNumber() % 8], 0));
		break;

	case 2103:
		handleObjectClick(game, message);
		break;

	default:
		break;
	}
}

// Scene2860_init (40B6D0)
void init(Game &game) {
	Scene *scene = game._scene;
	StatusBar *bar = game._statusBar.get();
	Inventory *inventory = bar->_inventory.get();

	scene->reset();
	game._hero = scene->aniById(kHeroId, 0);
	game._borrow.borrowMovements(kHeroStatics, kHeroMovements, kHeroPrev, kHeroNext, game.sceneById(kSourceScene)->aniById(2807, 0));
	game._handler = handler;

	if (game._exitCode == 1)
		game._entryQueue = copyQueue(scene, 2857, 0);
	else if (game._exitCode == 2)
		game._entryQueue = copyQueue(scene, 2862, 0);

	// crash guard: the original copies the queue without a test
	if (game._entryQueue)
		runQueue(new MessageQueue(game._entryQueue, 0, 0));

	bar->setup(1021, 6, 100, 1821, 1029, 0, 0, 0, 0);
	inventory->setPage(3);
	inventory->resetPage();

	if (!inventory->itemState(3)) {
		PictureObject *source = game._status ? game._status->pictureById(inventory->itemPictureId(3), 0) : nullptr;

		// crash guard: the original copies the picture without a test
		if (source) {
			PictureObject *picture = new PictureObject(source);

			scene->addPicture(picture);
			picture->setPos(300, 410);
			picture->_z = 80;
		}
	}

	if (inventory->itemState(2)) {
		PictureObject *picture = scene->pictureById(2870, 0);

		// crash guard: the original takes the picture without a test
		if (picture)
			picture->setPos(0, -1000);
	}

	TimedCommand *timer = game.addTimedCommand(new Message(3459, 2102, 0, 0, 0, 1, 0, 0, 0), 18, 1008, false, 0);

	timer->startAt(-1);
	setAmbientMessages(kAmbientMessages, 6);

	for (int i = 0; i < 8; i++) {
		AniObject *ani = aniOf(game, kNoShadow[i]);

		// crash guard: the original takes the animation without a test
		if (ani)
			ani->_shadowsOn = 0;
	}

	s_state._cutsceneNext = false;
}

}

void registerScene2860(Game &game) {
	game.registerStage(7, init);
	savedSlots().bind(0x4F0E10, s_state._cutsceneDone);
	savedSlots().bind(0x4F0E14, s_state._movieDone);
}

} // End of namespace Barmalei2000

} // End of namespace NGI
