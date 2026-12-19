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
#include "ngi/adv/barmalei2000/scene3331.h"
#include "ngi/adv/barmalei2000/scenes.h"
#include "ngi/adv/barmalei2000/stagetools.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {

namespace Barmalei2000 {

namespace {

enum {
	kBoyId = 430,
	kParrotId = 560,
	kElephantScene = 2950,
	kMonkeyScene = 2937
};

// Scene3331_initPointLeftPath (45AF30), Scene3331_initPointRightPath (45AF60)
const int kLeftX = 175;
const int kLeftY = 350;
const int kRightX = 630;
const int kRightY = 350;

// unk_4E3330, unk_4E3350: the lines of the parrot; unk_4E3480: the one that it says now and then
const uint16 kParrotLines[14] = {8104, 8105, 8106, 8107, 8108, 8109, 8110, 8111, 8112, 8113, 8114, 8115, 8116, 8117};
const int kParrotGate[14] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};
const uint16 kAmbientLines[1] = {4592};

// Scene3331_startRobberScene (45C0F0): the parrot leaves and the queue 3942 or 3973 plays
void startRobberScene(Game &game, int number) {
	WaysState &state = waysState();

	state._inputEnabled = 0;
	game.setWaitCursor();
	aniOrLibrary(game, 593);

	if (number == 1)
		runQueue(copyQueue(game._scene, 3942, 0));
	else if (number == 2)
		runQueue(copyQueue(game._scene, 3973, 0));

	game._parrot.setSpeechList(0, nullptr, nullptr);
	game._parrot.release();

	AniObject *parrot = aniOf(game, kParrotId);

	// crash guard: the original takes the animation without a test
	if (parrot)
		Ani::hide(parrot);
}

// Scene3331_handleMessage (45AF90): the view follows the boy
void scrollView(Game &game) {
	Scene *scene = game._scene;
	const Common::Rect &view = g_ngi->_sceneRect;
	const int x = game._hero->pivotX();

	if (heroFacesRight(game)) {
		if (x <= view.right - 400 || view.right >= backgroundWidth(scene) - g_ngi->_scrollSpeed) {
			if (scene->_x < 0)
				scene->_x = 0;
		} else {
			scene->_x = g_ngi->_scrollSpeed;
		}
	} else if (x >= view.left + 400) {
		if (scene->_x > 0)
			scene->_x = 0;
	} else {
		scene->_x = -8;
	}
}

// Scene3331_handleMessage (45AF90): the cursor over the scene
void chooseCursor(Game &game) {
	const Common::Rect &view = g_ngi->_sceneRect;
	const int x = game._mouse.x + view.left;
	const int y = game._mouse.y + view.top;

	game._statusBar->_inventory->cursor();

	const int id = static_cast<uint16>(game._scene->hitTest(x, y, nullptr));
	int cursor;

	if (id > 2018) {
		if (id > 4261) {
			cursor = id != 4439 ? edgeCursor(game, x, y) : kCursorHand;
		} else if (id < 4260) {
			if (id == 3432)
				cursor = kCursorLeftUp;
			else if (id == 3434)
				cursor = kCursorRight;
			else
				cursor = edgeCursor(game, x, y);
		} else {
			cursor = kCursorHand;
		}
	} else if (id == 2018) {
		cursor = kCursorHand;
	} else if (id == kBoyId) {
		cursor = heldItemCursor(game);
	} else {
		cursor = edgeCursor(game, x, y);
	}

	game.setCursor(cursor);
}

// Scene3331_handleMessage (45AF90): the end of the stage after the exit to the left
void leaveLeft(Game &game) {
	game._exitCode = 0;
	game._keepMusic = false;

	if (game._sound._music)
		game._keepMusic = leftStagesMusicId(game) == game._sound._music->id();

	game.sceneEnd();
}

// Scene3331_handleMessage (45AF90): the parrot has crossed the left edge, the robbers come
void parrotAtEdge(Game &game, bool second) {
	WaysState &state = waysState();
	AniObject *parrot = aniOf(game, kParrotId);

	// crash guard: the original takes the animation without a test
	if (parrot && parrot->pivotX() < 0) {
		startRobberScene(game, second ? 2 : 1);

		if (second)
			state._robberSecond = true;
		else
			state._robberFirst = true;
	}
}

// Scene3331_handleMessage (45AF90): every tick
void handleTick(Game &game) {
	WaysState &state = waysState();

	if (state._inputEnabled) {
		const int direction = exitDirection(game);

		if (direction) {
			if (direction == 2) {
				game._exitCode = 1;
				game._keepMusic = true;
				game.sceneEnd();
			} else if (state._robberFirst) {
				if (state._robberSecond)
					leaveLeft(game);
				else
					parrotAtEdge(game, true);
			} else {
				parrotAtEdge(game, false);
			}

			return;
		}
	}

	if (game._scene->_sceneId == 3331 && !(randomNumber() % 4))
		playAmbientMessage(game);

	if (game._active && !game._menu && state._inputEnabled)
		chooseCursor(game);

	scrollView(game);
}

// Scene3331_handleMessage (45AF90): the message 130 of the queues
void handleExit(Game &game, Message *msg) {
	StageVars &vars = stageVars();
	const int z = msg->_z;

	if (z == 10) {
		leaveLeft(game);
	} else if (z == 11) {
		if (vars._elefReleased && !vars._helperHintShown) {
			vars._helperHintShown = true;
			enterWays(game, 11);

			return;
		}

		game._exitCode = 3;

		if (!(game._progressFlags & 0x40))
			game._keepMusic = true;

		game.sceneEnd();
	} else if (z == 12) {
		if (vars._elefReleased && !vars._helperHintShown) {
			vars._helperHintShown = true;
			enterWays(game, 12);

			return;
		}

		game._keepMusic = true;
		game._exitCode = 2;
		game.sceneEnd();
	}
}

// Scene3331_handleMessage (45AF90): the click on the way to the left or to the right path
MessageQueue *clickPath(Game &game, int x, int y, int z) {
	MessageQueue *queue = buildWalkQueueLimited(game, true, 350, x, y, 50);

	if (queue) {
		queue->addCommandToEnd(new Command(kBoyId, 17, 2004, 0, 0, z, 0, 0, 0, 0));
		runOnObject(game._hero, queue);
	} else {
		game.post(new Message(kBoyId, 2004, 0, 0, z, 1, 0, 0, 0));
	}

	return queue;
}

// Scene3331_handleMessage (45AF90): a click
void handleClick(Game &game, Message *msg, bool taken) {
	WaysState &state = waysState();
	StageVars &vars = stageVars();
	const int x = msg->_x + g_ngi->_sceneRect.left;
	const int y = msg->_y + g_ngi->_sceneRect.top;

	// dword_4F1050 (a box that shows the click) is never set
	if (taken)
		return;

	state._heldItem = heldItemId(game);

	if (state._inputEnabled) {
		const int id = game._scene->clickHit(x, y);
		bool walk = false;

		if (id <= 2018) {
			if (id == 2018)
				parrotItemQueue(game, randomNumber() % 2 != 0);
			else if (id == kBoyId)
				useHeldItem(game, state._heldItem);
			else
				walk = true;
		} else if (id > 4261) {
			if (id != 4439) {
				walk = true;
			} else if (vars._dogReleased) {
				AniObject *dog = aniOf(game, 4439);

				// crash guard: the original takes the animation without a test
				if (dog)
					Ani::startAnim(dog, 116, 0);
			}
		} else if (id < 4260) {
			if (id == 3432) {
				if (!state._heldItem)
					clickPath(game, kLeftX, kLeftY, 41);
			} else if (id == 3434) {
				if (!state._heldItem)
					clickPath(game, kRightX, kRightY, 42);
			} else {
				walk = true;
			}
		} else {
			AniObject *bird = aniOf(game, id);

			// crash guard: the original takes the animation without a test
			if (bird && !(bird->_flags & 1))
				Ani::startAnim(bird, 866, 0);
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

// Scene3331_handleMessage (45AF90): the message 2004 of the boy
void boyCommand(Game &game, Message *msg) {
	AniObject *boy = game._hero;

	if (msg->_z == 41) {
		MessageQueue *queue = copyQueue(game._scene, 3433, 0);

		setCommandNumber(queue, 1, (boy->_flags & 8) ? 4402 : 4400);
		queueOn(boy, queue);
	} else if (msg->_z == 42) {
		MessageQueue *queue = copyQueue(game._scene, 3435, 0);

		setCommandNumber(queue, 1, (boy->_flags & 8) ? 4399 : 4401);
		queueOn(boy, queue);
	}
}

// Scene3331_handleMessage (45AF90): the message 2004 of the parrot
void parrotCommand(Game &game, Message *msg) {
	switch (msg->_z) {
	case 0: {
		AniObject *parrot = aniOf(game, kParrotId);

		// crash guard: the original takes the animation without a test
		if (parrot)
			game._parrot.start(static_cast<int>(parrot->_z), kParrotId, parrot->pivotX(), parrot->pivotY());

		game._parrot.setSpeechList(14, kParrotLines, kParrotGate);
		game._parrot.setSpeechFlags(2);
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

// Scene3331_handleMessage (45AF90): the timers of the birds and of the animals
void handleTimer(Game &game, Message *msg) {
	const int pid = static_cast<int16>(msg->_parentId);

	if (pid == 1163) {
		randomBird(game);
	} else if (pid == 4260) {
		AniObject *ani = aniOf(game, randomNumber() % 2 + 4260);

		// crash guard: the original takes the animation without a test
		if (ani && !(ani->_flags & 1))
			Ani::startAnim(ani, 866, 0);
	} else if (pid == 4269) {
		runQueue(copyQueue(game._scene, 4263, 0));
	}
}

// Scene3331_handleMessage (45AF90)
void handler(Game &game, Message *msg) {
	WaysState &state = waysState();
	Inventory *inventory = game._statusBar->_inventory.get();

	Game::globalHandler(game, msg);

	const bool taken = inventory->handleMessage(msg);
	const int pid = static_cast<uint16>(msg->_parentId);

	switch (msg->_cmd) {
	case 130:
		handleExit(game, msg);
		break;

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
		handleTick(game);
		break;

	case 1011:
		if (pid == kParrotId && msg->_z >= 1039 && msg->_z <= 1040) {
			AniObject *parrot = aniOf(game, pid, msg->_param);

			// crash guard: the original takes the animation without a test
			if (parrot)
				parrot->_shadowsOn = 1;
		}
		break;

	case 1012:
		if (!game._flock.rebounce(msg)) {
			if (pid == kBoyId) {
				if (msg->_z == 3880 || msg->_z == 3883) {
					inventory->setItemState(19, 0);
					inventory->addItem(19, true);
				}
			} else if (pid == kParrotId) {
				AniObject *parrot = aniOf(game, pid, msg->_param);

				// crash guard: the original takes the animation without a test
				if (parrot && msg->_z >= 1037 && msg->_z <= 1038)
					parrot->_shadowsOn = 0;

				game._parrot.onMovementEnd(msg);
			}
		}
		break;

	case 2001:
		scrollView(game);
		break;

	case 2004:
		if (pid == kBoyId)
			boyCommand(game, msg);
		else if (pid == kParrotId)
			parrotCommand(game, msg);
		break;

	case 2100:
		state._inputEnabled = msg->_z;

		if (!state._inputEnabled)
			game.setWaitCursor();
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

// Scene3331_init (45C270): the queues of the entry from the left
void entryLeft(Game &game) {
	WaysState &state = waysState();
	Scene *scene = game._scene;
	MessageQueue *queue = libraryQueue(game, 2758, true);

	setCommandX(queue, 0, 0);
	setCommandY(queue, 1, 350);
	setCommandX(queue, 1, 900);
	runQueue(queue);

	queue = libraryQueue(game, 2759, true);
	setCommandZ(queue, 0, 30);
	setCommandY(queue, 0, 400);
	setCommandX(queue, 0, 900);
	runQueue(queue);

	if ((game._progressFlags & 1) && !state._elefShown) {
		state._elefShown = true;

		AniObject *elephant = game.sceneById(kElephantScene)->aniById(2951, 0);

		// crash guard: the original takes the animation without a test
		if (elephant) {
			Ani::reset(elephant);
			scene->enterAni(elephant, true);
		}

		runQueue(copyQueue(scene, 4265, 0));
	}
}

// Scene3331_init (45C270): the queues of the entry from the right
void entryRight(Game &game) {
	WaysState &state = waysState();
	Scene *scene = game._scene;

	runQueue(copyQueue(scene, 3437, 1));
	runQueue(libraryQueue(game, 4447, true));

	if ((game._progressFlags & 2) && !state._monkeyShown) {
		state._monkeyShown = true;

		AniObject *monkey = game.sceneById(kMonkeyScene)->aniById(2938, 0);

		// crash guard: the original takes the animation without a test
		if (monkey)
			scene->enterAni(monkey, true);

		runQueue(copyQueue(scene, 4264, 0));

		if (game._sound.list(kMonkeyScene))
			game._sound._lists.push_back(game._sound.list(kMonkeyScene));
	}
}

// Scene3331_init (45C270)
void init(Game &game) {
	WaysState &state = waysState();
	Inventory *inventory = game._statusBar->_inventory.get();
	Scene *scene = game._scene;

	g_ngi->_scrollSpeed = 4;
	game._hero = aniOrLibrary(game, kBoyId);
	aniOrLibrary(game, kParrotId);
	game._handler = handler;
	startHelperTimer(game);
	runQueue(copyQueue(scene, 4268, 0));

	switch (game._exitCode) {
	case 0:
		entryLeft(game);
		break;

	case 1: {
		MessageQueue *queue = libraryQueue(game, 2756, true);

		setCommandY(queue, 1, 350);
		runQueue(queue);
		queue = libraryQueue(game, 2757, true);
		setCommandZ(queue, 0, 30);
		setCommandY(queue, 0, 400);
		runQueue(queue);
		break;
	}

	case 2:
		entryRight(game);
		break;

	case 3:
		runQueue(copyQueue(scene, 3436, 1));
		runQueue(libraryQueue(game, 4448, true));
		break;

	default:
		break;
	}

	state._timer4260 = game.addTimedCommand(new Message(4260, 2102, 0, 0, 0, 1, 0, 0, 0), 120, 1008, false, 0);
	state._timer4260->startAt(-1);
	state._timer4269 = game.addTimedCommand(new Message(4269, 2102, 0, 0, 0, 1, 0, 0, 0), 60, 1008, false, 0);
	state._timer4269->startAt(-1);
	game._parrot.setLeftLimit(-200);
	game._parrot.setRightEdgeFree(1);
	game._parrot.setLeftEdgeFree(1);
	game._parrot.setHoverOffset(60);
	game._scrollLimits.init(scene, true, true);
	setWalkLimits(0, 0);
	game._parrot.setRightLimit(900);
	state._inputEnabled = 0;
	game.setWaitCursor();

	if (!(game._progressFlags & 1)) {
		setAmbientMessages(kAmbientLines, 1);
		stageVars()._ambientChance = 240;
	}

	game._flock.spawnArea(randomNumber() % 2 + 3, -10, 0, 950, 300, true, 10, 256);

	const int hidden[4] = {4260, 4261, 4439, 4269};

	for (int i = 0; i < 4; i++) {
		AniObject *ani = aniOf(game, hidden[i]);

		// crash guard: the original takes the animation without a test
		if (ani)
			ani->_shadowsOn = 0;
	}

	game._statusBar->setup(1030, 6, 100, 1821, 1029, 0, 0, 0, 0);
	inventory->setPage(0);
	inventory->resetPage();
	state._heldItem = 0;
	startLeftStagesMusic(game);
}

} // End of anonymous namespace

WaysState &waysState() {
	static WaysState state;

	return state;
}

void registerScene3331(Game &game) {
	game.registerStage(13, init);
}

} // End of namespace Barmalei2000

} // End of namespace NGI
