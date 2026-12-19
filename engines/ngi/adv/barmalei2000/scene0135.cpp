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
#include "ngi/adv/barmalei/picker.h"
#include "ngi/adv/barmalei/scenetools.h"
#include "ngi/adv/barmalei2000/inventory.h"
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

// unk_4E0C08: the messages that the idle parrot sends at random
const uint16 kAmbientMessages[11] = {
	1654, 1639, 1638, 1643, 1644, 1646, 1647, 1648, 1809, 1811, 1819
};

// the lines of the parrot: unk_4E0C20, unk_4E0A88 and the gates unk_4E0C28, unk_4E0A98
const uint16 kSpeechAfter[4] = { 8027, 8028, 8029, 8030 };
const uint16 kSpeechBefore[7] = { 8054, 8055, 8056, 8057, 8058, 8059, 8060 };
const int kGateAfter[4] = { 1, 1, 1, 1 };
const int kGateBefore[7] = { 1, 1, 1, 1, 1, 1, 1 };

// the variables of the stage that only its code uses
struct State {
	/** dword_4EA8D4: the picture of the held item at the click, 0 without one */
	uint16 _heldItem = 0;
	/** dword_4EA900: the scene takes clicks; the message 2100 sets it */
	bool _inputEnabled = false;
	/** dword_4E0C38: the parrot says the lines after the item 7 was spent */
	int _speechAfter = 1;
	/** byte_4E0C3C: the monkeys have not run to the hero yet */
	bool _monkeysWait = true;
	/** byte_4E0C40: the monkey at the right end has not been sent yet */
	bool _farMonkeyWaits = true;
	/** dword_4EA8E0: the pictures that scroll with the view */
	VisibleObject *_scrollList[9] = {};
	int _scrollCount = 0;
};

State s_state;

// Scene0135_handleMessage (41BFA0): the walk to the click
void walkToClick(Game &game, int x, int y) {
	AniObject *hero = game._hero;
	Scene *scene = game._scene;
	MessageQueue *queue = nullptr;
	const int heroX = hero->pivotX();

	if (x > backgroundWidth(scene) - 150) {
		x = backgroundWidth(scene) + 300;
		game._parrot.setRightEdgeFree(1);
	}

	if (x >= 150) {
		if (x > 1800)
			x = 2000;
	} else {
		x = -280;
	}

	if (ABS(x - heroX) > 60 || hero->currMovement()) {
		uint16 cycle[2] = { 0, 0 };
		int endStatics;

		if (x <= heroX) {
			cycle[0] = 321;
			endStatics = 16461;
		} else {
			cycle[0] = 319;
			endStatics = 77;
		}

		queue = Ani::makeRunQueue(hero, x, y, 1, cycle, endStatics, 0, 0, -1, -1, false);

		if ((x > heroX && scene->_x < 0) || (x < heroX && scene->_x > 0))
			scene->_x = 0;
	}

	if (queue)
		runOnObject(hero, queue);
}

// Scene0135_handleMessage (41BFA0): the message 1001
void handleClick(Game &game, Message *message, bool taken) {
	const int x = g_ngi->_sceneRect.left + message->_x;
	const int y = g_ngi->_sceneRect.top + message->_y;

	if (taken)
		return;

	s_state._heldItem = heldItemId(game);

	const int id = static_cast<uint16>(game._scene->clickHit(x, y));
	bool walk = false;

	if (id <= 1165) {
		if (id == 430) {
			if (s_state._inputEnabled)
				useHeldItem(game, s_state._heldItem);
		} else if (id != 1165) {
			walk = true;
		}
	} else if (id > 1228) {
		if (id == 2018) {
			if (s_state._inputEnabled)
				parrotItemQueue(game, randomNumber() % 2);
		} else {
			walk = true;
		}
	} else if (id != 1228 && id != 1167 && id != 1169 && id != 1171) {
		walk = true;
	}

	if (walk && s_state._inputEnabled && !s_state._heldItem)
		walkToClick(game, x, y);

	if (s_state._heldItem) {
		game._statusBar->_inventory->dropHeld(false);
		s_state._heldItem = 0;
	}
}

// Scene0135_handleMessage (41BFA0): the pictures and the flock scroll with the view
void updateScroll(Game &game) {
	Scene *scene = game._scene;
	const Common::Rect &view = g_ngi->_sceneRect;
	const int step = g_ngi->_scrollSpeed;
	const int heroX = game._hero->pivotX();

	if (heroFacesRight(game)) {
		if (heroX > view.right - 400 && view.right < backgroundWidth(scene) - step)
			scene->_x = step;
		else if (scene->_x < 0)
			scene->_x = 0;
	} else if (heroX < view.left + 400) {
		scene->_x = -8;
	} else if (scene->_x > 0) {
		scene->_x = 0;
	}

	int dx = 0;

	if (static_cast<int>(scene->_x) >= step)
		dx = step / 2;
	else if (static_cast<int>(scene->_x) <= -step && view.left > 0)
		dx = step / -2;

	Common::Array<VisibleObject *> objects;

	for (int i = 0; i < s_state._scrollCount; i++)
		objects.push_back(s_state._scrollList[i]);

	shiftObjects(objects, dx, 0);
	game._flock.offsetAll(dx, 0);
	playAmbientMessage(game);
}

// Scene0135_handleMessage (41BFA0): the message 1008, the cursor, the exit, the marker
void handleTick(Game &game) {
	StatusBar *bar = game._statusBar.get();

	// GetCursor is never empty here
	if (game._active && !game._menu && s_state._inputEnabled) {
		const int x = game._mouse.x + g_ngi->_sceneRect.left;
		const int y = game._mouse.y + g_ngi->_sceneRect.top;
		const int id = static_cast<int16>(game._scene->hitTest(x, y, nullptr));
		int cursor;

		if (id == kHeroId) {
			cursor = heldItemCursor(game);
		} else if (id == 2018) {
			cursor = kCursorHand;
		} else {
			cursor = game._flock.cursorAt(id);

			if (cursor == kCursorPointer)
				cursor = edgeCursor(game, x, y);
		}

		game.setCursor(cursor);
	}

	const int direction = exitDirection(game);

	if (direction) {
		game._keepMusic = true;
		game._exitCode = direction - 1;
		game.sceneEnd();

		return;
	}

	bar->setMarker(350 * game._hero->pivotX() / backgroundWidth(game._scene) + 400, 0);
	bar->tick(0);
	updateScroll(game);
}

// Scene0135_handleMessage (41BFA0): the message 2004 of the parrot
void handleParrotCommand(Game &game, Message *message) {
	switch (message->_z) {
	case 0: {
		AniObject *parrot = aniOf(game, kParrotId);

		game._parrot.start(static_cast<int>(parrot->_z), kParrotId, parrot->pivotX(), parrot->pivotY());

		if (s_state._speechAfter)
			game._parrot.setSpeechList(4, kSpeechAfter, kGateAfter);
		else
			game._parrot.setSpeechList(7, kSpeechBefore, kGateBefore);

		game._parrot.setSpeechFlags(2);
		game._parrot.setRightLimit(2300);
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

// Scene0135_handleMessage (41BFA0): the hero runs out at the left end, the monkeys follow
void leaveLeft(Game &game) {
	Scene *scene = game._scene;
	MessageQueue *queue = copyQueue(scene, 4710, 1);

	setCommandX(queue, 1, g_ngi->_sceneRect.left - 100);
	runQueue(queue);

	queue = copyQueue(scene, 4710, 1);
	setCommandNumber(queue, 0, 7);
	setCommandX(queue, 1, g_ngi->_sceneRect.left - 200);
	setQueueObject(queue, 1671, 1);
	runQueue(queue);
	s_state._monkeysWait = false;
	sendGlobal(game, 0, 1576);
}

// Scene0135_handleMessage (41BFA0): the hero runs out at the right end
void leaveRight(Game &game) {
	Scene *scene = game._scene;

	if (!s_state._monkeysWait || game._hero->pivotX() <= backgroundWidth(scene) / 2) {
		if (s_state._farMonkeyWaits && game._hero->pivotX() > backgroundWidth(scene) - 400) {
			MessageQueue *queue = copyQueue(scene, 4711, 0);

			setCommandX(queue, 0, g_ngi->_sceneRect.right + 100);
			queueOn(aniOf(game, 1671), queue);
			s_state._farMonkeyWaits = false;
		}

		return;
	}

	MessageQueue *queue = copyQueue(scene, 4708, 1);

	setCommandX(queue, 1, g_ngi->_sceneRect.right + 100);
	runQueue(queue);

	queue = copyQueue(scene, 4708, 1);
	setCommandNumber(queue, 0, 7);
	setCommandX(queue, 1, g_ngi->_sceneRect.right + 200);
	setQueueObject(queue, 1671, 1);
	runQueue(queue);
	s_state._monkeysWait = false;
	sendGlobal(game, 0, 1576);
}

// Scene0135_handleMessage (41BFA0): the message 1012
void handleMovementEnd(Game &game, Message *message) {
	if (game._flock.rebounce(message))
		return;

	const int id = static_cast<uint16>(message->_parentId);

	if (id != kHeroId) {
		if (id == kParrotId)
			game._parrot.onMovementEnd(message);

		return;
	}

	Inventory *inventory = game._statusBar->_inventory.get();
	const int movement = message->_z;

	if (movement > 2910) {
		if (movement == 3880 || movement == 3883) {
			inventory->setItemState(19, 0);
			inventory->addItem(19, true);
		}

		return;
	}

	if (movement >= 2909) {
		inventory->setItemState(7, 0);
		inventory->addItem(7, true);

		return;
	}

	if (movement == 319) {
		if (game._exitCode == 1)
			leaveRight(game);
	} else if (movement == 321) {
		if (!game._exitCode && s_state._monkeysWait && game._hero->pivotX() < backgroundWidth(game._scene) / 2)
			leaveLeft(game);
	}
}

// Scene0135_handleMessage (41BFA0)
void handler(Game &game, Message *message) {
	Game::globalHandler(game, message);

	const bool taken = game._statusBar->_inventory->handleMessage(message);

	switch (message->_cmd) {
	case 130:
		game._statusBar->refresh(6, false);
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
		handleTick(game);
		break;

	case 1012:
		handleMovementEnd(game, message);
		break;

	case 2001:
		updateScroll(game);
		break;

	case 2004:
		if (static_cast<uint16>(message->_parentId) == kParrotId)
			handleParrotCommand(game, message);
		break;

	case 2100:
		s_state._inputEnabled = message->_z != 0;

		if (!s_state._inputEnabled)
			game.setWaitCursor();
		break;

	case 2102:
		switch (static_cast<uint16>(message->_parentId)) {
		case 1165:
		case 1167:
		case 1169:
		case 1171:
		case 1228:
			game._flock.startQueue(message);
			break;

		default:
			break;
		}
		break;

	case 2103:
		switch (static_cast<uint16>(message->_parentId)) {
		case 1165:
		case 1167:
		case 1169:
		case 1171:
		case 1228:
			game._flock.goStatics(message);
			break;

		default:
			break;
		}
		break;

	default:
		break;
	}
}

// Scene0135_init (41D060)
void init(Game &game) {
	Scene *scene = game._scene;
	StatusBar *bar = game._statusBar.get();
	Inventory *inventory = bar->_inventory.get();
	State &state = s_state;

	game._hero = takeFromScene(game, kLibraryScene, kHeroId);

	AniObject *parrot = takeFromScene(game, kLibraryScene, kParrotId);

	// crash guard: the original takes the animation without a test
	if (parrot)
		parrot->_shadowsOn = 1;

	AniObject *monkey = takeFromScene(game, kLibraryScene, 1671);

	// crash guard: the original takes the animation without a test
	if (monkey) {
		monkey->_shadowsOn = 0;

		AniObject *copy = scene->aniById(1671, 1);

		if (!copy) {
			copy = new AniObject(monkey);
			scene->enterAni(copy, true);
		}

		copy->_shadowsOn = 0;
	}

	bar->setup(1030, 6, 100, 1821, 1029, 0, 0, 0, 0);
	inventory->setPage(0);
	inventory->resetPage();
	game._handler = handler;

	if (game._exitCode == 1) {
		runQueue(libraryQueue(game, 2756, false));

		if (game._parrotPresent)
			runQueue(libraryQueue(game, 2757, false));
	} else if (!game._exitCode) {
		MessageQueue *queue = libraryQueue(game, 2758, true);
		const int width = backgroundWidth(scene);

		setCommandX(queue, 0, width - 800);
		setCommandX(queue, 1, width + 80);
		runQueue(queue);

		if (game._parrotPresent) {
			queue = libraryQueue(game, 2759, true);
			setCommandX(queue, 0, width + 70);
			runQueue(queue);
		}
	}

	scene->update(0);

	const Common::Point birds[5] = { Common::Point(450, 400), Common::Point(960, 380), Common::Point(1150, 400), Common::Point(1400, 410), Common::Point(1945, 420) };

	game._flock.spawn(5, birds);
	game._flock.spawnArea(randomNumber() % 2 + 3, -10, 0, 2000, 300, true, 10, 256);
	g_ngi->_scrollSpeed = 4;
	state._scrollCount = 0;

	static const int kScrolled[9] = { 1533, 1534, 1535, 2748, 2749, 2750, 2751, 2752, 2753 };

	for (int i = 0; i < 9; i++) {
		PictureObject *picture = scene->pictureById(kScrolled[i], 0);

		// crash guard: the original lists the picture without a test
		if (picture)
			state._scrollList[state._scrollCount++] = picture;
	}

	if (game._sound.list(scene->_sceneId))
		startHouseMusic(game);

	setAmbientMessages(kAmbientMessages, 11);
	state._inputEnabled = false;
	game.setWaitCursor();
	game._scrollLimits.init(scene, true, true);
	game._parrot.setRightLimit(2000);
	game._parrot.setLeftLimit(-200);
	game._parrot.setLeftEdgeFree(1);
	game._parrot.setRightEdgeFree(1);
	game._parrot.setHoverOffset(60);

	if (inventory->itemState(7) == 2)
		state._speechAfter = 0;

	state._heldItem = 0;
	state._monkeysWait = true;
	state._farMonkeyWaits = true;
}

}

void registerScene0135(Game &game) {
	game.registerStage(2, init);
}

} // End of namespace Barmalei2000

} // End of namespace NGI
