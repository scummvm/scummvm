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
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/barmalei/scenetools.h"
#include "ngi/adv/barmalei/sound.h"
#include "ngi/adv/barmalei2000/boy.h"
#include "ngi/adv/barmalei2000/inventory.h"
#include "ngi/adv/barmalei2000/scenes.h"
#include "ngi/adv/barmalei2000/stagetools.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {

namespace Barmalei2000 {

namespace {

enum {
	kHeroId = 2807,
	kParrotId = 4512,
	kHunterId = 4635,
	kItemPictureId = 4649,
	kLevels = 6,
	kLedges = 5
};

/** The ledges of every level of the wall: where the hero may climb from, left and right edge */
const int kLedge[kLevels][kLedges][2] = {
	{ { 147, 996 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } },
	{ { 152, 745 }, { 820, 996 }, { 0, 0 }, { 0, 0 }, { 0, 0 } },
	{ { 34, 331 }, { 398, 518 }, { 585, 742 }, { 813, 996 }, { 0, 0 } },
	{ { 0, 178 }, { 248, 358 }, { 424, 508 }, { 574, 785 }, { 852, 996 } },
	{ { 65, 154 }, { 223, 454 }, { 527, 647 }, { 716, 996 }, { 0, 0 } },
	{ { 234, 457 }, { 521, 736 }, { 807, 996 }, { 0, 0 }, { 0, 0 } }
};

/** wall_levelY: the y of the hero on every level */
const int kLevelY[kLevels] = { 1774, 1469, 1164, 859, 554, 249 };

/** The lines of the parrot, all allowed */
const uint16 kSpeech[10] = { 8278, 8279, 8280, 8281, 8282, 8283, 8284, 8285, 8286, 8287 };
const int kGate[10] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 };

// the variables of the stage that only its code uses
struct State {
	/** wall_level: the level the hero stands on, 0 at the bottom */
	int _level = 0;
	/** wall_inputEnabled */
	bool _inputEnabled = false;
};

State s_state;

// Scene2805_isInLedgeRange (458FF0): the hero at heroX stands on a ledge that holds x
bool isInLedgeRange(int heroX, int x) {
	int index = 0;

	while (heroX <= kLedge[s_state._level][index][0] || heroX >= kLedge[s_state._level][index][1]) {
		if (++index >= kLedges)
			return false;
	}

	return x > kLedge[s_state._level][index][0] + 23 && x < kLedge[s_state._level][index][1] - 23;
}

// Scene2805_getClickDirection (458A60) and the start of Scene2805_buildClimbQueue (458B90): 1 up,
// 2 down, 3 right, 4 left, 0 no way
int climbDirection(Game &game, int x, int y) {
	if (!s_state._inputEnabled)
		return 0;

	const int heroX = game._hero->pivotX();

	if (!isInLedgeRange(heroX, x))
		return 0;

	const int top = y - g_ngi->_sceneRect.top;
	int direction = 0;

	if (static_cast<uint16>(game._scene->hitTest(x, y, nullptr)) != 2814) {
		if (top < 200 && s_state._level < 5)
			direction = 1;
		else if (top > 370 && s_state._level > 0)
			direction = 2;
	}

	if (!direction)
		direction = (x < heroX) + 3;

	return direction;
}

// Scene2805_buildClimbQueue (458B90): the queue that walks to x, climbs and tells the input back
MessageQueue *buildClimbQueue(Game &game, int x, int y) {
	AniObject *hero = game._hero;
	const int heroX = hero->pivotX();
	const int direction = climbDirection(game, x, y);
	MessageQueue *queue = nullptr;

	if (!direction)
		return nullptr;

	const bool vertical = direction > 0 && direction < 3;
	MessageQueue *walk = nullptr;

	if (abs(x - heroX) > 60 || hero->currMovement() || abs(x - heroX) > 5) {
		uint16 cycle[1];
		int endStatics;

		if (x <= heroX) {
			cycle[0] = 321;
			endStatics = 16461;
		} else {
			cycle[0] = 319;
			endStatics = 77;
		}

		walk = Ani::makeRunQueue(hero, x, y, 1, cycle, endStatics, false, 0, -1, -1, true);

		// crash guard: the original appends to the queue without a test
		if (walk)
			walk->addCommandToEnd(new Command(kHeroId, 5, endStatics != 77 ? 318 : 316, x, kLevelY[s_state._level], 50, 1, 0, 0, 0));

		Scene *scene = game._scene;

		if (x > heroX && scene->_x < 0)
			scene->_x = 0;
		else if (x < heroX && scene->_x > 0)
			scene->_x = 0;
	}

	queue = walk;

	if (vertical) {
		if (!queue)
			queue = new MessageQueue(0x2704);

		int movement;

		if (direction == 1)
			movement = (x <= heroX) + 2811;
		else
			movement = x <= heroX ? 2813 : 2809;

		appendCommand(queue, 0, 17, 2100, 0, 0, 0, 0);
		appendCommand(queue, kHeroId, 1, movement, 0, 0, 0, 1);
	}

	return queue;
}

// Scene2805_handleMessage (457CC0): the cursor of the object under the mouse
void updateCursor(Game &game) {
	// GetCursor is never empty here
	if (!game._active || game._menu || !s_state._inputEnabled)
		return;

	const int x = game._mouse.x + g_ngi->_sceneRect.left;
	const int y = game._mouse.y + g_ngi->_sceneRect.top;
	int cursor;

	if (y >= g_ngi->_sceneRect.bottom) {
		cursor = game._statusBar->_inventory->cursor();
	} else {
		const int id = static_cast<uint16>(game._scene->hitTest(x, y, nullptr));

		if (id == 2815) {
			cursor = kCursorRightUp;
		} else if (id == kHunterId || id == kItemPictureId) {
			cursor = kCursorHand;
		} else {
			switch (climbDirection(game, x, y)) {
			case 1:
				cursor = kCursorUp;
				break;

			case 2:
				cursor = kCursorDown;
				break;

			case 3:
				cursor = kCursorRight;
				break;

			case 4:
				cursor = kCursorLeft;
				break;

			default:
				cursor = kCursorPointer;
				break;
			}
		}
	}

	game.setCursor(cursor);
}

// Scene2805_handleMessage (457CC0): every tick, the cursor and the view follows the hero
void handleTick(Game &game) {
	Scene *scene = game._scene;
	const Common::Rect &view = g_ngi->_sceneRect;
	const int step = g_ngi->_scrollSpeed;

	updateCursor(game);

	const int x = game._hero->pivotX();
	const int y = game._hero->pivotY();

	if (heroFacesRight(game)) {
		if (x > view.right - 400 && view.right < backgroundWidth(scene) - step) {
			scene->_x = step;
		} else if (scene->_x < 0) {
			scene->_x = 0;
		}
	} else if (x < view.left + 400) {
		scene->_x = -8;
	} else if (scene->_x > 0) {
		scene->_x = 0;
	}

	const int shift = y - view.top - 260;

	if (abs(shift) > 20)
		scene->_y = shift;
}

// Scene2805_handleMessage (457CC0): the click on the niche, the hero walks to its level point
void clickWall(Game &game) {
	// wall_pointLow, wall_pointHigh (Scene2805_initIds 457A00)
	const bool low = s_state._level < 4;
	const int x = low ? 915 : 295;
	const int y = low ? 1164 : 249;
	MessageQueue *queue = buildClimbQueue(game, x, y);
	const int direction = climbDirection(game, x, y);

	if (direction) {
		if (!queue)
			queue = new MessageQueue(0x11C1);

		appendCommand(queue, 0, 18, s_state._level < 4 ? 2900 : 2901, 0, 0, 0, 1);
	}

	runOnObject(game._hero, queue);
}

// Scene2805_handleMessage (457CC0): the click on the scene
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

	const int id = game._scene->clickHit(x, y);

	if (id == 2815) {
		clickWall(game);
	} else if (id == kHunterId) {
		AniObject *hunter = aniOf(game, kHunterId);

		// crash guard: the original takes the animation without a test
		if (hunter && !(hunter->_flags & 1) && staticsIdOf(hunter) == 77)
			Ani::startAnim(hunter, 210, 0);
	} else if (id == kItemPictureId) {
		MessageQueue *queue = buildClimbQueue(game, x, y);

		appendCommand(queue, kHeroId, 17, 2004, 0, 0, 15, 0);
		runOnObject(game._hero, queue);
	} else {
		runOnObject(game._hero, buildClimbQueue(game, x, y));
	}
}

// Scene2805_handleMessage (457CC0): the message 2004 of the hero, the pick up at the item
void handleHeroCommand(Game &game, Message *message) {
	if (message->_z != 15)
		return;

	MessageQueue *queue;

	if (game._hero->_flags & 8) {
		queue = copyQueue(game._scene, 2877);
		setCommandNumber(queue, 2, 4363);
		setCommandNumber(queue, 3, 4367);
	} else {
		queue = copyQueue(game._scene, 2876);
		setCommandNumber(queue, 2, 4361);
		setCommandNumber(queue, 3, 4366);
	}

	// crash guard: the original takes the queue without a test
	if (!queue)
		return;

	Ani::setQueueObject(queue, kHeroId, 0);
	Ani::queueMessageQueue(game._hero, queue);
}

// Scene2805_handleMessage (457CC0): the message 1012
void handleMovementEnd(Game &game, Message *message) {
	const int id = static_cast<uint16>(message->_parentId);

	if (id == kHeroId) {
		switch (message->_z) {
		case 2809:
		case 2813:
			s_state._inputEnabled = true;
			s_state._level--;
			break;

		case 2811:
		case 2812:
			s_state._inputEnabled = true;
			s_state._level++;

			// crash guard: the original takes the animation without a test
			if (aniOf(game, kHunterId) && (aniOf(game, kHunterId)->_flags & 4))
				runQueue(copyQueue(game._scene, 4644));
			break;

		default:
			break;
		}
	} else if (id == kParrotId) {
		game._parrot.onMovementEnd(message);
	}
}

// Scene2805_handleMessage (457CC0): the message 2000, the hero stops and climbs on
void handleWait(Game &game) {
	if (!s_state._inputEnabled)
		return;

	if (heroFacesRight(game)) {
		Ani::setStatic(game._hero, 77);
		Ani::startAnim(game._hero, 2811, 0);
	} else {
		Ani::setStatic(game._hero, 16461);
		Ani::startAnim(game._hero, 2812, 0);
	}

	s_state._inputEnabled = false;
	game.setWaitCursor();
}

// Scene2805_handleMessage (457CC0)
void handler(Game &game, Message *message) {
	Game::globalHandler(game, message);

	const bool taken = game._statusBar->_inventory->handleMessage(message);

	switch (message->_cmd) {
	case 130:
		if (message->_z >= 16 && message->_z <= 17) {
			game._exitCode = message->_z - 14;
			game.sceneEnd();
		}
		break;

	case 284: {
		PictureObject *picture = game._scene->pictureById(kItemPictureId, 0);

		game._statusBar->_inventory->addItem(25, true);

		// crash guard: the original takes the picture without a test
		if (picture)
			picture->setPos(-1000, -1000);
		break;
	}

	case 1001:
		handleClick(game, message, taken);
		break;

	case 1008:
	case 2001:
		handleTick(game);
		break;

	case 1012:
		handleMovementEnd(game, message);
		break;

	case 2000:
		handleWait(game);
		break;

	case 2004:
		if (static_cast<uint16>(message->_parentId) == kHeroId)
			handleHeroCommand(game, message);
		break;

	case 2100:
		s_state._inputEnabled = message->_z != 0;

		if (!s_state._inputEnabled)
			game.setWaitCursor();
		break;

	default:
		break;
	}
}

// Scene2805_init (459070)
void init(Game &game) {
	Scene *scene = game._scene;
	StatusBar *bar = game._statusBar.get();
	Inventory *inventory = bar->_inventory.get();
	int moveQueueId = 0;

	game._hero = aniOf(game, kHeroId);
	game._handler = handler;
	g_ngi->_scrollSpeed = 4;

	if (game._exitCode == 0) {
		moveQueueId = 2898;
		s_state._level = 2;
	} else if (game._exitCode == 1) {
		moveQueueId = 2810;
		s_state._level = 0;
	} else if (game._exitCode == 2) {
		moveQueueId = 2899;
		s_state._level = 5;
	}

	if (inventory->itemState(6)) {
		game._parrot.start(30, kParrotId, 260, 290);
		game._parrot.setRightLimit(260);
		game._parrot.setLeftLimit(320);
		game._parrot.setLeftEdgeFree(0);
		game._parrot.setRightEdgeFree(0);
	} else {
		game._parrot.start(30, kParrotId, 970, 1200);
		game._parrot.setRightLimit(1050);
		game._parrot.setLeftLimit(1000);
		game._parrot.setLeftEdgeFree(0);
		game._parrot.setRightEdgeFree(1);
	}

	game._parrot.setHoverOffset(360);
	game._parrot.setSpeechList(10, kSpeech, kGate);
	game._parrot.setSpeechFlags(2);

	if (game._exitCode == 0 || game._exitCode == 2)
		runQueue(copyQueue(scene, 4644));
	else if (game._exitCode != 1)
		ngiProcessError(Common::String::format("Wrong nExit in startHunterWall:%d", game._exitCode).c_str());

	s_state._inputEnabled = false;
	game.setWaitCursor();
	runQueue(copyQueue(scene, moveQueueId));
	scene->update(0);

	PictureObject *picture = scene->pictureById(kItemPictureId, 0);

	if (inventory->itemState(25)) {
		if (picture)
			picture->setPos(-1000, -1000);
	} else {
		if (!picture) {
			PictureObject *source = game._status ? game._status->pictureById(inventory->itemPictureId(25, 3), 0) : nullptr;

			// crash guard: the original copies the picture without a test
			if (source) {
				picture = new PictureObject(source);
				scene->addPicture(picture);
			}
		}

		// crash guard: the original takes the picture without a test
		if (picture) {
			picture->setPos(546, 327);
			picture->_z = 100;
		}
	}

	bar->setup(1021, 6, 100, 1821, 1029, 0, 0, 0, 0);
	inventory->setPage(3);
	inventory->resetPage();

	SoundList *list = game._sound.list(scene->_sceneId);

	if (list)
		game._sound._music = list->byId(4778);
}

}

void registerScene2805(Game &game) {
	game.registerStage(23, init);
}

} // End of namespace Barmalei2000

} // End of namespace NGI
