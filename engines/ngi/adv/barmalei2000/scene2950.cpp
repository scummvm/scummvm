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
#include "ngi/adv/barmalei2000/scene2950.h"
#include "ngi/adv/barmalei2000/scenes.h"
#include "ngi/adv/barmalei2000/stagetools.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {

namespace Barmalei2000 {

namespace {

enum {
	kBoyId = 430,
	kParrotId = 560,
	kElephantId = 2951,
	kRopeId = 2952,
	kItemPicture = 3080,
	kHelperItem = 3101,
	kStatusScene = 965
};

// initStatic_stage14ItemPoint (444E50): where the item lies when it has been dropped
const int kItemX = 460;
const int kItemY = 420;

// unk_4E2038, unk_4E2058: the lines of the parrot
const uint16 kParrotLines[14] = {8104, 8105, 8106, 8107, 8108, 8109, 8110, 8111, 8112, 8113, 8114, 8115, 8116, 8117};
const int kParrotGate[14] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};

// Scene2950_handleMessage (444E80): the cursor over the scene
void chooseCursor(Game &game) {
	ElephantState &state = elephantState();
	const Common::Rect &view = g_ngi->_sceneRect;
	const int x = game._mouse.x + view.left;
	const int y = game._mouse.y + view.top;

	game._statusBar->_inventory->cursor();

	const int id = static_cast<uint16>(game._scene->hitTest(x, y, nullptr));
	int cursor;

	if (id <= 2018) {
		if (id == 2018)
			cursor = kCursorHand;
		else if (id == kBoyId)
			cursor = heldItemCursor(game);
		else
			cursor = edgeCursor(game, x, y);
	} else if (id == kRopeId) {
		cursor = !state._done ? kCursorHand : edgeCursor(game, x, y);
	} else if (id == kItemPicture || id == 4431) {
		cursor = kCursorHand;
	} else {
		cursor = edgeCursor(game, x, y);
	}

	game.setCursor(cursor);
}

// Scene2950_handleMessage (444E80): the click on the picture of the item: the boy walks to it
void clickItem(Game &game) {
	AniObject *boy = game._hero;
	PictureObject *picture = game._scene->pictureById(kItemPicture, 1);

	// crash guard: the original takes the picture without a test
	if (!picture)
		return;

	const Common::Point size = picture->getFullSize();
	int x = size.x / 2 + picture->pivotX();
	const int y = picture->pivotY();
	int turn;

	if (x + 50 >= boy->pivotX()) {
		if (x - 50 <= boy->pivotX()) {
			turn = boy->_flags & 8;
		} else {
			x -= 50;
			turn = 0;
		}
	} else {
		x += 50;
		turn = 1;
	}

	MessageQueue *queue = buildWalkQueueLimited(game, true, 350, x, y, 50);

	if (!queue)
		queue = new MessageQueue(0x913);

	queue->addCommandToEnd(new Command(kBoyId, 17, 2004, 0, 0, turn + 15, 0, 0, 0, 0));
	runOnObject(boy, queue);
}

// Scene2950_handleMessage (444E80): the click on the rope with the item 3101 frees the elephant
void clickRope(Game &game) {
	ElephantState &state = elephantState();

	if (state._heldItem == kHelperItem) {
		AniObject *rope = aniOf(game, kRopeId);

		// crash guard: the original takes the animation without a test
		if (rope && !(rope->_flags & 1)) {
			runQueue(copyQueue(game._scene, 3007, 0));
			game._progressFlags |= 1;
			state._done = true;
			game._statusBar->_inventory->dropHeld(true);
			state._heldItem = 0;
			turnToAni(game, kRopeId, kBoyId);
		}
	} else {
		gestureAtAni(game, kRopeId, kBoyId);
	}
}

// Scene2950_handleMessage (444E80): a click
void handleClick(Game &game, Message *msg, bool taken) {
	ElephantState &state = elephantState();
	const int x = msg->_x + g_ngi->_sceneRect.left;
	const int y = msg->_y + g_ngi->_sceneRect.top;

	// dword_4F0AF0 (a box that shows the click) is never set
	if (taken)
		return;

	state._heldItem = heldItemId(game);

	if (state._inputEnabled) {
		const int id = game._scene->clickHit(x, y);
		bool walk = false;

		if (id <= 2018) {
			if (id == 2018)
				parrotItemQueue(game, true);
			else if (id == kBoyId)
				useHeldItem(game, state._heldItem);
			else
				walk = true;
		} else if (id == kRopeId) {
			clickRope(game);
		} else if (id == kItemPicture) {
			if (!state._heldItem)
				clickItem(game);
		} else if (id == 4431) {
			AniObject *item = aniOf(game, 4431);

			// crash guard: the original takes the animation without a test
			if (!state._heldItem && item && !(item->_flags & 1))
				Ani::startAnim(item, 116, 0);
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

// Scene2950_handleMessage (444E80): the message 2004 of the boy
void boyCommand(Game &game, Message *msg) {
	if (msg->_z == 15) {
		MessageQueue *queue = libraryQueue(game, 2896, false);

		setCommandNumber(queue, 3, 4319);
		setCommandNumber(queue, 4, 4342);
		queueOn(game._hero, queue);
	} else if (msg->_z == 16) {
		MessageQueue *queue = libraryQueue(game, 2897, false);

		setCommandNumber(queue, 3, 4321);
		setCommandNumber(queue, 4, 4343);
		queueOn(game._hero, queue);
	}
}

// Scene2950_handleMessage (444E80): the message 2004 of the parrot
void parrotCommand(Game &game, Message *msg) {
	ElephantState &state = elephantState();

	switch (msg->_z) {
	case 0: {
		AniObject *parrot = aniOf(game, kParrotId);

		// crash guard: the original takes the animation without a test
		if (!parrot)
			break;

		if (state._progress || (game._progressFlags & 1)) {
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

// Scene2950_handleMessage (444E80): the message 2100
void handleInput(Game &game, Message *msg) {
	ElephantState &state = elephantState();

	if (static_cast<int16>(msg->_parentId) == kElephantId) {
		if (state._timer)
			state._timer->startAt(-1);
	} else if ((game._progressFlags & 1) || state._progress || !msg->_z) {
		state._inputEnabled = msg->_z;

		if (!state._inputEnabled)
			game.setWaitCursor();
	} else if (msg->_z == 7) {
		state._inputEnabled = 1;
		state._progress = true;
	}
}

// Scene2950_handleMessage (444E80): the message 2102
void handleTimer(Game &game, Message *msg) {
	ElephantState &state = elephantState();
	const int pid = static_cast<uint16>(msg->_parentId);
	AniObject *ani = aniOf(game, pid, msg->_param);

	if (pid == 1163) {
		randomBird(game);
	} else if (pid == kElephantId && !state._done && randomNumber() % 2) {
		int queueId;

		if (randomNumber() % 5)
			queueId = 2955 - randomNumber() % 2;
		else
			queueId = 4301;

		MessageQueue *queue = copyQueue(game._scene, queueId, 0);

		if (queueId == 4301)
			setCommandZ(queue, 0, randomNumber() % 4 + 8154);

		queueOn(ani, queue);
	}
}

// Scene2950_handleMessage (444E80): the end of a movement
void handleMovementEnd(Game &game, Message *msg) {
	const int pid = static_cast<uint16>(msg->_parentId);
	AniObject *ani = aniOf(game, pid, msg->_param);

	if (pid > kParrotId) {
		if (pid == kElephantId) {
			// crash guard: the original takes the animation without a test
			if (ani && msg->_z == 112)
				ani->_shadowsOn = 1;
		} else if (pid == 4431) {
			stageVars()._itemPictureDropped = true;

			// crash guard: the original takes the animation without a test
			if (ani)
				Ani::hide(ani);

			PictureObject *source = game.sceneById(kStatusScene)->pictureById(kItemPicture, 0);

			// crash guard: the original copies the picture without a test
			if (source) {
				PictureObject *picture = new PictureObject(source);

				game._scene->addPicture(picture);
				picture->_z = 70;
				picture->setPos(kItemX, kItemY);
			}

			turnToAni(game, 4431, kBoyId);
		}
	} else if (pid == kParrotId) {
		game._parrot.onMovementEnd(msg);
	} else if (pid == kBoyId && (msg->_z == 3880 || msg->_z == 3883)) {
		Inventory *inventory = game._statusBar->_inventory.get();

		inventory->setItemState(19, 0);
		inventory->addItem(19, true);
	}
}

// Scene2950_handleMessage (444E80)
void handler(Game &game, Message *msg) {
	Game::globalHandler(game, msg);

	const bool taken = game._statusBar->_inventory->handleMessage(msg);
	const int pid = static_cast<uint16>(msg->_parentId);

	switch (msg->_cmd) {
	case 284: {
		game._statusBar->_inventory->addItem(12, true);

		PictureObject *picture = game._scene->pictureById(kItemPicture, 1);

		if (picture)
			picture->setPos(-1000, -1000);

		AniObject *item = aniOf(game, 4431);

		// crash guard: the original takes the animation without a test
		if (item)
			Ani::hide(item);
		break;
	}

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
			game._exitCode = 0;
			game.sceneEnd();
		} else if (game._active && !game._menu && elephantState()._inputEnabled) {
			chooseCursor(game);
		}
		break;

	case 1012:
		handleMovementEnd(game, msg);
		break;

	case 2004:
		if (pid == kBoyId)
			boyCommand(game, msg);
		else if (pid == kParrotId)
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

// Scene2950_init (445E10)
void init(Game &game) {
	ElephantState &state = elephantState();
	Inventory *inventory = game._statusBar->_inventory.get();
	Scene *scene = game._scene;

	game._hero = aniOrLibrary(game, kBoyId);
	aniOrLibrary(game, kParrotId);
	state._timer = game.addTimedCommand(new Message(kElephantId, 2102, 0, 0, 0, 1, 0, 0, 0), 18, 1008, false, 0);
	game._handler = handler;
	startHelperTimer(game);

	MessageQueue *queue = libraryQueue(game, 2756, true);

	setCommandY(queue, 1, 355);
	runQueue(queue);
	queue = libraryQueue(game, 2757, true);
	setCommandY(queue, 0, 375);
	runQueue(queue);
	state._done = (game._progressFlags & 1) != 0;

	if (!(game._progressFlags & 1)) {
		if (state._progress) {
			queue = copyQueue(scene, 2953, 0);
			setCommandZ(queue, 3, randomNumber() % 4 + 8154);
		} else {
			queue = copyQueue(scene, 4300, 0);
		}

		runQueue(queue);
		scene->update(0);
	}

	game._parrot.setRightLimit(600);
	game._parrot.setLeftLimit(-200);
	game._parrot.setRightEdgeFree(0);
	game._parrot.setLeftEdgeFree(1);
	game._parrot.setHoverOffset(60);
	game._scrollLimits.init(scene, false, true);
	state._inputEnabled = 0;
	game.setWaitCursor();
	setWalkLimits(400, 0);
	game._statusBar->setup(1030, 6, 100, 1821, 1029, 0, 0, 0, 0);
	inventory->setPage(0);
	inventory->resetPage();

	if (!state._done) {
		AniObject *elephant = aniOf(game, kElephantId);
		AniObject *rope = aniOf(game, kRopeId);

		// crash guard: the original takes the animations without a test
		if (elephant)
			elephant->_shadowsOn = 445;

		if (rope)
			rope->_shadowsOn = 0;
	}

	state._heldItem = 0;

	if (stageVars()._helperHintShown && !inventory->itemState(12)) {
		if (stageVars()._itemPictureDropped) {
			const int pictureId = inventory->itemPictureId(12, -1);
			PictureObject *picture = scene->pictureById(pictureId, 1);

			if (!picture) {
				PictureObject *source = game.sceneById(kStatusScene)->pictureById(pictureId, 0);

				// crash guard: the original copies the picture without a test
				if (source) {
					picture = new PictureObject(source);
					scene->addPicture(picture);
				}
			}

			// crash guard: the original takes the picture without a test
			if (picture) {
				picture->setPos(kItemX, kItemY);
				picture->_z = 70;
			}
		} else {
			AniObject *item = aniOf(game, 4431);

			// crash guard: the original takes the animation without a test
			if (item) {
				item->_z = 70;
				Ani::setStaticsAt(item, 412, 59, 116, 0);
				item->_shadowsOn = 0;
			}
		}
	}

	startLeftStagesMusic(game);
}

} // End of anonymous namespace

ElephantState &elephantState() {
	static ElephantState state;

	return state;
}

void registerScene2950(Game &game) {
	game.registerStage(14, init);
}

} // End of namespace Barmalei2000

} // End of namespace NGI
