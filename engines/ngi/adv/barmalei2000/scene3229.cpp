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
#include "ngi/adv/barmalei/scenetools.h"
#include "ngi/adv/barmalei2000/boy.h"
#include "ngi/adv/barmalei2000/inventory.h"
#include "ngi/adv/barmalei2000/scene3229.h"
#include "ngi/adv/barmalei2000/scenes.h"
#include "ngi/adv/barmalei2000/stagetools.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {

namespace Barmalei2000 {

namespace {

enum {
	kLibraryScene = 429,
	kStatusScene = 965,
	kBoyId = 430,
	kParrotId = 560,
	kBirdId = 4280
};

// word_4CD058: the speeches of the parrot at random
const uint16 kParrotSpeech[4] = {8089, 8090, 8071, 8072};

// the queue of the scene runs on the animation; nothing for a missing one
void queueSceneQueue(Game &game, AniObject *ani, int queueId) {
	queueOn(ani, copyQueue(game._scene, queueId, 0));
}

// Scene3229_handleMessage (402DF0): the view follows the hero
void followHero(Game &game) {
	Scene *scene = game._scene;
	const Common::Rect &view = g_ngi->_sceneRect;
	const int speed = g_ngi->_scrollSpeed;
	const int heroX = game._hero->pivotX();

	if (heroFacesRight(game)) {
		if (heroX > view.right - 400 && view.right < backgroundWidth(scene) - speed)
			scene->_x = speed;
		else if (scene->_x < 0)
			scene->_x = 0;
	} else if (heroX < view.left + 400) {
		scene->_x = -8;
	} else if (scene->_x > 0) {
		scene->_x = 0;
	}
}

// Scene3229_handleMessage (402DF0): the cursor of the mouse over the scene
void chooseCursor(Game &game) {
	game._statusBar->_inventory->cursor();

	const Common::Rect &view = g_ngi->_sceneRect;
	const int x = game._mouse.x + view.left;
	const int y = game._mouse.y + view.top;
	const int id = static_cast<uint16>(game._scene->hitTest(x, y, nullptr));
	int cursor;

	if (id > 2018) {
		if (id == 3083 || id == kBirdId)
			cursor = kCursorHand;
		else
			cursor = edgeCursor(game, x, y);
	} else if (id == 2018) {
		cursor = kCursorHand;
	} else if (id == kBoyId) {
		cursor = heldItemCursor(game);
	} else {
		cursor = edgeCursor(game, x, y);
	}

	game.setCursor(cursor);
}

// Scene3229_handleMessage (402DF0): every tick
void handleTick(Game &game) {
	BridgeState &state = bridgeState();
	AniObject *hero = game._hero;
	AniObject *parrot = aniOf(game, kParrotId);

	if (state._leaving) {
		// crash guard: the original takes the animation without a test
		if (parrot && parrot->pivotX() < -50)
			game.sceneEnd();
	} else {
		const int direction = exitDirection(game);

		if (direction) {
			game._exitCode = 2 - direction;

			if (direction == 2) {
				game.sceneEnd();
				return;
			}

			state._leaving = 1;
			state._inputEnabled = 0;

			Sound *music = game._sound._music;

			if (music && music->id() == leftStagesMusicId(game))
				game._keepMusic = true;

			game.setWaitCursor();

			// crash guard: the original takes the animation without a test
			if (parrot && parrot->pivotY() >= 250)
				queueOn(parrot, libraryQueue(game, 3234));

			return;
		}

		if (state._walkLeft && hero->pivotX() < 250)
			queueSceneQueue(game, parrot, 4296);
	}

	// crash guard: the original takes the animation without a test
	if (!state._introDone && parrot && parrot->pivotX() > g_ngi->_sceneRect.left) {
		Ani::moveToStatic(hero, 16461);
		runQueue(copyQueue(game._scene, 4295, 0));
		state._introDone = 1;
		state._inputEnabled = 0;
		game.setWaitCursor();
	}

	if (game._active && !game._menu && state._inputEnabled)
		chooseCursor(game);

	followHero(game);
}

// Scene3229_handleMessage (402DF0): a click
void handleClick(Game &game, Message *msg) {
	BridgeState &state = bridgeState();
	Inventory *inventory = game._statusBar->_inventory.get();
	const int mouseX = msg->_x + g_ngi->_sceneRect.left;
	const int mouseY = msg->_y + g_ngi->_sceneRect.top;

	state._heldItem = heldItemId(game);

	if (state._inputEnabled) {
		const int hit = game._scene->clickHit(mouseX, mouseY);

		if (hit == 3083) {
			if (!state._heldItem) {
				PictureObject *picture = game._scene->pictureById(3083, 1);

				inventory->addItem(8, true);
				turnToAni(game, kParrotId, kBoyId);

				// crash guard: the original takes the picture without a test
				if (picture)
					picture->setPos(-1000, -1000);
			}
		} else if (hit == kBirdId) {
			AniObject *bird = aniOf(game, kBirdId);

			// crash guard: the original takes the animation without a test
			if (bird && !(bird->_flags & 1))
				queueSceneQueue(game, bird, randomNumber() % 3 + 4374);
		} else if (hit == 2018) {
			parrotItemQueue(game, randomNumber() % 2 != 0);
		} else if (hit == kBoyId) {
			useHeldItem(game, state._heldItem);
		} else if (!state._heldItem) {
			MessageQueue *queue = buildWalkQueueLimited(game, false, 330, mouseX, mouseY, 50);

			if (queue) {
				runOnObject(game._hero, queue);

				if (mouseX < 100) {
					AniObject *parrot = aniOf(game, kParrotId);

					// crash guard: the original takes the animation without a test
					if (parrot && parrot->pivotY() < 250) {
						state._walkLeft = 1;
						state._inputEnabled = 0;
						game.setWaitCursor();
					}
				}
			}
		}
	}

	if (state._heldItem) {
		inventory->dropHeld(false);
		state._heldItem = 0;
	}
}

// Scene3229_handleMessage (402DF0): the parrot is asked to do something by the queues
void parrotCommand(Game &game, Message *msg) {
	AniObject *parrot = aniOf(game, kParrotId);

	switch (msg->_z) {
	case 0:
		// crash guard: the original takes the animation without a test
		if (parrot)
			Ani::moveToStatic(parrot, 212);
		break;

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

		// crash guard: the original takes the animation without a test
		if (parrot)
			Ani::setStepMove(parrot, 0, 0, 2, 0);
		break;

	case 6:
		game._parrot.release();
		break;

	default:
		break;
	}
}

// Scene3229_handleMessage (402DF0): the timers let the parrot and the bird do something
void idleAnimation(Game &game, Message *msg) {
	BridgeState &state = bridgeState();
	const int pid = msg->_parentId & 0xFFFF;
	AniObject *ani = aniOf(game, pid, msg->_param);

	if (pid == kParrotId) {
		// crash guard: the original takes the animation without a test
		if (!ani || state._leaving || state._walkLeft || (ani->_flags & 1) || staticsIdOf(ani) != 212 || !(randomNumber() % 2))
			return;

		MessageQueue *queue;

		if (!(randomNumber() % 3)) {
			queue = libraryQueue(game, 3232, true);
			setCommandZ(queue, 0, kParrotSpeech[randomNumber() % 4]);
		} else {
			queue = libraryQueue(game, 3231, true);
		}

		queueOn(ani, queue);
	} else {
		// crash guard: the original takes the animation without a test
		if (pid != kBirdId || !ani || (ani->_flags & 1) || !(randomNumber() % 2))
			return;

		queueSceneQueue(game, ani, randomNumber() % 3 + 4374);
	}
}

// Scene3229_handleMessage (402DF0)
void handler(Game &game, Message *msg) {
	BridgeState &state = bridgeState();
	Inventory *inventory = game._statusBar->_inventory.get();
	const int pid = msg->_parentId & 0xFFFF;

	if (msg->_cmd == 1604) {
		AniObject *hero = game._hero;
		bool inside = false;

		if (hero) {
			const int width = backgroundWidth(game._scene);
			const int limit = heroFacesRight(game) ? width - 290 : width - 210;
			const int heroX = hero->pivotX();

			inside = heroX > -200 && heroX < limit;
		}

		if (inside)
			msg->_cmd = 4590;
	}

	Game::globalHandler(game, msg);

	// the first of the dispatch is the click on the strip of the inventory
	const bool inventoryTook = inventory->handleMessage(msg);

	switch (msg->_cmd) {
	case 285:
		if (pid == kBoyId)
			boyMovementEnd(game);
		else if (pid == 2018)
			parrotPickup(game);
		break;

	case 1001:
		// dword_4E95BC (a box that shows the click) is never set
		if (!inventoryTook)
			handleClick(game, msg);
		break;

	case 1008:
		handleTick(game);
		break;

	case 1012:
		if (pid == kBoyId) {
			if (msg->_z == 3880 || msg->_z == 3883) {
				inventory->setItemState(19, 0);
				inventory->addItem(19, true);
			}
		} else if (pid == kParrotId) {
			game._parrot.onMovementEnd(msg);
		}
		break;

	case 2001:
		followHero(game);
		break;

	case 2004:
		if (pid == kParrotId)
			parrotCommand(game, msg);
		break;

	case 2100:
		state._inputEnabled = msg->_z;

		if (state._inputEnabled == 3)
			state._timerParrot->startAt(-1);

		if (!state._inputEnabled)
			game.setWaitCursor();
		break;

	case 2102:
		idleAnimation(game, msg);
		break;

	case 2103:
		if (pid == 151)
			game.post(new Message(0, 2000, 0, 0, 0, 1, 0, 0, 0));
		break;

	default:
		break;
	}
}

// Scene3229_init (403D90)
void init(Game &game) {
	BridgeState &state = bridgeState();
	Scene *library = game.sceneById(kLibraryScene);
	Inventory *inventory = game._statusBar->_inventory.get();

	game._shadeRatio = 0.4f;
	game._reflectionOffset = 40;
	game._hero = game._scene->aniById(kBoyId, 0);

	if (!game._hero) {
		game._hero = library->aniById(kBoyId, 0);
		game._scene->enterAni(game._hero, true);
	}

	Ani::setReflection(game._hero, true);

	if (!game._scene->aniById(kParrotId, 0))
		game._scene->enterAni(library->aniById(kParrotId, 0), true);

	game._handler = handler;
	g_ngi->_scrollSpeed = 4;
	state._timerParrot = game.addTimedCommand(new Message(kParrotId, 2102, 0, 0, 0, 1, 0, 0, 0), 13, 1008, false, 0);

	if (state._introDone)
		state._timerParrot->startAt(-1);

	state._timerBird = game.addTimedCommand(new Message(kBirdId, 2102, 0, 0, 0, 1, 0, 0, 0), 30, 1008, false, 0);
	state._timerBird->startAt(-1);

	if (game._exitCode == 1) {
		MessageQueue *queue = libraryQueue(game, 2758, true);

		setCommandY(queue, 1, 155);
		setCommandX(queue, 1, backgroundWidth(game._scene) + 100);
		runQueue(queue);
		g_ngi->_sceneRect.translate(2000, 0);
		runQueue(libraryQueue(game, 3233, true));
	} else if (game._exitCode == 0) {
		MessageQueue *queue = libraryQueue(game, 2756, true);

		setCommandY(queue, 1, 155);
		runQueue(queue);
		queue = libraryQueue(game, 2757, true);
		setCommandY(queue, 0, 190);
		setCommandX(queue, 0, -190);
		setCommandZ(queue, 0, 40);
		runQueue(queue);
	}

	AniObject *bird = aniOf(game, kBirdId);

	// crash guard: the original takes the animation without a test
	if (bird)
		Ani::setStaticsAt(bird, 782, 394, 233, 0);

	PictureObject *picture = game._scene->pictureById(3083, 1);

	if (inventory->itemState(8)) {
		if (picture)
			picture->setPos(-1000, 325);
	} else {
		if (!picture) {
			PictureObject *source = game.sceneById(kStatusScene)->pictureById(3083, 0);

			// crash guard: the original copies the picture without a test
			if (source) {
				picture = new PictureObject(source);
				game._scene->addPicture(picture);
			}
		}

		// crash guard: the original takes the picture without a test
		if (picture) {
			picture->_z = 25;
			picture->setPos(-40, 325);
		}
	}

	game._parrot.setRightLimit(backgroundWidth(game._scene) + 100);
	game._parrot.setLeftLimit(-100);
	game._parrot.setRightEdgeFree(1);
	game._parrot.setLeftEdgeFree(1);
	game._parrot.setHoverOffset(60);
	game._scrollLimits.init(game._scene, true, true);
	state._inputEnabled = 0;
	game.setWaitCursor();
	setWalkLimits(0, 0);
	game._statusBar->setup(1030, 6, 100, 1821, 1029, 0, 0, 0, 0);
	inventory->setPage(0);
	inventory->resetPage();

	SoundList *list = game._sound.list(game._scene->_sceneId);

	if (list)
		game._sound._music = list->byId(4766);

	state._heldItem = 0;
	state._leaving = 0;
	state._walkLeft = 0;
}

} // End of anonymous namespace

BridgeState &bridgeState() {
	static BridgeState state;

	return state;
}

void registerScene3229(Game &game) {
	game.registerStage(9, init);
}

} // End of namespace Barmalei2000

} // End of namespace NGI
