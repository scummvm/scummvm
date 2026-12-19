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
	kFloaterId = 2878,
	kFloaterCount = 3
};

// dword_4CE674: the icons of the bar by the level
const int kIcons[4] = { 0, 10, 8, 6 };
// unk_4CE688, dword_4F0D10: the pictures that drift past and where they start
const uint16 kFloaterPictures[kFloaterCount] = { 2839, 2840, 2841 };
const int kFloaterPlaces[kFloaterCount][2] = { { 534, 201 }, { 1071, 183 }, { 856, 150 } };
// dword_4F0CE0, dword_4F0CF0: where the boy leaves at the top, the exit codes (4E2ED4, 4E2ED8)
const int kZonesBoth[4] = { 239, 469, -1178, -948 };
const int kZonesLeft[2] = { -1178, -948 };
const int kCodesLeft[1] = { 1 };
const int kCodesBoth[2] = { 2, 4 };

struct State {
	/** dword_4F0CD4: the exit code of the scene that comes before the sea (the map gives 3) */
	int _returnExit = 0;
	/** dword_4E2ED0: the places of the exit, dword_4F0CD8 where they are, dword_4F0CAC their codes */
	int _zoneCount = 1;
	const int *_zones = nullptr;
	const int *_codes = nullptr;
	/** dword_4F0CB0: the way in, 1 from the left, 2 from the right */
	int _side = 0;
	/** dword_4F0CA8: the boy follows the cursor */
	int _cursorFollow = 0;
	/** word_4F0CD0: the item that was held at the click */
	int _heldItem = 0;
	/** unk_4F0CF8: the pictures that drift past */
	PictureObject *_floaters[kFloaterCount] = {};
};

State s_state;

// Scene2835_scrollFloater (454760): a picture that left the view comes in again on the other side
void scrollFloater(Game &game, PictureObject *picture, int span) {
	const Common::Rect &view = g_ngi->_sceneRect;
	const int dx = static_cast<int>(game._scene->_x);
	const int x = picture->pivotX();
	const int y = picture->pivotY();
	const int width = picture->getFullSize().x;

	if (dx > 0 && x + width < view.left) {
		const int newX = x + span;

		if (newX < view.left - width || newX > view.right)
			picture->setPos(newX, y);
	} else if (dx < 0 && x > view.right) {
		const int newX = x - span;

		if (newX < view.left - width || newX > view.right)
			picture->setPos(newX, y);
	}
}

// Scene2835_handleMessage (453EA0): the message 1001
void handleClick(Game &game, bool taken) {
	if (taken)
		return;

	s_state._heldItem = heldItemId(game);

	if (s_state._heldItem) {
		game._statusBar->_inventory->dropHeld(false);
		s_state._heldItem = 0;
	}

	Sea::onClick(game);
}

// Scene2835_handleMessage (453EA0): the boy leaves at the top
void checkExits(Game &game) {
	AniObject *boy = game._hero;
	const int x = boy->pivotX();

	if (boy->pivotY() >= 50)
		return;

	for (int i = 0; i < s_state._zoneCount; i++) {
		if (x > s_state._zones[2 * i] && x < s_state._zones[2 * i + 1]) {
			game._exitCode = s_state._codes[i];
			game._scene->_x = 0;
			game.sceneEnd();

			return;
		}
	}
}

// Scene2835_handleMessage (453EA0): the cursor over an exit
bool exitCursor(Game &game) {
	AniObject *boy = game._hero;
	const Common::Rect &view = g_ngi->_sceneRect;
	const int x = boy->pivotX();
	const bool flipped = (boy->_flags & 8) != 0;

	for (int i = 0; i < s_state._zoneCount; i++) {
		const int zoneLeft = s_state._zones[2 * i];
		const int zoneRight = s_state._zones[2 * i + 1];
		const bool inside = flipped ? (x > zoneLeft + 70 && x < zoneRight) : (x > zoneLeft && x < zoneRight - 70);

		if (!inside)
			continue;

		const Common::Point mouse = Sea::cursorPosition(game);
		const int cursorX = view.left + mouse.x;

		if (view.top + mouse.y < 120 && cursorX > zoneLeft - 50 && cursorX < zoneRight + 50)
			game.setCursor(kCursorUp);

		return true;
	}

	return false;
}

// Scene2835_handleMessage (453EA0): the messages 1008 and 2001, the world moves
void updateWorld(Game &game) {
	if (Sea::state()._paused)
		return;

	Sea::scrollByBoyState(game);
	Sea::updateCreatures(game);

	if (game._hero->pivotY() > 150)
		Sea::tickBar(game);
}

// Scene2835_handleMessage (453EA0): the message 1008
void handleTick(Game &game) {
	Sea::State &s = Sea::state();
	Scene *scene = game._scene;
	AniObject *boy = game._hero;
	const Common::Rect &view = g_ngi->_sceneRect;

	Sea::updateScroll(game, (boy->_flags & 8) != 0);

	// GetCursor is never empty here
	if (s_state._cursorFollow && game._active && !game._menu) {
		const Common::Point mouse = Sea::cursorPosition(game);
		const int id = static_cast<uint16>(scene->hitTest(view.left + mouse.x, view.top + mouse.y - 40, nullptr));

		if (id == 1994 || id == 2881)
			game.setCursor(kCursorHand);
		else
			Sea::followCursor(game);
	}

	for (int i = 0; i < kFloaterCount; i++) {
		// crash guard: the original takes the picture without a test
		if (s_state._floaters[i])
			scrollFloater(game, s_state._floaters[i], 2834);
	}

	const int x = boy->pivotX();

	checkExits(game);
	s._atExit = exitCursor(game) ? 1 : 0;

	if (s_state._side == 1 && x > s._viewMax + 50) {
		if (boy->currMovement() && movementIdOf(boy) != 3) {
			game._exitCode = 0;
			game.sceneEnd();
		}
	}

	if (s_state._cursorFollow && s._atExit && boy->pivotY() < 200) {
		const int movement = movementIdOf(boy);

		if (movement == 861 || movement == 862) {
			s_state._cursorFollow = 0;
			Ani::setStepMove(boy, 0, 0, 0, -6);
		}
	}

	Sea::checkFloaterPickup(game, kFloaterId);
}

// Scene2835_handleMessage (453EA0): the message 1012
void handleMovementEnd(Game &game, Message *message) {
	switch (static_cast<uint16>(message->_parentId)) {
	case 843:
		if (!Sea::state()._paused)
			Sea::onBoyMovementEnd(game, message);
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

// Scene2835_handleMessage (453EA0)
void handler(Game &game, Message *message) {
	Game::globalHandler(game, message);

	const bool taken = game._statusBar->_inventory->handleMessage(message);

	switch (message->_cmd) {
	case 130:
		if (message->_z == 2) {
			Sea::resumeSound(game);
			game._exitCode = 3;
			game.sceneEnd();
		}
		break;

	case 1001:
		handleClick(game, taken);
		break;

	case 1008:
		handleTick(game);
		updateWorld(game);
		break;

	case 1012:
		handleMovementEnd(game, message);
		break;

	case 2001:
		updateWorld(game);
		break;

	case 2004:
		if (message->_z == 17) {
			Ani::setStepMove(game._hero, 0, 0, 0, 0);
			postMessage(game, kBoyId, 1012, 0, 0, 21);
			s_state._cursorFollow = 1;
		}
		break;

	case 2102:
		if (static_cast<uint16>(message->_parentId) == 900)
			Sea::spawnCreature(game, message);
		else if (static_cast<uint16>(message->_parentId) == kFloaterId)
			Sea::startFloater(game, kFloaterId);
		break;

	case 2103:
		if (static_cast<uint16>(message->_parentId) == 151)
			postMessage(game, 0, 2000);
		break;

	default:
		break;
	}
}

// Scene2835_init (454880)
void init(Game &game) {
	Sea::State &s = Sea::state();
	Scene *scene = game._scene;
	Scene *sea = game.sceneById(842);
	StatusBar *bar = game._statusBar.get();
	Inventory *inventory = bar->_inventory.get();

	game._hero = scene->aniById(kBoyId, 0);

	// crash guard: the original takes the animation without a test
	if (!game._hero && sea) {
		game._hero = sea->aniById(kBoyId, 0);

		if (game._hero)
			scene->enterAni(game._hero, true);
	}

	static const uint16 kTaken[3] = { 1994, 900, 916 };

	for (int i = 0; i < 3; i++)
		takeFromScene(game, 842, kTaken[i]);

	game._faList = const_cast<Fa *>(sceneFa(game));
	addFaAnis(game, sceneFa(game));
	scene->reset();
	game._handler = handler;
	s._viewMin = -1414;
	s._viewMax = 1417;

	PictureObject *picture = scene->pictureById(4546, 0);

	// crash guard: the original takes the picture without a test
	if (picture)
		picture->setPos(picture->pivotX() + s._viewMin, picture->pivotY());

	bar->setup(2080, kIcons[game._difficulty], 29, 2097, 2097, 0, 0, 0, 0);
	inventory->setPage(1);
	inventory->resetPage();
	setObjectFlags(scene->_pictureObjects[0], true, false);

	picture = scene->pictureById(2836, 0);

	// crash guard: the original takes the picture without a test
	if (picture) {
		setObjectFlags(picture, true, false);
		setObjectFlags2(picture, true, false);
	}

	int exitCode = game._exitCode;

	if (exitCode == 3) {
		exitCode = s_state._returnExit;
		game._exitCode = exitCode;
	} else {
		s_state._returnExit = exitCode;
	}

	switch (exitCode) {
	case 0:
	case 1:
		game._entryQueue = copyQueue(scene, exitCode == 0 ? 2867 : 2842);
		s_state._zoneCount = 1;
		s_state._zones = kZonesLeft;
		s_state._codes = kCodesLeft;
		s_state._side = 1;
		break;

	case 2:
	case 4:
		game._entryQueue = copyQueue(scene, exitCode == 2 ? 2868 : 2869);
		s_state._zoneCount = 2;
		s_state._zones = kZonesBoth;
		s_state._codes = kCodesBoth;
		s_state._side = 2;
		break;

	default:
		break;
	}

	// crash guard: the original copies the queue without a test
	if (game._entryQueue)
		runQueue(new MessageQueue(game._entryQueue, 0, 0));

	scene->update(0);
	scene->update(0);

	// crash guard: the original takes the animation without a test
	AniObject *flower = scene->aniById(2881, 0);

	if (flower) {
		if (inventory->itemState(4))
			Ani::hide(flower);
		else
			Ani::startAnimEx(flower, 866, 0);
	}

	if (inventory->itemState(5)) {
		AniObject *ani = scene->aniById(1994, 0);

		// crash guard: the original takes the animation without a test
		if (ani)
			Ani::hide(ani);
	}

	if (game._exitCode == 1)
		Ani::setStepMove(game._hero, 0, 0, -8, 0);

	if (s_state._side == 1)
		Sea::setCreatureLimits(game, 320, -1183, 0, 1);
	else
		Sea::setCreatureLimits(game, 320, -1183, 1200, 2);

	game.addTimedCommand(new Message(900, 2102, 0, 0, 0, 1, 0, 0, 0), 50, 1008, false, 0)->startAt(-1);
	game.addTimedCommand(new Message(kFloaterId, 2102, 0, 0, 0, 1, 0, 0, 0), 40, 1008, false, 0)->startAt(-1);

	for (int i = 0; i < kFloaterCount; i++) {
		s_state._floaters[i] = scene->pictureById(kFloaterPictures[i], 0);

		// crash guard: the original takes the picture without a test
		if (!s_state._floaters[i])
			continue;

		if (randomNumber() % 2)
			s_state._floaters[i]->setPos(kFloaterPlaces[i][0] - 1417, kFloaterPlaces[i][1]);
		else
			s_state._floaters[i]->setPos(kFloaterPlaces[i][0], kFloaterPlaces[i][1]);
	}

	s_state._heldItem = 0;
	Sea::resetFlags(game);
	s._leftMargin = 200;
	s._slope = 0;

	if (s_state._side == 2)
		s._rightMargin = 200;
	else
		s._rightMargin = -200;

	s_state._cursorFollow = game._exitCode != 1;
	g_ngi->_scrollSpeed = 2;
	s._atExit = 0;

	if (game._sound.list(scene->_sceneId))
		game._sound._music = sceneSound(game, scene, 4765);
}

} // End of anonymous namespace

void registerScene2835(Game &game) {
	game.registerStage(6, init);
}

} // End of namespace Barmalei2000

} // End of namespace NGI
