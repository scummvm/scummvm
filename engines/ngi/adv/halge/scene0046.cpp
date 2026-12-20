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
	kScene = 46,
	kStage = 34,
	kHeroId = 2,
	kDropperId = 56,
	kBoyId = 82,
	kEntryQueue = 47,
	kMusicId = 1116,
	kMovementDrop = 57,
	kHeroStartMovement = 7,
	kFigures = 9,
	kSections = 6,
	kPickLimit = 4,
	kHelpButton = 909,
	kRulesHit = 1329,
	kHintHit = 1332,
	kStageTowers = 41,
	kStageFace = 54,
	kStageOwlMenu = 55
};

// dword_4FAB84: where the sections of the scene begin; the last one ends at the end of the scene
const uint kSectionStart[kSections] = { 700, 855, 1311, 1736, 2002, 2326 };
const uint kSectionEnd[kSections] = { 855, 1311, 1736, 2002, 2326, 99 };
// dword_4FABFC: the figure that is dropped in a section
const int kSectionFigure[kSections] = { 0, 1, 8, 2, 3, 5 };
// dword_4FAB98: the queue of the drop of a figure
const int kDropQueue[kFigures] = { 0, 99, 100, 101, 102, 103, 104, 105, 106 };
// dword_4FABD8: the movement of the boy of a figure
const int kBoyMovement[kFigures] = { 98, 83, 86, 85, 89, 91, 93, 95, 97 };
// dword_4FABBC and dword_4FABDC: the statics the boy stops at and the movement he walks with
const int kEndStatics[kFigures] = { 84, 87, 88, 90, 92, 94, 96, 98, 83 };
const int kWalkMovement[kFigures] = { 83, 86, 85, 89, 91, 93, 95, 97, 0 };
// word_4FAC12: the movement that the boy starts after the drop
const uint16 kAfterDrop[kFigures + 1] = { 0, 834, 837, 839, 841, 844, 846, 848, 850, 0 };

struct State {
	// the figures that were taken (gameGlobals 6080)
	uint _picked = 0;
	// the animation that drops the figures (6084)
	AniObject *_dropper = nullptr;
	// the boy waits for the figure of the section (6088)
	int _waiting = 0;
	// the figure that was dropped last (6092)
	int _figure = 0;
	// the ticks of the end (6096)
	int _timer = 0;
	// the boy stands in a section (6104)
	int _busy = 0;
	// the clicks make the boy walk (6112)
	int _walkEnabled = 1;
	// the section the boy walks in (6116)
	int _section = 0;
	// the ticks of the drop that are left, -1 for none (6120)
	int _phase = -1;
};

State s_state;

// Scene0046_walkTo (42AA00)
MessageQueue *walkTo(Game &game, bool exact, int startStatics, int x, int y, int startX, int startY) {
	AniObject *boy = game._hero;
	Scene *scene = game._scene;

	if (s_state._busy || !s_state._walkEnabled)
		return nullptr;

	int fromX = startX;

	if (startX == -1 && startY == -1)
		fromX = boy->pivotX();

	int target = x;

	if (target < 50)
		target = 80;

	const int distance = ABS(target - fromX);

	if (distance <= 60 && !boy->currMovement() && !(exact && distance > 5))
		return nullptr;

	uint16 cycle[2] = { 7, 0 };
	int endStatics = 6;

	if (!s_state._phase) {
		cycle[0] = kWalkMovement[s_state._figure];
		endStatics = kEndStatics[s_state._figure];
	}

	if (target <= fromX) {
		cycle[0] = 13;

		if (!exact)
			endStatics |= 0x4000;
	}

	MessageQueue *queue = Ani::makeRunQueue(boy, target, y, 1, cycle, endStatics, false, startStatics, startX, startY, exact);

	if ((target > fromX && scene->_x < 0) || (target < fromX && scene->_x > 0))
		scene->_x = 0;

	return queue;
}

// Scene0046_dropFigure (42A8A0)
void dropFigure(Game &game, int figure) {
	AniObject *boy = game._hero;

	if (s_state._busy || static_cast<uint>(boy->pivotX()) < kSectionEnd[0] - 100 || s_state._phase != -1)
		return;

	Scene *current = game._scene;

	// the click comes while the scene of the strip is the current one
	game._scene = game.sceneById(kScene);

	MessageQueue *queue = copyQueue(game._scene, kDropQueue[figure]);
	Command *command = queue ? queue->getCommandByIndex(0) : nullptr;

	// crash guard: the original takes the queue and the command without a test
	if (command) {
		command->_x = boy->pivotX() + 50;
		command->_y = -32;
		command->_z = 50;
	}

	Ani::queueMessageQueue(s_state._dropper, queue);
	s_state._phase = phaseCount(s_state._dropper, kMovementDrop);
	s_state._figure = figure;
	game._scene = current;
}

// Scene0046_handleMessage (429BF0): the figure that the picture holds goes into the strip
void takeFigure(Game &game, int id, int item) {
	if (s_state._picked > kPickLimit)
		return;

	PictureObject *picture = game._scene->pictureById(id, 0);

	// crash guard: the original takes the picture without a test
	if (picture)
		picture->setPos(-1000, -1000);

	game._statusBar->_inventory->addItem(item, true);
	s_state._picked++;
}

// Scene0046_handleMessage (429BF0): the message 1001
void handleClick(Game &game, Message *message, bool taken) {
	const int x = g_ngi->_sceneRect.left + message->_x;
	const int y = g_ngi->_sceneRect.top + message->_y;

	game._scene->clickHit(x, y);

	const uint id = game._scene->clickHit(x, y);

	switch (id) {
	case 45:
		takeFigure(game, id, 8);
		return;

	case 48:
	case 49:
	case 50:
	case 51:
		takeFigure(game, id, id - 39);
		return;

	case 52:
		takeFigure(game, id, 13);
		return;

	case 53:
		takeFigure(game, id, 14);
		return;

	case 54:
		takeFigure(game, id, 15);
		return;

	case kRulesHit:
		showHelpPage(game, 3, 0);
		return;

	case kHintHit:
		showHelpPage(game, 18, 1);
		return;

	default:
		break;
	}

	if (!taken && y < 515)
		runOnObject(game._hero, walkTo(game, false, 0, x, y, -1, -1));
}

// Scene0046_handleMessage (429BF0): the boy that stands in a section starts what he does there
void enterSection(Game &game, int x) {
	AniObject *boy = game._hero;

	if (static_cast<uint>(x) > kSectionStart[s_state._section] + 100 && static_cast<uint>(x) < kSectionEnd[s_state._section] - 100) {
		Ani::stopAnimPlain(boy);
		Ani::gotoMovementEnd(boy);
		s_state._timer = 1;

		if (s_state._figure)
			Ani::startAnim(boy, kAfterDrop[s_state._figure], 0);
		else
			s_state._timer = 49;

		s_state._busy = 1;
	}
}

// Scene0046_handleMessage (429BF0): the drop is over, the boy of the figure takes over
void finishDrop(Game &game) {
	Ani::queueMessageQueue(s_state._dropper, nullptr);
	Ani::hide(s_state._dropper);

	AniObject *boy = game._scene->aniById(kBoyId, 0);

	game._hero = boy;

	// crash guard: the original takes the animation without a test
	if (!boy)
		return;

	Ani::setStaticsAt(boy, s_state._dropper->pivotX(), s_state._dropper->pivotY(), kBoyMovement[s_state._figure], 0);
	boy->_z = 100;
	Ani::startAnimEx(boy, kBoyMovement[s_state._figure], 0);

	if (s_state._timer) {
		Ani::stopAnimPlain(boy);
		Ani::gotoMovementEnd(boy);
		s_state._timer = 1;

		if (s_state._figure)
			Ani::startAnim(boy, kAfterDrop[s_state._figure], 0);
		else
			s_state._timer = 49;

		s_state._busy = 1;
	}

	s_state._phase = -1;
}

// Scene0046_handleMessage (429BF0): the drop runs down
void stepDrop(Game &game) {
	if (s_state._phase == -1)
		return;

	s_state._phase--;

	if (s_state._phase == (s_state._figure == -1 ? 5 : 4)) {
		Ani::queueMessageQueue(game._hero, nullptr);
		Ani::hide(game._hero);
	}

	if (!s_state._phase)
		finishDrop(game);
}

// Scene0046_handleMessage (429BF0): the sections of the scene follow the boy
void followBoy(Game &game, int x) {
	const int section = s_state._section;
	bool enter = false;

	if (s_state._waiting && s_state._figure == kSectionFigure[section]) {
		s_state._waiting = 0;
	} else if (s_state._waiting == 1) {
		enter = true;
	} else if (s_state._figure != kSectionFigure[section] && section && s_state._phase == -1) {
		s_state._waiting = 1;
		enter = true;
	}

	if (enter)
		enterSection(game, x);

	if (section + 1 < kSections && static_cast<uint>(x) > kSectionEnd[section])
		s_state._section = section + 1;
}

void updateCursor(Game &game) {
	game._frame->scrollUpdate(0, 0);

	const int x = game._mouse.x + g_ngi->_sceneRect.left;
	const int y = game._mouse.y + g_ngi->_sceneRect.top;
	const uint id = static_cast<uint16>(game._scene->hitTest(x, y, nullptr));
	bool hand;

	if (id > kHelpButton)
		hand = id == kRulesHit || id == kHintHit;
	else
		hand = id == kHelpButton || id == 45 || (id > 47 && id <= 54);

	game.setCursor(hand ? Barmalei::kCursorHand : Barmalei::kCursorPointer);
}

// Scene0046_handleMessage (429BF0): the message 1008
void handleTick(Game &game) {
	game._statusBar->tick(0);

	Globals &globals = game._globals;

	if (s_state._busy)
		s_state._timer++;

	if (s_state._timer == 50) {
		game.playMovie((randomNumber() & 1) ? "Flic1-t1" : "Flic2-t1", false, false);
		globals._returnStage = kStage;
		globals._nextStage = kStageFace;
		globals._selector = 13;
		game._loadScreenOverride = 1;
		game._keepMusic = true;
		game._help->removeAll();
		game.sceneEnd();
	}

	if (game._hero && game._hero->pivotX() > 2800) {
		globals._nextStage = kStageTowers;
		game._help->removeAll();
		game.sceneEnd();
	}

	if (s_state._walkEnabled) {
		const int x = game._hero->pivotX();

		if (static_cast<uint>(x) >= kSectionStart[0] || s_state._picked > kPickLimit) {
			s_state._walkEnabled = 1;
			runOnObject(game._hero, walkTo(game, false, 0, 3000, 320, -1, -1));
			s_state._walkEnabled = 0;
		}
	}

	if (!s_state._busy)
		followBoy(game, game._hero->pivotX());

	stepDrop(game);
	updateCursor(game);
}

void handler(Game &game, Message *message) {
	Game::globalHandler(game, message);

	bool taken = false;

	if (message->_cmd != 2103 || (s_state._phase == -1 && static_cast<uint>(game._hero->pivotX()) > kSectionEnd[0] - 100))
		taken = game._statusBar->_inventory->handleMessage(message);

	switch (message->_cmd) {
	case 130:
		if (!s_state._busy) {
			s_state._timer = 40;
			s_state._busy = 1;
			sendGlobal(game, 1173);
		}
		break;

	case 1001:
		handleClick(game, message, taken);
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

	case 2103: {
		const int id = static_cast<uint16>(message->_parentId);

		if (id > 151) {
			if (id == kHelpButton && (s_state._phase != -1 || static_cast<uint>(game._hero->pivotX()) <= kSectionEnd[0] - 100))
				game._statusBar->_inventory->handleMessage(message);
		} else if (id == 151) {
			Message stage(0, 2000, 0, 0, 0, 1, 0, 0, 0);

			game._handler(game, &stage);
		} else if (id >= 131 && id <= 138) {
			dropFigure(game, id - 130);
		}
		break;
	}

	case 111112:
		game._help->removeAll();
		game._globals._nextStage = kStageOwlMenu;
		game._loadScreenOverride = 1;
		game._globals._returnStage = kStage;
		game.sceneEnd();
		break;

	case 111126:
		showHelpPage(game, 3, 0);
		break;

	default:
		break;
	}
}

// Scene0046_init (42AB50)
void init(Game &game) {
	Scene *scene = game._scene;

	game.setCursor(Barmalei::kCursorPointer);
	scene->reset();
	game._hero = scene->aniById(kHeroId, 0);
	s_state._dropper = scene->aniById(kDropperId, 0);
	game._handler = handler;
	Ani::setStaticsAt(game._hero, 100, 100, kHeroStartMovement, 0);
	game._hero->_z = 100;

	game._entryQueue = copyQueue(scene, kEntryQueue);
	runQueue(game._entryQueue ? new MessageQueue(game._entryQueue, 0, 0) : nullptr);
	scene->update(0);
	scene->update(0);

	Inventory *inventory = game._statusBar->_inventory.get();

	game._statusBar->setup(261, 1, 100, 261, 261, 0, 0, 0, 0);
	inventory->hideAllIcons();
	inventory->setPage(1);
	inventory->setCarryFlag(false);
	inventory->resetPage();
	s_state._walkEnabled = 1;
	s_state._section = 0;
	g_ngi->_scrollSpeed = 6;
	s_state._phase = -1;
	s_state._figure = 0;
	s_state._picked = 0;
	s_state._waiting = 0;
	s_state._busy = 0;
	s_state._timer = 0;

	SoundList *list = game._sound.list(867);

	if (list)
		game._sound._lists.push_back(list);

	if (game._sound.list(kScene) && !game._sound._lists.empty())
		game._sound._music = game._sound._lists.back()->byId(kMusicId);

	game._frame->init(true);
	game._frame->setMargins(200, 200, 300, 300);
	game._frame->setLocked(false);
}

} // End of anonymous namespace

// Scene0046 (stage 34): the way tower with the figures
void registerScene0046(Game &game) {
	game.registerStage(kStage, init);
}

} // End of namespace Halge

} // End of namespace NGI
