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
	kScene = 108,
	kStage = 36,
	kHeroId = 2,
	kMusicId = 1116,
	kBoard = 110,
	kEntryQueue = 109,
	kFailQueue = 116,
	kSlots = 7,
	kCopies = 4,
	kLetterY = 303,
	kHelpButton = 909,
	kRulesHit = 1329,
	kHintHit = 1332,
	kStageOwlMenu = 55,
	kStageFace = 54,
	kStageNext = 43
};

// aQop: the letters of the slots, the ids of the pictures o, p and q
const uint16 kLetters[kSlots] = { 113, 111, 112, 113, 112, 111, 112 };
// dword_4FAC5C: where the slots are
const int kSlotX[kSlots] = { 484, 721, 1047, 1344, 1561, 1847, 2167 };
// word_4FAC7E: the pictures that are copied for the letters
const uint16 kCopyOf[kCopies] = { 113, 112, 111, 112 };
// the items of the strip that put the letter of a slot (the ids of their hits)
const struct {
	int _hit;
	int _letter;
} kItems[] = { { 0x51, 1 }, { 0x76, 5 }, { 0x7E, 0 }, { 0x7F, 2 }, { 0x80, 3 }, { 0x81, 4 }, { 0x82, 6 } };

struct PuzzleState {
	// the hero walks on a click (6192)
	bool _walkEnabled = true;
	// the slot that the hero passes next (6196), the slot that gets the next letter (6172)
	uint _passing = 0;
	uint _slot = 0;
	// the scene ends (6200) and the ticks before the cut scene (6276)
	int _end = 0;
	uint _endTimer = 30;
	// the scene takes the clicks (6272)
	int _inputEnabled = 0;
	// the letter that is in a slot (6152) and its picture (6208)
	uint16 _placed[kSlots] = {0};
	PictureObject *_pictures[kSlots] = {nullptr};
	// the copy of the picture of a letter that is used by an item (6176)
	uint16 _copyNumber[kSlots] = {0};
	// the pictures that were copied (6240)
	PictureObject *_copies[kCopies] = {nullptr};
	uint _copyCount = 0;
};

PuzzleState s_state;

// Scene0108_walkTo (42BE50)
MessageQueue *walkTo(Game &game, int x, int y, int startX, int startY) {
	if (!s_state._walkEnabled)
		return nullptr;

	return wayWalk(game, false, 0, x, y, startX, startY);
}

void removeCopies(Game &game) {
	for (uint i = 0; i < s_state._copyCount; i++) {
		if (s_state._copies[i])
			game._scene->removePicture(s_state._copies[i]);
	}
}

void leave(Game &game, int stage) {
	game._globals._nextStage = stage;
	removeCopies(game);
	game._help->removeAll();
	game.sceneEnd();
}

// Scene0108_placeLetter (42BC10)
void placeLetter(Game &game, int item) {
	if (s_state._end || s_state._slot >= kSlots)
		return;

	PictureObject *picture = game.sceneById(kScene)->pictureById(kLetters[item], s_state._copyNumber[item]);

	// crash guard: the original takes the picture without a test
	if (picture)
		picture->setPos(kSlotX[s_state._slot], kLetterY);

	const uint slot = s_state._slot;
	const bool right = kLetters[slot] == kLetters[item];

	s_state._placed[slot] = kLetters[item];
	s_state._pictures[slot] = picture;
	s_state._slot++;
	sendGlobal(game, right ? 1161 : 1162);
}

// Scene0108_checkLetter (42BD60)
bool checkLetter(int placed, int expected) {
	switch (placed) {
	case 111:
		return true;

	case 112:
		if (expected != 111)
			return true;
		break;

	case 113:
		if (expected == 113)
			return true;
		break;

	default:
		return false;
	}

	PictureObject *picture = s_state._pictures[s_state._passing];

	if (picture)
		picture->setPos(-1000, -1000);

	return false;
}

void updateCursor(Game &game) {
	const int x = game._mouse.x + g_ngi->_sceneRect.left;
	const int y = game._mouse.y + g_ngi->_sceneRect.top;
	const int id = static_cast<uint16>(game._scene->hitTest(x, y, nullptr));
	const bool hand = id == kRulesHit || id == kBoard || id == kHelpButton || id == kHintHit;

	game.showCursor(true);
	game.setCursor(hand ? Barmalei::kCursorHand : Barmalei::kCursorPointer);
	game._frame->scrollUpdate(0, 0);
}

// the hero passes a slot: a wrong letter stops him
void passSlots(Game &game) {
	AniObject *hero = game._hero;

	if (s_state._passing >= kSlots || hero->pivotX() <= kSlotX[s_state._passing])
		return;

	if (!checkLetter(s_state._placed[s_state._passing], kLetters[s_state._passing])) {
		Ani::queueMessageQueue(hero, nullptr);
		queueOn(hero, copyQueue(game._scene, kFailQueue));
		s_state._end = 1;
	}

	s_state._passing++;
}

// Scene0108_handleMessage (42B260): the message 1008
void handleTick(Game &game) {
	game._statusBar->tick(0);

	AniObject *hero = game._hero;

	if (s_state._walkEnabled && hero->pivotX() >= kSlotX[0] - 50) {
		s_state._walkEnabled = true;
		MessageQueue *queue = walkTo(game, 3000, 320, -1, -1);

		s_state._walkEnabled = false;

		if (queue)
			runOnObject(hero, queue);
	}

	if (hero && hero->pivotX() > 2900)
		leave(game, kStageNext);

	passSlots(game);

	if (s_state._end) {
		if (s_state._endTimer) {
			s_state._endTimer--;
		} else {
			game.playMovie("Flic1-t3", false, false);
			game._globals._returnStage = kStage;
			game._globals._nextStage = kStageFace;
			game._globals._selector = 13;
			s_state._end = 0;
			game._loadScreenOverride = 1;
			game._keepMusic = true;
			removeCopies(game);
			game._help->removeAll();
			game.sceneEnd();
		}
	}

	updateCursor(game);
}

// Scene0108_handleMessage (42B260): the click on the board takes the picture away, the letters come
void takeBoard(Game &game) {
	PictureObject *board = game._scene->pictureById(kBoard, 0);

	// crash guard: the original takes the picture without a test
	if (board)
		board->setPos(-1000, -1000);

	Inventory *inventory = game._statusBar->_inventory.get();

	inventory->addItem(1, true);

	for (int item = 2; item <= kSlots; item++)
		inventory->addItem(item, false);

	runOnObject(game._hero, walkTo(game, 3000, 320, -1, -1));
	s_state._walkEnabled = false;
}

void handleObjectClick(Game &game, Message *message) {
	const int id = static_cast<uint16>(message->_parentId);

	for (uint i = 0; i < ARRAYSIZE(kItems); i++) {
		if (kItems[i]._hit == id) {
			placeLetter(game, kItems[i]._letter);
			return;
		}
	}

	if (id == kBoard) {
		takeBoard(game);
	} else if (id == 0x97) {
		Message stage(0, 2000, 0, 0, 0, 1, 0, 0, 0);

		game._handler(game, &stage);
	}
}

// Scene0108_handleMessage (42B260): the message 1001
void handleClick(Game &game, Message *message) {
	const int x = g_ngi->_sceneRect.left + message->_x;
	const int y = g_ngi->_sceneRect.top + message->_y;
	const int id = static_cast<uint16>(game._scene->clickHit(x, y));

	switch (id) {
	case kRulesHit:
		showHelpPage(game, 7, 0);
		break;

	case kHintHit:
		showHelpPage(game, 22, 1);
		break;

	default:
		runOnObject(game._hero, walkTo(game, x, y, -1, -1));
		break;
	}
}

void handler(Game &game, Message *message) {
	Game::globalHandler(game, message);

	if (game._statusBar->_inventory->handleMessage(message) || message->_y > g_ngi->_sceneRect.top + 479)
		return;

	switch (message->_cmd) {
	case 130:
		s_state._end = 1;
		sendGlobal(game, 1173);
		s_state._endTimer = s_state._endTimer != 0;
		break;

	case 1001:
		handleClick(game, message);
		break;

	case 1008:
		handleTick(game);
		break;

	case 2001:
		updateCursor(game);
		break;

	case 2100:
		s_state._inputEnabled = message->_z;

		if (!s_state._inputEnabled)
			game.setWaitCursor();
		break;

	case 2103:
		handleObjectClick(game, message);
		break;

	case 111112:
		removeCopies(game);
		game._help->removeAll();
		game._globals._nextStage = kStageOwlMenu;
		game._loadScreenOverride = 1;
		game._globals._returnStage = kStage;
		game.sceneEnd();
		s_state._end = 1;
		break;

	case 111126:
		showHelpPage(game, 7, 0);
		break;

	default:
		break;
	}
}

// Scene0108_init (42BF90)
void init(Game &game) {
	Scene *scene = game._scene;

	scene->reset();
	game._hero = scene->aniById(kHeroId, 0);

	SoundList *list = game._sound.list(867);

	if (list)
		game._sound._lists.push_back(list);

	if (game._sound.list(kScene) && !game._sound._lists.empty())
		game._sound._music = game._sound._lists.back()->byId(kMusicId);

	PictureObject *board = scene->pictureById(kBoard, 0);

	// crash guard: the original takes the picture without a test
	if (board) {
		const Common::Point size = board->getFullSize();

		board->setPos(195 - size.x / 2, 256 - size.y / 2);
	}

	s_state = PuzzleState();

	// the copy number of the letter pictures o, p and q
	int counts[3] = {0};

	for (int i = 0; i < kCopies; i++) {
		PictureObject *model = scene->pictureById(kCopyOf[i], 0);

		// crash guard: the original copies the picture without a test
		if (!model)
			continue;

		PictureObject *copy = new PictureObject(model);

		s_state._copies[s_state._copyCount++] = copy;
		scene->addPicture(copy);
		s_state._copyNumber[3 + i] = ++counts[kCopyOf[i] - 111];
	}

	game._handler = handler;
	game._entryQueue = copyQueue(scene, kEntryQueue);

	Command *command = game._entryQueue ? game._entryQueue->getCommandByIndex(0) : nullptr;

	// crash guard: the original takes the command without a test
	if (command) {
		command->_x = 20;
		command->_y = 193;
	}

	runQueue(game._entryQueue ? new MessageQueue(game._entryQueue, 0, 0) : nullptr);
	scene->update(0);
	scene->update(0);

	Inventory *inventory = game._statusBar->_inventory.get();

	game._statusBar->setup(261, 1, 100, 261, 261, 0, 0, 0, 0);
	inventory->hideAllIcons();
	inventory->setPage(1);
	inventory->resetPage();
	inventory->setCarryFlag(false);
	inventory->setScrollFlag(false);
	g_ngi->_scrollSpeed = 6;
	game._frame->init(true);
	game._frame->setMargins(200, 200, 300, 300);
	game._frame->setLocked(false);
}

} // End of anonymous namespace

// Scene0108 (stage 36): the way tower with the letters
void registerScene0108(Game &game) {
	game.registerStage(kStage, init);
}

} // End of namespace Halge

} // End of namespace NGI
