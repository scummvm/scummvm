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
#include "ngi/adv/barmalei2000/scene2886.h"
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
	kSavannaScene = 106,
	kWallScene = 3944,
	kStage = 26
};

// the lines of the parrot: aBCDFGH (4E04A0) and the gates unk_4E04B0
const uint16 kSpeech[7] = { 8290, 8291, 8292, 8294, 8295, 8296, 0 };
const int kSpeechGate[7] = { 1, 1, 1, 1, 1, 1, 1 };

// dword_4E9738, dword_4E973C (Scene2886_initOffsets 408680): where the parrot lands near the hero
const int kParrotOffsetX = 62;
const int kParrotOffsetY = 35;

// the variables of the stage
TreasureState &room() {
	return treasureState();
}

// the sound of the scene joins the music and plays at the volume of the music
void startMusic(Game &game, Sound *sound) {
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

// the music of the scene stops
void releaseMusic(Game &game) {
	if (game._sound._music)
		game._sound._music->release();
}

// Scene2886_handleMessage (4086B0): the cursor of the object under the mouse
void updateCursor(Game &game) {
	const int inventoryCursor = game._statusBar->_inventory->cursor();
	const int x = game._mouse.x + g_ngi->_sceneRect.left;
	const int y = game._mouse.y + g_ngi->_sceneRect.top;
	const int id = static_cast<uint16>(game._scene->hitTest(x, y, nullptr));
	int cursor;

	if (id == kHeroId)
		cursor = heldItemCursor(game);
	else if (id == 2018 || id == 2888)
		cursor = kCursorHand;
	else if (inventoryCursor != kCursorPointer)
		cursor = inventoryCursor;
	else
		cursor = edgeCursor(game, x, y);

	game.setCursor(cursor);
}

// Scene2886_handleMessage (4086B0): the scene 3944 takes over from the cave
void switchToWall(Game &game) {
	room()._switchPending = false;
	room()._inputEnabled = 0;
	game.setWaitCursor();
	game.showCursor(false);
	game.fadePalette(0, 256, -1, true);
	game.dropMenu();
	game._scene = game.sceneById(kWallScene);

	Scene *scene = game._scene;

	scene->reset();

	if (game._sound.list(scene->_sceneId)) {
		Sound *sound = sceneSound(game, game.sceneById(kSavannaScene), 1492);

		// crash guard: the original takes the sound without a test
		if (sound)
			sound->load();
	}

	MessageQueue *queue = copyQueue(scene, 3952, 0);

	game._faList = const_cast<Fa *>(sceneFa(game));
	addFaAnis(game, sceneFa(game));
	runQueue(queue);
	game.setScenePalette(scene, true, true);
}

// Scene2886_handleMessage (4086B0): every tick of the scene 3944
void handleWallTick(Game &game) {
	if (!room()._offsetY)
		return;

	AniObject *ani = aniOf(game, 184);

	// crash guard: the original takes the animation without a test
	if (ani)
		ani->setPos(ani->pivotX(), room()._offsetY + ani->pivotY());
}

// Scene2886_handleMessage (4086B0): every tick of the cave
void handleTick(Game &game) {
	Scene *scene = game._scene;

	if (room()._itemTaken) {
		runQueue(copyQueue(game.sceneById(2886), 4517, 0));
		room()._itemTaken = false;
	}

	if (exitDirection(game) == 1) {
		game._exitCode = 2;
		game.sceneEnd();

		return;
	}

	if (game._active && !game._menu && room()._inputEnabled)
		updateCursor(game);

	AniObject *hero = game._hero;

	if (!room()._crossed && hero->pivotX() > 350) {
		room()._crossed = true;
		runQueue(copyQueue(scene, 2893, 0));
	}

	if (room()._crossingPending && hero->pivotX() > 400 && !(hero->_flags & 8)) {
		room()._crossingPending = false;
		runQueue(copyQueue(scene, 4469, 0));
	}

	if (room()._switchPending) {
		// the Polish demo (4086B0) ends here
		if (g_ngi->isDemo())
			game.postClose();
		else
			switchToWall(game);
	}
}

// Scene2886_handleMessage (4086B0): the click on the scene
void handleClick(Game &game, Message *message, bool taken) {
	const int x = g_ngi->_sceneRect.left + message->_x;
	const int y = g_ngi->_sceneRect.top + message->_y;

	if (taken)
		return;

	room()._heldItem = heldItemId(game);

	if (room()._inputEnabled) {
		const int id = static_cast<uint16>(game._scene->clickHit(x, y));

		if (id == kHeroId) {
			useHeldItem(game, room()._heldItem);
		} else if (id == 2018) {
			parrotItemQueue(game, false);
		} else if (id == 2888) {
			if (room()._heldItem == 3098) {
				game._statusBar->_inventory->dropHeld(true);
				room()._heldItem = 0;
				runQueue(copyQueue(game._scene, 2892, 0));

				if (game._sound.list(game._scene->_sceneId)) {
					Sound *music = game._sound._music;

					if (music) {
						// crash guard: the original takes the buffer without a test
						if (music->buffer())
							music->buffer()->stop();

						music->release();
						game._sound._music = nullptr;
					}

					sendGlobal(game, 0, 4594);
				}
			}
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

// Scene2886_handleMessage (4086B0): the message 285, the end of a movement started by the scene
void handleMovementDone(Game &game, Message *message) {
	const int id = static_cast<uint16>(message->_parentId);

	if (id > 2018) {
		if (id == 3946 || id == 3950) {
			AniObject *ani = aniOf(game, 2764);

			// crash guard: the original takes the animation without a test
			if (ani) {
				Ani::setStaticsAt(ani, 380, -6, 866, 0);
				ani->_z = 150;
			}
		}
	} else if (id == 2018) {
		parrotPickup(game);
	} else if (id == kHeroId) {
		AniObject *hero = game._hero;
		const int movement = movementIdOf(hero);

		if (movement == 1988 || (movement >= 4411 && movement <= 4414) || movement == 4474) {
			boyMovementEnd(game);
		} else {
			AniObject *parrot = aniOf(game, kParrotId);

			// crash guard: the original takes the animation without a test
			if (parrot)
				Ani::setStaticsAt(parrot, kParrotOffsetX + hero->pivotX(), kParrotOffsetY + hero->pivotY(), 1045, 0);
		}
	}
}

// Scene2886_handleMessage (4086B0): the message 1012, the end of a movement of the hero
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

// Scene2886_handleMessage (4086B0): the message 1012
void handleMovementEnd(Game &game, Message *message) {
	const int id = static_cast<uint16>(message->_parentId);

	if (id == kHeroId) {
		handleHeroMovementEnd(game, message);
	} else if (id == kParrotId) {
		game._parrot.onMovementEnd(message);
	} else if (id == 3157) {
		AniObject *ani = aniOf(game, id, message->_param);

		// crash guard: the original takes the animation without a test
		if (ani)
			Ani::startAnim(ani, 925, 0);
	}
}

// Scene2886_handleMessage (4086B0): the message 2004 of the parrot
void handleParrotCommand(Game &game, Message *message) {
	switch (message->_z) {
	case 0: {
		AniObject *parrot = aniOf(game, kParrotId);

		game._parrot.start(static_cast<int>(parrot->_z), kParrotId, parrot->pivotX(), parrot->pivotY());
		game._parrot.setSpeechList(7, kSpeech, kSpeechGate);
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
		game.post(new Message(kParrotId, 1012, 0, 0, 1044, 1, 0, 0, 0));
		game.post(new Message(kHeroId, 1012, 0, 0, 320, 1, 0, 0, 0));
		break;

	case 4:
		game._parrot.release();
		Ani::setStepMove(aniOf(game, kParrotId), 0, 0, 2, 0);
		break;

	case 6: {
		game._parrot.release();

		AniObject *parrot = aniOf(game, kParrotId);
		AniObject *hero = game._hero;

		Ani::setStatic(hero, 77);

		const int x = hero->pivotX() + 100;
		const int y = hero->pivotY() + 35;
		uint16 cycle[2] = { static_cast<uint16>(parrot->pivotX() >= x ? 321 : 319), 0 };
		MessageQueue *queue = Ani::makeRunQueue(parrot, x, y, 1, cycle, 16461, false, 0, -1, -1, true);

		if (queue)
			runOnObject(parrot, queue);
		else
			Ani::moveToStatic(parrot, 16461);
		break;
	}

	default:
		break;
	}
}

// Scene2886_handleMessage (4086B0): the message 2004 with no object, the music of the scene
void handleMusicCommand(Game &game, Message *message) {
	Scene *scene = game._scene;
	const bool hasList = game._sound.list(scene->_sceneId) != nullptr;

	switch (message->_z) {
	case 1:
		if (hasList)
			startMusic(game, sceneSound(game, scene, 4819));
		break;

	case 2:
		if (hasList) {
			releaseMusic(game);
			startMusic(game, sceneSound(game, game.sceneById(kSavannaScene), 1492));
		}
		break;

	case 5:
		if (hasList)
			startMusic(game, sceneSound(game, scene, 4821));
		break;

	case 6:
		if (hasList && game._sound._music)
			game._sound._music->release();
		break;

	default:
		break;
	}
}

// Scene2886_handleMessage (4086B0): the message 2102 of a timer
void handleTimer(Game &game, Message *message) {
	const int id = static_cast<uint16>(message->_parentId);
	AniObject *ani = aniOf(game, id, message->_param);
	Scene *scene = game._scene;

	if (!ani)
		return;

	if (id <= 3157) {
		if (id == 3157) {
			// crash guard: the original takes the animation without a test
			if (aniOf(game, 3157))
				Ani::startAnim(aniOf(game, 3157), 925, 0);
		} else if (id == 2888) {
			if (randomNumber() % 2 && !(ani->_flags & 1)) {
				const int statics = staticsIdOf(ani);

				if (statics == 77)
					Ani::startAnim(ani, 866, 0);
				else if (statics == 229)
					Ani::startAnimEx(ani, 2889, 0);
			}
		}

		return;
	}

	if (id == 4462) {
		if (randomNumber() % 2)
			runQueue(copyQueue(scene, randomNumber() % 2 + 4471, 0));
	} else if (id == 4463) {
		runQueue(copyQueue(scene, 4470, 0));
	} else if (id == 4513) {
		sendGlobal(game, 0, 4667);
	}
}

// Scene2886_handleMessage (4086B0)
void handler(Game &game, Message *message) {
	Game::globalHandler(game, message);

	Inventory *inventory = game._statusBar->_inventory.get();
	const bool taken = inventory->handleMessage(message);

	if (taken && inventory->held() && (inventory->held()->_id & 0xFFFF) == 3098)
		room()._itemTaken = true;

	switch (message->_cmd) {
	case 130:
		if (message->_z == 1) {
			room()._switchPending = true;
		} else if (message->_z == 3) {
			game._exitCode = 1;
			game._keepMusic = true;
			game.sceneEnd();
		}
		break;

	case 284:
		if (static_cast<uint16>(message->_parentId) == kHeroId) {
			AniObject *parrot = aniOf(game, kParrotId);

			// crash guard: the original takes the animation without a test
			if (parrot) {
				Ani::queueMessageQueue(parrot, nullptr);
				Ani::hide(parrot);
			}
		} else if (static_cast<uint16>(message->_parentId) == 3946) {
			Ani::hide(aniOf(game, 3945));
		} else if (static_cast<uint16>(message->_parentId) == 3950) {
			Ani::hide(aniOf(game, 2764));
		}
		break;

	case 285:
		handleMovementDone(game, message);
		break;

	case 1001:
		handleClick(game, message, taken);
		break;

	case 1008:
		if (game._scene->_sceneId != 2886)
			handleWallTick(game);
		else
			handleTick(game);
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

	case 2000:
		if (static_cast<uint16>(message->_parentId) == 184)
			room()._offsetY = message->_y;
		else if (static_cast<uint16>(message->_parentId) == 4463)
			room()._crossingPending = true;
		break;

	case 2004:
		if (static_cast<uint16>(message->_parentId) == kParrotId)
			handleParrotCommand(game, message);
		else if (!static_cast<uint16>(message->_parentId))
			handleMusicCommand(game, message);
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

// Scene2886_init (409B50)
void init(Game &game) {
	Scene *scene = game._scene;
	StatusBar *bar = game._statusBar.get();
	Inventory *inventory = bar->_inventory.get();

	scene->reset();
	game._hero = aniOrLibrary(game, kHeroId);
	aniOrLibrary(game, kParrotId);
	aniOrLibrary(game, 1163);
	game._handler = handler;
	game._entryQueue = copyQueue(scene, 2891, 0);
	runQueue(game._entryQueue ? new MessageQueue(game._entryQueue, 0, 0) : nullptr);
	scene->update(0);
	scene->update(0);

	if (caveState()._visited) {
		MessageQueue *queue = libraryQueue(game, 2757, true);

		setCommandY(queue, 0, 405);
		setCommandZ(queue, 0, 40);
		runQueue(queue);
		game._parrot.setRightLimit(600);
		game._parrot.setLeftLimit(-200);
		game._parrot.setLeftEdgeFree(1);
		game._parrot.setRightEdgeFree(0);
		game._parrot.setHoverOffset(60);
		game._parrot.setFollowDistance(50);
	} else {
		TimedCommand *timer = game.addTimedCommand(new Message(4513, 2102, 0, 0, 0, 1, 0, 0, 0), 240, 1008, false, 0);

		timer->startAt(-1);
	}

	game._scrollLimits.init(scene, false, true);
	room()._inputEnabled = 0;
	game.setWaitCursor();
	bar->setup(1030, 6, 100, 1821, 1029, 0, 0, 0, 0);
	inventory->setPage(0);
	inventory->resetPage();

	if (inventory->itemState(6) == 2) {
		AniObject *ani = scene->aniById(2888, 0);

		Ani::startAnim(ani, 2882, 0);

		while (ani->_flags & 1)
			Ani::update(ani);
	}

	setWalkLimits(260, 0);
	room()._parrotMovement = 0;

	if (inventory->itemState(6)) {
		room()._crossingPending = false;
		runQueue(copyQueue(scene, 4470, 0));
		room()._timer4463 = game.addTimedCommand(new Message(4463, 2102, 0, 0, 0, 1, 0, 0, 0), 60, 1008, false, 0);
		room()._timer4463->startAt(-1);

		if (game._sound.list(scene->_sceneId))
			game._sound._music = sceneSound(game, scene, 4646);
	} else {
		room()._crossingPending = true;

		if (game._sound.list(scene->_sceneId))
			game._sound._music = sceneSound(game, scene, 4593);
	}

	room()._timer4462 = game.addTimedCommand(new Message(4462, 2102, 0, 0, 0, 1, 0, 0, 0), 17, 1008, false, 0);
	room()._timer4462->startAt(-1);
	scene->aniById(2888, 0)->_shadowsOn = 0;
	scene->aniById(4463, 0)->_shadowsOn = 0;
	scene->aniById(4462, 0)->_shadowsOn = 0;
	scene->aniById(4513, 0)->_shadowsOn = 0;
	room()._timer2888 = game.addTimedCommand(new Message(2888, 2102, 0, 0, 0, 1, 0, 0, 0), 15, 1008, false, 0);
	room()._timer2888->startAt(-1);
	room()._crossed = false;
	room()._heldItem = 0;
	room()._switchPending = false;
	room()._offsetY = 0;
	room()._parrotFollows = false;
	room()._itemTaken = false;
}

}

void registerScene2886(Game &game) {
	game.registerStage(kStage, init);
}

TreasureState &treasureState() {
	static TreasureState state;

	return state;
}

} // End of namespace Barmalei2000

} // End of namespace NGI
