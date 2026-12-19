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
#include "common/textconsole.h"

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/barmalei/picker.h"
#include "ngi/adv/barmalei/scenetools.h"
#include "ngi/adv/barmalei2000/inventory.h"
#include "ngi/adv/barmalei2000/scenes.h"
#include "ngi/adv/barmalei2000/stagetools.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {

namespace Barmalei2000 {

namespace {

enum {
	kHeroId = 586,
	kParrotId = 560,
	kLibraryScene = 429,
	kCutsceneScene = 2917
};

// unk_4E12B0: the statics that the hero takes from the animation 430
const uint16 kHeroStatics[15] = {
	317, 16701, 212, 16596, 215, 312, 111, 16495, 2906, 19290, 1325, 3882, 17709, 20266, 0
};
// word_4E12D0, unk_4E1338, word_4E1398: the movements and the statics at their ends
const uint16 kHeroMovements[49] = {
	318, 322, 309, 314, 315, 253, 259, 316, 320, 319, 321, 213, 216, 313, 254, 109, 255, 1257, 1141, 625, 596, 807, 808, 2780,
	2778, 4002, 2779, 2781, 2782, 2907, 2909, 2783, 2908, 2910, 3499, 3881, 1326, 3880, 3886, 3884, 3885, 3883, 1988, 4474, 4411, 4413, 4412, 4414, 0
};
const uint16 kHeroPrev[48] = {
	16461, 0, 77, 77, 77, 77, 16461, 77, 0, 0, 0, 0, 0, 0, 16461, 0, 0, 77, 16461, 0, 16461, 77, 77, 77,
	77, 800, 16461, 17184, 77, 0, 0, 16461, 0, 0, 77, 0, 0, 0, 16461, 0, 0, 0, 77, 16461, 77, 77, 16461, 16461
};
const uint16 kHeroNext[48] = {
	0, 16461, 0, 0, 0, 16461, 77, 0, 77, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 77, 77, 77,
	800, 77, 17184, 16461, 0, 0, 77, 0, 0, 16461, 0, 0, 0, 77, 0, 0, 0, 16461, 77, 16461, 77, 77, 16461, 16461
};

// unk_4E1240: the messages that the idle parrot sends at random
const uint16 kAmbientMessages[21] = {
	1654, 1639, 1640, 1641, 1642, 1643, 1644, 1648, 1649, 1809, 1811, 1812, 1813, 1814, 1815, 1816, 1817, 1818, 1882, 1883, 1819
};

// the lines of the parrot: unk_4E1270, unk_4E1288, unk_4E10B0 and the gates unk_4E1278, unk_4E10C0
const uint16 kSpeechOutside[4] = { 8022, 8023, 8024, 8025 };
const uint16 kSpeechEntrance[5] = { 8026, 8027, 8028, 8029, 8030 };
const uint16 kSpeechInside[7] = { 8054, 8055, 8056, 8057, 8058, 8059, 8060 };
const int kGateOutside[4] = { 1, 1, 1, 1 };
const int kGateInside[7] = { 1, 1, 1, 1, 1, 1, 1 };

// dword_4EA9A0, dword_4EA9A4: where the hero stands to use the key on the lock
const int kLockPlaceX = 898;
const int kLockPlaceY = 310;
// dword_4EA9A8, dword_4EA9AC: where the hero stands to leave through the right exit
const int kExitPlaceX = 1045;
const int kExitPlaceY = 310;
// dword_4EA9C8, dword_4EA9CC: where the picture 1737 stands when the key has not fallen yet
const int kKeyPictureX = 1104;
const int kKeyPictureY = 0;
// dword_4E123C, dword_4E1238: the parrot waits at this x, the hero comes when it is that near
const int kParrotWaitX = 1000;
const int kParrotWaitRange = 50;

// the variables of the stage that only its code uses
struct State {
	/** s1_boyState (4EA9DC): 1 after the run of the hero, 2 at the barrel, 3 after the movement */
	int _boyState = 0;
	/** s1_unused (4EA9D8): the copy of the ripple that the next drop starts */
	int _rippleCopy = 0;
	/** s1_heldItem (4EA9D0): the picture of the held item at the click, 0 without one */
	uint16 _heldItem = 0;
	/** s1_exitMode (4E12AC): 0 inside, 1 outside, 2 at the entrance of the house */
	int _exitMode = 1;
	/** s1_rightExitOpen (4EA9E0): the lock is open and the right exit leads on */
	bool _rightExitOpen = false;
	/** s1_debug (4EA9D4): a click shows its place */
	bool _debugClick = false;
	/** g_inputEnabled (4E1230) */
	bool _inputEnabled = true;
	/** g_scrollFollowsBoy (4E1234): the view follows the hero, else it goes to the right end */
	bool _scrollFollowsHero = true;
	/** dword_4E1284: the key lies on the roof */
	int _keyLying = 1;
	/** dword_4E1298: the gate of the first line of the parrot at the entrance */
	int _gateEntrance[5] = { 1, 1, 1, 1, 1 };
	/** s1_scrollList (4EA980): the pictures that scroll with the view */
	VisibleObject *_scrollList[2] = { nullptr, nullptr };
	/** dword_4EA97C, dword_4EA978: the timers of the ripple and of the bird */
	TimedCommand *_timerRipple = nullptr;
	TimedCommand *_timerBird = nullptr;
};

State s_state;

// the command of the queue; crash guard: the original takes it without a test
void setCommandX(MessageQueue *queue, int index, int x) {
	Command *command = queue ? queue->getCommandByIndex(index) : nullptr;

	if (command)
		command->_x = x;
}

// the same for a step of the y
void addCommandY(MessageQueue *queue, int index, int dy) {
	Command *command = queue ? queue->getCommandByIndex(index) : nullptr;

	if (command)
		command->_y += dy;
}

// MessageQueue_setObjectCopyForId (46E0B0)
void setQueueObject(MessageQueue *queue, int id, int copy) {
	// crash guard: the original takes the queue without a test
	if (queue)
		Ani::setQueueObject(queue, id, copy);
}

// ExCommand_ctor and the append at the end of the queue (sub_4A331B)
void appendCommand(MessageQueue *queue, int kind, int number, int z, int wait) {
	queue->addCommandToEnd(new Command(kHeroId, kind, number, 0, 0, z, wait, 0, 0, 0));
}

// Scene0568_buildWalkQueue (426760)
MessageQueue *buildWalkQueue(Game &game, int startStatics, bool exact, int x, int y, int startX, int startY) {
	AniObject *hero = game._hero;
	Scene *scene = game._scene;
	int fromX = startX;

	if (startX == -1 && startY == -1)
		fromX = hero->pivotX();

	int target = x;

	if (target > 1700)
		target = 2000;

	if ((target == kLockPlaceX && y == kLockPlaceY) || (target == kExitPlaceX && y == kExitPlaceY))
		exact = true;

	if (target < 150)
		target = -280;

	const int distance = ABS(target - fromX);

	if (distance <= 60 && !hero->currMovement() && (!exact || distance <= 5))
		return nullptr;

	uint16 cycle[2] = { 0, 0 };
	int endStatics;

	if (target <= fromX) {
		cycle[0] = 321;
		endStatics = 16461;
	} else {
		cycle[0] = 319;
		endStatics = 77;
	}

	MessageQueue *queue = Ani::makeRunQueue(hero, target, y, 1, cycle, endStatics, 0, startStatics, startX, startY, exact);

	if (s_state._scrollFollowsHero) {
		if (target > fromX && scene->_x < 0)
			scene->_x = 0;
		else if (target < fromX && scene->_x > 0)
			scene->_x = 0;
	}

	return queue;
}

// Scene0568_handleMessage (424750): the walk queue, or an empty one that the commands go to
MessageQueue *walkOrEmpty(Game &game, bool exact, int x, int y, int emptyId) {
	MessageQueue *queue = buildWalkQueue(game, 0, exact, x, y, -1, -1);

	if (!queue)
		queue = new MessageQueue(emptyId);

	return queue;
}

// Scene0568_handleMessage (424750): the pictures and the flock scroll with the view
void updateScroll(Game &game) {
	Scene *scene = game._scene;

	if (scene->_sceneId != 568)
		return;

	const Common::Rect &view = g_ngi->_sceneRect;
	const int step = g_ngi->_scrollSpeed;

	if (!s_state._scrollFollowsHero) {
		scene->_x = 800 - view.left;
	} else if (heroFacesRight(game)) {
		if (game._hero->pivotX() > view.right - 400 && view.right < backgroundWidth(scene) - step)
			scene->_x = step;
		else if (scene->_x < 0)
			scene->_x = 0;
	} else if (game._hero->pivotX() < view.left + 400) {
		scene->_x = -8;
	} else if (scene->_x > 0) {
		scene->_x = 0;
	}

	int dx = 0;

	if (static_cast<int>(scene->_x) >= step)
		dx = step / 2;
	else if (static_cast<int>(scene->_x) <= -step && view.left > 0)
		dx = step / -2;

	Common::Array<VisibleObject *> objects;

	for (int i = 0; i < 2; i++) {
		if (s_state._scrollList[i])
			objects.push_back(s_state._scrollList[i]);
	}

	shiftObjects(objects, dx, 0);
	game._flock.offsetAll(dx, 0);
	playAmbientMessage(game);
}

// Scene0568_handleMessage (424750): the cursor of the object under the mouse
void updateCursor(Game &game) {
	StatusBar *bar = game._statusBar.get();

	// GetCursor is never empty here
	if (!game._active || game._menu || !s_state._inputEnabled) {
		bar->tick(0);
		return;
	}

	bar->_inventory->cursor();

	const int x = game._mouse.x + g_ngi->_sceneRect.left;
	const int y = game._mouse.y + g_ngi->_sceneRect.top;
	const int id = static_cast<uint16>(game._scene->hitTest(x, y, nullptr));
	int cursor = kCursorPointer;
	bool other = false;

	if (id <= 1737) {
		if (id < 1733) {
			if (id == kHeroId)
				cursor = heldItemCursor(game);
			else
				other = true;
		} else {
			cursor = kCursorHand;
		}
	} else if (id > 1753) {
		if (id == 2018) {
			cursor = kCursorHand;
		} else if (id == 2825) {
			if (s_state._rightExitOpen)
				cursor = kCursorRight;
			else
				cursor = edgeCursor(game, x, y);
		} else {
			other = true;
		}
	} else if (id == 1753 || id == 1745) {
		cursor = kCursorHand;
	} else {
		other = true;
	}

	if (other) {
		cursor = game._flock.cursorAt(id);

		if (cursor == kCursorPointer)
			cursor = edgeCursor(game, x, y);
	}

	game.setCursor(cursor);
	bar->tick(0);
}

// Scene0568_handleMessage (424750): the scene 2917 plays inside the stage when the hero leaves
void startCutscene(Game &game) {
	static const int kHiddenShadows[5] = { 2920, 3394, 3889, 3890, 4258 };

	game.dropMenu();
	game._scene = game.sceneById(kCutsceneScene);

	Scene *scene = game._scene;

	scene->reset();

	for (int i = 0; i < 5; i++)
		aniOf(game, kHiddenShadows[i])->_shadowsOn = 0;

	if (game._statusBar->_inventory->itemState(1))
		scene->pictureById(2919, 0)->setPos(-1000, -1000);

	setupScene2917(game);

	MessageQueue *queue = copyQueue(scene, 3389, 0);

	game._faList = const_cast<Fa *>(sceneFa(game));
	addFaAnis(game, sceneFa(game));
	s_state._inputEnabled = false;
	game.setWaitCursor();
	aniOf(game, 593)->_shadowsOn = 0;
	runQueue(queue);
	stageVars()._cutsceneSeen = true;

	if (game._sound._music) {
		Sound *sound = sceneSound(game, scene, 4502);

		// crash guard: the original takes the sound without a test
		if (sound) {
			sound->load();

			if (sound->buffer()) {
				sound->buffer()->setVolume(game._sound._musicVolume);
				sound->play(1);
				game._sound._music->release();
				game._sound._music = sound;
			}
		}
	}

	game.showCursor(false);
}

// Scene0568_handleMessage (424750): every tick, the exit, the cursor, the scroll
void handleTick(Game &game) {
	if (s_state._inputEnabled) {
		const int direction = exitDirection(game);

		if (direction) {
			game._exitCode = direction - 1;

			if (stageVars()._houseVariant && !stageVars()._cutsceneSeen) {
				startCutscene(game);
			} else {
				if (game._exitCode == 1)
					game._keepMusic = true;

				game.post(new Message(0, 130, 0, 0, 7, 1, 0, 0, 0));

				return;
			}
		}
	}

	if (game._scene->_sceneId == 568)
		updateCursor(game);

	updateScroll(game);
}

// Scene0568_handleMessage (424750): the click on the scene
void handleClick(Game &game, Message *message, bool taken) {
	const int x = g_ngi->_sceneRect.left + message->_x;
	const int y = g_ngi->_sceneRect.top + message->_y;

	if (s_state._debugClick)
		warning("Click x %d y %d", x, y);

	if (taken)
		return;

	s_state._heldItem = heldItemId(game);

	const int id = static_cast<uint16>(game._scene->clickHit(x, y));
	bool walk = false;

	if (s_state._inputEnabled) {
		if (id <= 567) {
			walk = !id || id >= 566;
		} else if (id > 586) {
			if (id <= 1755) {
				walk = id == 1755 || (id >= 1716 && id <= 1719);
			} else if (id == 2018) {
				parrotItemQueue(game, randomNumber() % 2);
			} else {
				walk = id == 2825 && !s_state._rightExitOpen;
			}
		} else if (id == kHeroId) {
			useHeldItem(game, s_state._heldItem);
		} else {
			walk = id == 569;
		}
	}

	if (walk && !s_state._heldItem) {
		MessageQueue *queue = buildWalkQueue(game, 0, false, x, y, -1, -1);

		if (queue)
			runOnObject(game._hero, queue);
	}

	if (s_state._heldItem) {
		game._statusBar->_inventory->dropHeld(false);
		s_state._heldItem = 0;
	}
}

// Scene0568_handleMessage (424750): the end of a movement of the hero
void handleHeroMovementEnd(Game &game, Message *message) {
	Inventory *inventory = game._statusBar->_inventory.get();
	const int movement = message->_z;

	if (movement <= 799) {
		if (movement == 799 || movement == 693) {
			s_state._boyState = 1;
			game._parrot.setFollowDistance(30);
			game._statusBar->setMarker(700, 0);
		}

		return;
	}

	if (movement > 1783) {
		if (movement > 3880) {
			if (movement != 3883)
				return;
		} else if (movement != 3880) {
			if (static_cast<uint>(movement - 2909) <= 1) {
				inventory->setItemState(7, 0);
				inventory->addItem(7, true);
			}

			return;
		}

		inventory->setItemState(19, 0);
		inventory->addItem(19, true);

		return;
	}

	if (movement != 1783 && movement != 1774)
		return;

	if (s_state._scrollFollowsHero) {
		s_state._inputEnabled = true;

		return;
	}

	AniObject *parrot = aniOf(game, kParrotId);
	Scene *scene = game._scene;
	MessageQueue *queue;

	if (g_ngi->_sceneRect.right == 800 && ABS(parrot->pivotX() - kParrotWaitX) < kParrotWaitRange)
		queue = copyQueue(scene, 1754, 0);
	else
		queue = copyQueue(scene, 1851, 0);

	Ani::queueMessageQueue(game._hero, queue);
}

// Scene0568_handleMessage (424750): the message 1012
void handleMovementEnd(Game &game, Message *message) {
	if (game._flock.rebounce(message))
		return;

	const int id = static_cast<uint16>(message->_parentId);

	if (id > kHeroId) {
		if (id == 2777 && message->_z == 866)
			s_state._rightExitOpen = true;
	} else if (id != kHeroId) {
		if (id == kParrotId)
			game._parrot.onMovementEnd(message);
	} else {
		handleHeroMovementEnd(game, message);
	}
}

// Scene0568_handleMessage (424750): the parrot lines of the entrance and the state of the parrot
void setParrotSpeech(Game &game, int mode) {
	if (mode == 2) {
		game._parrot.setSpeechList(5, kSpeechEntrance, s_state._gateEntrance);
		game._parrot.setSpeechFlags(2);
	} else if (mode) {
		game._parrot.setSpeechList(4, kSpeechOutside, kGateOutside);
		game._parrot.setSpeechFlags(1);
	} else {
		game._parrot.setSpeechList(7, kSpeechInside, kGateInside);
		game._parrot.setSpeechFlags(2);
	}
}

// Scene0568_handleMessage (424750): the message 2004 of the parrot
void handleParrotCommand(Game &game, Message *message) {
	switch (message->_z) {
	case 0: {
		AniObject *parrot = aniOf(game, kParrotId);

		game._parrot.start(static_cast<int>(parrot->_z), kParrotId, parrot->pivotX(), parrot->pivotY());
		setParrotSpeech(game, s_state._exitMode);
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
		game._parrot.setSpeechList(4, kSpeechOutside, kGateOutside);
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

// Scene0568_handleMessage (424750): the message 2000 of an animation
void handleSignal(Game &game, Message *message) {
	const int id = static_cast<uint16>(message->_parentId);

	if (id == kParrotId) {
		if (message->_z == 177)
			setParrotSpeech(game, 2);
	} else if (id == 1747) {
		game.post(new Message(0, randomNumber() % 7 + 1868, 0, 0, 0, 1, 0, 0, 0));
	}
}

// Scene0568_handleMessage (424750): the message 2102 of a timer
void handleTimer(Game &game, Message *message) {
	Scene *scene = game._scene;

	if (scene->_sceneId != 568)
		return;

	const int id = static_cast<uint16>(message->_parentId);

	if (id <= 1228) {
		if (id == 1228 || id == 1165 || id == 1167 || id == 1169 || id == 1171)
			game._flock.startQueue(message);

		return;
	}

	if (id == 1747) {
		if (randomNumber() % 3) {
			MessageQueue *queue = copyQueue(scene, 1748, 1);

			if (queue) {
				Command *command = queue->getCommandByIndex(0);

				command->_x += randomNumber() % 50;
				Ani::setQueueObject(queue, 1747, s_state._rippleCopy);
				s_state._rippleCopy = (s_state._rippleCopy + 1) % 3;
				queue->next();
			}
		}
	} else if (id == 1749) {
		MessageQueue *queue = nullptr;
		AniObject *hero = game._hero;

		if (randomNumber() % 2) {
			if (hero->pivotX() > 130 && heroFacesRight(game))
				queue = copyQueue(scene, 1751, 0);
		} else if ((heroFacesRight(game) && hero->pivotX() > 287) || (!heroFacesRight(game) && hero->pivotX() < 227)) {
			queue = copyQueue(scene, 1750, 0);
		}

		runQueue(queue);
	}
}

// Scene0568_handleMessage (424750): the click on a picture where the key can fall from
void clickKeyPicture(Game &game, int id) {
	Scene *scene = game._scene;

	game._statusBar->setMarker(500, 0);

	MessageQueue *queue = copyQueue(scene, 1752, 0);
	PictureObject *picture = scene->pictureById(id, 0);
	const int x = static_cast<int>(picture->_x) + picture->getFullSize().x / 2;

	setCommandX(queue, 0, x);

	Command *command = queue ? queue->getCommandByIndex(0) : nullptr;

	if (command) {
		stageVars()._keyX = command->_x;
		stageVars()._keyY = command->_y;
	}

	runQueue(queue);
	picture->setPos(-1000, 0);
	s_state._keyLying = 0;
	s_state._gateEntrance[0] = 0;
}

// Scene0568_handleMessage (424750): the click on the key in the tree
void clickKey(Game &game) {
	if (s_state._heldItem)
		return;

	AniObject *key = aniOf(game, 1733);
	AniObject *hero = game._hero;
	int x = key->pivotX();
	const int y = key->pivotY();
	bool turned;

	if (x + 50 >= hero->pivotX()) {
		if (x - 50 <= hero->pivotX()) {
			turned = (hero->_flags & 8) != 0;
		} else {
			x -= 50;
			turned = false;
		}
	} else {
		x += 50;
		turned = true;
	}

	MessageQueue *queue = walkOrEmpty(game, true, x, y, 5656);

	appendCommand(queue, 17, 2100, 0, 0);

	if (turned) {
		appendCommand(queue, 19, 16461, 0, 1);
		appendCommand(queue, 1, 2779, 0, 1);
		appendCommand(queue, 1, 2781, 0, 1);
	} else {
		appendCommand(queue, 19, 77, 0, 1);
		appendCommand(queue, 1, 2778, 0, 1);
		appendCommand(queue, 1, 4002, 0, 1);
	}

	appendCommand(queue, 17, 2100, 1, 0);
	runOnObject(hero, queue);
}

// Scene0568_handleMessage (424750): the click on the lock
void clickLock(Game &game) {
	AniObject *lock = aniOf(game, 1753);

	if (s_state._heldItem != 2770) {
		Ani::startAnim(lock, 291, 0);

		return;
	}

	if (!s_state._inputEnabled)
		return;

	game._statusBar->_inventory->dropHeld(true);
	s_state._heldItem = 0;

	MessageQueue *queue = walkOrEmpty(game, false, kLockPlaceX, kLockPlaceY, 4545);

	queue->addCommand(0, new Command(kHeroId, 17, 2100, 0, 0, 0, 0, 0, 0, 0));
	appendCommand(queue, 19, 77, 0, 1);
	appendCommand(queue, 1, 1742, 0, 1);
	appendCommand(queue, 1, 2780, 0, 1);
	appendCommand(queue, 17, 2100, 1, 0);
	runOnObject(game._hero, queue);
}

// Scene0568_handleMessage (424750): the click on the right exit
void clickRightExit(Game &game) {
	MessageQueue *queue = walkOrEmpty(game, false, kExitPlaceX, kExitPlaceY, 4545);

	queue->addCommand(0, new Command(kHeroId, 17, 2100, 0, 0, 0, 0, 0, 0, 0));
	appendCommand(queue, 1, 807, 0, 1);
	appendCommand(queue, 17, 130, 100, 0);
	runOnObject(game._hero, queue);
	game._hero->_z = 70;
}

// Scene0568_handleMessage (424750): the click on the barrel
void clickBarrel(Game &game) {
	AniObject *barrel = aniOf(game, 1745);

	if (barrel->_flags & 1)
		return;

	Ani::startAnim(barrel, 142, 0);

	if (game._sound.list(game._scene->_sceneId)) {
		if (sceneSound(game, game.sceneById(kLibraryScene), 1507) == game._sound._music)
			s_state._boyState = 2;
	}
}

// Scene0568_handleMessage (424750): the message 2103, the click on an object
void handleObjectClick(Game &game, Message *message) {
	const int id = static_cast<uint16>(message->_parentId);

	if (id > 1165) {
		if (id > 1228) {
			if (id > 1745) {
				if (id == 1753)
					clickLock(game);
				else if (id == 2825 && s_state._inputEnabled && s_state._rightExitOpen && !s_state._heldItem)
					clickRightExit(game);
			} else if (id == 1745) {
				clickBarrel(game);
			} else if (id == 1733) {
				clickKey(game);
			} else if (id > 1733 && id <= 1737 && s_state._inputEnabled) {
				clickKeyPicture(game, id);
			}

			return;
		}

		if (id != 1228 && id != 1167 && id != 1169 && id != 1171)
			return;
	} else if (id != 1165) {
		if (id == kHeroId && s_state._inputEnabled)
			useHeldItem(game, s_state._heldItem);

		return;
	}

	game._flock.goStatics(message);
}

// Scene0568_handleMessage (424750): the message 285, the end of a movement started by the scene
void handleMovementDone(Game &game, Message *message) {
	const int id = static_cast<uint16>(message->_parentId);

	if (id != kHeroId) {
		if (id == 2018) {
			parrotPickup(game);
		} else {
			AniObject *robber = aniOf(game, 570);

			// crash guard: the original takes the animation without a test
			if (robber) {
				Ani::queueMessageQueue(robber, nullptr);
				Ani::setStaticsAt(robber, 1260, 293, 1063, 0);
			}
		}

		return;
	}

	if (game._hero->currMovement()) {
		const int movement = game._hero->currMovement()->_id & 0xFFFF;

		if (movement == 1988 || movement == 4411 || movement == 4412 || movement == 4413 || movement == 4414 || movement == 4474) {
			boyMovementEnd(game);

			return;
		}
	}

	Ani::startAnim(aniOf(game, 2777), 866, 0);
	Ani::hide(aniOf(game, 1753));
}

// Scene0568_handleMessage (424750)
void handler(Game &game, Message *message) {
	Game::globalHandler(game, message);

	const bool taken = game._statusBar->_inventory->handleMessage(message);

	switch (message->_cmd) {
	case 130:
		if (message->_z == 7) {
			game.sceneEnd();
		} else if (message->_z == 100) {
			game._exitCode = 2;
			stageVars()._houseVariant = 1;
			game.sceneEnd();
		} else {
			game._statusBar->refresh(6, false);
		}
		break;

	case 284:
		game._statusBar->_inventory->addItem(0, true);
		Ani::hide(aniOf(game, 1733));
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
		if (static_cast<uint16>(message->_parentId) == kHeroId && message->_z == 1741)
			game._statusBar->setMarker(770, 0);
		break;

	case 1012:
		handleMovementEnd(game, message);
		break;

	case 2000:
		handleSignal(game, message);
		break;

	case 2001:
		updateScroll(game);
		break;

	case 2004:
		if (static_cast<uint16>(message->_parentId) == 151)
			game.sceneEnd();
		else if (static_cast<uint16>(message->_parentId) == kParrotId)
			handleParrotCommand(game, message);
		else if (static_cast<uint16>(message->_parentId) == kHeroId)
			s_state._boyState = 3;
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

// Scene0568_handleMessage (424750): the queue of the entry from the side the hero came from
void enterFromSide(Game &game) {
	Scene *scene = game._scene;
	Inventory *inventory = game._statusBar->_inventory.get();
	MessageQueue *queue;

	switch (game._exitCode) {
	case 0: {
		s_state._exitMode = 2;
		queue = libraryQueue(game, 2758, true);

		const int width = backgroundWidth(scene);

		setCommandX(queue, 0, width - 800);
		setCommandX(queue, 1, width + 80);
		addCommandY(queue, 1, 5);
		setQueueObject(queue, kHeroId, 0);
		runQueue(queue);

		if (game._parrotPresent) {
			queue = libraryQueue(game, 2759, true);
			setCommandX(queue, 0, width + 70);
			addCommandY(queue, 0, 40);
			setCommandZ(queue, 0, 40);
			runQueue(queue);
		}
		break;
	}

	case 1:
		queue = libraryQueue(game, 2756, true);
		addCommandY(queue, 1, 5);
		setQueueObject(queue, kHeroId, 0);
		runQueue(queue);

		if (game._parrotPresent) {
			queue = libraryQueue(game, 2757, true);
			addCommandY(queue, 0, 40);
			setCommandZ(queue, 0, 40);
			runQueue(queue);
		}

		if (inventory->itemState(0))
			s_state._exitMode = 2;
		break;

	case 2:
		runQueue(copyQueue(scene, 2826, 0));

		if (game._parrotPresent) {
			queue = libraryQueue(game, 2757, true);
			setCommandX(queue, 0, 700);
			addCommandY(queue, 0, 40);
			setCommandZ(queue, 0, 40);
			runQueue(queue);
		}

		s_state._exitMode = 2;
		break;

	default:
		break;
	}
}

// Scene0568_init (426920)
void init(Game &game) {
	Scene *scene = game._scene;
	StatusBar *bar = game._statusBar.get();
	Inventory *inventory = bar->_inventory.get();
	State &state = s_state;

	game._hero = scene->aniById(kHeroId, 0);
	game._borrow.borrowMovements(kHeroStatics, kHeroMovements, kHeroPrev, kHeroNext);
	bar->setup(1030, 6, 100, 1822, 1029, 0, 0, 0, 0);
	inventory->setPage(0);
	inventory->resetPage();
	game._handler = handler;
	aniOrLibrary(game, kParrotId);

	const Common::Point birds[3] = { Common::Point(450, 390), Common::Point(1150, 350), Common::Point(1450, 390) };

	game._flock.spawn(3, birds);
	game._flock.spawnArea(randomNumber() % 2 + 3, -10, 0, 2000, 300, true, 10, 140);
	g_ngi->_scrollSpeed = 4;
	state._boyState = 0;

	for (int i = 0; i < 4; i++)
		scene->pictureById(i + 1734, 0)->setPos(-1000, 0);

	state._keyLying = 0;
	state._gateEntrance[0] = 0;

	if (!inventory->itemState(0)) {
		if (stageVars()._keyX == -1) {
			scene->pictureById(1737, 0)->setPos(kKeyPictureX, kKeyPictureY);
			state._keyLying = 1;
			state._gateEntrance[0] = 1;
		} else {
			MessageQueue *queue = copyQueue(scene, 1752, 1);

			if (queue) {
				queue->getCommandByIndex(0)->_x = stageVars()._keyX;
				queue->getCommandByIndex(0)->_y = stageVars()._keyY;
				queue->next();
			}

			AniObject *key = scene->aniById(1733, 0);

			Ani::update(key);
			Ani::update(key);

			while (key->_flags & 1)
				Ani::update(key);
		}
	}

	state._inputEnabled = true;
	state._rippleCopy = 0;
	state._scrollFollowsHero = true;
	bar->refresh(6, true);
	startQueue(scene, 1743, 1);
	scene->update(0);
	scene->update(0);
	scene->update(0);
	enterFromSide(game);

	if (inventory->itemState(7) == 2)
		state._exitMode = 0;

	scene->update(0);
	scene->update(0);
	state._rightExitOpen = inventory->itemState(0) == 2;

	if (state._rightExitOpen) {
		AniObject *lock = scene->aniById(2777, 0);

		Ani::startAnim(lock, 866, 0);

		while (lock->_flags & 1)
			Ani::update(lock);

		Ani::hide(scene->aniById(1753, 0));
	}

	scene->aniById(1753, 0)->_shadowsOn = 0;

	AniObject *ripple = scene->aniById(1747, 0);

	ripple->_shadowsOn = 0;

	for (int i = 1; i < 3; i++) {
		AniObject *copy = scene->aniById(ripple->_id, i);

		if (!copy) {
			copy = new AniObject(ripple);
			scene->enterAni(copy, true);
		}

		copy->_shadowsOn = 0;
	}

	state._scrollList[0] = scene->pictureById(567, 0);
	state._scrollList[1] = scene->pictureById(569, 0);

	scene->aniById(1749, 0)->_shadowsOn = 0;
	scene->aniById(1733, 0)->_shadowsOn = 0;
	scene->pictureById(1824, 0)->setPos(-250, 360);
	game._parrot.setRightLimit(2000);
	game._parrot.setLeftLimit(-200);
	game._parrot.setLeftEdgeFree(1);
	game._parrot.setRightEdgeFree(1);
	game._parrot.setHoverOffset(60);

	if (game._sound.list(scene->_sceneId))
		startHouseMusic(game);

	state._timerRipple = game.addTimedCommand(new Message(1747, 2102, 0, 0, 0, 1, 0, 0, 0), 10, 1008, false, 0);
	state._timerRipple->startAt(-1);
	state._timerBird = game.addTimedCommand(new Message(1749, 2102, 0, 0, 0, 1, 0, 0, 0), 150, 1008, false, 0);
	state._timerBird->startAt(-1);
	setAmbientMessages(kAmbientMessages, 21);
	game._scrollLimits.init(scene, true, true);
	state._inputEnabled = false;
	game.setWaitCursor();
	state._heldItem = 0;
}

}

void registerScene0568(Game &game) {
	game.registerStage(1, init);
}

} // End of namespace Barmalei2000

} // End of namespace NGI
