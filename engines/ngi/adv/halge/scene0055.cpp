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
#include "ngi/adv/barmalei/cursor.h"
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/barmalei/picker.h"
#include "ngi/adv/barmalei/scenetools.h"
#include "ngi/adv/halge/help.h"
#include "ngi/adv/halge/inventory.h"
#include "ngi/adv/halge/scenes.h"
#include "ngi/adv/halge/statusbar.h"
#include "ngi/adv/halge/tools.h"
#include "ngi/adv/halge/towertools.h"

namespace NGI {

namespace Halge {

namespace {

enum {
	kScene = 55,
	kStage = 39,
	kHeroId = 2,
	kMosquito = 141,
	kMosquitoMovement = 142,
	kMosquitoCount = 10,
	kMusicId = 1117,
	kGroundY = 335,
	kSwatLeft = 139,
	kSwatRight = 140,
	kStandLeft = 5,
	kStandRight = 12,
	kFirstItem = 16,
	kHelpButton = 909,
	kRulesHit = 1329,
	kHintHit = 1332,
	kStageOwlMenu = 55,
	kStageFace = 54,
	kStageNext = 46
};

struct TowerState {
	// the mosquitoes that fly (6684) and where each of them drifts (6564)
	int _alive[kMosquitoCount] = {0};
	int _driftX[kMosquitoCount] = {0};
	int _driftY[kMosquitoCount] = {0};
	// the mosquitoes that are caught (6668)
	int _caught = 0;
	// the hero may walk (6672), the swatter is down (6732) and the ticks it stays (6680)
	int _walkEnabled = 0;
	int _busy = 0;
	int _swatTimer = 0;
	// the last place of the mouse (6660, 6664)
	int _mouseX = 0;
	int _mouseY = 0;
	// the ticks of the end of the scene (6644), the hero walks on (6476)
	int _endTimer = 0;
	int _leaving = 0;
};

TowerState s_state;

// Scene0055_walkTo (42FEC0)
MessageQueue *walkTo(Game &game, int x, int y) {
	if (!s_state._walkEnabled)
		return nullptr;

	return wayWalk(game, false, 0, x, y, -1, -1);
}

AniObject *mosquito(Game &game, int index) {
	return game._scene->aniById(kMosquito, index);
}

// Scene0055_killMosquito (430360)
void killMosquito(Game &game, int index) {
	s_state._alive[index] = 0;

	AniObject *ani = mosquito(game, index);

	// crash guard: the original takes the animation without a test
	if (ani) {
		Ani::hide(ani);
		ani->setPos(-100, -100);
	}

	Inventory *inventory = game._statusBar->_inventory.get();

	inventory->hideAllIcons();
	inventory->setPage(1);
	inventory->resetPage();
	s_state._caught++;

	if (s_state._caught == 10)
		s_state._endTimer = 1;

	inventory->addItem(s_state._caught + kFirstItem - 1, true);
}

// Scene0055_spawnSwarm (430200)
void spawnSwarm(Game &game) {
	Scene *scene = game._scene;

	for (int i = 0; i < kMosquitoCount; i++) {
		AniObject *ani;

		s_state._alive[i] = 1;

		if (i) {
			AniObject *source = mosquito(game, 0);

			// crash guard: the original copies the animation without a test
			if (!source)
				break;

			ani = new AniObject(source);
			scene->enterAni(ani, true);
		} else {
			ani = mosquito(game, 0);

			// crash guard: the original takes the animation without a test
			if (!ani)
				break;
		}

		const int y = randomNumber() % 251 + 50;
		const int x = randomNumber() % 101 + i * 100 + 50;

		s_state._driftX[i] = 0;
		s_state._driftY[i] = 0;
		ani->setPos(x, y);
		ani->_z = 150;
		// the place of the movement is not used: the movement -1 only sets the flag
		Ani::setStaticsAt(ani, kMosquitoMovement, 0, -1, i);
		Ani::startAnimEx(ani, kMosquitoMovement, i);
	}
}

void removeMosquitoes(Game &game) {
	for (int i = 1; i < kMosquitoCount; i++) {
		AniObject *ani = mosquito(game, i);

		// crash guard: the original takes the animation without a test
		if (ani)
			game._scene->removeAni(ani);
	}
}

// Scene0055_handleMessage (42F3C0): the mosquitoes that fly about
void flyMosquitoes(Game &game) {
	for (int i = 0; i < kMosquitoCount; i++) {
		if (!s_state._alive[i])
			continue;

		AniObject *ani = mosquito(game, i);

		if (!ani)
			continue;

		const int x = ani->pivotX() + randomNumber() % 11 - 5;
		const int y = ani->pivotY() + randomNumber() % 11 - 5;

		if (!(randomNumber() % 30)) {
			s_state._driftY[i] = randomNumber() % 11 - 5;
			s_state._driftX[i] = randomNumber() % 11 - 5;
		}

		const int newX = x + s_state._driftX[i];
		const int newY = y + s_state._driftY[i];

		if (newX < 50 && s_state._driftX[i] < 0)
			s_state._driftX[i] = -s_state._driftX[i];

		if (newY < 50 && s_state._driftY[i] < 0)
			s_state._driftY[i] = -s_state._driftY[i];

		if (newX > 1720 && s_state._driftX[i] > 0)
			s_state._driftX[i] = -s_state._driftX[i];

		if (newY > 300 && s_state._driftY[i] > 0)
			s_state._driftY[i] = -s_state._driftY[i];

		ani->setPos(newX, newY);
	}
}

void updateCursor(Game &game) {
	game._frame->scrollUpdate(0, 0);

	const int x = game._mouse.x + g_ngi->_sceneRect.left;
	const int y = game._mouse.y + g_ngi->_sceneRect.top;
	const int id = static_cast<uint16>(game._scene->hitTest(x, y, nullptr));
	const bool hand = id == kRulesHit || id == kHintHit || id == kMosquito || id == kHelpButton;

	game.showCursor(true);
	game.setCursor(hand ? Barmalei::kCursorHand : Barmalei::kCursorPointer);
}

// Scene0055_handleMessage (42F3C0): the scene ends, 20 ticks after the last mosquito or the clock
void finish(Game &game) {
	Globals &globals = game._globals;

	if (s_state._caught == 10) {
		globals._nextStage = kStageNext;
	} else {
		game.playMovie("Flic1-t6", false, false);
		globals._returnStage = kStage;
		globals._nextStage = kStageFace;
		globals._selector = 13;
		game._loadScreenOverride = 1;
		game._keepMusic = true;
	}

	removeMosquitoes(game);
	game._help->removeAll();
	game.sceneEnd();
}

// Scene0055_handleMessage (42F3C0): the message 1008
void handleTick(Game &game) {
	game._statusBar->tick(0);

	if (s_state._busy) {
		if (s_state._swatTimer)
			s_state._swatTimer--;
		else
			s_state._busy = 0;
	}

	if (s_state._endTimer)
		s_state._endTimer++;

	if (s_state._endTimer == 12) {
		s_state._endTimer = 11;

		if (!s_state._leaving) {
			s_state._leaving = 1;
			game._hero->setPos(game._hero->pivotX(), kGroundY);

			MessageQueue *queue = walkTo(game, 2000, kGroundY);

			s_state._walkEnabled = 0;
			runOnObject(game._hero, queue);
		}

		if (game._hero->pivotX() > 1700)
			s_state._endTimer = 13;
	}

	if (s_state._endTimer == 20)
		finish(game);

	flyMosquitoes(game);
	updateCursor(game);
}

// Scene0055_handleMessage (42F3C0): the click swats the mosquito that is near the mouse
void swat(Game &game) {
	if (s_state._busy)
		return;

	int found = -1;

	for (int i = 0; i < kMosquitoCount; i++) {
		if (!s_state._alive[i])
			continue;

		AniObject *ani = mosquito(game, i);

		if (!ani)
			continue;

		const int dy = ani->pivotY() - s_state._mouseY;
		const int dx = ani->pivotX() - s_state._mouseX;

		if (dy * dy + dx * dx < 625) {
			found = i;
			break;
		}
	}

	if (found < 0)
		return;

	const int caught = s_state._caught;
	AniObject *boy = game._hero;
	AniObject *target = mosquito(game, found);
	const int boyX = boy->pivotX();
	int offset;

	s_state._busy = 1;
	s_state._swatTimer = 13;
	Ani::queueMessageQueue(boy, nullptr);
	Ani::stopAnim(boy);
	Ani::stopAnimPlain(boy);

	if (boyX >= target->pivotX()) {
		Ani::setStaticsAt(boy, boyX, kGroundY, kStandRight, 0);
		Ani::startAnim(boy, kSwatRight, 0);
		offset = -202;
	} else {
		Ani::setStaticsAt(boy, boyX, kGroundY, kStandLeft, 0);
		Ani::startAnim(boy, kSwatLeft, 0);
		offset = 202;
	}

	for (int i = 0; i < kMosquitoCount; i++) {
		if (!s_state._alive[i])
			continue;

		AniObject *ani = mosquito(game, i);

		// crash guard: the original takes the animation without a test
		if (!ani)
			continue;

		const int dy = boy->pivotY() - 155 - ani->pivotY();
		const int dx = offset + boy->pivotX() - ani->pivotX();

		if (dy * dy + dx * dx < 1600)
			killMosquito(game, i);
	}

	if (caught == s_state._caught)
		sendGlobal(game, 479);
}

// Scene0055_handleMessage (42F3C0): the message 1001
void handleClick(Game &game, Message *message, bool taken) {
	const int x = g_ngi->_sceneRect.left + message->_x;
	const int y = g_ngi->_sceneRect.top + message->_y;

	game._scene->clickHit(x, y);
	swat(game);

	if (taken)
		return;

	dropHeldAfterClick(game);

	// the original compares the low word of the message pointer with the ids of the help hits
	if (s_state._walkEnabled && !s_state._busy)
		runOnObject(game._hero, walkTo(game, s_state._mouseX, s_state._mouseY));
}

void handleObjectClick(Game &game, Message *message) {
	switch (static_cast<uint16>(message->_parentId)) {
	case kRulesHit:
		showHelpPage(game, 13, 0);
		break;

	case kHintHit:
		showHelpPage(game, 28, 1);
		break;

	default:
		break;
	}
}

void handler(Game &game, Message *message) {
	Game::globalHandler(game, message);

	bool taken = false;

	// the item pictures of the strip (144, 146 to 154) do not go to the strip
	if (message->_cmd != 2103) {
		taken = game._statusBar->_inventory->handleMessage(message);
	} else {
		const int id = static_cast<uint16>(message->_parentId);

		if (id != 144 && (id < 146 || id > 154))
			taken = game._statusBar->_inventory->handleMessage(message);
	}

	switch (message->_cmd) {
	case 130:
		if (!s_state._endTimer) {
			sendGlobal(game, 1173);
			s_state._endTimer = 13;
		}
		break;

	case 1001:
		handleClick(game, message, taken);
		break;

	case 1006:
		s_state._mouseX = message->_x + g_ngi->_sceneRect.left;
		s_state._mouseY = message->_y + g_ngi->_sceneRect.top;
		break;

	case 1008:
		handleTick(game);
		break;

	case 2001:
		updateCursor(game);
		break;

	case 2103:
		handleObjectClick(game, message);
		break;

	case 111112:
		removeMosquitoes(game);
		game._help->removeAll();
		game._globals._nextStage = kStageOwlMenu;
		game._loadScreenOverride = 1;
		game._globals._returnStage = kStage;
		game.sceneEnd();
		break;

	case 111126:
		showHelpPage(game, 13, 0);
		break;

	default:
		break;
	}
}

// Scene0055_init (430010)
void init(Game &game) {
	Scene *scene = game._scene;

	scene->reset();
	game._hero = scene->aniById(kHeroId, 0);
	game._handler = handler;
	s_state = TowerState();

	SoundList *list = game._sound.list(867);

	if (list)
		game._sound._lists.push_back(list);

	if (game._sound.list(kScene) && !game._sound._lists.empty())
		game._sound._music = game._sound._lists.back()->byId(kMusicId);

	Ani::setStaticsAt(game._hero, -75, kGroundY, 8, 0);
	game._hero->_z = 100;
	s_state._walkEnabled = 1;
	runOnObject(game._hero, walkTo(game, 100, kGroundY));
	scene->update(0);

	Inventory *inventory = game._statusBar->_inventory.get();

	game._statusBar->setup(261, 1, 200, 261, 261, 0, 0, 0, 0);
	inventory->hideAllIcons();
	inventory->setCarryFlag(false);
	inventory->setPage(1);
	inventory->resetPage();
	spawnSwarm(game);
	game._scrollStep = 8;
	game._frame->init(true);
	game._frame->setMargins(200, 200, 300, 300);
	game._frame->setLocked(false);
}

} // End of anonymous namespace

// Scene0055 (stage 39): the way tower with the mosquitoes
void registerScene0055(Game &game) {
	game.registerStage(kStage, init);
}

} // End of namespace Halge

} // End of namespace NGI
