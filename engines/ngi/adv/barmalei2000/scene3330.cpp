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

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/ngi32vrt.h"
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/barmalei/picker.h"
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
	kHelperId = 1163,
	kFlowerHelperId = 1164,
	kDogId = 4392,
	kLeftPathId = 3363,
	kRightPathId = 3364,
	kPictureId = 4748
};

// Scene3330_initPointLeftPath (45CC90), Scene3330_initPointRightPath (45CCC0): hero points
const int kLeftX = 570;
const int kLeftY = 295;
const int kRightX = 1250;
const int kRightY = 295;

// the variables of the stage that only its code uses
struct State {
	/** ways1_inputEnabled */
	bool _inputEnabled = false;
	/** ways1_dogFed: the dog has got the food, it does not bark any more */
	bool _dogFed = false;
	/** ways1_heldItem: the picture of the held item at the click, 0 without one */
	uint16 _heldItem = 0;
	/** ways1_visitLeft, ways1_visitRight: how often the hero came in from the left, from the right */
	int _visitLeft = 0;
	int _visitRight = 0;
	/** ways1_lionShown, ways1_lion2Shown, ways1_shamanShown: the figures of the other stages came */
	bool _lionShown = false;
	bool _lion2Shown = false;
	bool _shamanShown = false;
	/** ways1_timer1163, ways1_timer1164 */
	TimedCommand *_timerDog = nullptr;
	TimedCommand *_timerFlower = nullptr;
};

State s_state;

// an animation of another scene joins this scene (Scene_getAniById, Scene_addAni)
void addFromScene(Game &game, int sceneId, int aniId) {
	AniObject *ani = game.sceneById(sceneId)->aniById(aniId, 0);

	// crash guard: the original takes the animation without a test
	if (ani)
		game._scene->enterAni(ani, true);
}

// Scene3330_handleMessage (45CCF0): the pictures of the view scroll after the hero
void updateScroll(Game &game) {
	Scene *scene = game._scene;
	const Common::Rect &view = g_ngi->_sceneRect;
	const int step = g_ngi->_scrollSpeed;

	if (heroFacesRight(game)) {
		if (game._hero->pivotX() > view.right - 400 && view.right < backgroundWidth(scene) - step)
			scene->_x = step;
		else if (scene->_x < 0)
			scene->_x = 0;
	} else if (game._hero->pivotX() < view.left + 400) {
		scene->_x = -8;
	} else if (scene->_x > 0) {
		scene->_x = 0;
	}
}

// Scene3330_handleMessage (45CCF0): the cursor of the object under the mouse
void updateCursor(Game &game) {
	// GetCursor is never empty here
	if (!game._active || game._menu || !s_state._inputEnabled)
		return;

	game._statusBar->_inventory->cursor();

	const int x = game._mouse.x + g_ngi->_sceneRect.left;
	const int y = game._mouse.y + g_ngi->_sceneRect.top;
	const int id = static_cast<uint16>(game._scene->hitTest(x, y, nullptr));
	int cursor;

	if (id > 1164) {
		if (id > 2258) {
			if (id == kDogId || id == kPictureId)
				cursor = kCursorHand;
			else if (id == kLeftPathId)
				cursor = kCursorLeftUp;
			else if (id == kRightPathId)
				cursor = kCursorRightUp;
			else
				cursor = edgeCursor(game, x, y);
		} else if (id == 2258 || id == 2018) {
			cursor = kCursorHand;
		} else {
			cursor = edgeCursor(game, x, y);
		}
	} else if (id == kFlowerHelperId) {
		cursor = kCursorHand;
	} else if (id == kHeroId) {
		cursor = heldItemCursor(game);
	} else {
		cursor = edgeCursor(game, x, y);
	}

	game.setCursor(cursor);
}

// Scene3330_handleMessage (45CCF0): every tick, the exit, the cursor and the scroll
void handleTick(Game &game) {
	const int direction = exitDirection(game);

	if (direction) {
		if (direction == 2) {
			game._exitCode = 0;
			game._keepMusic = true;
			stageVars()._leftToWays1 = true;
		} else {
			if (game._sound._music && game._sound._music->id() == rightStagesMusicId(game))
				game._keepMusic = true;

			game._exitCode = 2;
		}

		game.sceneEnd();

		return;
	}

	updateCursor(game);
	updateScroll(game);
}

// Scene3330_handleMessage (45CCF0): the click on the dog
void clickDog(Game &game) {
	Inventory *inventory = game._statusBar->_inventory.get();

	if (s_state._heldItem != 3083) {
		gestureAtAni(game, kDogId, kHeroId);

		return;
	}

	AniObject *dog = aniOf(game, kDogId);

	// crash guard: the original takes the animation without a test
	if (!dog || (dog->_flags & 1))
		return;

	runQueue(copyQueue(game._scene, 4395));
	s_state._dogFed = true;
	game._progressFlags |= 4;
	inventory->dropHeld(true);
	s_state._heldItem = 0;
	turnToAni(game, kDogId, kHeroId);
	stageVars()._dogChained = false;
	Ani::moveToStaticWait(aniOf(game, kHelperId), 4390);
}

// Scene3330_handleMessage (45CCF0): the click on a path: the hero walks to its end and the
// message 2004 of the hero follows
void clickPath(Game &game, int x, int y, int commandZ) {
	if (s_state._heldItem)
		return;

	MessageQueue *queue = buildWalkQueueLimited(game, true, 295, x, y, 50, -1, -1, 0);

	if (!queue) {
		game.post(new Message(kHeroId, 2004, 0, 0, commandZ, 1, 0, 0, 0));

		return;
	}

	appendCommand(queue, kHeroId, 17, 2004, 0, 0, commandZ, 0);
	runOnObject(game._hero, queue);
}

// Scene3330_handleMessage (45CCF0): the click on the scene
void handleClick(Game &game, Message *message, bool taken) {
	const int x = g_ngi->_sceneRect.left + message->_x;
	const int y = g_ngi->_sceneRect.top + message->_y;
	Inventory *inventory = game._statusBar->_inventory.get();

	if (taken)
		return;

	s_state._heldItem = heldItemId(game);

	if (s_state._inputEnabled) {
		const int id = static_cast<uint16>(game._scene->clickHit(x, y));
		bool walk = false;

		if (id <= kHelperId) {
			if (id == kHelperId)
				game.post(new Message(kHelperId, 2102, 0, 0, 1, 1, 0, 0, 0));
			else if (id == kHeroId)
				useHeldItem(game, s_state._heldItem);
			else
				walk = true;
		} else if (id >= kRightPathId) {
			if (id == kRightPathId) {
				clickPath(game, kRightX, kRightY, 42);
			} else if (id == kDogId) {
				clickDog(game);
			} else if (id == kPictureId) {
				PictureObject *picture = game._scene->pictureById(kPictureId, 0);

				picture->setPos(-1000, -1000);
				inventory->addItem(22, true);
			} else {
				walk = true;
			}
		} else if (id == kLeftPathId) {
			clickPath(game, kLeftX, kLeftY, 41);
		} else if (id == 2018) {
			parrotItemQueue(game, randomNumber() % 2);
		} else {
			walk = true;
		}

		if (walk && !s_state._heldItem) {
			int walkX = x;

			if (walkX < 300)
				walkX = -200;

			MessageQueue *queue = buildWalkQueueLimited(game, false, 330, walkX, y, 50, -1, -1, 0);

			if (queue)
				runOnObject(game._hero, queue);
		}
	}

	if (s_state._heldItem) {
		inventory->dropHeld(false);
		s_state._heldItem = 0;
	}
}

// Scene3330_handleMessage (45CCF0): the message 2004 of the hero, the end of a path
void handleHeroCommand(Game &game, Message *message) {
	MessageQueue *queue;
	const bool turned = (game._hero->_flags & 8) != 0;

	if (message->_z == 41) {
		queue = copyQueue(game._scene, 3365);
		setCommandNumber(queue, 2, turned ? 4402 : 4400);
	} else if (message->_z == 42) {
		queue = copyQueue(game._scene, 3366);
		setCommandNumber(queue, 2, turned ? 4399 : 4401);
	} else {
		return;
	}

	Ani::queueMessageQueue(game._hero, queue);
}

// Scene3330_handleMessage (45CCF0): the message 2004 of the parrot
void handleParrotCommand(Game &game, Message *message) {
	switch (message->_z) {
	case 0: {
		AniObject *parrot = aniOf(game, kParrotId);

		game._parrot.start(static_cast<int>(parrot->_z), kParrotId, parrot->pivotX(), parrot->pivotY());
		chooseSpeechSet(game);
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

	case 0x11:
		if (game._parrotPresent) {
			MessageQueue *queue = libraryQueue(game, 4448, true);

			setCommandPos(queue, 0, 370, 285);
			runQueue(queue);
		}
		break;

	default:
		break;
	}
}

// Scene3330_handleMessage (45CCF0): the message 2102 of a timer
void handleTimer(Game &game, Message *message) {
	const int id = static_cast<uint16>(message->_parentId);
	AniObject *ani = aniOf(game, id, message->_param);

	if (id == kHelperId) {
		if (!s_state._dogFed) {
			// crash guard: the original takes the animation without a test
			if ((randomNumber() % 3 || message->_z == 1) && ani && !(ani->_flags & 1)) {
				const int queueId = randomNumber() % 2 ? 4393 : 4394;

				Ani::queueMessageQueue(ani, copyQueue(game._scene, queueId, 1));
			}

			return;
		}

		if (stageVars()._helperHint)
			randomBird(game);

		return;
	}

	if (id != kFlowerHelperId || !stageVars()._boyBusy || !(randomNumber() % 2) || !ani || (ani->_flags & 1))
		return;

	Ani::queueMessageQueue(ani, libraryQueue(game, randomNumber() % 4 + 4382));
}

// Scene3330_handleMessage (45CCF0): the message 284, the hero hides the flower
void handleHide(Game &game, Message *message) {
	if (static_cast<uint16>(message->_parentId) != kHeroId)
		return;

	const int movement = game._hero->currMovement() ? game._hero->currMovement()->_id & 0xFFFF : 0;

	if (movement == 2266 || movement == 2268 || movement == 4475)
		Ani::hide(aniOf(game, 2258));
	else
		ngiProcessError("Hide in BoyCommon");
}

// Scene3330_handleMessage (45CCF0): the message 1011
void handleMovementStart(Game &game, Message *message) {
	if (static_cast<uint16>(message->_parentId) == kParrotId && message->_z >= 1039 && message->_z <= 1040)
		aniOf(game, kParrotId, message->_param)->_shadowsOn = 1;
}

// Scene3330_handleMessage (45CCF0): the message 1012
void handleMovementEnd(Game &game, Message *message) {
	if (game._flock.rebounce(message))
		return;

	const int id = static_cast<uint16>(message->_parentId);

	if (id == kHeroId) {
		if (message->_z == 3880 || message->_z == 3883) {
			game._statusBar->_inventory->setItemState(19, 0);
			game._statusBar->_inventory->addItem(19, true);
		}
	} else if (id == kParrotId) {
		if (message->_z >= 1037 && message->_z <= 1038)
			aniOf(game, kParrotId, message->_param)->_shadowsOn = 0;

		game._parrot.onMovementEnd(message);
	}
}

// Scene3330_handleMessage (45CCF0)
void handler(Game &game, Message *message) {
	Game::globalHandler(game, message);

	const bool taken = game._statusBar->_inventory->handleMessage(message);

	switch (message->_cmd) {
	case 130:
		if (message->_z == 11) {
			game._keepMusic = true;
			game._exitCode = 1;
			game.sceneEnd();
		} else if (message->_z == 12) {
			game._exitCode = 3;
			game._keepMusic = true;
			game.sceneEnd();
		}
		break;

	case 284:
		handleHide(game, message);
		break;

	case 285:
		if (static_cast<uint16>(message->_parentId) == kHeroId)
			boyMovementEnd(game);
		else if (static_cast<uint16>(message->_parentId) == kFlowerHelperId)
			placeFlower(game);
		else if (static_cast<uint16>(message->_parentId) == 2018)
			parrotPickup(game);
		break;

	case 1001:
		handleClick(game, message, taken);
		break;

	case 1008:
		handleTick(game);
		break;

	case 1011:
		handleMovementStart(game, message);
		break;

	case 1012:
		handleMovementEnd(game, message);
		break;

	case 2001:
		updateScroll(game);
		break;

	case 2004:
		if (static_cast<uint16>(message->_parentId) == kHeroId)
			handleHeroCommand(game, message);
		else if (static_cast<uint16>(message->_parentId) == kParrotId)
			handleParrotCommand(game, message);
		else if (static_cast<uint16>(message->_parentId) == 2258)
			boyAtFlower(game);
		break;

	case 2100:
		s_state._inputEnabled = message->_z != 0;

		if (!s_state._inputEnabled)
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

// Scene3330_init (45E000): the figures of the stages that were played come in
void showFigure(Game &game, int sceneId, int aniId, int queueId) {
	addFromScene(game, sceneId, aniId);
	runQueue(copyQueue(game._scene, queueId));
}

// Scene3330_init (45E000): the entry from the left, the exit 0
void enterFromLeft(Game &game) {
	Scene *scene = game._scene;
	MessageQueue *queue;
	bool placed = false;

	if (s_state._visitLeft <= 1) {
		if (s_state._visitLeft) {
			queue = copyQueue(scene, 4460, 1);
			game._hero->setPos(500, 200);
			placed = true;
			s_state._visitLeft = 2;
			setCommandZ(queue, 4, 8185);
			setCommandZ(queue, 8, 8186);
		} else {
			queue = copyQueue(scene, 3996);
			game._hero->setPos(500, 200);
			placed = true;
			s_state._visitLeft = 1;
		}
	} else {
		queue = copyQueue(scene, 3367, 1);

		if (game._parrotPresent) {
			MessageQueue *parrot = libraryQueue(game, 4448, true);

			setCommandPos(parrot, 0, 370, 285);
			runQueue(parrot);
		}
	}

	runQueue(queue);

	if (!placed) {
		for (int i = 0; i < 5; i++)
			Ani::update(game._hero);
	}

	if ((game._progressFlags & 0x20) && !s_state._lionShown) {
		s_state._lionShown = true;
		showFigure(game, 3105, 3130, 4433);
	} else if ((game._progressFlags & 8) && !s_state._lion2Shown) {
		s_state._lion2Shown = true;
		showFigure(game, 3105, 3119, 4434);
	}
}

// Scene3330_init (45E000): the entry from the right, the exit 3
void enterFromRight(Game &game) {
	Scene *scene = game._scene;
	MessageQueue *queue;
	bool placed = false;

	if (s_state._visitRight <= 1) {
		queue = copyQueue(scene, 4248);
		game._hero->setPos(1500, 200);
		placed = true;

		if (s_state._visitRight) {
			setCommandZ(queue, 3, 8189);
			setCommandZ(queue, 6, 8190);
			s_state._visitRight = 2;
		} else {
			setCommandZ(queue, 3, 8187);
			setCommandZ(queue, 6, 8188);
			s_state._visitRight = 1;
		}

		aniOf(game, 593)->_shadowsOn = 0;
	} else {
		queue = copyQueue(scene, 3368, 1);
	}

	runQueue(queue);

	if (game._parrotPresent) {
		MessageQueue *parrot = libraryQueue(game, 4447, true);

		setCommandPos(parrot, 0, 1500, 285);

		if (placed)
			parrot->addCommand(0, new Command(kParrotId, 2, 72, 0, 0, 0, 1, 0, 0, 0));

		runQueue(parrot);
	}

	if ((game._progressFlags & 0x10) && !s_state._shamanShown) {
		s_state._shamanShown = true;
		showFigure(game, 3104, 3107, 4432);
	}
}

// Scene3330_init (45E000): the entry by the exit code of the stage before
void enterFromSide(Game &game) {
	MessageQueue *queue;

	switch (game._exitCode) {
	case 0:
		enterFromLeft(game);
		break;

	case 1:
		queue = libraryQueue(game, 2758, true);
		setCommandX(queue, 0, 1200);
		setCommandPos(queue, 1, 1800, 295);
		runQueue(queue);

		if (game._parrotPresent) {
			queue = libraryQueue(game, 2759, true);
			setCommandZ(queue, 0, 30);
			setCommandPos(queue, 0, 1800, 350);
			runQueue(queue);
		}
		break;

	case 2:
		queue = libraryQueue(game, 2756, true);
		setCommandY(queue, 1, 295);
		runQueue(queue);

		// crash guard: the original adds the command to the queue without a test
		if (queue)
			queue->addCommand(5, new Command(kHeroId, 1, 319, 0, 0, 0, 1, 0, 0, 0));

		if (game._parrotPresent) {
			queue = libraryQueue(game, 2757, true);
			setCommandZ(queue, 0, 30);
			setCommandY(queue, 0, 350);
			runQueue(queue);
		}
		break;

	case 3:
		enterFromRight(game);
		break;

	default:
		break;
	}
}

// Scene3330_init (45E000)
void init(Game &game) {
	Scene *scene = game._scene;
	StatusBar *bar = game._statusBar.get();
	Inventory *inventory = bar->_inventory.get();

	g_ngi->_scrollSpeed = 4;
	game._hero = aniOrLibrary(game, kHeroId);
	aniOrLibrary(game, kParrotId);

	if (!aniOf(game, 593)) {
		AniObject *ani = aniOrLibrary(game, 593);

		// crash guard: the original takes the animation without a test
		if (ani)
			ani->_shadowsOn = 1;
	}

	aniOrLibrary(game, kFlowerHelperId);
	aniOrLibrary(game, kHelperId);
	game._handler = handler;
	enterFromSide(game);

	if (!stageVars()._dogChained || (game._progressFlags & 4)) {
		if (stageVars()._helperHint)
			startHelperTimer(game);
	} else {
		runQueue(copyQueue(scene, 4391));
		s_state._timerDog = game.addTimedCommand(new Message(kHelperId, 2102, 0, 0, 0, 1, 0, 0, 0), 10, 1008, false, 0);
		s_state._timerDog->startAt(-1);
		aniOf(game, kHelperId)->_shadowsOn = 0;
		aniOf(game, kDogId)->_shadowsOn = 0;

		if (!inventory->itemState(22)) {
			PictureObject *picture = scene->pictureById(kPictureId, 0);

			picture->setPos(-picture->pivotX(), picture->pivotY());
		}
	}

	game._parrot.setLeftLimit(200);
	game._parrot.setRightEdgeFree(1);
	game._parrot.setLeftEdgeFree(0);
	game._parrot.setHoverOffset(60);
	game._scrollLimits.init(scene, true, true);
	setWalkLimits(0, 0);
	game._parrot.setRightLimit(1900);
	s_state._inputEnabled = false;
	game.setWaitCursor();
	game._flock.spawnArea(randomNumber() % 2 + 3, -10, 0, 1950, 300, true, 10, 256);
	bar->setup(1030, 6, 100, 1821, 1029, 0, 0, 0, 0);
	inventory->setPage(0);
	inventory->resetPage();
	s_state._timerFlower = game.addTimedCommand(new Message(kFlowerHelperId, 2102, 0, 0, 0, 1, 0, 0, 0), 120, 1008, false, 0);
	s_state._heldItem = 0;
	s_state._dogFed = (game._progressFlags & 4) != 0;
	startRightStagesMusic(game);
}

}

void registerScene3330(Game &game) {
	game.registerStage(18, init);
	savedSlots().bind(0x4F0E24, s_state._visitRight);
	savedSlots().bind(0x4F0E28, s_state._visitLeft);
	savedSlots().bind(0x4F0E54, s_state._shamanShown);
	savedSlots().bind(0x4F0E58, s_state._lionShown);
	savedSlots().bind(0x4F0E5C, s_state._lion2Shown);
}

} // End of namespace Barmalei2000

} // End of namespace NGI
