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
	kScene = 381,
	kStage = 38,
	kHeroId = 2,
	kLampId = 403,
	kMusicId = 1118,
	kEntryQueue = 425,
	kLampSetupQueue = 421,
	kLampQueue = 422,
	kStartQueue = 423,
	kLever = 382,
	kSwitches = 4,
	kHelpButton = 909,
	kRulesHit = 1329,
	kHintHit = 1332,
	kStageOwlMenu = 55,
	kStageFace = 54,
	kStageNext = 45
};

// word_4FACC0: the animations (and the hits) of the four switches
const uint16 kSwitchId[kSwitches] = { 383, 388, 394, 398 };
// dword_4FACC8, dword_4FACD8, dword_4FACE8: the queues of a switch (set up, on, off)
const int kSetupQueue[kSwitches] = { 409, 412, 415, 418 };
const int kOnQueue[kSwitches] = { 410, 413, 416, 419 };
const int kOffQueue[kSwitches] = { 411, 414, 417, 420 };

struct TowerState {
	// the ticks since a switch was touched (6412)
	int _timer = 0;
	// the switches are in play (6416), the four are on (6424)
	int _active = 0;
	int _solved = 0;
	// the end of the scene counts up to 20 (6428), the hero walks on (6408)
	int _end = 0;
	int _walking = 0;
	// the switches that are on (6440)
	int _on[kSwitches] = {0};
};

TowerState s_state;

// Scene0381_walkTo (42E940)
MessageQueue *walkTo(Game &game, int x, int y) {
	return wayWalk(game, false, 0, x, y, -1, -1);
}

AniObject *lamp(Game &game) {
	return game._scene->aniById(kLampId, 0);
}

PictureObject *lever(Game &game) {
	return game._scene->pictureById(kLever, 0);
}

// Scene0381_toggleSwitch (42EA60)
void toggleSwitch(Game &game, int index) {
	// crash guard: the original takes the switch without a test
	if (index < 0 || index >= kSwitches)
		return;

	int queueId;

	if (!s_state._on[index]) {
		s_state._on[index] = 1;
		queueId = kOnQueue[index];
	} else {
		s_state._on[index] = 0;
		queueId = kOffQueue[index];
	}

	s_state._timer = 0;
	queueOn(game._scene->aniById(kSwitchId[index], 0), copyQueue(game._scene, queueId));
}

void updateCursor(Game &game) {
	const int x = game._mouse.x + g_ngi->_sceneRect.left;
	const int y = game._mouse.y + g_ngi->_sceneRect.top;
	const int id = static_cast<uint16>(game._scene->hitTest(x, y, nullptr));
	bool hand = id == kHelpButton || id == kRulesHit || id == kHintHit;

	if (id == kLever || id == kSwitchId[0] || id == kSwitchId[1] || id == kSwitchId[2] || id == kSwitchId[3])
		hand = s_state._active || s_state._solved;

	game.showCursor(true);
	game.setCursor(hand ? Barmalei::kCursorHand : Barmalei::kCursorPointer);

	if (!s_state._solved && !s_state._active && g_ngi->_sceneRect.left > 100) {
		s_state._active = 1;

		PictureObject *picture = lever(game);

		// crash guard: the original takes the picture without a test
		if (picture)
			picture->setPos(-1000, -1000);

		queueOn(lamp(game), copyQueue(game._scene, kStartQueue));

		for (int i = 0; i < kSwitches; i++) {
			s_state._on[i] = 0;
			s_state._timer = 0;
			queueOn(game._scene->aniById(kSwitchId[i], 0), copyQueue(game._scene, kOffQueue[i]));
		}
	}

	game._frame->scrollUpdate(0, 0);
}

// Scene0381_handleMessage (42DF10): the four switches are on
void checkSolved(Game &game) {
	for (int i = 0; i < kSwitches; i++) {
		if (!s_state._on[i])
			return;
	}

	queueOn(lamp(game), copyQueue(game._scene, kLampQueue));

	PictureObject *picture = lever(game);

	// crash guard: the original takes the picture without a test
	if (picture) {
		picture->setPos(777, 174);
		picture->_z = 90;
	}

	s_state._solved = 1;
	s_state._active = 0;
}

// Scene0381_handleMessage (42DF10): the end of the scene counts up
void stepEnd(Game &game) {
	int end = s_state._end;

	if (end == 2) {
		end = 1;
		s_state._end = 1;

		if (!s_state._walking) {
			s_state._walking = 1;
			runOnObject(game._hero, walkTo(game, 1850, 335));
			end = s_state._end;
		}

		if (game._hero->pivotX() > 1750)
			end = 3;
	} else if (!end) {
		return;
	}

	s_state._end = ++end;

	if (end != 20)
		return;

	Globals &globals = game._globals;

	if (s_state._solved) {
		globals._nextStage = kStageNext;
	} else {
		game.playMovie("Flic1-t5", false, false);
		globals._returnStage = kStage;
		globals._nextStage = kStageFace;
		globals._selector = 13;
		game._loadScreenOverride = 1;
		game._keepMusic = true;
	}

	game._help->removeAll();
	game.sceneEnd();
}

// Scene0381_handleMessage (42DF10): the message 1008
void handleTick(Game &game) {
	game._statusBar->tick(0);

	if (s_state._active && ++s_state._timer == 72) {
		for (int i = 0; i < kSwitches; i++) {
			if (s_state._on[i])
				toggleSwitch(game, i);
		}

		s_state._timer = 0;
	}

	if (!s_state._solved && s_state._active)
		checkSolved(game);

	stepEnd(game);
	updateCursor(game);
}

// Scene0381_handleMessage (42DF10): the click on a switch toggles it and its two neighbours
void clickSwitch(Game &game, int id) {
	int index = -1;

	for (int i = 0; i < kSwitches; i++) {
		if (kSwitchId[i] == id) {
			index = i;
			break;
		}
	}

	toggleSwitch(game, index);
	toggleSwitch(game, index ? index - 1 : 3);
	toggleSwitch(game, index >= 3 ? 0 : index + 1);
}

// Scene0381_handleMessage (42DF10): the message 1001
void handleClick(Game &game, Message *message) {
	const int x = g_ngi->_sceneRect.left + message->_x;
	const int y = g_ngi->_sceneRect.top + message->_y;
	const int id = static_cast<uint16>(game._scene->clickHit(x, y));

	dropHeldAfterClick(game);

	if (s_state._end)
		return;

	if (id > kSwitchId[3]) {
		if (id == kHelpButton || id == kRulesHit || id == kHintHit)
			return;
	} else if (id == kSwitchId[3] || id == kSwitchId[0] || id == kSwitchId[1] || id == kSwitchId[2]) {
		if (s_state._active)
			clickSwitch(game, id);

		return;
	}

	runOnObject(game._hero, walkTo(game, x, y));
}

void handleObjectClick(Game &game, Message *message, bool solved) {
	switch (static_cast<uint16>(message->_parentId)) {
	case kRulesHit:
		showHelpPage(game, 11, 0);
		break;

	case kHintHit:
		showHelpPage(game, 26, 1);
		break;

	case kLever:
		if (solved) {
			PictureObject *picture = lever(game);

			s_state._end = 1;

			// crash guard: the original takes the picture without a test
			if (picture)
				picture->setPos(-1000, 1000);

			game._statusBar->_inventory->addItem(72, true);
		}
		break;

	case kHelpButton:
		if (!solved)
			game._statusBar->_inventory->handleMessage(message);
		break;

	default:
		break;
	}
}

void handler(Game &game, Message *message) {
	Game::globalHandler(game, message);

	const bool solved = s_state._solved;
	bool taken = false;

	if (!solved)
		taken = game._statusBar->_inventory->handleMessage(message);

	switch (message->_cmd) {
	case 130:
		if (!s_state._end) {
			sendGlobal(game, 1173);
			s_state._end = 10;
		}
		break;

	case 1001:
		if (!taken)
			handleClick(game, message);
		break;

	case 1008:
		handleTick(game);
		break;

	case 2001:
		updateCursor(game);
		break;

	case 2100:
		if (!message->_z)
			game.setWaitCursor();
		break;

	case 2103:
		handleObjectClick(game, message, solved);
		break;

	case 111112:
		game._help->removeAll();
		game._globals._nextStage = kStageOwlMenu;
		game._loadScreenOverride = 1;
		game._globals._returnStage = kStage;
		game.sceneEnd();
		break;

	case 111126:
		showHelpPage(game, 11, 0);
		break;

	default:
		break;
	}
}

// Scene0381_init (42EB50)
void init(Game &game) {
	Scene *scene = game._scene;

	scene->reset();
	game._hero = scene->aniById(kHeroId, 0);
	s_state = TowerState();
	game._handler = handler;

	SoundList *list = game._sound.list(867);

	if (list)
		game._sound._lists.push_back(list);

	if (game._sound.list(kScene) && !game._sound._lists.empty())
		game._sound._music = game._sound._lists.back()->byId(kMusicId);

	game._entryQueue = copyQueue(scene, kEntryQueue);

	MessageQueue *run = game._entryQueue ? new MessageQueue(game._entryQueue, 0, 0) : nullptr;
	Command *command = run ? run->getCommandByIndex(0) : nullptr;

	// crash guard: the original takes the command without a test
	if (command) {
		command->_x = 50;
		command->_y = 300;
		command->_z = 80;
	}

	runQueue(run);

	PictureObject *picture = lever(game);

	// crash guard: the original takes the picture without a test
	if (picture) {
		picture->setPos(777, 174);
		picture->_z = 90;
	}

	scene->update(0);
	scene->update(0);

	Inventory *inventory = game._statusBar->_inventory.get();

	inventory->dropHeld(false);
	game._statusBar->setup(261, 1, 100, 261, 261, 0, 0, 0, 0);
	inventory->hideAllIcons();
	inventory->setPage(1);
	inventory->resetPage();
	inventory->setCarryFlag(false);
	inventory->setScrollFlag(true);

	for (int i = 0; i < kSwitches; i++) {
		AniObject *ani = scene->aniById(kSwitchId[i], 0);

		s_state._on[i] = 1;
		queueOn(ani, copyQueue(scene, kSetupQueue[i]));
		queueOn(ani, copyQueue(scene, kOnQueue[i]));
	}

	queueOn(lamp(game), copyQueue(scene, kLampSetupQueue));
	queueOn(lamp(game), copyQueue(scene, kLampQueue));
	game._scrollStep = 10;
	game._frame->init(true);
	game._frame->setMargins(200, 200, 300, 300);
	game._frame->setLocked(false);
}

} // End of anonymous namespace

// Scene0381 (stage 38): the way tower with the switches
void registerScene0381(Game &game) {
	game.registerStage(kStage, init);
}

} // End of namespace Halge

} // End of namespace NGI
