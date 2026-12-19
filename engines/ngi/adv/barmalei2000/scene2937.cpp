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
#include "ngi/adv/barmalei/scenetools.h"
#include "ngi/adv/barmalei2000/boy.h"
#include "ngi/adv/barmalei2000/inventory.h"
#include "ngi/adv/barmalei2000/scene2937.h"
#include "ngi/adv/barmalei2000/scenes.h"
#include "ngi/adv/barmalei2000/stagetools.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {

namespace Barmalei2000 {

namespace {

enum {
	kBoyId = 430,
	kParrotId = 560,
	kMonkeyId = 2938,
	kBananaId = 2947,
	kHelperItem = 3080
};

// unk_4E2B60, unk_4E2B80: the lines of the parrot
const uint16 kParrotLines[14] = {8104, 8105, 8106, 8107, 8108, 8109, 8110, 8111, 8112, 8113, 8114, 8115, 8116, 8117};
const int kParrotGate[14] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};

// Scene2937_handleMessage (4519C0): the cursor over the scene
void chooseCursor(Game &game) {
	MonkeyState &state = monkeyState();
	const Common::Rect &view = g_ngi->_sceneRect;
	const int x = game._mouse.x + view.left;
	const int y = game._mouse.y + view.top;

	game._statusBar->_inventory->cursor();

	const int id = static_cast<uint16>(game._scene->hitTest(x, y, nullptr));
	int cursor;

	if (id > 2018) {
		if ((id != kMonkeyId && id != kBananaId) || state._done)
			cursor = edgeCursor(game, x, y);
		else
			cursor = kCursorHand;
	} else if (id != 2018) {
		if (id == kBoyId)
			cursor = heldItemCursor(game);
		else
			cursor = edgeCursor(game, x, y);
	} else {
		cursor = kCursorHand;
	}

	game.setCursor(cursor);
}

// Scene2937_handleMessage (4519C0): the click on the monkey, it waves
void clickMonkey(Game &game) {
	MonkeyState &state = monkeyState();

	if (state._done)
		return;

	AniObject *monkey = aniOf(game, kMonkeyId);

	// crash guard: the original takes the animation without a test
	if (monkey && !(monkey->_flags & 1))
		Ani::queueMessageQueue(monkey, copyQueue(game._scene, 2944, 0));
}

// Scene2937_handleMessage (4519C0): the click on the banana, with the item 3080 the monkey is fed
void clickBanana(Game &game) {
	MonkeyState &state = monkeyState();

	if (state._heldItem == kHelperItem) {
		AniObject *banana = aniOf(game, kBananaId);

		// crash guard: the original takes the animation without a test
		if (banana && !(banana->_flags & 1)) {
			runQueue(copyQueue(game._scene, 2948, 0));
			state._done = true;
			game._progressFlags |= 2;
			turnToAni(game, kBananaId, kBoyId);
			game._statusBar->_inventory->dropHeld(true);

			AniObject *monkey = aniOf(game, kMonkeyId);

			// crash guard: the original takes the animation without a test
			if (monkey)
				Ani::setStatic(monkey, 2163);
		}
	} else {
		gestureAtAni(game, kBananaId, kBoyId);
	}
}

// Scene2937_handleMessage (4519C0): a click
void handleClick(Game &game, Message *msg, bool taken) {
	MonkeyState &state = monkeyState();
	const int x = msg->_x + g_ngi->_sceneRect.left;
	const int y = msg->_y + g_ngi->_sceneRect.top;

	// dword_4F0C7C (a box that shows the click) is never set
	if (taken)
		return;

	state._heldItem = heldItemId(game);

	if (state._inputEnabled) {
		const int id = game._scene->clickHit(x, y);
		bool walk = false;

		if (id > 2018) {
			if (id == kMonkeyId)
				clickMonkey(game);
			else if (id == kBananaId)
				clickBanana(game);
			else
				walk = true;
		} else if (id == 2018) {
			parrotItemQueue(game, true);
		} else if (id == kBoyId) {
			useHeldItem(game, state._heldItem);
		} else {
			walk = true;
		}

		if (walk && !state._heldItem) {
			MessageQueue *queue = buildWalkQueueLimited(game, false, 330, x, y, 50);

			if (queue)
				runOnObject(game._hero, queue);
		}
	}

	if (state._heldItem) {
		game._statusBar->_inventory->dropHeld(false);
		state._heldItem = 0;
	}
}

// Scene2937_handleMessage (4519C0): the message 2004 of the parrot
void parrotCommand(Game &game, Message *msg) {
	MonkeyState &state = monkeyState();

	switch (msg->_z) {
	case 0: {
		AniObject *parrot = aniOf(game, kParrotId);

		// crash guard: the original takes the animation without a test
		if (!parrot)
			break;

		if (state._progress || (game._progressFlags & 2)) {
			game._parrot.start(static_cast<int>(parrot->_z), kParrotId, parrot->pivotX(), parrot->pivotY());
			game._parrot.setSpeechList(14, kParrotLines, kParrotGate);
			game._parrot.setSpeechFlags(2);
		} else {
			Ani::queueMessageQueue(parrot, nullptr);
			Ani::startAnim(parrot, 1048, 0);
		}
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

	case 4: {
		game._parrot.release();

		AniObject *parrot = aniOf(game, kParrotId);

		// crash guard: the original takes the animation without a test
		if (parrot)
			Ani::setStepMove(parrot, 0, 0, 2, 0);
		break;
	}

	case 6:
		game._parrot.release();
		break;

	default:
		break;
	}
}

// Scene2937_handleMessage (4519C0): the message 2100
void handleInput(Game &game, Message *msg) {
	MonkeyState &state = monkeyState();

	if (static_cast<int16>(msg->_parentId) == kMonkeyId) {
		if (state._timer)
			state._timer->startAt(-1);
	} else if ((game._progressFlags & 2) || state._progress || !msg->_z) {
		state._inputEnabled = msg->_z;

		if (!state._inputEnabled)
			game.setWaitCursor();
	} else if (msg->_z == 7) {
		state._inputEnabled = 1;
		state._progress = true;
	}
}

// Scene2937_handleMessage (4519C0): the message 2102
void handleTimer(Game &game, Message *msg) {
	MonkeyState &state = monkeyState();
	const int pid = static_cast<uint16>(msg->_parentId);
	AniObject *ani = aniOf(game, pid, msg->_param);

	if (pid == 1163) {
		randomBird(game);
	} else if (pid == kMonkeyId && !state._done && randomNumber() % 2) {
		int queueId;

		if (randomNumber() % 3) {
			queueId = randomNumber() % 2 ? 2939 : 2942;
		} else {
			const int choice = randomNumber() % 3;

			if (choice == 0)
				queueId = 2943;
			else if (choice == 1)
				queueId = 2944;
			else
				queueId = 4303;
		}

		MessageQueue *queue = copyQueue(game._scene, queueId, 0);

		if (queueId == 4303)
			setCommandZ(queue, 0, randomNumber() % 4 + 8167);

		queueOn(ani, queue);
	}
}

// Scene2937_handleMessage (4519C0)
void handler(Game &game, Message *msg) {
	Inventory *inventory = game._statusBar->_inventory.get();

	Game::globalHandler(game, msg);

	const bool taken = inventory->handleMessage(msg);
	const int pid = static_cast<uint16>(msg->_parentId);

	switch (msg->_cmd) {
	case 285:
		if (pid == kBoyId)
			boyMovementEnd(game);
		else if (pid == 2018)
			parrotPickup(game);
		break;

	case 1001:
		handleClick(game, msg, taken);
		break;

	case 1008:
		if (exitDirection(game) == 1) {
			game._keepMusic = true;
			game._exitCode = 2;
			game.sceneEnd();
		} else if (game._active && !game._menu && monkeyState()._inputEnabled) {
			chooseCursor(game);
		}
		break;

	case 1012:
		if (pid == kBoyId) {
			if (msg->_z == 3880 || msg->_z == 3883) {
				inventory->setItemState(19, 0);
				inventory->addItem(19, true);
			}
		} else if (pid == kParrotId) {
			game._parrot.onMovementEnd(msg);
		}
		break;

	case 2004:
		if (pid == kParrotId)
			parrotCommand(game, msg);
		break;

	case 2100:
		handleInput(game, msg);
		break;

	case 2102:
		handleTimer(game, msg);
		break;

	case 2103:
		if (pid == 151)
			game.post(new Message(0, 2000, 0, 0, 0, 1, 0, 0, 0));
		break;

	default:
		break;
	}
}

// Scene2937_init (452590)
void init(Game &game) {
	MonkeyState &state = monkeyState();
	Inventory *inventory = game._statusBar->_inventory.get();
	Scene *scene = game._scene;

	game._hero = aniOrLibrary(game, kBoyId);
	aniOrLibrary(game, kParrotId);
	state._timer = game.addTimedCommand(new Message(kMonkeyId, 2102, 0, 0, 0, 1, 0, 0, 0), 12, 1008, false, 0);
	game._handler = handler;
	startHelperTimer(game);

	MessageQueue *queue = libraryQueue(game, 2756, true);

	setCommandY(queue, 1, 355);
	runQueue(queue);
	queue = libraryQueue(game, 2757, true);
	setCommandY(queue, 0, 375);
	runQueue(queue);
	state._done = (game._progressFlags & 2) != 0;

	if (!(game._progressFlags & 2)) {
		if (state._progress) {
			queue = copyQueue(scene, 2941, 0);
			setCommandZ(queue, 3, randomNumber() % 4 + 8167);
		} else {
			queue = copyQueue(scene, 4302, 0);
		}

		runQueue(queue);
		scene->update(0);
	}

	game._parrot.setRightLimit(400);
	game._parrot.setLeftLimit(-200);
	game._parrot.setLeftEdgeFree(1);
	game._parrot.setRightEdgeFree(0);
	game._parrot.setHoverOffset(60);
	game._scrollLimits.init(scene, false, true);
	state._inputEnabled = 0;
	game.setWaitCursor();
	setWalkLimits(300, 0);
	game._statusBar->setup(1030, 6, 100, 1821, 1029, 0, 0, 0, 0);
	inventory->setPage(0);
	inventory->resetPage();

	AniObject *banana = aniOf(game, kBananaId);
	AniObject *monkey = aniOf(game, kMonkeyId);

	// crash guard: the original takes the animations without a test
	if (banana)
		banana->_shadowsOn = 0;

	if (monkey)
		monkey->_shadowsOn = 0;

	state._heldItem = 0;
	startLeftStagesMusic(game);
}

} // End of anonymous namespace

MonkeyState &monkeyState() {
	static MonkeyState state;

	return state;
}

void registerScene2937(Game &game) {
	game.registerStage(16, init);
}

} // End of namespace Barmalei2000

} // End of namespace NGI
