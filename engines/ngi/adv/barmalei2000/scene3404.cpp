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
#include "ngi/adv/barmalei2000/scenes.h"
#include "ngi/adv/barmalei2000/stagetools.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {

namespace Barmalei2000 {

namespace {

enum {
	kHeroId = 3439,
	kParrotId = 560,
	kHelperId = 1163,
	kRopeId = 3412,
	kObject3413 = 3413,
	kObject3440 = 3440,
	kWellScene = 183
};

// unk_4E39E0: the statics that the hero takes from the animation 430
const uint16 kHeroStatics[20] = {
	317, 16701, 212, 16596, 215, 312, 800, 17184, 111, 16495, 986, 17370, 138, 16522, 1325, 3882, 17709, 20266, 0, 0
};
// word_4E3A08, unk_4E3A78, word_4E3AE8: the movements and the statics at their ends
const uint16 kHeroMovements[56] = {
	318, 322, 309, 314, 315, 253, 259, 316, 320, 319, 321, 213, 216, 313, 625, 596, 807, 808, 1041, 3177, 3178, 3266, 109, 255,
	254, 2778, 4002, 2779, 2781, 331, 3286, 332, 3287, 1186, 1182, 1183, 3289, 3284, 3288, 345, 346, 3499, 3881, 1326, 3880, 3886,
	3884, 3885, 3883, 1988, 4474, 4411, 4413, 4412, 4414, 0
};
const uint16 kHeroPrev[56] = {
	16461, 0, 77, 77, 77, 77, 16461, 77, 0, 0, 0, 0, 0, 0, 0, 16461, 77, 77, 16461, 16461, 16461, 16461, 0, 0,
	16461, 77, 0, 16461, 0, 77, 0, 16461, 0, 0, 0, 0, 0, 0, 0, 0, 0, 77, 0, 0, 0, 16461, 0, 0,
	0, 77, 16461, 77, 77, 16461, 16461, 0
};
const uint16 kHeroNext[56] = {
	0, 16461, 0, 0, 0, 16461, 77, 0, 77, 0, 0, 0, 0, 0, 0, 0, 77, 77, 16461, 16461, 16461, 16461, 0, 0,
	0, 0, 77, 0, 16461, 0, 77, 0, 16461, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 77, 0, 0, 0,
	16461, 77, 16461, 77, 77, 16461, 16461, 0
};

// unk_4E3870 and unk_4E3890: the lines of the parrot on the way out of the well, and the gates
const uint16 kSpeechLong[14] = {
	8104, 8105, 8106, 8107, 8108, 8109, 8110, 8111, 8112, 8113, 8114, 8115, 8116, 8117
};
const int kGateLong[14] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 };
// unk_4E39C0 and unk_4E39C8: the lines when the stage is entered from the left
const uint16 kSpeechFromLeft[2] = { 8173, 8174 };
const int kGateFromLeft[2] = { 1, 1 };
// unk_4E39D0 and unk_4E39D4: the line when the stage is entered from the right
const uint16 kSpeechFromRight[1] = { 8172 };
const int kGateFromRight[1] = { 1 };

// wellout_ropeX, wellout_ropeY (Scene3404_initPointRopeWalk 461570): the hero at the rope
const int kRopeX = 415;
const int kRopeY = 349;

// the variables of the stage that only its code uses
struct State {
	/** wellout_inputEnabled */
	bool _inputEnabled = false;
	/** wellout_ropeLowered: the rope hangs down the well */
	bool _ropeLowered = false;
	/** wellout_heldItem: the picture of the held item at the click, 0 without one */
	uint16 _heldItem = 0;
	/** wellout_speechCount, wellout_speechIds, wellout_speechFlags */
	int _speechCount = 0;
	const uint16 *_speechIds = nullptr;
	const int *_speechGates = nullptr;
	/** wellout_timer1163: the timed message of the helper animation */
	TimedCommand *_timerHelper = nullptr;
};

State s_state;

// Scene3404_handleMessage (4615A0): the message 2004 of the parrot
void handleParrotCommand(Game &game, Message *message) {
	switch (message->_z) {
	case 0: {
		AniObject *parrot = aniOf(game, kParrotId);

		game._parrot.start(static_cast<int>(parrot->_z), kParrotId, parrot->pivotX(), parrot->pivotY());

		if (game._progressFlags & 0x40) {
			chooseSpeechSet(game);
			break;
		}

		game._parrot.setSpeechList(s_state._speechCount, s_state._speechIds, s_state._speechGates);

		if (s_state._speechCount == 14)
			game._parrot.setSpeechFlags(2);
		else
			game._parrot.setSpeechFlags(1);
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

	default:
		break;
	}
}

// Scene3404_handleMessage (4615A0): the message 2000 of an animation
void handleSignal(Game &game, Message *message) {
	if (static_cast<uint16>(message->_parentId) != kParrotId || message->_z != 177)
		return;

	if (game._progressFlags & 0x40) {
		chooseSpeechSet(game);
	} else {
		game._parrot.setSpeechList(14, kSpeechLong, kGateLong);
		game._parrot.setSpeechFlags(2);
	}
}

// Scene3404_handleMessage (4615A0): the message 2102 of the timer of the helper animation
void handleTimer(Game &game, Message *message) {
	AniObject *helper = aniOf(game, static_cast<uint16>(message->_parentId), message->_param);

	if (static_cast<uint16>(message->_parentId) != kHelperId)
		return;

	if (s_state._ropeLowered) {
		if (!(randomNumber() % 5))
			randomBird(game);

		return;
	}

	// crash guard: the original takes the animation without a test
	if (!helper || !((randomNumber() % 3 || message->_z == 1) && !(helper->_flags & 1)))
		return;

	const int queueId = randomNumber() % 2 ? 3406 : 3415;
	MessageQueue *queue = copyQueue(game._scene, queueId, 1);

	if (queueId == 3415) {
		int count = randomNumber() % 4;

		for (int i = 0; i < count; i++) {
			Command *command = queue ? queue->getCommandByIndex(1) : nullptr;

			// crash guard: the original copies the command without a test
			if (command)
				queue->addCommandToEnd(new Command(command));
		}
	}

	Ani::queueMessageQueue(helper, queue);
}

// Scene3404_handleMessage (4615A0): the cursor of the object under the mouse
void updateCursor(Game &game) {
	// GetCursor is never empty here
	if (!game._active || game._menu || !s_state._inputEnabled)
		return;

	game._statusBar->_inventory->cursor();

	const int x = game._mouse.x + g_ngi->_sceneRect.left;
	const int y = game._mouse.y + g_ngi->_sceneRect.top;
	const int id = static_cast<uint16>(game._scene->hitTest(x, y, nullptr));
	int cursor;

	if (id > 3412) {
		if (id == 3413 || id == 3440)
			cursor = kCursorHand;
		else if (id == 3439)
			cursor = heldItemCursor(game);
		else
			cursor = edgeCursor(game, x, y);
	} else if (id == 3412) {
		if (!s_state._ropeLowered)
			cursor = kCursorHand;
		else
			cursor = edgeCursor(game, x, y);
	} else if (id == 2018) {
		cursor = kCursorHand;
	} else {
		cursor = edgeCursor(game, x, y);
	}

	game.setCursor(cursor);
}

// Scene3404_handleMessage (4615A0): every tick, the exit and the cursor
void handleTick(Game &game) {
	const int direction = exitDirection(game);

	if (direction) {
		if (direction == 2) {
			game._exitCode = 3;

			if (!(game._progressFlags & 0x40))
				game._keepMusic = true;
		} else {
			game._exitCode = 1;
			game._keepMusic = true;
		}

		game.sceneEnd();

		return;
	}

	updateCursor(game);
}

// Scene3404_handleMessage (4615A0): the click on the object 3412
void clickRope(Game &game) {
	Inventory *inventory = game._statusBar->_inventory.get();

	if (s_state._heldItem != 3083) {
		gestureAtAni(game, kRopeId, kHeroId);

		return;
	}

	AniObject *rope = aniOf(game, kRopeId);

	// crash guard: the original takes the animation without a test
	if (!rope || (rope->_flags & 1))
		return;

	Ani::setStatic(aniOf(game, kHelperId), 139);
	runQueue(copyQueue(game._scene, 3416));
	game._progressFlags |= 4;
	s_state._ropeLowered = true;
	inventory->dropHeld(true);
	s_state._heldItem = 0;
	turnToAni(game, kRopeId, kHeroId);
}

// Scene3404_handleMessage (4615A0): the click on the object 3440
void clickObject3440(Game &game) {
	MessageQueue *queue;

	if (!game._parrotPresent) {
		gestureSound(game, 0, 0, game._hero->_id & 0xFFFF);

		return;
	}

	queue = buildWalkQueueLimited(game, true, 349, kRopeX, kRopeY, 50, -1, -1, 0);

	if (!queue) {
		queue = copyQueue(game._scene, 3443);
		Ani::queueMessageQueue(game._hero, queue);

		return;
	}

	appendCommand(queue, 0, 18, 3443, 0, 0, 0, 1);
	runOnObject(game._hero, queue);
}

// Scene3404_handleMessage (4615A0): the click on the scene
void handleClick(Game &game, Message *message, bool taken) {
	const int x = g_ngi->_sceneRect.left + message->_x;
	const int y = g_ngi->_sceneRect.top + message->_y;
	Inventory *inventory = game._statusBar->_inventory.get();

	if (taken)
		return;

	s_state._heldItem = heldItemId(game);

	if (s_state._inputEnabled) {
		const int id = static_cast<uint16>(game._scene->clickHit(x, y));
		bool walk = false;

		if (id > 2018) {
			switch (id) {
			case kRopeId:
				clickRope(game);
				break;

			case kObject3413:
				if (s_state._heldItem == 3445) {
					runQueue(copyQueue(game._scene, 3441));
					inventory->dropHeld(true);
					s_state._heldItem = 0;
				}
				break;

			case kHeroId:
				useHeldItem(game, s_state._heldItem);
				break;

			case kObject3440:
				clickObject3440(game);
				break;

			default:
				walk = true;
				break;
			}
		} else if (id == 2018) {
			parrotItemQueue(game, false);
		} else if (id == kHelperId) {
			game.post(new Message(kHelperId, 2102, 0, 0, 1, 1, 0, 0, 0));
		} else {
			walk = true;
		}

		if (walk && !s_state._heldItem) {
			if (x >= 500 && !game._parrotPresent) {
				gestureSound(game, 0, 0, game._hero->_id & 0xFFFF);
			} else {
				MessageQueue *queue = buildWalkQueueLimited(game, false, 330, x, y, 50, -1, -1, 0);

				if (queue)
					runOnObject(game._hero, queue);
			}
		}
	}

	if (s_state._heldItem) {
		inventory->dropHeld(false);
		s_state._heldItem = 0;
	}
}

// Scene3404_handleMessage (4615A0): the message 285, the end of a movement started by the scene
void handleMovementDone(Game &game, Message *message) {
	const int id = static_cast<uint16>(message->_parentId);

	if (id == 2018) {
		parrotPickup(game);

		return;
	}

	if (id != kHeroId)
		return;

	const int movement = game._hero->currMovement() ? game._hero->currMovement()->_id & 0xFFFF : 0;

	if (movement > 4318) {
		if (movement >= 4411 && (movement <= 4414 || movement == 4474)) {
			boyMovementEnd(game);

			return;
		}
	} else if (movement == 4318 || movement == 1988) {
		boyMovementEnd(game);

		return;
	}

	Ani::setStaticsAt(aniOf(game, kObject3440), -1, -1, -1, 0);
}

// Scene3404_handleMessage (4615A0): the message 1011
void handleMovementStart(Game &game, Message *message) {
	if (static_cast<uint16>(message->_parentId) != kHeroId)
		return;

	if (message->_z == 2760) {
		game._hero->_shadowsOn = 0;
	} else if (message->_z == 2761) {
		AniObject *object = aniOf(game, kObject3440);

		Ani::gotoMovementEnd(object);
		Ani::stopAnimPlain(object);
	}
}

// Scene3404_handleMessage (4615A0): the message 1012
void handleMovementEnd(Game &game, Message *message) {
	const int id = static_cast<uint16>(message->_parentId);

	if (id == kParrotId) {
		game._parrot.onMovementEnd(message);

		return;
	}

	if (id != kHeroId)
		return;

	const int movement = message->_z;

	if (movement > 3880) {
		if (movement != 3883)
			return;
	} else if (movement != 3880) {
		if (movement == 2760)
			Ani::startAnimEx(aniOf(game, kObject3440), 866, 0);
		else if (movement == 2761)
			game._hero->_shadowsOn = 1;

		return;
	}

	game._statusBar->_inventory->setItemState(19, 0);
	game._statusBar->_inventory->addItem(19, true);
}

// Scene3404_handleMessage (4615A0)
void handler(Game &game, Message *message) {
	Game::globalHandler(game, message);

	const bool taken = game._statusBar->_inventory->handleMessage(message);

	switch (message->_cmd) {
	case 130:
		if (message->_z == 12) {
			game._exitCode = 2;
			game.sceneEnd();
		}
		break;

	case 284:
		Ani::hide(aniOf(game, kObject3440));
		break;

	case 285:
		handleMovementDone(game, message);
		break;

	case 1001:
		handleClick(game, message, taken);
		break;

	case 1008:
		handleTick(game);
		break;

	case 1011:
		handleMovementStart(game, message);
		break;

	case 1012:
		handleMovementEnd(game, message);
		break;

	case 2000:
		handleSignal(game, message);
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
		if (static_cast<uint16>(message->_parentId) == 151)
			game.post(new Message(0, 2000, 0, 0, 0, 1, 0, 0, 0));
		break;

	default:
		break;
	}
}

// Scene3404_init (462590): the hero takes two movements of the animation 184 of the scene 183
void borrowClimbMovements(Game &game) {
	AniObject *source = game.sceneById(kWellScene)->aniById(184, 0);
	AniObject *hero = game._hero;
	Statics *statics = hero->getStatic(187);
	static const int kMovements[2] = { 186, 2755 };

	// crash guard: the original takes the animation without a test
	if (!source)
		return;

	for (int i = 0; i < 2; i++) {
		Movement *movement = source->getMovement(kMovements[i]);

		// crash guard: the original takes the movement without a test
		if (!movement)
			continue;

		movement->_prevStatic = statics;
		movement->_nextStatic = statics;
		Ani::addMovement(hero, movement);
	}
}

// Scene3404_init (462590): the queue of the hero that comes in, by the exit of the stage before
void enterFromSide(Game &game) {
	Scene *scene = game._scene;
	Inventory *inventory = game._statusBar->_inventory.get();
	MessageQueue *queue;

	if (game._exitCode == 0) {
		queue = libraryQueue(game, 2756, true);
		setCommandY(queue, 1, 353);
		Ani::setQueueObject(queue, kHeroId, 0);
		runQueue(queue);

		if (game._parrotPresent) {
			queue = libraryQueue(game, 2757, true);
			setCommandY(queue, 0, 373);
			runQueue(queue);
			s_state._speechCount = 2;
			s_state._speechIds = kSpeechFromLeft;
			s_state._speechGates = kGateFromLeft;
		}
	} else if (game._exitCode == 1) {
		MessageQueue *entry;

		if (stageVars()._wellRopeUsed) {
			setTemplateQueue(scene, 4286, 1671, 1);

			// crash guard: the original copies the animation without a test
			if (AniObject *source = aniOf(game, 1671))
				scene->enterAni(new AniObject(source), true);

			entry = copyQueue(scene, 4288);
		} else {
			runQueue(copyQueue(scene, 3442));
			entry = libraryQueue(game, 2759, true);
			setCommandPos(entry, 0, 900, 369);
		}

		runQueue(entry);
		s_state._speechCount = 14;
		s_state._speechIds = kSpeechLong;
		s_state._speechGates = kGateLong;

		AniObject *object = aniOf(game, kObject3440);

		Ani::update(object);
		Ani::startAnimEx(object, 866, 0);
		game._hero->_shadowsOn = 0;
	} else if (game._exitCode == 3) {
		queue = libraryQueue(game, 2758, true);
		setCommandPos(queue, 1, 900, 349);
		Ani::setQueueObject(queue, kHeroId, 0);
		runQueue(queue);

		if (game._parrotPresent) {
			queue = libraryQueue(game, 2759, true);
			setCommandPos(queue, 0, 900, 369);
			runQueue(queue);
			s_state._speechCount = 1;
			s_state._speechIds = kSpeechFromRight;
			s_state._speechGates = kGateFromRight;
		}
	}

	if (game._exitCode != 1 && inventory->itemState(18) == 2)
		runQueue(copyQueue(scene, 3442));
}

// Scene3404_init (462590)
void init(Game &game) {
	Scene *scene = game._scene;
	StatusBar *bar = game._statusBar.get();
	Inventory *inventory = bar->_inventory.get();

	game._hero = scene->aniById(kHeroId, 0);
	game._borrow.borrowMovements(kHeroStatics, kHeroMovements, kHeroPrev, kHeroNext);

	if (inventory->itemState(18))
		borrowClimbMovements(game);

	aniOrLibrary(game, kParrotId);
	game._faList = sceneFa(game);
	addFaAnis(game, sceneFa(game));
	game._handler = handler;

	if (!(game._progressFlags & 0x40))
		startHelperTimer(game);

	enterFromSide(game);

	s_state._ropeLowered = (game._progressFlags & 0x44) != 0;

	if (!s_state._ropeLowered) {
		runQueue(copyQueue(scene, 3411));
		scene->update(0);
	}

	if (!(game._progressFlags & 0x40)) {
		s_state._timerHelper = game.addTimedCommand(new Message(kHelperId, 2102, 0, 0, 0, 1, 0, 0, 0), 10, 1008, false, 0);
		s_state._timerHelper->startAt(-1);
	}

	game._parrot.setRightLimit(1000);
	game._parrot.setLeftLimit(600);
	game._parrot.setRightEdgeFree(1);
	game._parrot.setLeftEdgeFree(0);
	game._parrot.setHoverOffset(60);

	if (stageVars()._leftToWays1) {
		game._scrollLimits.init(scene, true, true);
		setWalkLimits(0, 0);
	} else {
		game._scrollLimits.init(scene, true, false);
		setWalkLimits(0, 450);
	}

	s_state._inputEnabled = false;
	game.setWaitCursor();
	bar->setup(1030, 6, 100, 1821, 1029, 0, 0, 0, 0);
	inventory->setPage(0);
	inventory->resetPage();
	aniOf(game, kHelperId)->_shadowsOn = 0;
	aniOf(game, kRopeId)->_shadowsOn = 0;
	aniOf(game, kObject3440)->_shadowsOn = 0;
	s_state._heldItem = 0;

	if (game._progressFlags & 0x40)
		startRightStagesMusic(game);
	else
		startLeftStagesMusic(game);
}

}

void registerScene3404(Game &game) {
	game.registerStage(17, init);
}

} // End of namespace Barmalei2000

} // End of namespace NGI
