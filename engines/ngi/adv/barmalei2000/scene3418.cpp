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
#include "ngi/ngi32vrt.h"
#include "ngi/adv/barmalei/scenetools.h"
#include "ngi/adv/barmalei2000/boy.h"
#include "ngi/adv/barmalei2000/inventory.h"
#include "ngi/adv/barmalei2000/scene3418.h"
#include "ngi/adv/barmalei2000/scenes.h"
#include "ngi/adv/barmalei2000/stagetools.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {

namespace Barmalei2000 {

namespace {

enum {
	kBoyId = 430,
	kParrotId = 560,
	kFlowerPlantId = 4369,
	kFlowerId = 2258,
	kFlowerItemId = 4396,
	kPorcupineId = 1164,
	kFlowerPicture = 3083,
	kElephantScene = 2950,
	kStatusScene = 965,
	kMusicScene = 4747,
	kMusicId = 4761
};

// Scene3418_initPointFlowerPicture (4594F0): where the picture of the flower lies
const int kPictureX = 377;
const int kPictureY = 411;

// Scene3418_handleMessage (459520): the view follows the boy
void scrollView(Game &game) {
	Scene *scene = game._scene;
	const Common::Rect &view = g_ngi->_sceneRect;
	const int x = game._hero->pivotX();

	if (heroFacesRight(game)) {
		if (x <= view.right - 400 || view.right >= backgroundWidth(scene) - g_ngi->_scrollSpeed) {
			if (scene->_x < 0)
				scene->_x = 0;
		} else {
			scene->_x = g_ngi->_scrollSpeed;
		}
	} else if (x >= view.left + 400) {
		if (scene->_x > 0)
			scene->_x = 0;
	} else {
		scene->_x = -8;
	}
}

// Scene3418_handleMessage (459520): the cursor over the scene
void chooseCursor(Game &game) {
	const Common::Rect &view = g_ngi->_sceneRect;
	const int x = game._mouse.x + view.left;
	const int y = game._mouse.y + view.top;

	game._statusBar->_inventory->cursor();

	const int id = static_cast<uint16>(game._scene->hitTest(x, y, nullptr));
	int cursor;

	if (id > 2018) {
		if (id != kFlowerId && id != kFlowerPicture && id != kFlowerPlantId)
			cursor = edgeCursor(game, x, y);
		else
			cursor = kCursorHand;
	} else if (id != 2018) {
		if (id == kBoyId)
			cursor = heldItemCursor(game);
		else
			cursor = edgeCursor(game, x, y);
	} else {
		cursor = kCursorHand;
	}

	game.setCursor(cursor);
}

// Scene3418_handleMessage (459520): every tick
void handleTick(Game &game) {
	WayState &state = wayState();
	StageVars &vars = stageVars();

	if (game._active && !game._menu && state._inputEnabled)
		chooseCursor(game);

	if (state._inputEnabled) {
		const int direction = exitDirection(game);

		if (direction) {
			game._exitCode = direction;

			if ((direction == 1 && rightStagesMusicId(game) == kMusicId) || game._exitCode == 2)
				game._keepMusic = true;

			if (game._exitCode == 1 && !vars._flowerTriggered) {
				runQueue(copyQueue(game._scene, 4381, 0));
				state._inputEnabled = 0;
				game.setWaitCursor();

				return;
			}

			if (!vars._flowerState) {
				AniObject *flower = aniOf(game, kFlowerId);

				if (flower && (flower->_flags & 4))
					vars._flowerState = 1;
			}

			game.sceneEnd();

			return;
		}
	}

	const int x = game._hero->pivotX();

	game._statusBar->setMarker(350 * x / backgroundWidth(game._scene) + 400, 0);
	game._statusBar->tick(0);
	scrollView(game);
}

// Scene3418_handleMessage (459520): the message 130 of the queues
void handleExit(Game &game, Message *msg) {
	if (msg->_z != 13) {
		game._statusBar->refresh(6, false);

		return;
	}

	game._exitCode = 1;

	if (rightStagesMusicId(game) == kMusicId)
		game._keepMusic = true;

	game.sceneEnd();
}

// Scene3418_handleMessage (459520): the end of a movement of the boy
void handleBoyDone(Game &game) {
	StageVars &vars = stageVars();
	// crash guard: the original reads the movement without a test
	const int movement = game._hero->currMovement() ? game._hero->currMovement()->_id & 0xFFFF : 0;

	if (movement == 4322) {
		PictureObject *picture = game._scene->pictureById(kFlowerPicture, 1);

		// crash guard: the original takes the picture without a test
		if (picture)
			picture->setPos(-1000, -1000);

		game._statusBar->_inventory->addItem(22, true);
		vars._flowerState = 1;
	} else if (movement == 4475 || movement == 2266 || movement == 2268) {
		AniObject *flower = aniOf(game, kFlowerId);

		// crash guard: the original takes the animation without a test
		if (flower)
			Ani::hide(flower);
	} else {
		ngiProcessError("Hide in BoyCommon");
	}
}

// Scene3418_handleMessage (459520): the click on the picture of the flower, the boy walks to it
void clickPicture(Game &game) {
	AniObject *boy = game._hero;
	PictureObject *picture = game._scene->pictureById(kFlowerPicture, 1);

	// crash guard: the original takes the picture without a test
	if (!picture)
		return;

	const Common::Point size = picture->getFullSize();
	int x = size.x / 2 + picture->pivotX();
	const int y = picture->pivotY();
	int turn;

	if (x + 50 >= boy->pivotX()) {
		if (x - 50 <= boy->pivotX()) {
			turn = boy->_flags & 8;
		} else {
			x -= 50;
			turn = 0;
		}
	} else {
		x += 50;
		turn = 1;
	}

	MessageQueue *queue = buildWalkQueueLimited(game, true, 334, x, y, 50);

	if (!queue)
		queue = new MessageQueue(0x913);

	queue->addCommandToEnd(new Command(kBoyId, 17, 2004, 0, 0, turn + 15, 0, 0, 0, 0));
	runOnObject(boy, queue);
}

// Scene3418_handleMessage (459520): the click on the flower
void clickFlower(Game &game) {
	StageVars &vars = stageVars();
	AniObject *plant = aniOf(game, kFlowerPlantId);

	// crash guard: the original takes the animation without a test
	if (!plant || (plant->_flags & 1))
		return;

	int movement;

	if (vars._flowerState == 0) {
		movement = 866;
	} else if (vars._flowerState == 1) {
		movement = 4371;
		vars._flowerTriggered = true;
	} else {
		movement = vars._flowerState == 2 ? 1742 : 0;
	}

	if (movement)
		Ani::startAnim(plant, movement, 0);
}

// Scene3418_handleMessage (459520): a click
void handleClick(Game &game, Message *msg, bool taken) {
	WayState &state = wayState();
	const int x = msg->_x + g_ngi->_sceneRect.left;
	const int y = msg->_y + g_ngi->_sceneRect.top;

	// way_debugClick (4F1020), a box that shows the click, is never set
	if (!state._inputEnabled || taken)
		return;

	state._heldItem = heldItemId(game);

	const int id = game._scene->clickHit(x, y);
	bool walk = false;

	if (id <= 2018) {
		if (id == 2018)
			parrotItemQueue(game, randomNumber() % 2 != 0);
		else if (id == kBoyId)
			useHeldItem(game, state._heldItem);
		else
			walk = true;
	} else if (id == kFlowerId) {
		AniObject *flower = aniOf(game, kFlowerId);

		// crash guard: the original takes the animation without a test
		if (flower && !(flower->_flags & 1))
			walkToFlower(game, 334);
	} else if (id == kFlowerPicture) {
		if (!state._heldItem)
			clickPicture(game);
	} else if (id == kFlowerPlantId) {
		clickFlower(game);
	} else {
		walk = true;
	}

	if (walk && !state._heldItem) {
		if (game._parrotPresent || x < 500) {
			MessageQueue *queue = buildWalkQueueLimited(game, false, 330, x, y, 50);

			if (queue)
				runOnObject(game._hero, queue);
		} else {
			gestureSound(game, 0, 0, kBoyId);
		}
	}

	if (state._heldItem) {
		game._statusBar->_inventory->dropHeld(false);
		state._heldItem = 0;
	}
}

// Scene3418_handleMessage (459520): the message 2004 of the boy
void boyCommand(Game &game, Message *msg) {
	if (msg->_z == 15) {
		MessageQueue *queue = libraryQueue(game, 2896, false);

		setCommandNumber(queue, 3, 4322);
		setCommandNumber(queue, 4, 4344);
		queueOn(game._hero, queue);
	} else if (msg->_z == 16) {
		MessageQueue *queue = libraryQueue(game, 2897, false);

		setCommandNumber(queue, 3, 4324);
		setCommandNumber(queue, 4, 4345);
		queueOn(game._hero, queue);
	}
}

// Scene3418_handleMessage (459520): the message 2004 of the parrot
void parrotCommand(Game &game, Message *msg) {
	switch (msg->_z) {
	case 0: {
		AniObject *parrot = aniOf(game, kParrotId);

		// crash guard: the original takes the animation without a test
		if (parrot)
			game._parrot.start(static_cast<int>(parrot->_z), kParrotId, parrot->pivotX(), parrot->pivotY());

		game._parrot.setRightLimit(0x8FC);
		chooseSpeechSet(game);
		break;
	}

	case 3:
		game._parrot.attach();
		break;

	case 4: {
		game._parrot.release();

		AniObject *parrot = aniOf(game, kParrotId);

		// crash guard: the original takes the animation without a test
		if (parrot)
			Ani::setStepMove(parrot, 0, 0, 2, 0);
		break;
	}

	default:
		break;
	}
}

// Scene3418_handleMessage (459520): the message 2102 of the porcupine
void handleTimer(Game &game, Message *msg) {
	const int pid = static_cast<int16>(msg->_parentId);
	AniObject *ani = aniOf(game, pid, msg->_param);

	if (pid == kPorcupineId && stageVars()._boyBusy && randomNumber() % 2 && ani && !(ani->_flags & 1)) {
		MessageQueue *queue = libraryQueue(game, randomNumber() % 4 + 4382, false);

		queueOn(ani, queue);
	}
}

// Scene3418_handleMessage (459520): the picture of the flower is put on the ground
void dropPicture(Game &game) {
	Scene *scene = game._scene;
	PictureObject *picture = scene->pictureById(kFlowerPicture, 1);

	if (!picture) {
		PictureObject *source = game.sceneById(kStatusScene)->pictureById(kFlowerPicture, 0);

		// crash guard: the original copies the picture without a test
		if (!source)
			return;

		picture = new PictureObject(source);
		scene->addPicture(picture);
	}

	picture->_z = 30;
	picture->setPos(kPictureX, kPictureY);
}

// Scene3418_handleMessage (459520): the end of a movement of the flower plant
void handlePlantDone(Game &game) {
	StageVars &vars = stageVars();
	AniObject *plant = aniOf(game, kFlowerPlantId);

	// crash guard: the original takes the animation without a test
	if (!plant)
		return;

	const int movement = plant->currMovement() ? plant->currMovement()->_id & 0xFFFF : 0;

	if (movement == 1742) {
		AniObject *item = aniOf(game, kFlowerItemId);

		// crash guard: the original takes the animation without a test
		if (!item)
			return;

		Ani::setStaticsAt(item, 200, 62, 116, 0);
		item->_z = 30;
		Ani::startAnim(item, 116, 0);
		vars._flowerState = 0;
		vars._flowerPictureDropped = true;
	} else if (movement == 4371) {
		AniObject *flower = aniOrLibrary(game, kFlowerId);

		// crash guard: the original takes the animation without a test
		if (!flower)
			return;

		Ani::setStaticsAt(flower, 183, 40, 27, 0);
		flower->_z = 30;
		Ani::startAnim(flower, 27, 0);
		vars._flowerState = 0;
	}
}

// Scene3418_handleMessage (459520)
void handler(Game &game, Message *msg) {
	WayState &state = wayState();
	Inventory *inventory = game._statusBar->_inventory.get();

	Game::globalHandler(game, msg);

	const bool taken = inventory->handleMessage(msg);
	const int pid = static_cast<uint16>(msg->_parentId);

	switch (msg->_cmd) {
	case 130:
		handleExit(game, msg);
		break;

	case 284:
		if (pid == kBoyId)
			handleBoyDone(game);
		break;

	case 285:
		if (pid == kBoyId)
			boyMovementEnd(game);
		else if (pid == 2018)
			parrotPickup(game);
		else if (pid == kFlowerPlantId)
			handlePlantDone(game);
		break;

	case 1001:
		handleClick(game, msg, taken);
		break;

	case 1008:
		handleTick(game);
		break;

	case 1012: {
		AniObject *ani = aniOf(game, pid, msg->_param);

		if (pid == kBoyId) {
			if (msg->_z == 3880 || msg->_z == 3883) {
				inventory->setItemState(19, 0);
				inventory->addItem(19, true);
			}
		} else if (pid == kParrotId) {
			game._parrot.onMovementEnd(msg);
		} else if (pid == kFlowerItemId) {
			// crash guard: the original takes the animation without a test
			if (ani)
				Ani::hide(ani);

			dropPicture(game);
		}
		break;
	}

	case 2001:
		scrollView(game);
		break;

	case 2004:
		if (pid == kBoyId)
			boyCommand(game, msg);
		else if (pid == kParrotId)
			parrotCommand(game, msg);
		else if (pid == kFlowerId)
			boyAtFlower(game);
		break;

	case 2100:
		state._inputEnabled = msg->_z;

		if (!state._inputEnabled)
			game.setWaitCursor();
		break;

	case 2102:
		handleTimer(game, msg);
		break;

	default:
		break;
	}
}

// Scene3418_init (45A670): the hero and the parrot come in, from the left (0) or from the right
void enterHero(Game &game, AniObject *boy) {
	StageVars &vars = stageVars();
	Scene *scene = game._scene;
	MessageQueue *parrotQueue = nullptr;
	int number = 0;

	if (game._exitCode) {
		if (game._exitCode <= 0 || game._exitCode > 2) {
			parrotQueue = nullptr;
		} else {
			if (vars._wayVisited) {
				number = 0;
			} else {
				number = 60;
				vars._wayVisited = true;
				Ani::setStaticsAt(boy, 900, 0, 318, 0);

				MessageQueue *queue = copyQueue(scene, 4291, 0);
				AniObject *elephant = game.sceneById(kElephantScene)->aniById(2951, 0);

				// crash guard: the original takes the animation without a test
				if (elephant)
					scene->enterAni(elephant, true);

				runQueue(queue);
			}

			MessageQueue *queue = libraryQueue(game, 2758, true);
			const int width = backgroundWidth(scene);

			setCommandX(queue, 0, width - 800);
			setCommandX(queue, 1, width + 80);
			setCommandY(queue, 1, 334);
			queue->addCommand(0, new Command(kBoyId, 2, number, 0, 0, 0, 1, 0, 0, 0));
			runQueue(queue);
			parrotQueue = queue;

			if (game._parrotPresent) {
				parrotQueue = libraryQueue(game, 2759, true);
				setCommandX(parrotQueue, 0, width + 70);
			}
		}
	} else {
		MessageQueue *queue = libraryQueue(game, 2756, true);

		setCommandY(queue, 1, 334);
		runQueue(queue);

		if (!game._parrotPresent)
			return;

		parrotQueue = libraryQueue(game, 2757, true);
	}

	// crash guard: the original takes the queue without a test
	if (game._parrotPresent && parrotQueue) {
		setCommandY(parrotQueue, 0, 354);
		parrotQueue->addCommand(0, new Command(kParrotId, 2, number, 0, 0, 0, 1, 0, 0, 0));
		runQueue(parrotQueue);
	}
}

// Scene3418_init (45A670)
void init(Game &game) {
	WayState &state = wayState();
	StageVars &vars = stageVars();
	Inventory *inventory = game._statusBar->_inventory.get();
	Scene *scene = game._scene;

	AniObject *boy = aniOrLibrary(game, kBoyId);

	game._hero = boy;

	AniObject *parrot = aniOrLibrary(game, kParrotId);

	// crash guard: the original takes the animation without a test
	if (parrot)
		parrot->_shadowsOn = 1;

	aniOrLibrary(game, kPorcupineId);
	game._statusBar->setup(1030, 6, 100, 1821, 1029, 0, 0, 0, 0);
	inventory->setPage(0);
	inventory->resetPage();
	game._handler = handler;
	enterHero(game, boy);
	scene->update(0);
	runQueue(copyQueue(scene, 4380, 0));
	g_ngi->_scrollSpeed = 4;
	state._inputEnabled = 0;
	game.setWaitCursor();
	game._scrollLimits.init(scene, true, true);
	setWalkLimits(0, 0);
	game._parrot.setRightLimit(2000);
	game._parrot.setLeftLimit(-200);
	game._parrot.setLeftEdgeFree(1);
	game._parrot.setRightEdgeFree(1);
	game._parrot.setHoverOffset(60);
	state._timer = game.addTimedCommand(new Message(kPorcupineId, 2102, 0, 0, 0, 1, 0, 0, 0), 120, 1008, false, 0);
	state._timer->startAt(-1);

	if (game._sound.enabled())
		game._sound._music = sceneSound(game, game.sceneById(kMusicScene), kMusicId);

	if (vars._flowerPictureDropped && !inventory->itemState(22))
		dropPicture(game);

	AniObject *flower = game.sceneById(429)->aniById(kFlowerId, 0);
	AniObject *item = aniOf(game, kFlowerItemId);

	// crash guard: the original takes the animations without a test
	if (flower)
		flower->_shadowsOn = 0;

	if (item)
		item->_shadowsOn = 0;

	state._heldItem = 0;
}

} // End of anonymous namespace

WayState &wayState() {
	static WayState state;

	return state;
}

void registerScene3418(Game &game) {
	game.registerStage(15, init);
}

} // End of namespace Barmalei2000

} // End of namespace NGI
