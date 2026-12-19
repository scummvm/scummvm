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
#include "ngi/adv/barmalei2000/scene3403.h"
#include "ngi/adv/barmalei2000/scenes.h"
#include "ngi/adv/barmalei2000/stagetools.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {

namespace Barmalei2000 {

namespace {

enum {
	kLibraryScene = 429,
	kHouseScene = 183,
	kStatusScene = 965,
	kBoyId = 184,
	kBucketPicture = 3201,
	kBucketAni = 3421,
	kHeroBorrowId = 430
};

// the statics and the movements that the boy takes from the animation 430
// (unk_4E36D0, word_4E36F8, unk_4E3750, word_4E37A8)
const uint16 kHeroStatics[18] = {
	317, 16701, 212, 16596, 215, 312, 111, 16495, 2906, 2259, 2926, 4335,
	20719, 1325, 3882, 17709, 20266, 0
};
const uint16 kHeroMovements[42] = {
	318, 322, 309, 314, 315, 253, 259, 316, 320, 319, 321, 213,
	216, 313, 254, 109, 255, 1257, 1141, 625, 596, 2782, 2907, 2911,
	132, 2960, 2923, 2927, 2928, 4334, 4336, 4352, 4353, 3499, 3881, 1326,
	3880, 3886, 3884, 3885, 3883, 0
};
const uint16 kHeroPrev[41] = {
	16461, 0, 77, 77, 77, 77, 16461, 77, 0, 0, 0, 0,
	0, 0, 16461, 0, 0, 77, 16461, 0, 16461, 77, 0, 0,
	0, 77, 77, 0, 0, 77, 16461, 0, 0, 77, 0, 0,
	0, 16461, 0, 0, 0
};
const uint16 kHeroNext[41] = {
	0, 16461, 0, 0, 0, 16461, 77, 0, 77, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	77, 77, 0, 0, 77, 0, 0, 77, 16461, 0, 0, 0,
	77, 0, 0, 0, 16461
};

// wellin_ropeAniIds (4CE738): the animations of the rope; wellin_dropAniIds (4CE6E0) and
// wellin_dropXTable (4CE6F0): the drops that fall and the three places of each
const uint16 kRopeAnis[3] = {2763, 954, 2764};
const uint16 kDropAnis[6] = {196, 7002, 7003, 7004, 7001, 7006};
const int kDropX[18] = {250, 440, 550, 250, 450, 560, 245, 455, 565, 250, 440, 550, 250, 455, 575, 250, 450, 560};
// wellin_fallOffsets (4E36B0): the steps of the fall of the stunned boy
const int kFallOffsets[7] = {0, 2, 4, 8, 12, 16, 20};

// Scene3403_initPointAni2764 (45EF80) and the others: the places of the stage
const int kAni2764X = 401;
const int kAni2764Y = 767;
const int kAni954X = 402;
const int kAni954Y = 275;
const int kAni2763X = 400;
const int kAni2763Y = -220;
const int kBottomX = 417;
const int kBottomY = 921;
const int kTopX = 417;
const int kTopY = -25;
const int kLowerWalkX = 332;
const int kLowerWalkY = 989;
const int kBucketX = 248;
const int kBucketY = 1050;

// the queue of the scene is for the boy, the commands of the walk to a place on the rope
void addCommand(MessageQueue *queue, int parent, int kind, int number, int x, int y, int z, int wait) {
	queue->addCommandToEnd(new Command(parent, kind, number, x, y, z, wait, 0, 0, 0));
}

// the picture of the bucket joins the scene as a copy of the picture of the status scene
PictureObject *bucketPicture(Game &game) {
	PictureObject *picture = game._scene->pictureById(kBucketPicture, 1);

	if (picture)
		return picture;

	PictureObject *source = game.sceneById(kStatusScene)->pictureById(kBucketPicture, 0);

	// crash guard: the original copies the picture without a test
	if (!source)
		return nullptr;

	picture = new PictureObject(source);
	game._scene->addPicture(picture);

	return picture;
}

// Scene3403_handleMessage (45F0D0): the view follows the boy up and down
void scrollView(Game &game) {
	Scene *scene = game._scene;
	AniObject *boy = game._hero;
	const Common::Rect &view = g_ngi->_sceneRect;
	const int speed = g_ngi->_scrollSpeed;
	const int y = boy->pivotY();
	const int movement = movementIdOf(boy);

	if (movement < 2760 || (movement > 2762 && movement != 2771)) {
		if (y <= view.top + 250) {
			if (y < view.top + 230)
				scene->_y = -3 * speed;
		} else {
			scene->_y = 3 * speed;
		}

		if (movement == 186) {
			if (scene->_y > 0)
				scene->_y = 0;
		} else if (movement == 2755 && scene->_y < 0) {
			scene->_y = 0;
		}
	}
}

// Scene3403_handleMessage (45F0D0): the cursor of the mouse over the scene
void chooseCursor(Game &game) {
	WellState &state = wellState();
	const Common::Rect &view = g_ngi->_sceneRect;
	const int x = game._mouse.x + view.left;
	const int y = game._mouse.y + view.top;
	int cursor;

	if (y >= view.bottom) {
		cursor = game._statusBar->_inventory->cursor();
	} else if (state._onRope) {
		if (y < kTopY + 100)
			cursor = kCursorLeftUp;
		else if (y > kBottomY - 50)
			cursor = kCursorLeftDown;
		else if (y < view.top + 200)
			cursor = kCursorUp;
		else if (y > view.bottom - 200)
			cursor = kCursorDown;
		else
			cursor = kCursorPointer;
	} else {
		const int id = static_cast<uint16>(game._scene->hitTest(x, y, nullptr));

		if (id == kBoyId) {
			cursor = heldItemCursor(game);
		} else if (id != kBucketPicture && id != kBucketAni) {
			if (state._inputEnabled && y < 1000)
				cursor = kCursorRight;
			else if (y < 1000)
				cursor = edgeCursor(game, x, y);
			else
				cursor = kCursorPointer;
		} else {
			cursor = kCursorHand;
		}
	}

	game.setCursor(cursor);
}

// Scene3403_handleMessage (45F0D0): every tick
void handleTick(Game &game) {
	WellState &state = wellState();
	AniObject *boy = game._hero;

	game.clearTempList();

	if (game._active && !game._menu && state._inputEnabled)
		chooseCursor(game);

	int step;

	if (state._fallingAni && Ani::pixelOverlap(state._fallingAni, boy)) {
		Ani::queueMessageQueue(state._fallingAni, nullptr);
		Ani::startAnim(state._fallingAni, 127, 0);
		state._fallingAni = nullptr;
		state._stunned = false;
		Ani::moveToStaticWait(boy, 187);
		Ani::startAnim(boy, 188, 0);
		step = 6;
		state._stunned = true;
		state._fallStep = 6;
	} else {
		step = state._fallStep;
	}

	if (step) {
		boy->setPos(boy->pivotX(), boy->pivotY() + kFallOffsets[step]);
		state._fallStep--;
	}

	scrollView(game);
}

// Scene3403_handleMessage (45F0D0): the click on the ground (not on the rope) walks the boy
MessageQueue *walkOnGround(Game &game, int x, int y) {
	AniObject *boy = game._hero;
	const int fromX = boy->pivotX();
	bool lower = false;
	MessageQueue *queue = nullptr;
	MessageQueue *result = nullptr;
	int targetX = x;
	int targetY = y;

	if (y < 1000) {
		targetX = kLowerWalkX;
		targetY = kLowerWalkY;
		lower = true;
	}

	if (targetX >= 300) {
		if (targetX > 600)
			targetX = 550;
	} else {
		targetX = 250;
	}

	const int distance = ABS(targetX - fromX);

	if (distance > 60 || boy->currMovement() || (lower && distance > 5)) {
		uint16 cycle[2] = {0, 0};
		int endStatics;

		if (targetX <= fromX) {
			cycle[0] = 321;
			endStatics = 16461;
		} else {
			cycle[0] = 319;
			endStatics = 77;
		}

		queue = Ani::makeRunQueue(boy, targetX, targetY, 1, cycle, endStatics, false, 0, -1, -1, lower);
		result = queue;
	}

	if (lower) {
		if (!queue)
			queue = new MessageQueue(0x1EC6);

		addCommand(queue, kBoyId, 17, 2100, targetX, targetY, 0, 0);
		addCommand(queue, kBoyId, 5, 253, targetX, targetY, boy->_z, 1);
		addCommand(queue, 2764, 6, 2761, targetX, targetY, boy->_z, 0);
		addCommand(queue, kBoyId, 1, 2771, 0, 0, 0, 1);
		addCommand(queue, kBoyId, 17, 2004, targetX, targetY, 0, 0);
		addCommand(queue, kBoyId, 17, 2100, targetX, targetY, 1, 0);
		addCommand(queue, kBoyId, 1, 186, 0, 0, 0, 1);
		result = queue;
	}

	return result;
}

// Scene3403_handleMessage (45F0D0): the click on the rope takes the boy up or down
MessageQueue *walkOnRope(Game &game, int x, int y) {
	AniObject *boy = game._hero;
	Scene *scene = game._scene;
	const int fromY = boy->pivotY();
	bool fit = false;
	bool atEnd = false;
	MessageQueue *queue = nullptr;
	int targetX = x;
	int targetY = y;

	if (targetY > kBottomY - 50) {
		targetX = kBottomX;
		fit = true;
		targetY = kBottomY;
		atEnd = true;
	}

	if (targetY > kBottomY - 100) {
		targetX = kBottomX;
		targetY = kBottomY;
		fit = true;
	} else if (targetY >= kTopY + 100) {
		if (targetY < 200) {
			targetX = kTopX;
			targetY = kTopY;
			fit = true;
		}
	} else {
		targetX = kTopX;
		fit = true;
		targetY = kTopY;
		atEnd = true;
	}

	const int distance = ABS(targetY - fromY);

	if (distance > 60 || boy->currMovement() || (fit && distance > 5)) {
		uint16 cycle[2] = {0, 0};

		cycle[0] = targetY <= fromY ? 186 : 2755;
		queue = Ani::makeRunQueue(boy, targetX, targetY, 1, cycle, 187, true, 0, -1, -1, fit);

		if ((targetY > fromY && scene->_x < 0) || (targetY < fromY && scene->_y > 0))
			scene->_y = 0;
	}

	if (atEnd) {
		if (!queue)
			queue = new MessageQueue(0x1EC6);

		if (targetX == kTopX && targetY == kTopY) {
			addCommand(queue, kBoyId, 17, 2100, targetX, targetY, 0, 0);
			addCommand(queue, kBoyId, 17, 130, targetX, targetY, 1, 0);
		} else {
			addCommand(queue, kBoyId, 17, 2100, targetX, targetY, 0, 0);
			addCommand(queue, kBoyId, 5, 2762, targetX, targetY, boy->_z, 1);
			addCommand(queue, 2764, 6, 2761, targetX, targetY, boy->_z, 0);
			addCommand(queue, kBoyId, 1, 2762, 0, 0, 0, 1);
			addCommand(queue, kBoyId, 17, 2004, targetX, targetY, 1, 0);
			addCommand(queue, kBoyId, 17, 2100, targetX, targetY, 1, 0);
		}
	}

	return queue;
}

// Scene3403_handleMessage (45F0D0): a click
void handleClick(Game &game, Message *msg) {
	WellState &state = wellState();
	StageVars &vars = stageVars();
	const int mouseX = msg->_x + g_ngi->_sceneRect.left;
	const int mouseY = msg->_y + g_ngi->_sceneRect.top;

	state._heldItem = heldItemId(game);

	if (state._inputEnabled) {
		MessageQueue *queue = nullptr;

		if (!state._onRope) {
			const int hit = game._scene->clickHit(mouseX, mouseY);

			if (hit == kBoyId) {
				useHeldItem(game, state._heldItem);
			} else if (hit == kBucketPicture) {
				PictureObject *picture = game._scene->pictureById(kBucketPicture, 1);

				// crash guard: the original takes the picture without a test
				if (picture) {
					const Common::Point size = picture->getFullSize();

					walkAndTurn(game, 989, 50, picture->pivotX() + size.x / 2, picture->pivotY() + size.y / 2);
				}
			} else if (hit == kBucketAni) {
				AniObject *bucket = aniOf(game, kBucketAni);

				// crash guard: the original takes the animation without a test
				if (bucket && !(bucket->_flags & 1)) {
					int queueId;

					if (vars._bucketSeen) {
						queueId = 3425;
					} else {
						queueId = 3424;
						vars._bucketSeen = true;
					}

					runQueue(copyQueue(game._scene, queueId, 0));
				}
			} else if (!state._heldItem) {
				queue = walkOnGround(game, mouseX, mouseY);
			}
		} else if (state._stunned) {
			game.post(new Message(0, 2000, 0, 0, 0, 1, 0, 0, 0));
		} else {
			queue = walkOnRope(game, mouseX, mouseY);
		}

		if (queue)
			runOnObject(game._hero, queue);
	}

	if (state._heldItem) {
		game._statusBar->_inventory->dropHeld(false);
		state._heldItem = 0;
	}
}

// Scene3403_handleMessage (45F0D0): the boy has used the picks, the rope animations stop or run
void stopRopeAnis(Game &game) {
	for (int i = 0; i < 3; i++) {
		AniObject *ani = aniOf(game, kRopeAnis[i]);

		// crash guard: the original takes the animation without a test
		if (ani && (ani->_flags & 1))
			Ani::stopAnimPlain(ani);
	}
}

// Scene3403_handleMessage (45F0D0): the end of a movement of the boy
void boyMovementEnded(Game &game, Message *msg, AniObject *ani) {
	WellState &state = wellState();
	AniObject *boy = game._hero;
	const int z = msg->_z;

	if (z <= 2760) {
		if (z == 2760) {
			for (int i = 0; i < 3; i++) {
				AniObject *rope = aniOf(game, kRopeAnis[i]);

				// crash guard: the original takes the animation without a test
				if (rope && !(rope->_flags & 1))
					Ani::startAnimEx(rope, 866, 0);
			}
		} else if (z != 186) {
			if ((z == 188 || z == 191) && state._stunned) {
				Ani::queueMessageQueue(ani, nullptr);
				Ani::startAnimEx(ani, 186, 0);
			}
		} else if (boy->pivotY() < 0) {
			game._exitCode = 1;
			game.sceneEnd();
		}

		return;
	}

	if (z == 2761) {
		stopRopeAnis(game);
	} else if (z == 2762) {
		state._autoUp = false;
		boy->_shadowsOn = 1;
		stopRopeAnis(game);
	} else if (z == 2771) {
		Ani::queueMessageQueue(boy, nullptr);
		stageVars()._wellRopeUsed = true;
		state._inputEnabled = 1;
		boy->_shadowsOn = 0;
		state._onRope = true;
	}
}

// Scene3403_handleMessage (45F0D0): the movement of an animation ends
void movementEnded(Game &game, Message *msg) {
	const int pid = msg->_parentId & 0xFFFF;
	AniObject *ani = aniOf(game, pid, msg->_param);

	if (pid == kBoyId) {
		boyMovementEnded(game, msg, ani);
		return;
	}

	if (pid == 954 || (pid >= 2763 && pid <= 2764))
		return;

	if (msg->_z == 127) {
		// crash guard: the original takes the animation without a test
		if (ani)
			Ani::hide(ani);
	}
}

// Scene3403_handleMessage (45F0D0): the timers of the drops, of the bucket and of the sounds
void timerMessage(Game &game, Message *msg) {
	WellState &state = wellState();
	AniObject *boy = game._hero;
	const int pid = msg->_parentId & 0xFFFF;
	AniObject *ani = aniOf(game, pid, msg->_param);

	if (pid > 196) {
		if (pid == 593) {
			int pick = randomNumber() % 3;

			if (pick == state._lastPick)
				pick = (pick + 1) % 3;

			sendGlobal(game, 0, pick + 4847);
			state._lastPick = pick;
		} else if (pid == 3405) {
			queueOn(ani, copyQueue(game._scene, 3408, 0));
		}

		return;
	}

	if (pid == 196) {
		if (state._dropsEnabled) {
			const int index = randomNumber() % 6;
			AniObject *drop = aniOf(game, kDropAnis[index]);
			MessageQueue *queue = copyQueue(game.sceneById(kHouseScene), 199, 1);

			setCommandY(queue, 0, g_ngi->_sceneRect.top - 50);
			setCommandX(queue, 0, kDropX[3 * index + randomNumber() % 3] + g_ngi->_sceneRect.left);

			// crash guard: the original takes the queue without a test
			if (queue)
				Ani::setQueueObject(queue, kDropAnis[index], 0);

			queueOn(drop, queue);
			state._fallingAni = drop;
		}
	} else if (pid != 151) {
		return;
	}

	if (!state._onRope || !state._inputEnabled || state._dropsEnabled || state._stunned)
		return;

	if (state._autoUp) {
		if (boy->pivotY() >= kTopY + 70)
			queueOn(boy, copyQueue(game.sceneById(kHouseScene), 2949, 0));
		else
			game.post(new Message(0, 1001, 100, 10, 0, 1, 0, 0, 0));
	} else if (boy->pivotY() <= kBottomY - 70) {
		queueOn(boy, copyQueue(game._scene, 4712, 0));
	} else {
		game.post(new Message(0, 1001, 100, kBottomY + 10, 0, 1, 0, 0, 0));
	}
}

// Scene3403_handleMessage (45F0D0): the commands of the boy 2004
void boyCommand(Game &game, Message *msg) {
	WellState &state = wellState();
	const int pid = msg->_parentId & 0xFFFF;

	if (pid == kBoyId) {
		if (msg->_z == 0)
			state._onRope = true;
		else if (msg->_z == 1)
			state._onRope = false;

		return;
	}

	if (pid != kHeroBorrowId)
		return;

	MessageQueue *queue;

	if (msg->_z == 15) {
		queue = libraryQueue(game, 2896, true);
		setCommandNumber(queue, 3, 4334);
		setCommandNumber(queue, 4, 4352);
	} else if (msg->_z == 16) {
		queue = libraryQueue(game, 2897, true);
		setCommandNumber(queue, 3, 4336);
		setCommandNumber(queue, 4, 4353);
	} else {
		return;
	}

	// crash guard: the original takes the queue without a test
	if (queue)
		Ani::setQueueObject(queue, kBoyId, 0);

	queueOn(game._hero, queue);
}

// Scene3403_handleMessage (45F0D0)
void handler(Game &game, Message *msg) {
	WellState &state = wellState();
	Inventory *inventory = game._statusBar->_inventory.get();
	AniObject *boy = game._hero;
	const int pid = msg->_parentId & 0xFFFF;

	Game::globalHandler(game, msg);

	const bool inventoryTook = inventory->handleMessage(msg);

	switch (msg->_cmd) {
	case 130:
		game._exitCode = 1;
		game.sceneEnd();
		break;

	case 284:
		if (pid == kBoyId) {
			const int movement = movementIdOf(boy);

			if (movement == 4334 || movement == 4336) {
				inventory->addItem(17, true);

				PictureObject *picture = game._scene->pictureById(kBucketPicture, 1);

				// crash guard: the original takes the picture without a test
				if (picture)
					picture->setPos(-1000, -1000);
			} else {
				AniObject *ani = aniOf(game, boy->pivotY() >= 800 ? 2764 : 2763);

				// crash guard: the original takes the animation without a test
				if (ani)
					Ani::hide(ani);
			}
		}
		break;

	case 285:
		if (pid == kBoyId) {
			AniObject *ani = aniOf(game, 2764);

			// crash guard: the original takes the animation without a test
			if (ani)
				Ani::setStaticsAt(ani, kAni2764X, kAni2764Y, 866, 0);
		} else if (pid == kBucketAni) {
			PictureObject *picture = game._scene->pictureById(kBucketPicture, 1);

			// crash guard: the original takes the picture without a test
			if (picture) {
				picture->_z = 25;
				picture->setPos(kBucketX, kBucketY);
			}
		}
		break;

	case 1001:
		// wellin_debugClick (4F10EC), a box that shows the click, is never set
		if (!inventoryTook)
			handleClick(game, msg);
		break;

	case 1008:
		handleTick(game);
		break;

	case 1012:
		movementEnded(game, msg);
		break;

	case 2000:
		if (!pid && (boy->_flags & 1) && movementIdOf(boy) == 186 && state._dropsEnabled) {
			Ani::moveToStaticWait(boy, 187);
			queueOn(boy, copyQueue(game.sceneById(kHouseScene), 200, 0));
		}
		break;

	case 2001:
		scrollView(game);
		break;

	case 2004:
		boyCommand(game, msg);
		break;

	case 2021:
		if (msg->_param) {
			AniObject *ani = aniOf(game, pid, msg->_param);

			// crash guard: the original takes the animation without a test
			if (ani)
				game._tempAnis.push_back(ani);
		}
		break;

	case 2100:
		state._inputEnabled = msg->_z;

		if (!state._inputEnabled)
			game.setWaitCursor();
		break;

	case 2102:
		timerMessage(game, msg);
		break;

	default:
		break;
	}
}

// Scene3403_init (460E50)
void init(Game &game) {
	WellState &state = wellState();
	StageVars &vars = stageVars();
	Inventory *inventory = game._statusBar->_inventory.get();
	Scene *scene = game._scene;
	const Fa *fa = sceneFa(game);

	game._faList = fa;
	addFaAnis(game, fa);
	game._hero = aniOf(game, kBoyId);

	AniObject *boy = game._hero;

	game._borrow.borrowMovements(kHeroStatics, kHeroMovements, kHeroPrev, kHeroNext);
	game._handler = handler;
	runQueue(copyQueue(scene, 3407, 0));

	AniObject *ani = aniOf(game, 2763);

	ani->_shadowsOn = 0;
	Ani::setStaticsAt(ani, kAni2763X, kAni2763Y, 866, 0);
	ani->_z = 100;
	Ani::startAnimEx(ani, 866, 0);

	ani = aniOf(game, 954);
	ani->_shadowsOn = 0;
	Ani::setStaticsAt(ani, kAni954X, kAni954Y, 866, 0);
	ani->_z = 100;
	Ani::startAnimEx(ani, 866, 0);

	ani = aniOf(game, 2764);
	ani->_shadowsOn = 0;
	Ani::setStaticsAt(ani, kAni2764X, kAni2764Y, 866, 0);
	ani->_z = 100;
	Ani::startAnimEx(ani, 866, 0);

	aniOf(game, kBucketAni)->_shadowsOn = 0;
	boy->_shadowsOn = 0;
	Ani::setStaticsAt(boy, 417, 0, 2755, 0);
	boy->_z = 70;
	Ani::startAnim(boy, 2755, 0);
	g_ngi->_scrollSpeed = 4;
	state._timer196 = game.addTimedCommand(new Message(196, 2102, 0, 0, 0, 1, 0, 0, 0), 12, 1008, false, 0);
	state._timer3405 = game.addTimedCommand(new Message(3405, 2102, 0, 0, 0, 1, 0, 0, 0), 38, 1008, false, 0);
	state._timer3405->startAt(-1);
	state._timer593 = game.addTimedCommand(new Message(593, 2102, 0, 0, 0, 1, 0, 0, 0), 60, 1008, false, 0);
	state._timer593->startAt(-1);
	state._onRope = true;
	state._stunned = false;
	state._dropsEnabled = false;
	state._inputEnabled = 1;

	PictureObject *picture = scene->pictureById(kBucketPicture, 1);

	if (inventory->itemState(17)) {
		if (picture)
			picture->setPos(-1000, -1000);
	} else {
		picture = bucketPicture(game);

		// crash guard: the original takes the picture without a test
		if (picture) {
			picture->_z = 25;

			if (vars._bucketSeen)
				picture->setPos(kBucketX, kBucketY);
			else
				picture->setPos(-1000, -1000);
		}
	}

	game._statusBar->setup(1030, 6, 100, 1821, 1029, 0, 0, 0, 0);
	inventory->setPage(0);
	inventory->resetPage();
	game._scrollLimits.init(scene, false, false);

	SoundList *list = game._sound.list(scene->_sceneId);

	if (list)
		game._sound._music = list->byId(4846);

	vars._wellRopeUsed = false;
	state._autoUp = true;
}

} // End of anonymous namespace

WellState &wellState() {
	static WellState state;

	return state;
}

void registerScene3403(Game &game) {
	game.registerStage(11, init);
}

} // End of namespace Barmalei2000

} // End of namespace NGI
