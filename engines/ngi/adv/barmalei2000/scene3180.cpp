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
#include "ngi/adv/barmalei2000/scenes.h"
#include "ngi/adv/barmalei2000/stagetools.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {

namespace Barmalei2000 {

namespace {

enum {
	kHeroId = 3181,
	kParrotId = 560,
	kLibraryScene = 429
};

// unk_4E14B8, word_4E14D8, unk_4E1530, word_4E1588: the statics and the movements that the hero
// takes from the animation 430 and the statics at the ends of the movements
const uint16 kHeroStatics[16] = {
	317, 16701, 212, 16596, 215, 312, 111, 16495, 2906, 2259, 2926, 1325, 3882, 17709, 20266, 0
};
const uint16 kHeroMovements[44] = {
	318, 322, 309, 314, 315, 253, 259, 316, 320, 319, 321, 213, 216, 313, 254, 109, 255, 1257, 1141, 625, 596, 2782,
	2907, 2911, 132, 2960, 2923, 2927, 2928, 3499, 3881, 1326, 3880, 3886, 3884, 3885, 3883, 1988, 4474, 4411, 4413, 4412, 4414, 0
};
const uint16 kHeroPrev[44] = {
	16461, 0, 77, 77, 77, 77, 16461, 77, 0, 0, 0, 0, 0, 0, 16461, 0, 0, 77, 16461, 0, 16461, 77,
	0, 0, 0, 77, 77, 0, 0, 77, 0, 0, 0, 16461, 0, 0, 0, 77, 16461, 77, 77, 16461, 16461, 0
};
const uint16 kHeroNext[44] = {
	0, 16461, 0, 0, 0, 16461, 77, 0, 77, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 77, 77, 0, 0, 77, 0, 0, 0, 77, 0, 0, 0, 16461, 77, 16461, 77, 77, 16461, 16461, 0
};

// the foot of the rope (dword_4EAA00, dword_4EAA04)
const int kRopeX = 425;
const int kRopeY = 245;

// the variables of the stage that only its code uses
struct State {
	/** dword_4EAA08: the picture of the held item at the click, 0 without one */
	uint16 _heldItem = 0;
	/** dword_4EAA10: the scene takes clicks; the message 2100 sets it */
	bool _inputEnabled = false;
	/** dword_4EAA14: the hero has said the line at the end of the movement 3188 */
	bool _lineSaid = false;
};

State s_state;

// Scene3180_buildWalkQueue (4283F0)
MessageQueue *buildWalkQueue(Game &game, bool fit, int startStatics, int x, int y, int startX, int startY) {
	AniObject *hero = game._hero;
	int fromX = startX;

	if (startX == -1 && startY == -1)
		fromX = hero->pivotX();

	int targetY = y;

	if (x > kRopeX - 100) {
		targetY = kRopeY;
		x = kRopeX;
		fit = true;
	}

	if (x < 150)
		x = -280;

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

	return Ani::makeRunQueue(hero, x, targetY, 1, cycle, endStatics, 0, startStatics, startX, startY, fit);
}

// Scene3180_handleMessage (4278D0): the message 1001
void handleClick(Game &game, Message *message, bool taken) {
	State &state = s_state;
	const int x = g_ngi->_sceneRect.left + message->_x;
	const int y = g_ngi->_sceneRect.top + message->_y;

	if (taken)
		return;

	state._heldItem = heldItemId(game);

	if (state._inputEnabled) {
		MessageQueue *queue = nullptr;
		const int id = static_cast<uint16>(game._scene->clickHit(x, y));

		if (id == 2018) {
			parrotItemQueue(game, true);
		} else if (id == kHeroId) {
			useHeldItem(game, state._heldItem);
		} else if (id != 3193 && !state._heldItem) {
			queue = buildWalkQueue(game, false, 0, x, y, -1, -1);
		}

		runOnObject(game._hero, queue);
	}

	if (state._heldItem) {
		game._statusBar->_inventory->dropHeld(false);
		state._heldItem = 0;
	}
}

// Scene3180_handleMessage (4278D0): the view follows the hero
void scrollByHero(Game &game) {
	Scene *scene = game._scene;

	if (scene->_sceneId != 3180)
		return;

	const Common::Rect &view = g_ngi->_sceneRect;
	const int step = g_ngi->_scrollSpeed;
	const int heroX = game._hero->pivotX();

	if (heroFacesRight(game)) {
		if (heroX <= view.right - 400 || view.right >= backgroundWidth(scene) - step) {
			if (static_cast<int>(scene->_x) < 0)
				scene->_x = 0;
		} else {
			scene->_x = step;
		}
	} else if (heroX >= view.left + 400) {
		if (static_cast<int>(scene->_x) > 0)
			scene->_x = 0;
	} else {
		scene->_x = -8;
	}
}

// Scene3180_handleMessage (4278D0): the message 1008, the exit, the cursor, the view
void handleTick(Game &game) {
	if (game._scene->_sceneId == 3180) {
		if (exitDirection(game))
			postMessage(game, 0, 130, 0, 0, 57);

		// GetCursor is never empty here
		if (game._active && !game._menu && s_state._inputEnabled) {
			const int x = game._mouse.x + g_ngi->_sceneRect.left;
			const int y = game._mouse.y + g_ngi->_sceneRect.top;
			const int id = static_cast<uint16>(game._scene->hitTest(x, y, nullptr));
			int cursor;

			if (id == 430)
				cursor = heldItemCursor(game);
			else if (id == 2018)
				cursor = kCursorHand;
			else if (id == 3193)
				cursor = kCursorRightDown;
			else
				cursor = edgeCursor(game, x, y);

			game.setCursor(cursor);
		}
	}

	scrollByHero(game);
}

// Scene3180_handleMessage (4278D0): the message 2004 of the parrot
void handleParrotCommand(Game &game, Message *message) {
	switch (message->_z) {
	case 0: {
		AniObject *parrot = aniOf(game, kParrotId);

		game._parrot.start(static_cast<int>(parrot->_z), kParrotId, parrot->pivotX(), parrot->pivotY());
		break;
	}

	case 3:
		game._parrot.attach();
		break;

	case 4:
		game._parrot.release();
		Ani::setStepMove(aniOf(game, kParrotId), 0, 0, 2, 0);
		break;

	case 5:
		game._parrot.release();
		break;

	default:
		break;
	}
}

// Scene3180_handleMessage (4278D0): the click on the rope 3193
void clickRope(Game &game) {
	MessageQueue *queue = buildWalkQueue(game, false, 0, kRopeX, kRopeY, -1, -1);

	if (!queue)
		queue = new MessageQueue(0x15B3);

	appendCommand(queue, kHeroId, 1, 813, 0, 0, 0, 1);
	appendCommand(queue, kHeroId, 6, 813, 0, 0, 0, 0);
	appendCommand(queue, kHeroId, 2, 1, 0, 0, 0, 1);
	appendCommand(queue, kHeroId, 17, 130, 0, 0, 5, 0);
	runOnObject(game._hero, queue);
	s_state._inputEnabled = false;
	game.setWaitCursor();
}

// Scene3180_handleMessage (4278D0): the message 1012
void handleMovementEnd(Game &game, Message *message) {
	const int id = static_cast<uint16>(message->_parentId);

	if (id == kParrotId) {
		game._parrot.onMovementEnd(message);
	} else if (id == kHeroId) {
		if (message->_z == 3188) {
			if (!s_state._lineSaid) {
				gestureSound(game, game._hero->pivotX() - 1, 8081, kHeroId);
				s_state._lineSaid = true;
			}
		} else if (message->_z == 3880 || message->_z == 3883) {
			Inventory *inventory = game._statusBar->_inventory.get();

			inventory->setItemState(19, 0);
			inventory->addItem(19, true);
		}
	}
}

// Scene3180_handleMessage (4278D0)
void handler(Game &game, Message *message) {
	State &state = s_state;

	Game::globalHandler(game, message);

	const bool taken = game._statusBar->_inventory->handleMessage(message);

	switch (message->_cmd) {
	case 130:
		game._exitCode = message->_z == 57 ? 1 : 4;
		game.sceneEnd();
		break;

	case 285:
		if (static_cast<uint16>(message->_parentId) == 2018)
			parrotPickup(game);
		else if (static_cast<uint16>(message->_parentId) == kHeroId)
			boyMovementEnd(game);
		break;

	case 1001:
		handleClick(game, message, taken);
		break;

	case 1008:
		handleTick(game);
		break;

	case 2001:
		scrollByHero(game);
		break;

	case 1012:
		handleMovementEnd(game, message);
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

	case 2103:
		if (static_cast<uint16>(message->_parentId) == 3193 && !state._heldItem)
			clickRope(game);
		break;

	default:
		break;
	}
}

// Scene3180_init (428530)
void init(Game &game) {
	Scene *scene = game._scene;
	StatusBar *bar = game._statusBar.get();
	Inventory *inventory = bar->_inventory.get();

	game._hero = scene->aniById(kHeroId, 0);
	game._borrow.borrowMovements(kHeroStatics, kHeroMovements, kHeroPrev, kHeroNext);
	borrowTripMovements(game);
	game._handler = handler;

	MessageQueue *queue = nullptr;

	if (game._exitCode) {
		if (game._exitCode == 1 || game._exitCode == 4) {
			game._entryQueue = copyQueue(scene, 3191, 0);

			// crash guard: the original copies the queue without a test
			if (game._entryQueue)
				queue = new MessageQueue(game._entryQueue, 0, 0);
		}
	} else {
		queue = libraryQueue(game, 2756, true);
		addCommandY(queue, 1, 50);
		setQueueObject(queue, kHeroId, 0);
	}

	runQueue(queue);
	runQueue(copyQueue(scene, 3223, 0));
	scene->update(0);

	// crash guard: the original takes the animations without a test
	if (AniObject *ani = aniOf(game, 3221))
		Ani::startAnimEx(ani, 866, 0);

	if (AniObject *ani = aniOf(game, 3222))
		Ani::startAnimEx(ani, 866, 0);

	g_ngi->_scrollSpeed = 4;
	game._parrot.setRightLimit(300);
	game._parrot.setLeftLimit(-200);
	game._parrot.setLeftEdgeFree(1);
	game._parrot.setRightEdgeFree(0);
	game._parrot.setHoverOffset(60);
	bar->setup(1030, 6, 100, 1821, 1029, 0, 0, 0, 0);
	inventory->setPage(0);
	inventory->resetPage();
	game._scrollLimits.init(scene, false, true);

	if (game._sound.list(scene->_sceneId))
		game._sound._music = sceneSound(game, scene, 4585);

	game.showCursor(false);
	s_state._heldItem = 0;
}

}

void registerScene3180(Game &game) {
	game.registerStage(8, init);
}

} // End of namespace Barmalei2000

} // End of namespace NGI
