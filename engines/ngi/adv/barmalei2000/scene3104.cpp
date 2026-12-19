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
#include "ngi/adv/barmalei/picker.h"
#include "ngi/adv/barmalei/scenetools.h"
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
	kShamanId = 3107,
	kShamanHeadId = 3108,
	kObject3115 = 3115,
	kPictureId = 4427
};

// the variables of the stage that only its code uses
struct State {
	/** dword_4F0C98: the input is on */
	bool _inputEnabled = false;
	/** dword_4F0C8C: the picture of the held item at the click, 0 without one */
	uint16 _heldItem = 0;
	/** dword_4F0C9C: the parrot may talk or play (the timer of its message 2102 runs) */
	bool _parrotTalks = false;
	/** dword_4F0E64: the hero has walked far enough to the right to see the shaman */
	bool _shamanSeen = false;
	/** dword_4F0C90: the timed message 2102 of the parrot */
	TimedCommand *_timerParrot = nullptr;
};

State s_state;

// Scene3104_handleMessage (452A20): the view follows the hero to the right at a distance
void updateScroll(Game &game) {
	Scene *scene = game._scene;
	const Common::Rect &view = g_ngi->_sceneRect;
	const int step = g_ngi->_scrollSpeed;
	const int x = game._hero->pivotX();

	if (heroFacesRight(game)) {
		if ((x <= view.right - 400 && (x <= 200 || x <= view.left + 100)) || view.right >= backgroundWidth(scene) - step) {
			if (scene->_x < 0)
				scene->_x = 0;
		} else {
			scene->_x = step;
		}
	} else if (x < view.left + 400) {
		scene->_x = -8;
	} else if (scene->_x > 0) {
		scene->_x = 0;
	}
}

// Scene3104_handleMessage (452A20): the cursor of the object under the mouse
void updateCursor(Game &game) {
	// GetCursor is never empty here
	if (!game._active || game._menu || !s_state._inputEnabled)
		return;

	game._statusBar->_inventory->cursor();

	const int x = game._mouse.x + g_ngi->_sceneRect.left;
	const int y = game._mouse.y + g_ngi->_sceneRect.top;
	const int id = static_cast<uint16>(game._scene->hitTest(x, y, nullptr));
	int cursor;

	if (id > 2018) {
		if (id == kShamanHeadId || id == kObject3115 || id == kPictureId)
			cursor = kCursorHand;
		else
			cursor = edgeCursor(game, x, y);
	} else if (id == 2018) {
		cursor = kCursorHand;
	} else if (id == kHeroId) {
		cursor = heldItemCursor(game);
	} else {
		cursor = edgeCursor(game, x, y);
	}

	game.setCursor(cursor);
}

// Scene3104_handleMessage (452A20): every tick, the exit, the cursor and the scroll
void handleTick(Game &game) {
	if (exitDirection(game) == 1) {
		game._exitCode = 3;
		game._keepMusic = true;
		game.sceneEnd();

		return;
	}

	updateCursor(game);
	updateScroll(game);
}

// Scene3104_handleMessage (452A20): the click on the head of the shaman
void clickShamanHead(Game &game) {
	if (!s_state._shamanSeen)
		return;

	if (s_state._heldItem != 3210) {
		gestureAtAni(game, kShamanHeadId, kHeroId);

		return;
	}

	AniObject *head = aniOf(game, kShamanHeadId);

	// crash guard: the original takes the animation without a test
	if (!head || (head->_flags & 1))
		return;

	runQueue(copyQueue(game._scene, 3116));
	turnToAni(game, kShamanHeadId, kHeroId);
	game._statusBar->_inventory->dropHeld(true);
}

// Scene3104_handleMessage (452A20): a click on the scene walks; one at the left edge sends the
// parrot away
void walkTo(Game &game, int x, int y) {
	MessageQueue *queue = buildWalkQueueLimited(game, false, 330, x, y, 50, -1, -1, 0);

	if (!queue)
		return;

	runOnObject(game._hero, queue);

	if (x < 100) {
		Ani::queueMessageQueue(aniOf(game, kParrotId), copyQueue(game._scene, 0x1166 | ((game._progressFlags >> 4) & 1)));
		s_state._inputEnabled = false;
		game.setWaitCursor();
	}
}

// Scene3104_handleMessage (452A20): the click on the scene
void handleClick(Game &game, Message *message, bool taken) {
	const int x = g_ngi->_sceneRect.left + message->_x;
	const int y = g_ngi->_sceneRect.top + message->_y;

	if (taken)
		return;

	s_state._heldItem = heldItemId(game);

	if (s_state._inputEnabled) {
		const int id = static_cast<uint16>(game._scene->clickHit(x, y));
		bool walk = true;

		if (id > 2018) {
			if (id > kObject3115) {
				walk = id != 3194 && id != kPictureId;
			} else if (id == kObject3115) {
				walk = false;
			} else if (id == kShamanHeadId) {
				clickShamanHead(game);
				walk = false;
			}
		} else if (id == 2018) {
			parrotItemQueue(game, true);
			walk = false;
		} else if (id == kHeroId) {
			useHeldItem(game, s_state._heldItem);
			walk = false;
		}

		if (walk && !s_state._heldItem)
			walkTo(game, x, y);
	}

	if (s_state._heldItem) {
		game._statusBar->_inventory->dropHeld(false);
		s_state._heldItem = 0;
	}
}

// Scene3104_handleMessage (452A20): the message 2004 of the parrot
void handleParrotCommand(Game &game, Message *message) {
	switch (message->_z) {
	case 0: {
		AniObject *parrot = aniOf(game, kParrotId);

		game._parrot.start(static_cast<int>(parrot->_z), kParrotId, parrot->pivotX(), parrot->pivotY());
		chooseSpeechSet(game);
		break;
	}

	case 1:
		game._parrot.attach();
		game._parrot.leave();
		break;

	case 3:
	case 5:
		game._parrot.attach();
		game.post(new Message(kParrotId, 1012, 0, 0, 1048, 1, 0, 0, 0));
		break;

	case 4:
		game._parrot.release();
		Ani::setStepMove(aniOf(game, kParrotId), 0, 0, 2, 0);
		break;

	case 6:
		game._parrot.release();
		break;

	case 7:
		s_state._parrotTalks = false;
		s_state._timerParrot->stop();
		break;

	case 8:
		s_state._parrotTalks = true;
		s_state._timerParrot->start();
		break;

	default:
		break;
	}
}

// Scene3104_handleMessage (452A20): the message 2102 of the timer of the parrot
void handleTimer(Game &game, Message *message) {
	const int id = static_cast<uint16>(message->_parentId);
	AniObject *parrot = aniOf(game, id);

	if (id != kParrotId || !s_state._parrotTalks || !parrot || (parrot->_flags & 1))
		return;

	MessageQueue *queue = nullptr;

	if (randomNumber() % 2) {
		queue = libraryQueue(game, 3231);
	} else {
		uint16 soundId = 0;

		if (game._parrot.playNextSpeech(soundId, 213, parrot)) {
			queue = libraryQueue(game, 3232);
			setCommandZ(queue, 0, soundId);
		}
	}

	if (queue)
		Ani::queueMessageQueue(parrot, queue);
}

// Scene3104_handleMessage (452A20): the message 2103, the click on an object
void handleObjectClick(Game &game, Message *message) {
	const int id = static_cast<uint16>(message->_parentId);

	if (id == 151) {
		game.post(new Message(0, 2000, 0, 0, 0, 1, 0, 0, 0));
	} else if (id == kObject3115) {
		AniObject *ani = aniOf(game, id, message->_param);

		// crash guard: the original takes the animation without a test
		if (ani && !(ani->_flags & 1))
			Ani::queueMessageQueue(ani, copyQueue(game._scene, 3120));
	} else if (id == kPictureId) {
		Inventory *inventory = game._statusBar->_inventory.get();

		if (!inventory->itemState(13)) {
			inventory->addItem(13, true);
			game._scene->pictureById(kPictureId, 0)->setPos(-1000, -1000);
			turnToAni(game, kShamanHeadId, kHeroId);
		}
	}
}

// Scene3104_handleMessage (452A20): the message 1012
void handleMovementEnd(Game &game, Message *message) {
	const int id = static_cast<uint16>(message->_parentId);

	if (id == kHeroId) {
		if (message->_z == 319) {
			if (g_ngi->_sceneRect.left > 140 && !s_state._shamanSeen) {
				s_state._shamanSeen = true;
				Ani::queueMessageQueue(game._hero, copyQueue(game._scene, 4452));
			}
		} else if (message->_z == 3880 || message->_z == 3883) {
			game._statusBar->_inventory->setItemState(19, 0);
			game._statusBar->_inventory->addItem(19, true);
		}
	} else if (id == kParrotId) {
		game._parrot.onMovementEnd(message);
	} else if (id == kShamanId && message->_z == 112) {
		game._progressFlags |= 0x10;
	}
}

// Scene3104_handleMessage (452A20)
void handler(Game &game, Message *message) {
	Game::globalHandler(game, message);

	const bool taken = game._statusBar->_inventory->handleMessage(message);

	switch (message->_cmd) {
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
		handleTimer(game, message);
		break;

	case 2103:
		handleObjectClick(game, message);
		break;

	default:
		break;
	}
}

// Scene3104_init (453850)
void init(Game &game) {
	Scene *scene = game._scene;
	StatusBar *bar = game._statusBar.get();
	Inventory *inventory = bar->_inventory.get();

	g_ngi->_scrollSpeed = 4;
	game._hero = aniOrLibrary(game, kHeroId);
	aniOrLibrary(game, kParrotId);
	game._handler = handler;
	runQueue(libraryQueue(game, 2756, true));

	if (game._parrotPresent) {
		MessageQueue *queue;

		if (game._progressFlags & 0x10) {
			queue = libraryQueue(game, 2757, true);
			setCommandY(queue, 0, 345);
			setCommandZ(queue, 0, 40);
		} else {
			queue = copyQueue(scene, 4453);
		}

		runQueue(queue);
	}

	if (!(game._progressFlags & 0x10))
		runQueue(copyQueue(scene, 3114));

	runQueue(copyQueue(scene, 3220));
	game._parrot.setRightLimit(500);
	game._parrot.setLeftLimit(-200);
	game._parrot.setLeftEdgeFree(1);
	game._parrot.setRightEdgeFree(0);
	game._parrot.setHoverOffset(60);
	game._scrollLimits.init(scene, false, true);
	s_state._inputEnabled = false;
	game.setWaitCursor();
	setWalkLimits(300, 0);
	bar->setup(1030, 6, 100, 1821, 1029, 0, 0, 0, 0);
	inventory->setPage(0);
	inventory->resetPage();

	PictureObject *picture = scene->pictureById(kPictureId, 0);

	// crash guard: the original takes the picture without a test
	if (picture) {
		if (inventory->itemState(13)) {
			picture->setPos(1000, 1000);
		} else {
			picture->_z = 300;
			picture->setPos(858, 246);
		}
	}

	aniOf(game, kObject3115)->_shadowsOn = 0;
	aniOf(game, kShamanHeadId)->_shadowsOn = 0;
	aniOf(game, kShamanId)->_shadowsOn = 0;
	s_state._heldItem = 0;
	s_state._timerParrot = game.addTimedCommand(new Message(kParrotId, 2102, 0, 0, 0, 1, 0, 0, 0), 63, 1008, false, 0);
	chooseSpeechSet(game);
	s_state._parrotTalks = false;
	startRightStagesMusic(game);
}

}

void registerScene3104(Game &game) {
	game.registerStage(19, init);
	savedSlots().bind(0x4F0E64, s_state._shamanSeen);
}

} // End of namespace Barmalei2000

} // End of namespace NGI
