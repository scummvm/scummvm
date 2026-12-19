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
#include "ngi/adv/barmalei2000/savegame.h"
#include "ngi/adv/barmalei2000/scenes.h"
#include "ngi/adv/barmalei2000/stagetools.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {

namespace Barmalei2000 {

namespace {

enum {
	kHeroId = 430,
	kParrotId = 560,
	kLionId = 3119,
	kLionCubId = 3121,
	kLionessId = 3129,
	kLionessLieId = 3130
};

// the variables of the stage that only its code uses
struct State {
	/** dword_4F0C60: the input is on */
	bool _inputEnabled = false;
	/** dword_4F0C58: the picture of the held item at the click, 0 without one */
	uint16 _heldItem = 0;
	/** dword_4F0C64: the lion 3119 has gone (it does not move again) */
	bool _lionGone = false;
	/** dword_4F0C68: the lion 3130 has gone */
	bool _lionessGone = false;
	/** dword_4F0E60: the stage has been entered before */
	bool _visited = false;
};

State s_state;

// Scene3105_handleMessage (44FFB0): the cursor of the object under the mouse
void updateCursor(Game &game) {
	// GetCursor is never empty here
	if (!game._active || game._menu || !s_state._inputEnabled)
		return;

	game._statusBar->_inventory->cursor();

	const int x = game._mouse.x + g_ngi->_sceneRect.left;
	const int y = game._mouse.y + g_ngi->_sceneRect.top;
	const int id = static_cast<uint16>(game._scene->hitTest(x, y, nullptr));
	int cursor = edgeCursor(game, x, y);

	if (id > kParrotId) {
		if (id == 2018 || id == kLionCubId || id == kLionessId)
			cursor = kCursorHand;
	} else if (id == kParrotId) {
		if (!game._parrotPresent)
			cursor = kCursorHand;
	} else if (id == kHeroId) {
		cursor = heldItemCursor(game);
	}

	game.setCursor(cursor);
}

// heroGroup_fadeOut (47DE40)
void fadeOutGroup(Game &game, int aniId) {
	// crash guard: the original takes the groups without a test
	if (game._groups)
		game._groups->fadeOut(aniId);
}

// Scene3105_handleMessage (44FFB0): the click with the item on the cub or on the lioness
void clickLions(Game &game, int id) {
	Inventory *inventory = game._statusBar->_inventory.get();

	if (!((s_state._heldItem == 3086 && id == kLionessId) || (s_state._heldItem == 3201 && id == kLionCubId))) {
		gestureAtAni(game, id, kHeroId);

		return;
	}

	AniObject *ani = aniOf(game, id);

	// crash guard: the original takes the animation without a test
	if (!ani || (ani->_flags & 1))
		return;

	MessageQueue *queue = nullptr;

	if (id == kLionCubId) {
		queue = copyQueue(game._scene, 3125);
		s_state._lionGone = true;
		ani = aniOf(game, kLionId);
		fadeOutGroup(game, kLionId);
		turnToAni(game, id, kHeroId);
	} else {
		s_state._inputEnabled = false;
		game.setWaitCursor();

		if (game._hero->pivotX() <= 640) {
			Ani::moveToStatic(game._hero, 77);
		} else {
			MessageQueue *walk = buildWalkQueueLimited(game, false, 330, 570, 0, 50, -1, -1, 0);

			appendCommand(walk, kHeroId, 19, 77, 0, 0, 0, 1);
			runOnObject(game._hero, walk);
		}

		queue = copyQueue(game._scene, 3135);
		s_state._lionessGone = true;
		game._parrotPresent = false;

		AniObject *parrot = aniOf(game, kParrotId);

		stageVars()._parrotX = parrot->pivotX();
		stageVars()._parrotY = parrot->pivotY();
		ani = aniOf(game, kLionessLieId);
		fadeOutGroup(game, kLionessLieId);
	}

	// crash guard: the original takes the animation without a test
	if (ani)
		Ani::moveToStatic(ani, 2163);

	runQueue(queue);
	inventory->dropHeld(true);
}

// Scene3105_handleMessage (44FFB0): the click on the parrot
void clickParrot(Game &game) {
	AniObject *parrot = aniOf(game, kParrotId);
	Inventory *inventory = game._statusBar->_inventory.get();

	if (!parrot || (parrot->_flags & 1) || staticsIdOf(parrot) != 2977)
		return;

	if (s_state._heldItem) {
		if (s_state._heldItem == 3452 || s_state._heldItem == 4436) {
			queueCopy(game._scene, parrot, 4451);
			inventory->dropHeld(true);
			s_state._heldItem = 0;
			game._parrotPresent = true;
			sendGlobal(game, 0, 4601);
		}

		return;
	}

	if (game._parrotPresent)
		return;

	MessageQueue *queue = buildWalkQueueLimited(game, true, 347, stageVars()._parrotX - 84, stageVars()._parrotY - 60, 50, -1, -1, 0);

	if (queue) {
		appendCommand(queue, kHeroId, 17, 2004, 0, 0, 0, 0);
		runOnObject(game._hero, queue);
	} else {
		game.post(new Message(kHeroId, 2004, 0, 0, 0, 1, 0, 0, 0));
	}
}

// Scene3105_handleMessage (44FFB0): the click on the scene
void handleClick(Game &game, Message *message, bool taken) {
	const int x = g_ngi->_sceneRect.left + message->_x;
	const int y = g_ngi->_sceneRect.top + message->_y;

	if (taken)
		return;

	s_state._heldItem = heldItemId(game);

	if (s_state._inputEnabled) {
		const int id = static_cast<uint16>(game._scene->clickHit(x, y));
		bool walk = false;

		if (id > kParrotId) {
			if (id == 2018)
				parrotItemQueue(game, false);
			else if (id == kLionCubId || id == kLionessId)
				clickLions(game, id);
			else
				walk = true;
		} else if (id == kParrotId) {
			clickParrot(game);
		} else if (id == kHeroId) {
			useHeldItem(game, s_state._heldItem);
		} else {
			walk = true;
		}

		if (walk && !s_state._heldItem) {
			MessageQueue *queue = buildWalkQueueLimited(game, false, 330, x, y, 50, -1, -1, 0);

			runOnObject(game._hero, queue);
		}
	}

	if (s_state._heldItem) {
		game._statusBar->_inventory->dropHeld(false);
		s_state._heldItem = 0;
	}
}

// Scene3105_handleMessage (44FFB0): the message 2004 of the hero
void handleHeroCommand(Game &game, Message *message) {
	if (message->_z == 143) {
		AniObject *parrot = aniOf(game, kParrotId);

		gestureSound(game, parrot->pivotX(), 0x2022, kHeroId);
	} else if (!game._parrotPresent) {
		MessageQueue *queue = libraryQueue(game, 2970);

		setCommandPos(queue, 3, stageVars()._parrotX - 84, stageVars()._parrotY - 60);
		queueOn(game._hero, queue);
	}
}

// Scene3105_handleMessage (44FFB0): the message 2004 of the parrot
void handleParrotCommand(Game &game, Message *message) {
	AniObject *parrot = aniOf(game, kParrotId);

	switch (message->_z) {
	case 0:
		game._parrot.start(static_cast<int>(parrot->_z), kParrotId, parrot->pivotX(), parrot->pivotY());
		game._parrot.setFollowDistance(80);
		chooseSpeechSet(game);
		break;

	case 1:
		game._parrot.attach();
		game._parrot.leave();
		break;

	case 3:
	case 5:
		game._parrot.attach();
		game.post(new Message(kParrotId, 1012, 0, 0, 1049, 1, 0, 0, 0));
		break;

	case 4:
		game._parrot.release();
		Ani::setStepMove(parrot, 0, 0, 2, 0);
		break;

	case 6:
		game._parrot.release();

		if (parrot->pivotX() <= 600) {
			Ani::moveToStatic(parrot, 77);
		} else {
			uint16 cycle[1] = { 321 };
			MessageQueue *queue = Ani::makeRunQueue(parrot, 550, 0, 1, cycle, 77, false, 0, -1, -1, false);

			runOnObject(parrot, queue);
		}
		break;

	case 7:
		game._parrot.release();
		break;

	default:
		break;
	}
}

// Scene3105_handleMessage (44FFB0): the messages 2102 of the timers of the lions
void handleTimer(Game &game, Message *message) {
	const int id = static_cast<uint16>(message->_parentId);
	AniObject *ani = aniOf(game, id, message->_param);

	// crash guard: the original takes the animation without a test
	if (!ani)
		return;

	if (id == kLionId) {
		if (s_state._lionGone || !s_state._inputEnabled || (ani->_flags & 1) || staticsIdOf(ani) != 2163 || !(randomNumber() % 2))
			return;

		if (!(randomNumber() % 5)) {
			MessageQueue *queue = copyQueue(game._scene, 3128);

			setCommandZ(queue, 1, randomNumber() % 5 + 8207);
			queueOn(ani, queue);

			return;
		}

		queueCopy(game._scene, ani, 3127 - (randomNumber() & 1));
	} else if (id == kLionessLieId) {
		if (s_state._lionessGone || (ani->_flags & 1) || staticsIdOf(ani) != 2163 || !(randomNumber() % 2))
			return;

		queueCopy(game._scene, ani, 3137 - (randomNumber() & 1));
	}
}

// Scene3105_handleMessage (44FFB0): the message 1012
void handleMovementEnd(Game &game, Message *message) {
	const int id = static_cast<uint16>(message->_parentId);

	if (id == kLionId) {
		if (message->_z == 112)
			game._progressFlags |= 8;
	} else if (id == kLionessLieId) {
		if (message->_z == 112)
			game._progressFlags |= 0x20;
	} else if (id == kParrotId) {
		if (message->_z == 2958) {
			AniObject *parrot = aniOf(game, kParrotId);

			stageVars()._parrotX = parrot->pivotX();
			stageVars()._parrotY = parrot->pivotY();
		}

		game._parrot.onMovementEnd(message);
	} else if (id == kHeroId && (message->_z == 3880 || message->_z == 3883)) {
		game._statusBar->_inventory->setItemState(19, 0);
		game._statusBar->_inventory->addItem(19, true);
	}
}

// Scene3105_handleMessage (44FFB0): the end of a movement of the hero
void handleMovementDone(Game &game) {
	// crash guard: the original takes the movement without a test
	Movement *movement = game._hero->currMovement();

	if (!movement || static_cast<uint16>(movement->_id) != 2960) {
		boyMovementEnd(game);

		return;
	}

	AniObject *parrot = aniOf(game, kParrotId);

	Ani::setStaticsAt(parrot, game._hero->pivotX() + 29, game._hero->pivotY() + 27, 2958, 0);
	queueOn(parrot, libraryQueue(game, 2971));
}

// Scene3105_handleMessage (44FFB0)
void handler(Game &game, Message *message) {
	Game::globalHandler(game, message);

	const bool taken = game._statusBar->_inventory->handleMessage(message);

	switch (message->_cmd) {
	case 284:
		if (static_cast<uint16>(message->_parentId) == kHeroId)
			Ani::hide(aniOf(game, kParrotId));
		break;

	case 285:
		if (static_cast<uint16>(message->_parentId) == kHeroId)
			handleMovementDone(game);
		else if (static_cast<uint16>(message->_parentId) == 2018)
			parrotPickup(game);
		break;

	case 1001:
		handleClick(game, message, taken);
		break;

	case 1008:
		if (exitDirection(game) == 2) {
			game._keepMusic = true;
			game._exitCode = 0;
			game.sceneEnd();
		} else {
			updateCursor(game);
		}
		break;

	case 1012:
		handleMovementEnd(game, message);
		break;

	case 2004:
		if (static_cast<uint16>(message->_parentId) == kHeroId)
			handleHeroCommand(game, message);
		else if (static_cast<uint16>(message->_parentId) == kParrotId)
			handleParrotCommand(game, message);
		break;

	case 2100:
		s_state._inputEnabled = message->_z != 0;

		if (!s_state._inputEnabled)
			game.setWaitCursor();
		break;

	case 2102:
		handleTimer(game, message);
		break;

	case 2103:
		if (static_cast<uint16>(message->_parentId) == 151)
			game.post(new Message(0, 2000, 0, 0, 0, 1, 0, 0, 0));
		break;

	default:
		break;
	}
}

// Scene3105_init (451330)
void init(Game &game) {
	Scene *scene = game._scene;
	StatusBar *bar = game._statusBar.get();
	Inventory *inventory = bar->_inventory.get();

	game._hero = aniOrLibrary(game, kHeroId);

	AniObject *parrot = aniOrLibrary(game, kParrotId);
	TimedCommand *timer = game.addTimedCommand(new Message(kLionId, 2102, 0, 0, 0, 1, 0, 0, 0), 18, 1008, false, 0);

	timer->startAt(-1);
	timer = game.addTimedCommand(new Message(kLionessLieId, 2102, 0, 0, 0, 1, 0, 0, 0), 37, 1008, false, 0);
	timer->startAt(-1);
	game._handler = handler;

	MessageQueue *queue;

	if (s_state._visited) {
		queue = libraryQueue(game, 2758, true);
		setCommandPos(queue, 1, 900, 347);

		Command *command = queue ? queue->getCommandByIndex(4) : nullptr;

		// crash guard: the original takes the command without a test
		if (command) {
			for (int i = 0; i < 3; i++)
				queue->addCommand(4, new Command(command));
		}
	} else {
		queue = copyQueue(scene, 4456);
		s_state._visited = true;
	}

	runQueue(queue);

	if (game._parrotPresent) {
		queue = libraryQueue(game, 2759, true);
		setCommandPos(queue, 0, 900, 375);
		runQueue(queue);
	} else {
		Ani::setStaticsAt(parrot, stageVars()._parrotX, stageVars()._parrotY, 2959, 0);
	}

	s_state._lionGone = true;
	s_state._lionessGone = true;

	if (!(game._progressFlags & 0x20)) {
		runQueue(copyQueue(scene, 3134));
		s_state._lionessGone = false;
	}

	if (!(game._progressFlags & 8)) {
		runQueue(copyQueue(scene, 3122));
		s_state._lionGone = false;
	}

	scene->update(0);
	game._parrot.setRightLimit(1000);
	game._parrot.setLeftLimit(400);
	game._parrot.setLeftEdgeFree(0);
	game._parrot.setRightEdgeFree(1);
	game._parrot.setHoverOffset(60);
	game._scrollLimits.init(scene, true, false);
	s_state._inputEnabled = false;
	game.setWaitCursor();
	setWalkLimits(0, 200);
	bar->setup(1030, 6, 100, 1821, 1029, 0, 0, 0, 0);
	inventory->setPage(0);
	inventory->resetPage();
	aniOf(game, kLionessId)->_shadowsOn = 0;
	aniOf(game, kLionCubId)->_shadowsOn = 0;
	s_state._heldItem = 0;
	startRightStagesMusic(game);
}

}

void registerScene3105(Game &game) {
	game.registerStage(20, init);
	savedSlots().bind(0x4F0E60, s_state._visited);
}

} // End of namespace Barmalei2000

} // End of namespace NGI
