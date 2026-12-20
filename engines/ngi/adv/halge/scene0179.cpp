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
	kScene = 179,
	kStage = 40,
	kHeroId = 2,
	kControlId = 186,
	kMusicId = 1118,
	kEntryQueue = 201,
	kControlSetupQueue = 578,
	kControlQueue = 572,
	kLamps = 5,
	kPicks = 3,
	kFirstPick = 190,
	kLastItemPick = 193,
	kLastItem = 81,
	kHelpButton = 909,
	kRulesHit = 1329,
	kHintHit = 1332,
	kStageOwlMenu = 55,
	kStageFace = 54,
	kStageNext = 47
};

// word_4FAD3C: the animations (and the hits) of the five lamps
const uint16 kLampId[kLamps] = { 383, 388, 394, 398, 181 };
// dword_4FAD48, dword_4FAD5C, dword_4FAD70: the queues of a lamp (set up, on, off)
const int kSetupQueue[kLamps] = { 199, 200, 563, 564, 198 };
const int kOnQueue[kLamps] = { 567, 568, 569, 570, 571 };
const int kOffQueue[kLamps] = { 573, 574, 575, 576, 577 };
// dword_4FAD30: the items that the pictures 190 to 192 give
const int kPickItem[kPicks] = { 78, 79, 80 };

struct TowerState {
	// the lamps are in play (6796), the ticks since a lamp was touched (6800)
	int _active = 0;
	int _timer = 0;
	// the puzzle is solved (6804), the end counter up to 20 (6808), the hero walks on (6792)
	int _solved = 0;
	int _end = 0;
	int _walking = 0;
	// the items taken from the pictures 190 to 192 (6816), the item 81 is taken (6824)
	int _picked = 0;
	int _lastTaken = 0;
	// the hero may walk (6820)
	int _walkEnabled = 1;
	// the lamps that are on (6828)
	int _on[kLamps] = {0};
};

TowerState s_state;

// Scene0179_walkTo (4312E0)
MessageQueue *walkTo(Game &game, int x, int y) {
	if (!s_state._walkEnabled)
		return nullptr;

	return wayWalk(game, false, 0, x, y, -1, -1);
}

AniObject *control(Game &game) {
	return game._scene->aniById(kControlId, 0);
}

// Scene0179_toggleLamp (431420)
void toggleLamp(Game &game, int index) {
	// crash guard: the original takes the lamp without a test
	if (index < 0 || index >= kLamps)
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
	queueOn(game._scene->aniById(kLampId[index], 0), copyQueue(game._scene, queueId));
}

void updateCursor(Game &game) {
	const int x = game._mouse.x + g_ngi->_sceneRect.left;
	const int y = game._mouse.y + g_ngi->_sceneRect.top;
	const int id = static_cast<uint16>(game._scene->hitTest(x, y, nullptr));
	bool hand = id == kHelpButton || id == kRulesHit || id == kHintHit || (id >= kFirstPick && id <= kLastItemPick) || id == kLampId[4];

	for (int i = 0; i < kLamps - 1; i++)
		hand = hand || id == kLampId[i];

	game.showCursor(true);
	game.setCursor(hand ? Barmalei::kCursorHand : Barmalei::kCursorPointer);
	game._frame->scrollUpdate(0, 0);
}

// Scene0179_handleMessage (430810): the end of the scene counts up
void stepEnd(Game &game) {
	int end = s_state._end;

	if (end == 2) {
		end = 1;
		s_state._end = 1;

		if (!s_state._walking) {
			s_state._walking = 1;
			runOnObject(game._hero, walkTo(game, 1900, 335));
			s_state._walkEnabled = 0;
			end = s_state._end;
		}

		if (game._hero->pivotX() > 1700)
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
		game.playMovie("Flic1-t7", false, false);
		globals._returnStage = kStage;
		globals._nextStage = kStageFace;
		globals._selector = 13;
		game._loadScreenOverride = 1;
		game._keepMusic = true;
	}

	game._help->removeAll();
	game.sceneEnd();
}

// Scene0179_handleMessage (430810): the message 1008
void handleTick(Game &game) {
	game._statusBar->tick(0);

	if (s_state._active && ++s_state._timer == 36) {
		for (int i = 0; i < kLamps; i++) {
			if (s_state._on[i])
				toggleLamp(game, i);
		}

		s_state._timer = 0;
	}

	bool counting = true;

	if (!s_state._solved) {
		bool allOn = s_state._active != 0;

		for (int i = 0; i < kLamps && allOn; i++)
			allOn = s_state._on[i] != 0;

		if (allOn) {
			queueOn(control(game), copyQueue(game._scene, kControlQueue));
			s_state._active = 0;
		}

		if (s_state._lastTaken && s_state._picked == kPicks) {
			s_state._solved = 1;
			s_state._end = 2;
			counting = false;
		}
	}

	if (counting)
		stepEnd(game);
	updateCursor(game);
}

// Scene0179_handleMessage (430810): the click on a lamp toggles it and its two neighbours
void clickLamp(Game &game, int id) {
	int index = -1;

	for (int i = 0; i < kLamps; i++) {
		if (kLampId[i] == id) {
			index = i;
			break;
		}
	}

	toggleLamp(game, index);
	toggleLamp(game, index ? index - 1 : 4);
	toggleLamp(game, index >= 4 ? 0 : index + 1);
}

void takePicture(Game &game, int id, int item) {
	PictureObject *picture = game._scene->pictureById(id, 0);

	// crash guard: the original takes the picture without a test
	if (picture)
		picture->setPos(-1000, -1000);

	game._statusBar->_inventory->addItem(item, true);
}

// Scene0179_handleMessage (430810): the message 1001
void handleClick(Game &game, Message *message) {
	const int x = g_ngi->_sceneRect.left + message->_x;
	const int y = g_ngi->_sceneRect.top + message->_y;
	const int id = static_cast<uint16>(game._scene->clickHit(x, y));

	dropHeldAfterClick(game);

	if (!s_state._walkEnabled)
		return;

	if (id == kLampId[2] || id == kLampId[0] || id == kLampId[1] || id == kLampId[4] || id == kLampId[3]) {
		if (s_state._active)
			clickLamp(game, id);

		return;
	}

	if (id >= kFirstPick && id < kFirstPick + kPicks) {
		// crash guard: the original reads the item table past its end
		if (s_state._picked < kPicks)
			takePicture(game, id, kPickItem[s_state._picked]);

		s_state._picked++;
		return;
	}

	if (id == kLastItemPick) {
		takePicture(game, id, kLastItem);
		s_state._lastTaken = 1;
		return;
	}

	if (id == kHelpButton || id == kRulesHit || id == kHintHit)
		return;

	runOnObject(game._hero, walkTo(game, x, y));
}

void handleObjectClick(Game &game, Message *message) {
	switch (static_cast<uint16>(message->_parentId)) {
	case kRulesHit:
		showHelpPage(game, 15, 0);
		break;

	case kHintHit:
		showHelpPage(game, 30, 1);
		break;

	default:
		break;
	}
}

void handler(Game &game, Message *message) {
	Game::globalHandler(game, message);

	bool taken = false;

	// the pictures 194 to 197 of the strip do not go to the strip
	if (message->_cmd != 2103 || static_cast<uint16>(message->_parentId) < 194 || static_cast<uint16>(message->_parentId) > 197)
		taken = game._statusBar->_inventory->handleMessage(message);

	switch (message->_cmd) {
	case 130:
		if (!s_state._end) {
			sendGlobal(game, 1173);
			s_state._end = 3;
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
		handleObjectClick(game, message);
		break;

	case 111112:
		game._help->removeAll();
		game._globals._nextStage = kStageOwlMenu;
		game._loadScreenOverride = 1;
		game._globals._returnStage = kStage;
		game.sceneEnd();
		break;

	case 111126:
		showHelpPage(game, 15, 0);
		break;

	default:
		break;
	}
}

// Scene0179_init (431500)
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
		command->_y = 290;
		command->_z = 80;
	}

	runQueue(run);
	scene->update(0);
	scene->update(0);

	Inventory *inventory = game._statusBar->_inventory.get();

	game._statusBar->setup(261, 1, 150, 261, 261, 0, 0, 0, 0);
	inventory->hideAllIcons();
	inventory->setPage(1);
	inventory->resetPage();
	inventory->setScrollFlag(true);
	inventory->setCarryFlag(false);

	for (int i = 0; i < kLamps; i++)
		queueOn(scene->aniById(kLampId[i], 0), copyQueue(scene, kSetupQueue[i]));

	queueOn(control(game), copyQueue(scene, kControlSetupQueue));
	s_state._active = 1;
	game._scrollStep = 10;
	game._frame->init(true);
	game._frame->setMargins(200, 200, 300, 300);
	game._frame->setLocked(false);
}

} // End of anonymous namespace

// Scene0179 (stage 40): the way tower with the lamps
void registerScene0179(Game &game) {
	game.registerStage(kStage, init);
}

} // End of namespace Halge

} // End of namespace NGI
