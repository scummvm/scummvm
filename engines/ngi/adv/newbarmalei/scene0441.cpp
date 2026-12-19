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
#include "ngi/adv/newbarmalei/motion.h"
#include "ngi/adv/newbarmalei/newbarmalei.h"
#include "ngi/adv/newbarmalei/scene.h"
#include "ngi/adv/newbarmalei/scenes.h"
#include "ngi/adv/newbarmalei/statusbar.h"

namespace NGI {

namespace Newbarmalei {

namespace {

enum {
	kHero = 463,
	kPan = 442,
	kTail = 443,
	kKitten = 444,
	kParrotAni = 560,
	kKittens = 5
};

// dword_4E0AF8: the places where the view stops at the door
const int kDoorStops[4] = { 570, 340, 110, -120 };
// dword_4E0B14: the message of the kitten that comes out, by the difficulty
const int kKittenMessage[4] = { 0, 12, 3, 0 };
// dword_4E0B24: one in so many ticks the door opens with a kitten, by the difficulty
const int kDoorChance[4] = { 0, 555, 7, 2 };
// dword_4E0B34, dword_4E0B44: the ticks and the cells of the status bar, by the difficulty
const int kStatusTicks[4] = { 0, 150, 150, 150 };
const int kStatusCells[4] = { 0, 3, 3, 2 };

// the sounds of the parrot: unk_4E0B58, unk_4E0B70, unk_4E0BB0, unk_4E0BC8
const uint16 kSpeechStart[3] = { 1384, 1385, 1386 };
const uint16 kSpeechPlay[10] = { 1398, 1399, 1400, 1401, 1402, 1403, 1404, 1405, 1406, 1469 };
const uint16 kSpeechCarry[4] = { 1475, 1476, 1477, 1478 };
const uint16 kSpeechDoor[5] = { 1470, 1471, 1472, 1473, 1474 };
// unk_4E0BF0: the messages that play now and then
const uint16 kAmbient[10] = { 1654, 1641, 1650, 1639, 1643, 1810, 1812, 1815, 1820, 1819 };

// unk_4E0C08, unk_4E0C20, unk_4E0C50, unk_4E0C80: what the hero takes from the library
const uint16 kBorrowStatics[9] = { 317, 16701, 212, 16596, 215, 312, 111, 16495, 0 };
const uint16 kBorrowMovements[23] = {
	318, 322, 309, 314, 315, 253, 259, 316, 320, 319, 321, 213, 216, 313, 1031, 254, 109, 255, 1257, 1141, 625, 596, 0
};
const uint16 kBorrowPrev[22] = { 16461, 0, 77, 77, 77, 77, 16461, 77, 0, 0, 0, 0, 0, 0, 77, 16461, 0, 0, 77, 16461, 0, 16461 };
const uint16 kBorrowNext[22] = { 0, 16461, 0, 0, 0, 16461, 77, 0, 77, 0, 0, 0, 0, 0, 77, 0, 0, 0, 0, 0, 0, 0 };

// the variables of the scene: they keep their values from one visit to the next
struct State {
	// s441_exitX: the place where the kittens are taken out
	int _exitX = 1160;
	// dword_4E7AF8: the kittens that are caught
	int _caught[kKittens] = {};
	// dword_4E7B0C: the hero carries a kitten
	int _carry = 0;
	// dword_4E7AF0: the kitten in the hands of the hero, dword_4E7AF4: the one that was let go
	AniObject *_grabbed = nullptr;
	AniObject *_released = nullptr;
	// dword_4E7ADC: the end, dword_4E7AE0: the door is open, dword_4E7AE4: the game runs
	int _ending = 0;
	int _doorOpen = 0;
	int _started = 0;
	// dword_4E7AE8: the hero leaves, dword_4E7AEC: the hero goes on walking
	int _leaving = 0;
	int _walkOn = 0;
	// dword_4E0B08: Pan plays his idle animations, dword_4E0B0C: the clicks are taken
	int _idle = 1;
	int _clicks = 1;
	// dword_4E0B10: the start of the end of the scene
	int _variant = 1;
	// the gates of the sounds of the parrot: dword_4E0B60, dword_4E0B88, dword_4E0BB8, dword_4E0BD8
	int _gateStart[3] = { 1, 0, 1 };
	int _gatePlay[10] = { 0, 1, 1, 1, 1, 1, 1, 1, 0, 0 };
	int _gateCarry[4] = { 1, 1, 1, 1 };
	int _gateDoor[5] = { 1, 0, 0, 0, 1 };
	// dword_4E7AAC, dword_4E7AA8, dword_4E7AA0
	TimedCommand *_kittenTimer = nullptr;
	TimedCommand *_panTimer = nullptr;
	TimedCommand *_flowerTimer = nullptr;
	// unk_4E7AB0: the pictures that scroll with the view
	VisibleObject *_scrolled[6] = {};
};

State s441;

int sumCaught() {
	int sum = 0;

	for (int i = 0; i < kKittens; i++)
		sum += s441._caught[i];

	return sum;
}

// the width of the first picture of the scene
int backgroundWidth(Scene *scene) {
	return scene->_pictureObjects[0]->getFullSize().x;
}

// a copy of a queue of the scene
MessageQueue *copyQueue(Scene *scene, int id, int flag) {
	MessageQueue *source = scene->queueById(id);

	// crash guard: the queue is in the scene
	if (!source)
		return nullptr;

	return new MessageQueue(source, 0, flag);
}

void setQueueObject(MessageQueue *queue, int id, int copy) {
	// crash guard: the queue is in the scene
	if (queue)
		Ani::setQueueObject(queue, id, copy);
}

AniObject *kitten(Game &game, int copy) {
	return game._scene->aniById(kKitten, copy);
}

Message *plainMessage(int parent, int kind) {
	return new Message(parent, kind, 0, 0, 0, 1, 0, 0, 0);
}

// the queue goes to the global list and the hero runs it
void runHero(Game &game, MessageQueue *queue) {
	// crash guard: the hero has a way to go
	if (!queue)
		return;

	g_ngi->_globalMessageQueueList->addMessageQueue(queue);
	Ani::queueMessageQueue(game._hero, queue);
}

// the id of the current statics of an object, 0 without one
int staticsIdOf(AniObject *ani) {
	Statics *statics = ani->currStatics();

	// crash guard: an object that stands has statics
	return statics ? static_cast<uint16>(statics->_id) : 0;
}

// Scene0441_isHeroFacingRight (42AA80)
bool isHeroFacingRight(Game &game) {
	AniObject *hero = game._hero;
	Movement *movement = hero->currMovement();

	if (movement) {
		if (movement->_currMovement)
			return movement->_flipFlag != 0;

		return !movement->_flipFlag;
	}

	Statics *statics = hero->currStatics();

	if (statics)
		return !(static_cast<uint16>(statics->_id) & 0x4000);

	return true;
}

// the movements 500 and 501 of the hero are linked while he carries a kitten
void linkCarryMovements(Game &game, int link) {
	Movement *first = game._hero->getMovement(500);
	Movement *second = game._hero->getMovement(501);

	// crash guard: the hero has borrowed these movements
	if (first && second) {
		first->_link = link;
		second->_link = link;
	}
}

// the music of the scene goes on with the sound of its list
void startSceneMusic(Game &game, SoundList *list, int id, bool volumeFirst) {
	Sound *old = game._sound._music;

	// crash guard: the music of the stage is loaded
	if (old && old->buffer())
		old->buffer()->stop();

	Sound *music = list->byId(id);

	game._sound._music = music;

	// crash guard: the sound is in the list and is loaded
	if (!music || !music->buffer())
		return;

	if (volumeFirst)
		music->buffer()->setVolume(-10000);

	if (game._sound._musicVolume > game._sound._minVolume)
		music->play(1);

	if (!volumeFirst)
		music->buffer()->setVolume(game._sound._musicVolume);
}

// Scene0441_updateDoor (4272C0)
void updateDoor(Game &game) {
	Scene *scene = game._scene;
	AniObject *pan = scene->aniById(kPan, 0);
	const Common::Point anchor = pan->getSomeXY();
	const int left = pan->pivotX() - anchor.x;
	const int right = pan->pivotX() + anchor.x;
	const Common::Rect &view = g_ngi->_sceneRect;

	if (s441._doorOpen) {
		if (view.right < left && staticsIdOf(pan) == 445 && !s441._ending) {
			s441._doorOpen = 0;
			s441._idle = 0;
			Ani::queueMessageQueue(pan, copyQueue(scene, 479, 0));
		}

		return;
	}

	bool open = false;

	if (game._hero->pivotX() - s441._exitX > -50 && staticsIdOf(pan) == 138 && isHeroFacingRight(game) && view.right > right)
		open = true;
	else if (s441._ending)
		open = true;

	if (!open)
		return;

	if (kDoorChance[game._difficulty] > 0 && !(randomNumber() % kDoorChance[game._difficulty]))
		game.post(plainMessage(kKitten, 2000));

	s441._doorOpen = 1;
	s441._idle = 1;
	Ani::queueMessageQueue(pan, copyQueue(scene, 478, 0));
	Ani::queueMessageQueue(scene->aniById(kTail, 0), copyQueue(scene, 486, 0));

	if (!s441._ending && s441._carry == 1)
		game._parrot.setSpeechList(5, kSpeechDoor, s441._gateDoor);
}

// Scene0441_checkHeroEnd (427680)
void checkHeroEnd(Game &game) {
	if (s441._carry != 1)
		return;

	const int heroX = game._hero->pivotX();

	if (heroX <= s441._exitX + 40 && !(heroX > s441._exitX && sumCaught() >= 4))
		return;

	Movement *movement = game._hero->currMovement();

	if (movement && static_cast<uint16>(movement->_id) == 295) {
		game.post(plainMessage(0, 2000));

		if (sumCaught() >= 4)
			s441._clicks = 0;
	}
}

// Scene0441_hitTestKittens (4277C0)
bool hitTestKittens(Game &game, int x, int y) {
	for (int i = 0; i < kKittens; i++) {
		AniObject *ani = kitten(game, i);

		if (!(ani->_flags & 4))
			continue;

		const Common::Point size = Ani::currentSize(ani);
		const Common::Point anchor = ani->getSomeXY();
		const int left = ani->pivotX() - anchor.x;
		const int top = ani->pivotY() - anchor.y;

		if (x >= left && x < left + size.x && y >= top && y < top + size.y) {
			Message *message = plainMessage(kKitten, 2103);

			message->_param = i;
			game.post(message);

			return true;
		}
	}

	return false;
}

// Scene0441_moveHeroTo (42A730)
MessageQueue *moveHeroTo(Game &game, int startStatics, int x, int y, int startX, int startY) {
	AniObject *hero = game._hero;
	const int fromX = (startX == -1 && startY == -1) ? hero->pivotX() : startX;
	int target = x;
	int endStatics = 0;
	bool fit = false;
	uint16 cycle[1] = { 0 };

	if (x - s441._exitX > -60 && !s441._leaving) {
		if (s441._carry) {
			target = s441._exitX + (sumCaught() < 4 ? 90 : 30);
			fit = true;
		} else {
			target = s441._exitX;
		}

		if (fromX >= target)
			return nullptr;
	}

	if (target > backgroundWidth(game._scene) - 20 && s441._leaving)
		target = backgroundWidth(game._scene) + 400;

	if (target < 50)
		target = 80;

	s441._walkOn = 0;

	if (ABS(target - fromX) <= 49 && !hero->currMovement() && !fit)
		return nullptr;

	if (target <= fromX) {
		if (!s441._carry) {
			cycle[0] = 321;
			endStatics = 16461;
		} else if (s441._carry == 1) {
			cycle[0] = 507;
			endStatics = 16875;
		}
	} else if (!s441._carry) {
		cycle[0] = 319;
		endStatics = 77;
	} else if (s441._carry == 1) {
		cycle[0] = 506;
		endStatics = 491;
	}

	MessageQueue *queue = Ani::makeRunQueue(hero, target, y, 1, cycle, endStatics, false, startStatics, startX, startY, fit);

	if (queue && s441._carry == 1)
		queue->addCommandToEnd(new Command(kHero, 1, target <= fromX ? 523 : 295, 0, 0, 0, 1, 0, 0, 0));

	Scene *scene = game._scene;

	if ((target > fromX && static_cast<int>(scene->_x) < 0) || (target < fromX && static_cast<int>(scene->_x) > 0))
		scene->_x = 0;

	return queue;
}

// Scene0441_restart (42A280)
void restart(Game &game) {
	Scene *scene = game._scene;

	game.showCursor(false);
	game.fadePalette(0, 256, -1, true);
	game._parrot.setRightLimit(1050);

	for (int i = 0; i < kKittens; i++)
		s441._caught[i] = 0;

	s441._grabbed = nullptr;
	s441._released = nullptr;
	s441._carry = 0;
	s441._idle = 1;
	s441._doorOpen = 0;
	s441._clicks = 0;
	s441._ending = 0;
	s441._leaving = 0;
	s441._walkOn = 0;
	s441._gatePlay[8] = 0;
	s441._gatePlay[9] = 0;
	game.dropMenu();

	scene->reset();
	game._flock.clear();
	game._flock.spawnArea(randomNumber() % 2 + 2, -10, 0, 1200, 300, true, 0, 256);
	scene->pictureById(561, 0)->setPos(100, 400);
	scene->pictureById(565, 0)->setPos(1000, 350);
	scene->pictureById(1532, 0)->setPos(1600, 0);
	scene->pictureById(1520, 0)->setPos(1000, 0);
	scene->pictureById(1513, 0)->setPos(600, 0);
	scene->pictureById(1512, 0)->setPos(100, 0);
	game._parrot.setSpeechList(10, kSpeechPlay, s441._gatePlay);

	MessageQueue *queue = copyQueue(scene, s441._variant ? 1651 : 1098, 0);

	// crash guard: the queue is in the scene
	if (queue)
		queue->next();

	for (int i = 1; i < 5; i++)
		kitten(game, i)->_z = 50;

	s441._kittenTimer->start();
	s441._panTimer->start();
	game.post(new Message(0, 1001, 100, 0, 0, 1, 0, 0, 0));

	for (int i = 0; i < 9; i++)
		game._statusBar->placeIcon(0);

	for (int i = 0; i < 6; i++)
		game._statusBar->removeCells(1);

	game.drawStatusBar(true);

	SoundList *list = game._sound.list(scene->_sceneId);

	if (list)
		startSceneMusic(game, list, 1499, true);

	game.setScenePalette(true, true);
	game.showCursor(true);
}

// Scene0441_handleMessage (427970): the messages 130
void sceneAction(Game &game, Message *message) {
	Scene *scene = game._scene;
	const Common::Rect &view = g_ngi->_sceneRect;

	switch (message->_z) {
	case 2: {
		game.showCursor(false);

		MessageQueue *queue = copyQueue(scene, 1245, 1);
		int stop = 0;

		while (stop < 4 && view.left <= kDoorStops[stop] + 70)
			stop++;

		// crash guard: the queue is in the scene
		if (!queue)
			return;

		if (stop < 4) {
			queue->getCommandByIndex(1)->_x = kDoorStops[stop];

			for (int i = stop; i > 0; i--)
				queue->addCommand(4, new Command(queue->getCommandByIndex(4)));
		}

		if (view.left <= 550) {
			static_cast<Command *>(queue->getCommandByIndex(0))->_messageNum = 1531;
			s441._variant = 1;
		} else {
			static_cast<Command *>(queue->getCommandByIndex(0))->_messageNum = 1530;
			s441._variant = 0;
		}

		Ani::queueMessageQueue(game._hero, queue);
		game._parrot.setRightLimit(-100);
		game._parrot.setLeftEdgeFree(1);
		s441._clicks = 0;
		s441._walkOn = 0;
		s441._ending = 1;
		game._parrot.release();

		MessageQueue *library = copyQueue(game.sceneById(429), 1096, 0);
		SoundList *list = game._sound.list(429);

		if (list)
			startSceneMusic(game, list, 1507, false);

		Ani::queueMessageQueue(scene->aniById(kParrotAni, 0), library);
		scene->_x = 0;
		break;
	}

	case 3:
		restart(game);
		break;

	case 4:
		game.sceneEnd();
		break;

	default:
		break;
	}
}

// Scene0441_handleMessage (427970): the messages 284, an animation ends its disappearance
void hideObject(Game &game, int parent) {
	Scene *scene = game._scene;

	if (parent == kParrotAni) {
		Ani::hide(scene->aniById(kParrotAni, 0));
	} else if (parent == 593) {
		Ani::hide(scene->aniById(282, 0));
	} else if (s441._grabbed) {
		Ani::queueMessageQueue(s441._grabbed, nullptr);
		Ani::hide(s441._grabbed);

		if (parent == kPan) {
			s441._released = s441._grabbed;
			s441._grabbed = nullptr;
			s441._caught[s441._released->_copyId] = 1;
		} else {
			s441._carry = 1;
		}
	}
}

// Scene0441_handleMessage (427970): the messages 285, the kitten or the flower follows
void carryObject(Game &game, int parent) {
	Scene *scene = game._scene;
	AniObject *hero = game._hero;

	if (parent == 593) {
		AniObject *flower = scene->aniById(282, 0);
		AniObject *bush = scene->aniById(593, 0);

		Ani::setStaticsAt(flower, bush->pivotX() + 126, bush->pivotY() + 68, 866, 0);
		flower->_z = bush->_z;
		return;
	}

	if (!s441._grabbed)
		return;

	const bool facingRight = isHeroFacingRight(game);

	if (facingRight)
		Ani::setStaticsAt(s441._grabbed, hero->pivotX() + 25, hero->pivotY() + 50, 132, 0);
	else
		Ani::setStaticsAt(s441._grabbed, hero->pivotX() - 25, hero->pivotY() + 50, 333, 0);

	if (hero->pivotX() >= s441._exitX && isHeroFacingRight(game)) {
		AniObject *pan = scene->aniById(kPan, 0);

		Ani::queueMessageQueue(pan, nullptr);
		Ani::setFlags40(pan, false);
		pan->_callback2 = nullptr;
		Ani::setStaticsAt(pan, 1445, 320, 446, 0);
		Ani::startAnim(pan, 446, 0);
		s441._doorOpen = 1;
		s441._idle = 0;
	} else {
		MessageQueue *queue = copyQueue(scene, 511, 1);

		setQueueObject(queue, kKitten, s441._grabbed->_copyId);
		Ani::queueMessageQueue(s441._grabbed, queue);
		s441._grabbed = nullptr;
	}

	s441._carry = 0;

	if (!s441._ending && sumCaught() < 4)
		s441._clicks = 1;
}

// Scene0441_handleMessage (427970): the messages 484, Pan is called
void callPan(Game &game) {
	Scene *scene = game._scene;

	s441._idle = 0;

	if (!s441._ending) {
		game._parrot.activate();
		game._parrot.setRightLimit(1250);
	}

	for (int i = 0; i < kKittens; i++)
		kitten(game, i)->_shadowsOn = 390;

	AniObject *pan = scene->aniById(kPan, 0);
	MessageQueue *queue = nullptr;

	if (s441._started) {
		if (!s441._carry && !s441._ending) {
			queue = copyQueue(scene, 485, 0);
			game.showCursor(false);
		}
	} else {
		queue = copyQueue(scene, 515, 0);
		s441._started = 1;
		game.showCursor(false);
	}

	Ani::queueMessageQueue(pan, queue);
}

// Scene0441_handleMessage (427970): the part of 2001 that moves the view
void scrollView(Game &game) {
	Scene *scene = game._scene;
	AniObject *hero = game._hero;
	const Common::Rect &view = g_ngi->_sceneRect;
	const int step = game._scrollStep;
	int shift = 0;

	if (static_cast<int>(scene->_x) < step || view.right >= backgroundWidth(scene) - step) {
		if (static_cast<int>(scene->_x) <= -step && view.left > 0)
			shift = step / -2;
	} else {
		shift = step / 2;
	}

	Common::Array<VisibleObject *> scrolled(s441._scrolled, 6);

	shiftObjects(scrolled, shift, 0);

	if (s441._ending)
		return;

	const int heroX = hero->pivotX();

	if (isHeroFacingRight(game)) {
		if (heroX > s441._exitX - 100 && view.left < 948) {
			scene->_x = static_cast<int16>(948 - view.left);
			scene->_y = static_cast<uint32>(948 - view.left) >> 16;
		} else if (heroX > view.right - 400) {
			scene->_x = 8;
		} else if (static_cast<int>(scene->_x) < 0) {
			scene->_x = 0;
		}
	} else if (heroX < view.left + 400) {
		scene->_x = -8;
	} else if (static_cast<int>(scene->_x) > 0) {
		scene->_x = 0;
	}

	if (!s441._ending)
		game.playRandomAmbientMessage();
}

// Scene0441_handleMessage (427970): the messages 1008, the tick of the game
void tick(Game &game) {
	Scene *scene = game._scene;
	AniObject *hero = game._hero;
	const Common::Rect &view = g_ngi->_sceneRect;

	if (game._active) {
		const int x = view.left + game._mouse.x;
		const int y = view.top + game._mouse.y;
		const int hit = static_cast<uint16>(scene->hitTest(x, y, nullptr));

		if (hit == kPan || (hit == kKitten && s441._started))
			game.setCursor(kCursorHand);
		else if (hit == kKitten)
			game.setCursor(kCursorPointer);
		else
			game.setCursor(game._scrollLimits.cursorAt(x));
	}

	updateDoor(game);
	checkHeroEnd(game);

	AniObject *parrot = scene->aniById(kParrotAni, 0);
	const int width = backgroundWidth(scene);

	if (s441._ending || hero->pivotX() <= width + 50 || parrot->pivotX() <= width + 50) {
		if (s441._clicks && hero->pivotX() > width - 250) {
			runHero(game, moveHeroTo(game, 0, width + 100, 0, -1, -1));
			s441._clicks = 0;
			game.showCursor(false);
			game._parrot.setRightEdgeFree(1);
		}
	} else {
		game.sceneEnd();
	}

	if (sumCaught() < 5 && !s441._ending && s441._started && game._status)
		game._statusBar->tick(0);

	int visible = 0;

	for (int i = 0; i < kKittens; i++) {
		AniObject *ani = kitten(game, i);

		if ((ani->_flags & 4) && ani->pivotX() > view.left && ani->pivotX() < view.right)
			visible++;
	}

	s441._gateStart[1] = visible >= 2;

	if (view.left >= 800) {
		for (int i = 0; i < 10; i++) {
			if (i != 8)
				s441._gatePlay[i] = 0;
		}
	} else {
		for (int i = 0; i < 10; i++) {
			if (i != 8)
				s441._gatePlay[i] = 1;
		}

		s441._gatePlay[0] = visible >= 2;
		s441._gatePlay[9] = visible >= 2;
	}

	scrollView(game);
}

// Scene0441_handleMessage (427970): the messages 2004
void parrotStep(Game &game, Message *message) {
	Scene *scene = game._scene;
	const int parent = message->_parentId & 0xFFFF;

	if (parent == kParrotAni) {
		switch (message->_z) {
		case 0: {
			AniObject *parrot = scene->aniById(kParrotAni, 0);

			game._parrot.place(static_cast<int>(parrot->_z), parrot->pivotX(), parrot->pivotY());
			game._parrot.setSpeechList(3, kSpeechStart, s441._gateStart);
			break;
		}

		case 1:
			game._parrot.setSpeechList(10, kSpeechPlay, s441._gatePlay);
			game._status = game.sceneById(965);
			break;

		case 3:
			game._parrot.attach();
			break;

		case 4:
			game._parrot.release();
			Ani::setStepMove(scene->aniById(kParrotAni, 0), 0, 0, 2, 0);
			break;

		case 5:
			game._parrot.setMode(1);
			game._scrollLimits.setRight(scene, true);
			game._parrot.setRightLimit(3000);
			game._parrot.setSpeechList(0, kSpeechPlay, s441._gatePlay);
			game._parrot.attach();
			break;

		default:
			break;
		}
	} else if (parent == 1717 && s441._ending) {
		restart(game);
	}
}

// Scene0441_handleMessage (427970): the messages 1012, a movement ends
void movementEnd(Game &game, Message *message) {
	Scene *scene = game._scene;
	AniObject *hero = game._hero;
	const int parent = message->_parentId & 0xFFFF;
	AniObject *ani = scene->aniById(parent, message->_param);

	switch (parent) {
	case kPan:
		if (message->_z == 291) {
			s441._leaving = 1;
		} else if (message->_z == 446) {
			const int caught = sumCaught();

			s441._idle = 1;

			if (caught == 5) {
				Ani::queueMessageQueue(ani, copyQueue(scene, 516, 0));
				s441._idle = 0;
				s441._gateDoor[3] = 0;
				s441._gatePlay[8] = 0;
				game.showCursor(false);
				s441._clicks = 0;
			} else if (caught == 1) {
				s441._gateDoor[0] = 0;
				s441._gateDoor[1] = 1;
			} else if (caught == 3) {
				s441._gateDoor[1] = 0;
				s441._gateDoor[2] = 1;
			} else if (caught == 4) {
				s441._gateDoor[2] = 0;
				s441._gateDoor[3] = 1;
			}

			game._parrot.setSpeechList(10, kSpeechPlay, s441._gatePlay);
		}

		break;

	case kTail:
		Ani::queueMessageQueue(ani, nullptr);

		if (message->_z == 142 || message->_z == 451)
			Ani::startAnim(ani, s441._idle ? 142 : 143, 0);

		break;

	case kHero:
		switch (message->_z) {
		case 295:
		case 523:
			if (s441._walkOn) {
				Ani::queueMessageQueue(hero, nullptr);
				Ani::startAnim(hero, message->_z, 0);
				s441._gateCarry[0] = 0;
			}

			break;

		case 489:
		case 490:
			if (!s441._ending) {
				s441._clicks = 1;
				game._parrot.setSpeechList(4, kSpeechCarry, s441._gateCarry);
				s441._gateCarry[0] = 0;
			}

			linkCarryMovements(game, 1);
			break;

		case 497:
		case 499: {
			const bool right = isHeroFacingRight(game);
			AniObject *best = nullptr;

			for (int i = 0; i < kKittens; i++) {
				AniObject *other = kitten(game, i);

				if (!(other->_flags & 4))
					continue;

				int distance;

				if (right) {
					if (other == s441._grabbed)
						continue;

					distance = other->pivotX() - hero->pivotX();
				} else {
					distance = hero->pivotX() - other->pivotX();
				}

				if (distance > 0 && distance < 70 && (!best || other->pivotX() > best->pivotX()))
					best = other;
			}

			if (best) {
				s441._grabbed = best;
			} else if (!s441._ending) {
				Ani::queueMessageQueue(hero, copyQueue(scene, isHeroFacingRight(game) ? 495 : 496, 0));
				s441._grabbed = nullptr;
			}

			break;
		}

		case 502:
		case 510:
			if (!s441._ending && sumCaught() < 5) {
				game._parrot.setSpeechList(10, kSpeechPlay, s441._gatePlay);
				s441._clicks = 1;
			}

			break;

		case 508:
		case 509:
			if (!s441._ending)
				s441._walkOn = 1;

			linkCarryMovements(game, 0);
			break;

		default:
			break;
		}

		break;

	case kParrotAni:
		game._parrot.onMovementEnd(message);

		if (message->_z == 1039)
			s441._leaving = 1;

		break;

	default:
		break;
	}
}

// Scene0441_handleMessage (427970): the messages 2000
void script(Game &game, Message *message) {
	Scene *scene = game._scene;
	AniObject *hero = game._hero;
	const int parent = message->_parentId & 0xFFFF;

	if (parent) {
		const int caught = sumCaught();

		if (parent == kKitten && caught >= 3 && caught < 5 && !s441._doorOpen && game._difficulty > 1) {
			int index = caught;

			for (int i = 0; i < kKittens; i++) {
				if (s441._caught[i]) {
					index = i;
					s441._caught[i] = 0;
					game._statusBar->removeCells(1);
					break;
				}
			}

			MessageQueue *queue = copyQueue(scene, 972, 0);

			setQueueObject(queue, kKitten, index);
			Ani::queueMessageQueue(kitten(game, index), queue);
			s441._gatePlay[8] = 1;
		}

		return;
	}

	if (!s441._clicks || message->_z)
		return;

	s441._walkOn = 0;

	if (s441._doorOpen && s441._idle && !(hero->_flags & 1) && staticsIdOf(hero) == 77) {
		MessageQueue *queue = copyQueue(game.sceneById(429), randomNumber() % 3 + 481, 0);

		setQueueObject(queue, static_cast<uint16>(hero->_id), 0);
		Ani::queueMessageQueue(hero, queue);
		s441._idle = 0;
		s441._started = 1;
		game._status = game.sceneById(965);
		game._parrot.activate();
		game._parrot.setRightLimit(1250);
		game.showCursor(false);
		return;
	}

	if (hero->pivotX() < 980 && s441._started && !s441._carry && (hero->pivotX() > 120 || isHeroFacingRight(game))) {
		Ani::queueMessageQueue(hero, nullptr);

		MessageQueue *queue;

		if (isHeroFacingRight(game)) {
			queue = copyQueue(scene, 493, 0);
			Ani::setStatic(hero, 77);
		} else {
			queue = copyQueue(scene, 494, 0);
			Ani::setStatic(hero, 16461);
		}

		Ani::queueMessageQueue(hero, queue);
		s441._clicks = 0;
		return;
	}

	if (s441._carry == 1) {
		Ani::queueMessageQueue(hero, nullptr);

		if (isHeroFacingRight(game))
			Ani::moveToStatic(hero, 77);
		else
			Ani::moveToStatic(hero, 16461);

		s441._clicks = 0;
	}
}

// the kitten that is free to come out (not seen, not in the hands of the hero, not caught)
bool kittenFree(Game &game, AniObject *ani) {
	return !(ani->_flags & 4) && ani != s441._grabbed && !s441._caught[ani->_copyId];
}

// Scene0441_handleMessage (427970): the messages 2102, the timers
void timer(Game &game, Message *message) {
	Scene *scene = game._scene;
	const int parent = message->_parentId & 0xFFFF;
	AniObject *ani = scene->aniById(parent, message->_param);

	if (parent == kKitten) {
		bool any = false;

		for (int i = 0; i < kKittens && !any; i++)
			any = kittenFree(game, kitten(game, i));

		if (!any || s441._ending)
			return;

		for (;;) {
			const int index = randomNumber() % kKittens;
			AniObject *pick = kitten(game, index);

			if (!kittenFree(game, pick))
				continue;

			MessageQueue *queue;

			if (s441._started) {
				queue = copyQueue(scene, 492, 1);

				// crash guard: the queue is in the scene
				if (queue)
					queue->getCommandByIndex(19)->_messageNum = kKittenMessage[game._difficulty];
			} else {
				if (randomNumber() % 2) {
					queue = copyQueue(scene, 465, 1);
					pick->_shadowsOn = 470;
				} else {
					queue = copyQueue(scene, 466, 1);
					pick->_shadowsOn = 448;
				}

				const int last = randomNumber() % 3 + 3;

				// crash guard: the queue is in the scene
				for (int i = 3; queue && i < last; i++)
					queue->removeCommand(i, true);
			}

			setQueueObject(queue, kKitten, index);
			Ani::queueMessageQueue(kitten(game, index), queue);
			return;
		}
	}

	if (parent == 1163) {
		if (!s441._ending && s441._started && randomNumber() % 4 && !(ani->_flags & 4))
			Ani::queueMessageQueue(ani, copyQueue(scene, 1490, 0));

		return;
	}

	if (parent == kPan) {
		if (s441._ending || !s441._idle || (ani->_flags & 1) || staticsIdOf(ani) != 445)
			return;

		Ani::queueMessageQueue(ani, copyQueue(scene, randomNumber() % 3 + 512, 0));
		return;
	}

	if (parent == 151 && s441._carry == 1)
		game.post(plainMessage(0, 2000));
}

// Scene0441_handleMessage (427970): the messages 2103, the click on an object
void clickObject(Game &game, Message *message) {
	Scene *scene = game._scene;
	AniObject *hero = game._hero;
	const int parent = message->_parentId & 0xFFFF;

	if (parent == kHero) {
		if (s441._carry == 1)
			game.post(plainMessage(0, 2000));

		return;
	}

	if (parent == kPan) {
		AniObject *pan = scene->aniById(kPan, message->_param);

		if ((pan->_flags & 1) || staticsIdOf(pan) != 445)
			runHero(game, moveHeroTo(game, 0, pan->pivotX(), pan->pivotY(), -1, -1));
		else
			game.post(plainMessage(0, 484));

		return;
	}

	if (parent != kKitten && parent != 1163)
		return;

	if (!s441._started || s441._carry || !s441._clicks || hero->pivotX() >= 980)
		return;

	AniObject *target = scene->aniById(parent, parent == kKitten ? message->_param : 0);

	Ani::queueMessageQueue(hero, nullptr);

	if (target->pivotX() <= hero->pivotX())
		Ani::setStatic(hero, 16461);
	else
		Ani::setStatic(hero, 77);

	game.post(plainMessage(0, 2000));
}

// Scene0441_handleMessage (427970)
void handleMessage(Game &game, Message *message) {
	Game::globalHandler(game, message);

	Scene *scene = game._scene;
	const Common::Rect &view = g_ngi->_sceneRect;
	const int parent = message->_parentId & 0xFFFF;

	switch (message->_cmd) {
	case 130:
		sceneAction(game, message);
		break;

	case 284:
		hideObject(game, parent);
		break;

	case 285:
		carryObject(game, parent);
		break;

	case 361: {
		AniObject *ani = scene->aniById(parent, 0);

		// crash guard: the object is in the scene
		if (ani)
			Ani::setStepMove(ani, 0, 0, message->_x, message->_y);

		break;
	}

	case 484:
		callPan(game);
		break;

	case 487:
		s441._idle = message->_z;
		break;

	case 520: {
		// crash guard: a kitten was let go before
		if (!s441._released)
			break;

		MessageQueue *queue = copyQueue(scene, randomNumber() % 2 + 517, 1);

		setQueueObject(queue, kKitten, s441._released->_copyId);
		Ani::queueMessageQueue(s441._released, queue);
		game._statusBar->addCells(1);
		break;
	}

	case 1001:
		if (s441._clicks) {
			const int x = view.left + message->_x;
			const int y = view.top + message->_y;
			const int id = static_cast<uint16>(scene->clickHit(x, y));

			if ((!id || id == 565 || id == 561) && !hitTestKittens(game, x, y))
				runHero(game, moveHeroTo(game, 0, x, y, -1, -1));
		}

		break;

	case 1008:
		tick(game);
		break;

	case 1011:
		if (parent == kHero && (message->_z == 480 || message->_z == 488) && !s441._ending)
			s441._clicks = 1;

		break;

	case 1012:
		if (!game._flock.rebounce(message))
			movementEnd(game, message);

		break;

	case 2000:
		script(game, message);
		break;

	case 2001:
		scrollView(game);
		break;

	case 2004:
		parrotStep(game, message);
		break;

	case 2100:
		if (!s441._ending || !message->_z) {
			s441._clicks = message->_z;

			if (s441._clicks)
				game.showCursor(true);
		}

		break;

	case 2102:
		timer(game, message);
		break;

	case 2103:
		clickObject(game, message);
		break;

	default:
		break;
	}
}

// the animation of the library scene joins the scene when it is not in it yet
AniObject *takeLibraryAni(Game &game, int id) {
	AniObject *ani = game.sceneById(429)->aniById(id, 0);

	// crash guard: the library scene has the animation
	if (!ani)
		return nullptr;

	if (!game._scene->aniById(ani->_id, 0))
		game._scene->enterAni(ani, true);

	return ani;
}

TimedCommand *startTimer(Game &game, int parent, int limit) {
	TimedCommand *command = game.addTimedCommand(new Message(parent, 2102, 0, 0, 0, 1, 0, 0, 0), limit, 1008, false, 0);

	command->startAt(-1);

	return command;
}

// Scene0441_init (42AAF0)
void init(Game &game) {
	Scene *scene = game._scene;

	game._parrot.setRightLimit(1050);

	for (int i = 0; i < kKittens; i++)
		s441._caught[i] = 0;

	s441._grabbed = nullptr;
	s441._released = nullptr;
	s441._carry = 0;
	s441._idle = 1;
	s441._doorOpen = 0;
	s441._clicks = 0;
	s441._ending = 0;
	s441._leaving = 0;
	s441._walkOn = 0;
	s441._gatePlay[8] = 0;
	s441._gatePlay[9] = 0;

	game._hero = scene->aniById(kHero, 0);
	game._borrow.borrowMovements(kBorrowStatics, kBorrowMovements, kBorrowPrev, kBorrowNext);
	game._hero->getMovement(500)->_link = 0;
	game._hero->getMovement(501)->_link = 0;

	AniObject *parrot = takeLibraryAni(game, kParrotAni);

	Ani::reset(parrot);
	game._parrot.release();
	parrot->_callback1 = nullptr;
	game._handler = handleMessage;

	game._startQueue = copyQueue(scene, 464, 0);

	if (game._startQueue)
		(new MessageQueue(game._startQueue, 0, 0))->next();

	scene->aniById(kPan, 0)->_shadowsOn = 0;
	scene->aniById(kTail, 0)->_shadowsOn = 0;
	scene->aniById(kKitten, 0)->_shadowsOn = 470;

	for (int i = 1; i < 5; i++) {
		AniObject *ani = kitten(game, i);

		if (!ani) {
			ani = new AniObject(kitten(game, 0));
			scene->enterAni(ani, true);
		}

		ani->_z = 50;
		Ani::update(ani);
	}

	takeLibraryAni(game, 593)->_callback1 = nullptr;
	takeLibraryAni(game, 1163)->_callback1 = nullptr;
	takeLibraryAni(game, 282);

	s441._scrolled[0] = scene->pictureById(561, 0);
	s441._scrolled[1] = scene->pictureById(565, 0);
	s441._scrolled[2] = scene->pictureById(1512, 0);
	s441._scrolled[3] = scene->pictureById(1513, 0);
	s441._scrolled[4] = scene->pictureById(1520, 0);
	s441._scrolled[5] = scene->pictureById(1532, 0);

	MessageQueue *queue = copyQueue(scene, 1893, 0);

	// crash guard: the queue is in the scene
	if (queue)
		queue->next();

	game._parrot.setRightLimit(1050);
	s441._kittenTimer = startTimer(game, kKitten, 45);
	s441._panTimer = startTimer(game, kPan, 45);
	s441._flowerTimer = startTimer(game, 1163, 100);

	game._status = game.sceneById(965);
	game._statusBar->setup(1030, kStatusCells[game._difficulty], kStatusTicks[game._difficulty], 1032, 0, 0, 5, 0, 0);
	game._status = nullptr;

	game._scrollStep = 4;
	game._parrot.setTalkChance(4);
	game._parrot.setHoverOffset(48);

	SoundList *list = game._sound.list(scene->_sceneId);

	if (list)
		game._sound._music = list->byId(1499);

	game._flock.spawnArea(randomNumber() % 2 + 2, -10, 0, 1200, 300, true, 0, 256);
	game._ambientCount = 10;
	game._ambientList = kAmbient;
	game._scrollLimits.init(scene, false, false);
	game._scrollLimits._right = 1300;
	s441._started = 0;
}

}

void registerScene0441(Game &game) {
	game.registerStage(9, init);
}

} // End of namespace Newbarmalei

} // End of namespace NGI
