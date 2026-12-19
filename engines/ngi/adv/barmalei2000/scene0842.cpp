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
#include "ngi/messages.h"
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/barmalei/picker.h"
#include "ngi/adv/barmalei/scenetools.h"
#include "ngi/adv/barmalei2000/inventory.h"
#include "ngi/adv/barmalei2000/scenes.h"
#include "ngi/adv/barmalei2000/sea.h"
#include "ngi/adv/barmalei2000/stagetools.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {

namespace Barmalei2000 {

namespace {

enum {
	kBoyId = 843,
	kSharkId = 14,
	kCrabId = 923,
	kFloaterId = 2852,
	kMarkerId = 3236
};

// dword_4CD984: the icons of the bar by the level, dword_4CD994: the time between two bites
const int kIcons[4] = { 0, 6, 5, 4 };
const int kCrabTime[4] = { 0, 25, 15, 15 };

// Scene0842_handleMessage (4301F0): the message 1001
void handleClick(Game &game, bool taken) {
	Sea::State &s = Sea::state();
	AniObject *boy = game._hero;

	if (taken)
		return;

	s._heldItem = heldItemId(game);

	const int x = boy->pivotX();
	const bool flipped = (boy->_flags & 8) != 0;

	if (s._boyFree || s._waitStatics) {
		if (x <= 3335 || x >= 3435 || flipped) {
			if (x > 3620 && x < 3720 && flipped)
				Sea::teleportBoy(game, true);
			else
				Sea::onClick(game);
		} else {
			Sea::teleportBoy(game, false);
		}
	}

	if (s._heldItem) {
		game._statusBar->_inventory->dropHeld(false);
		s._heldItem = 0;
	}
}

// Scene0842_handleMessage (4301F0): the message 1008, the boy leaves the sea
void checkExits(Game &game) {
	Sea::State &s = Sea::state();
	AniObject *boy = game._hero;
	const Common::Rect &view = g_ngi->_sceneRect;
	const int x = boy->pivotX();
	const int y = boy->pivotY();
	Movement *movement = boy->currMovement();

	if ((x < s._viewMin + 250 && y < -70) || x < s._viewMin - 50) {
		if (movement && (movement->_id & 0xFFFF) != 849) {
			game._exitCode = 0;
			game.sceneEnd();

			return;
		}
	}

	if (!(((x <= s._viewMax - 250 || y >= -70) && x <= s._viewMax + 50) || !movement || (movement->_id & 0xFFFF) == 21))
		return;

	if (y >= -70)
		return;

	const int id = movement ? (movement->_id & 0xFFFF) : staticsIdOf(boy);

	if (id == 16571 || id == 3239 || (id >= 186 && id <= 187)) {
		game._exitCode = 3;
		game.sceneEnd();

		return;
	}

	PictureObject *marker = game._scene->pictureById(kMarkerId, 0);

	// crash guard: the original takes the picture without a test
	if (marker && view.right >= marker->pivotX()) {
		game.setCursorPos(Sea::cursorPosition(game).x, 200);
	} else {
		Sea::leaveToMap(game, 0);
	}
}

// Scene0842_handleMessage (4301F0): the message 1008, the cursor and the crab
void followAndCrab(Game &game) {
	Sea::State &s = Sea::state();
	Scene *scene = game._scene;
	const Common::Rect &view = g_ngi->_sceneRect;
	AniObject *source = game._hero;

	if (s._eaten) {
		AniObject *shark = scene->aniById(kSharkId, 0);

		// crash guard: the original takes the animation without a test
		if (shark)
			source = shark;
	}

	Sea::updateScroll(game, (source->_flags & 8) != 0);

	// GetCursor is never empty here
	if (!s._inZone && game._active && !game._menu) {
		const Common::Point mouse = Sea::cursorPosition(game);
		const int x = view.left + mouse.x;
		const int y = view.top + mouse.y - 40;

		if (static_cast<uint16>(scene->hitTest(x, y, nullptr)) == 4648)
			game.setCursor(kCursorHand);
		else
			Sea::followCursor(game);
	}

	Sea::updateScrollStep(game);

	AniObject *crab = scene->aniById(kCrabId, 0);

	// crash guard: the original takes the animation without a test
	if (crab && game._hero->pivotX() > 800) {
		const int distance = game._hero->pivotX() - crab->pivotX();

		Sea::crabStep(game, crab);

		if (s._crabDelay > 0) {
			s._crabDelay--;
		} else {
			Ani::queueMessageQueue(crab, copyQueue(scene, distance >= 0 ? 2079 : 2078));
			s._crabDelay = kCrabTime[game._difficulty];
		}
	}

	Sea::checkFloaterPickup(game, kFloaterId);
}

// Scene0842_handleMessage (4301F0): the messages 1008 and 2001, the world moves
void updateWorld(Game &game) {
	if (Sea::state()._paused)
		return;

	Sea::testBoyZone(game);
	Sea::updateCreatures(game);
	Sea::updateMines(game);
	Sea::scrollLayers(game, true);

	PictureObject *marker = game._scene->pictureById(kMarkerId, 0);

	// crash guard: the original takes the picture without a test
	if (marker && g_ngi->_sceneRect.right < marker->pivotX() - 250)
		Sea::tickBar(game);
}

// Scene0842_handleMessage (4301F0): the message 1008
void handleTick(Game &game) {
	Sea::State &s = Sea::state();

	if (s._paused)
		return;

	if (!s._eaten)
		checkExits(game);

	if (!s._paused)
		followAndCrab(game);

	updateWorld(game);
}

// Scene0842_handleMessage (4301F0): the crab ends a movement
void crabMovementEnd(Game &game, Message *message) {
	Sea::State &s = Sea::state();
	AniObject *boy = game._hero;
	AniObject *crab = aniOf(game, kCrabId, message->_param);

	// crash guard: the original takes the animation without a test
	if (!crab)
		return;

	switch (message->_z) {
	case 866:
		Ani::queueMessageQueue(crab, nullptr);

		if (crab->pivotX() <= boy->pivotX() + 170)
			Ani::startAnim(crab, 926, 0);
		else
			Ani::startAnim(crab, 866, 0);
		break;

	case 925:
		Ani::queueMessageQueue(crab, nullptr);

		if (crab->pivotX() >= boy->pivotX() - 170)
			Ani::startAnim(crab, 927, 0);
		else
			Ani::startAnim(crab, 925, 0);
		break;

	case 926:
		if (!(game._progressFlags & 0x80))
			s._crabDelay = 0;
		else
			Ani::startAnim(crab, 1, 0);
		break;

	case 927:
		if (!(game._progressFlags & 0x80))
			s._crabDelay = 0;
		else
			Ani::startAnim(crab, 928, 0);
		break;

	case 928:
	case 1:
		s._crabDelay = 0;
		break;

	default:
		break;
	}
}

// Scene0842_handleMessage (4301F0): the message 1012
void handleMovementEnd(Game &game, Message *message) {
	Sea::State &s = Sea::state();

	switch (static_cast<uint16>(message->_parentId)) {
	case kBoyId:
		if (!s._paused)
			Sea::onBoyMovementEnd(game, message);
		break;

	case kSharkId:
		Sea::onSharkMovementEnd(game, message, static_cast<int>(game._hero->_z) < 180);
		break;

	case kCrabId:
		crabMovementEnd(game, message);
		break;

	case 900:
	case 906:
	case 909:
	case 916:
	case 917:
	case 2083:
	case 2084:
		Sea::onCreatureMove(game, message);
		break;

	default:
		break;
	}
}

// Scene0842_handleMessage (4301F0)
void handler(Game &game, Message *message) {
	Sea::State &s = Sea::state();

	Game::globalHandler(game, message);

	const bool taken = game._statusBar->_inventory->handleMessage(message);

	switch (message->_cmd) {
	case 130:
		if (message->_z == 2) {
			Sea::setNoRise(1);
			Sea::resumeSound(game);
		}
		break;

	case 284:
		if (static_cast<uint16>(message->_parentId) == kBoyId) {
			AniObject *ani = game._scene->aniById(1994, 0);

			// crash guard: the original takes the animation without a test
			if (ani)
				Ani::hide(ani);
		}
		break;

	case 1001:
		handleClick(game, taken);
		break;

	case 1008:
		handleTick(game);
		break;

	case 1012:
		handleMovementEnd(game, message);
		break;

	case 2001:
		updateWorld(game);
		break;

	case 2004:
		if (message->_z == 10) {
			Sea::returnFromMap(game, kIcons[game._difficulty], 842);
		} else if (message->_z == 17) {
			postMessage(game, kBoyId, 1012, 0, 0, 849);
			Ani::setStepMove(game._hero, 0, 0, 8, 0);
		}
		break;

	case 2102:
		if (static_cast<uint16>(message->_parentId) == 900) {
			if (!s._paused)
				Sea::spawnCreature(game, message);
		} else if (static_cast<uint16>(message->_parentId) == kFloaterId && !s._paused) {
			Sea::startFloater(game, kFloaterId);
		}
		break;

	case 2103:
		if (static_cast<uint16>(message->_parentId) == 151)
			postMessage(game, 0, 2000);
		break;

	default:
		break;
	}
}

// Scene0842_init (430FD0)
void init(Game &game) {
	Sea::State &s = Sea::state();
	Scene *scene = game._scene;
	StatusBar *bar = game._statusBar.get();
	Inventory *inventory = bar->_inventory.get();

	game._hero = scene->aniById(kBoyId, 0);
	game._hero->setPos(10, 10);
	game._handler = handler;

	game._scene = game.sceneById(702);
	game._scene->reset();
	g_ngi->_sceneRect.translate(0, 240);
	runQueue(copyQueue(game._scene, 1977));
	Sea::updateMapPictures(game, false);
	game._scene = scene;
	game._status = game.sceneById(965);

	for (int i = 0; i < 3; i++) {
		PictureObject *picture = scene->pictureById(i + 24, 0);

		// crash guard: the original takes the picture without a test
		if (picture)
			picture->setPos(-1000, 0);
	}

	s._viewMin = 0;
	s._viewMax = (game._progressFlags & 0x80) ? 4300 : 2000;

	if (game._exitCode == 0)
		game._entryQueue = copyQueue(scene, 2846);
	else if (game._exitCode == 1 || game._exitCode == 4)
		game._entryQueue = copyQueue(scene, 874);

	if (!(game._progressFlags & 0x80)) {
		// crash guard: the original takes the command of the queue without a test
		if (game._entryQueue && game._entryQueue->getCommandByIndex(2))
			setCommandX(game._entryQueue, 2, 1500);
	} else {
		inventory->setItemState(19, 2);
		inventory->setItemState(5, 2);
		inventory->setItemState(20, 2);
		inventory->setItemState(21, 2);
	}

	bar->setup(2080, kIcons[game._difficulty], 100, 2097, 2097, 0, 0, 0, 0);
	inventory->setPage(1);
	inventory->resetPage();
	setObjectFlags(scene->_pictureObjects[0], true, false);

	// crash guard: the original copies the queue without a test
	if (game._entryQueue)
		runQueue(new MessageQueue(game._entryQueue, 0, 0));

	scene->update(0);
	scene->update(0);
	Sea::buildScenery(game, true, true);

	if (game._exitCode == 0)
		s._inZone = 1;
	else if (game._exitCode == 1 || game._exitCode == 4)
		s._inZone = 0;

	Sea::setCreatureLimits(game, 430, 0, 0, 1);
	game.addTimedCommand(new Message(900, 2102, 0, 0, 0, 1, 0, 0, 0), 40, 1008, false, 0)->startAt(-1);
	game.addTimedCommand(new Message(kFloaterId, 2102, 0, 0, 0, 1, 0, 0, 0), 40, 1008, false, 0)->startAt(-1);

	static const uint16 kMovements[4] = { 2042, 2043, 2049, 2050 };

	for (int i = 0; i < 4; i++)
		game._hero->getMovement(kMovements[i])->_link = 0;

	s._heldItem = 0;

	if (game._sound.list(scene->_sceneId)) {
		if (!(game._progressFlags & 0x80))
			game._sound._music = sceneSound(game, game.sceneById(183), 4764);
		else
			game._sound._music = sceneSound(game, scene, 4763);
	}
}

} // End of anonymous namespace

void registerScene0842(Game &game) {
	game.registerStage(4, init);
}

} // End of namespace Barmalei2000

} // End of namespace NGI
