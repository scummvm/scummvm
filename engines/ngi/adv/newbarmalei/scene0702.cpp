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
#include "ngi/messages.h"
#include "ngi/adv/newbarmalei/borrow.h"
#include "ngi/adv/newbarmalei/cursor.h"
#include "ngi/adv/newbarmalei/motion.h"
#include "ngi/adv/newbarmalei/newbarmalei.h"
#include "ngi/adv/newbarmalei/parrot.h"
#include "ngi/adv/newbarmalei/quiz.h"
#include "ngi/adv/newbarmalei/scene.h"
#include "ngi/adv/newbarmalei/scene0702.h"
#include "ngi/adv/newbarmalei/scenes.h"
#include "ngi/adv/newbarmalei/scenetools.h"
#include "ngi/adv/newbarmalei/statusbar.h"

namespace NGI {

namespace Newbarmalei {

namespace {

enum {
	kCompassSectors = 6,
	kMaps = 10,
	kMapPictures = 4,
	kFloors = 3
};

// the sector pictures of the compass (compassPictureIds)
const uint16 kCompassPictures[kCompassSectors] = { 2066, 2068, 2065, 2064, 2063, 2067 };
// where the sector pictures stand (dword_4E70B8) and where the compass is hidden (dword_4E70E8)
const int kCompassPlaces[kCompassSectors][2] = { { 100, 602 }, { 200, 683 }, { 558, 683 }, { 674, 602 }, { 600, 531 }, { 161, 531 } };
const int kCompassHidden[2] = { -100, 0 };
// the angles that separate the sectors (dbl_4E70F0)
const double kCompassAngles[kCompassSectors] = {
	3.1415926535 * -0.9500000000000001, 3.1415926535 * -0.5, 3.1415926535 * -0.05,
	3.1415926535 * 0.05, 3.1415926535 * 0.5, 3.1415926535 * 0.9500000000000001
};

// the floors: y, left and right end of the walk (dword_4CE5C0, dword_4CE5D0, dword_4CE5E0)
const int kFloorY[kFloors] = { 476, 517, 558 };
const int kFloorLeft[kFloors] = { 251, 235, 219 };
const int kFloorRight[kFloors] = { 560, 544, 528 };
// the place the walk snaps to (dword_4E78B0, dword_4E78B4), the middle (dword_4E7768)
const int kSnapX = 387;
const int kSnapY = 517;
const int kMiddleX = 335;

// the pictures that the map shows by the level and where (unk_4CE570, dword_4E7770)
// the pictures of the map that hide at first (unk_4E0710)
const uint16 kMapIds[kMaps][kMapPictures] = {
	{ 4087, 4088, 4105, 0 }, { 4094, 4088, 4096, 0 }, { 4097, 4110, 4105, 4101 }, { 4092, 4087, 0, 0 }, { 4088, 4087, 4105, 0 },
	{ 4088, 4094, 4103, 0 }, { 4088, 4106, 0, 0 }, { 4106, 4105, 0, 0 }, { 4110, 4087, 4096, 0 }, { 4105, 4087, 0, 0 }
};
const int kMapPlaces[kMaps][kMapPictures][2] = {
	{ { 6, 172 }, { 608, 174 }, { 689, 185 }, { 129, 270 } },
	{ { 615, 208 }, { 21, 171 }, { 662, 177 }, { 6, 1 } },
	{ { 0, 193 }, { 603, 172 }, { 661, 174 }, { 758, 191 } },
	{ { 0, 175 }, { 639, 161 }, { 6, 1 }, { 6, 1 } },
	{ { 719, 169 }, { 0, 159 }, { 226, 172 }, { 6, 1 } },
	{ { 26, 169 }, { 153, 215 }, { 671, 215 }, { 6, 1 } },
	{ { 14, 170 }, { 651, 206 }, { 6, 1 }, { 6, 1 } },
	{ { 48, 207 }, { 667, 167 }, { 6, 1 }, { 6, 1 } },
	{ { 717, 169 }, { 562, 166 }, { 9, 168 }, { 6, 1 } },
	{ { 117, 170 }, { 648, 157 }, { 6, 1 }, { 6, 1 } }
};
const uint16 kMapHidden[18] = { 4087, 4088, 4089, 4090, 4091, 4092, 4093, 4094, 4096, 4097, 4110, 4100, 4101, 4102, 4103, 4104, 4105, 4106 };

// what the boy (unk_4E06D8 to word_4E06B8) and the creature (unk_4E0640 to word_4E0668) take over
const uint16 kBoyStatics[] = { 317, 16701, 0 };
const uint16 kBoyMovements[] = { 316, 320, 253, 259, 319, 321, 591, 1031, 807, 808, 318, 322, 1041, 0 };
const uint16 kBoyPrev[] = { 77, 0, 77, 16461, 0, 0, 592, 77, 77, 77, 16461, 0, 16461 };
const uint16 kBoyNext[] = { 0, 77, 16461, 77, 0, 0, 592, 77, 77, 77, 0, 16461, 16461 };
const uint16 kCreatureStatics[] = { 1152, 1148, 0 };
const uint16 kCreatureMovements[] = { 1147, 1151, 1155, 2206, 253, 259, 0 };
const uint16 kCreaturePrev[] = { 699, 0, 0, 699, 699, 17083 };
const uint16 kCreatureNext[] = { 0, 0, 699, 699, 17083, 699 };

// what the parrot says (unk_4E0624 with unk_4E0628, 4E0630 with unk_4E0638)
const uint16 kParrotSpeech[2] = { 2661, 2662 };
const uint16 kParrotSpeechLate[2] = { 2667, 2668 };
const int kParrotGate[2] = { 1, 1 };

// the movement of the turtles after the riddle (unk_4CE560)
const int kTurtleStart[3] = { 10, 0, 20 };

struct State {
	// compassEnable (4E01F0): the sectors that show; dword_4E70B0, dword_4E70B4: the middle
	int _compassEnable[kCompassSectors];
	int _centerX;
	int _centerY;
	// islandFloor (4E0734)
	int _floor;
	// compassWalkPending, cursorOn, stageStep, cleanup2177, exitFlag, parrotSet, endDelay
	// and sceneSwitchStep
	int _compassWalkPending;
	int _cursorOn;
	int _stageStep;
	int _cleanup2177;
	int _exitFlag;
	int _parrotSet;
	int _endDelay;
	int _sceneSwitchStep;
	// creatureFlag, creatureIdleOn, creatureReactOn, toSeashorePending, firstVisitFlag, islandQuizDone
	int _creatureFlag[3];
	int _creatureIdleOn;
	int _creatureReactOn;
	int _toSeashorePending;
	int _firstVisit;
	int _quizDone;
	// g_stage4Queue (4E7744)
	int _stage4Queue;
	// dword_4E76F4, 4E76F8, 4E76FC, 4E7700: the timers of the scene
	TimedCommand *_timers[4];
};

State s = {
	{ 1, 1, 1, 1, 1, 1 }, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, { 1, 1, 1 }, 1, 1, 1, 1, 0, 0, { nullptr, nullptr, nullptr, nullptr }
};

PictureObject *picture(Scene *scene, int id) {
	return scene->pictureById(id, 0);
}

// the picture is put to the place; none when the scene has no such picture
void placePicture(Scene *scene, int id, int x, int y) {
	// crash guard: the original moves the picture without a test
	if (PictureObject *pic = picture(scene, id))
		pic->setPos(x, y);
}

// the message that ends a walk, 2000 for the handler of the scene
Command *walkEnd() {
	Command *command = new Command(0, 17, 2000, 0, 0, 0, 1, 0, 0, 0);

	command->_wait = 0;

	return command;
}

// Scene0702_hideCompass (402420)
void hideCompass(Scene *scene) {
	for (int i = 0; i < kCompassSectors; i++)
		placePicture(scene, kCompassPictures[i], kCompassHidden[0], kCompassHidden[1]);
}

// Scene0702_updateCompass (402500): the sector at the mouse shows
void updateCompass(Scene *scene, int x, int y) {
	const double angle = atan2(static_cast<double>(s._centerY - y), static_cast<double>(x - s._centerX));
	int sector = 0;

	while (sector < kCompassSectors && angle >= kCompassAngles[sector])
		sector++;

	sector %= kCompassSectors;

	if (s._compassEnable[sector])
		placePicture(scene, kCompassPictures[sector], kCompassPlaces[sector][0], kCompassPlaces[sector][1]);
}

// Scene0702_getVisibleCompass (4025D0): the sector that shows, -1 for none
int visibleCompass(Scene *scene) {
	for (int i = 0; i < kCompassSectors; i++) {
		PictureObject *pic = picture(scene, kCompassPictures[i]);

		// crash guard: the original reads the place of the picture without a test
		if (pic && pic->pivotX() > 0)
			return i;
	}

	return -1;
}

// Scene0702_getCompassPos (402640): the place of the sector, -2 asks for the one that shows
Common::Point compassPos(Scene *scene, int sector) {
	if (sector == -2)
		sector = visibleCompass(scene);

	if (sector > -1)
		return Common::Point(kCompassPlaces[sector][0], kCompassPlaces[sector][1]);

	return Common::Point();
}

// Scene0702_setCompassCenter (4026D0): the middle of the picture 775; the sectors that may show
void setCompassCenter(Scene *scene, const int *enabled) {
	PictureObject *pic = picture(scene, 775);

	// crash guard: the original reads the picture without a test
	if (pic) {
		s._centerX = pic->pivotX() + pic->getFullSize().x / 2;
		s._centerY = pic->pivotY() + pic->getFullSize().y / 2;
	}

	for (int i = 0; i < kCompassSectors; i++)
		s._compassEnable[i] = enabled ? enabled[i] : 1;
}

// AniObject_makeRunQueue (4752F0) of the hero from the place of the call to the row at x
MessageQueue *runTo(Game &game, int x, int y, uint16 *cycle, int endStatics, bool vertical, int startStatics, int fromX, int fromY, bool fit) {
	return Ani::makeRunQueue(game._hero, x, y, 1, cycle, endStatics, vertical, startStatics, fromX, fromY, fit);
}

// the commands of the queue go to the end of the other one and the queue is freed
void appendQueue(MessageQueue *to, MessageQueue *from) {
	for (int i = 0; from->getCommandByIndex(i); i++)
		to->addCommandToEnd(new Command(from->getCommandByIndex(i)));

	delete from;
}

// Scene0702_buildWalkQueue (41A140): the walk of the hero to the place (from -1: from the hero)
MessageQueue *buildWalkQueue(Game &game, int word, int x, int y, int fromX, int fromY) {
	AniObject *hero = game._hero;
	MessageQueue *up = nullptr;
	MessageQueue *down = nullptr;
	MessageQueue *run = nullptr;
	MessageQueue *result = nullptr;
	int startX = hero->pivotX();

	if (fromX != -1 || fromY != -1)
		startX = fromX;

	int row = y > 538 ? 2 : (y >= 496 ? 1 : 0);
	bool snap = false;

	if (abs(x - kSnapX) < 20 && kFloorY[row] == kSnapY) {
		x = kSnapX;
		snap = true;
	}

	if (x > kFloorRight[row] - 30) {
		x = kFloorRight[row];
		snap = true;
	} else if (x < kFloorLeft[row] + 30) {
		x = kFloorLeft[row];
		snap = true;
	}

	int floor = s._floor;
	const int savedFloor = floor;
	const int targetY = kFloorY[row];
	Movement *movement = hero->currMovement();

	if (movement) {
		if (movement->_id == 807)
			floor = s._floor - 1;
		else if (movement->_id == 808)
			floor = s._floor + 1;

		s._floor = floor;
	}

	if (row == floor) {
		const int distance = abs(x - startX);

		if (distance > 72 || movement || (snap && distance > 10)) {
			uint16 cycle[2] = { 0, 0 };
			int endStatics;

			if (x <= startX) {
				cycle[0] = 321;
				endStatics = 16461;
			} else {
				cycle[0] = 319;
				endStatics = 77;
			}

			if (snap)
				endStatics = 77;

			run = runTo(game, x, targetY, cycle, endStatics, false, word, fromX, fromY, snap);

			if (snap) {
				if (!run)
					run = new MessageQueue(1734);

				run->addCommandToEnd(new Command(731, 5, 253, x, targetY, hero->_z, 1, 0, 0, 0));
			}
		}
	} else {
		const int edge = (x <= kMiddleX || startX <= kMiddleX) ? kFloorLeft[floor] : kFloorRight[floor];

		s._floor = savedFloor;
		up = buildWalkQueue(game, 0, edge, kFloorY[floor], -1, -1);
		s._floor = floor;

		uint16 cycle[2] = { static_cast<uint16>(807 + (row > floor)), 0 };

		down = runTo(game, edge, targetY, cycle, 77, true, 77, edge, kFloorY[floor], false);

		// crash guard: the original appends the command to the queue of the run without a test
		if (down)
			down->addCommandToEnd(new Command(151, 17, 2103, x, targetY, 0, 0, 0, 0, 0));
	}

	if (up || down || run) {
		result = new MessageQueue(9999);

		if (up)
			appendQueue(result, up);

		if (down)
			appendQueue(result, down);

		if (run)
			appendQueue(result, run);
	}

	s._floor = savedFloor;

	return result;
}

// Scene0702_updateFloor (41A7D0): the floor of the hero and how far away he is
void updateFloor(Game &game) {
	AniObject *hero = game._hero;
	const int y = hero->pivotY();

	s._floor = y > 538 ? 2 : (y >= 496 ? 1 : 0);

	static const int kDepth[kFloors] = { 215, 60, 30 };

	hero->_z = kDepth[s._floor];
}

// Scene0702_floorEdge (41A860): the hero walks out of the island at the end of the floor
void floorEdge(Game &game) {
	AniObject *hero = game._hero;
	const int x = hero->pivotX();

	if (x <= kFloorRight[s._floor] - 20) {
		if (x >= kFloorLeft[s._floor] + 20)
			return;

		static const uint16 kLeft[kFloors] = { 2054, 2055, 2056 };

		Ani::startAnim(hero, kLeft[s._floor], 0);
	} else {
		static const uint16 kRight[kFloors] = { 811, 813, 815 };

		Ani::startAnim(hero, kRight[s._floor], 0);
	}

	game.post(new Message(0, 2100, 0, 0, 0, 1, 0, 0, 0));
}

// Scene0702_turtleIdle (4190E0): the turtle of the copy plays a movement of its own
void turtleIdle(Game &game, int copy) {
	Scene *scene = game._scene;
	AniObject *turtle = scene->aniById(730, copy);

	// crash guard: the original reads the turtle without a test
	if (!turtle)
		return;

	const int movement = turtle->currMovement() ? turtle->currMovement()->_id : 0;

	if (movement > 216) {
		if (movement == 625 || movement == 629)
			return;
	} else if (movement == 216 || movement == 213) {
		return;
	}

	int id;

	if (turtle->_flags & 8)
		id = 769 - (randomNumber() & 1);
	else
		id = 751 - (randomNumber() & 1);

	MessageQueue *queue = copyQueue(scene, id, 1);

	// crash guard: the original changes the commands of a queue that it may not have made
	if (!queue)
		return;

	queue->getCommandByIndex(3)->_z = game._quiz->optionQueue(copy);
	Ani::setQueueObject(queue, 730, copy);
	g_ngi->_globalMessageQueueList->_deleteParent = true;
	Ani::queueMessageQueue(turtle, queue);
	g_ngi->_globalMessageQueueList->_deleteParent = false;
}

// Scene0702_toSeashore (416950): the boy leaves for the seashore when the creature is gone
void toSeashore(Game &game) {
	Scene *scene = game._scene;

	if (s._toSeashorePending) {
		AniObject *creature = scene->aniById(4014, 0);

		if (creature && (creature->_flags & 4) && creature->pivotX() < 730) {
			s._toSeashorePending = 0;
			game.dropMenu();
			game.fadePalette(0, 256, -1, true);
			Ani::queueMessageQueue(creature, nullptr);

			Scene *shore = game.sceneById(2177);

			game._scene = shore;
			shore->reset();

			MessageQueue *queue = copyQueue(shore, 2179);

			shore->enterAni(creature, true);

			Scene *library = game.sceneById(429);

			// crash guard: the original adds the animation of the library without a test
			if (AniObject *robber = library->aniById(593, 0))
				shore->enterAni(robber, true);

			if (queue)
				queue->next();

			game.setScenePalette(true, true);
		}
	}

	if (s._exitFlag) {
		game.dropMenu();

		// crash guard: the original hides the parrot without a test
		if (AniObject *parrot = scene->aniById(560, 0))
			Ani::hide(parrot);

		Scene *shore = game.sceneById(2177);

		game._scene = shore;

		MessageQueue *queue = copyQueue(shore, 2197);
		Scene *library = game.sceneById(429);

		// crash guard: the original adds the animation of the library without a test
		if (AniObject *robber = library->aniById(593, 0))
			shore->enterAni(robber, true);

		if (queue)
			queue->next();

		game._progressState._lateGame = true;
		s._exitFlag = 0;
	}
}

} // End of anonymous namespace

// Scene0702_updateMapPictures (419F80)
void updateMapPictures(Game &game, int level) {
	Scene *scene = game._scene;

	if (!level) {
		placePicture(scene, 4109, -2000, 0);
		placePicture(scene, 797, -2000, 0);
		placePicture(scene, 776, -2000, 0);
		placePicture(scene, 775, -2000, 0);

		// crash guard: the original stops the surf without a test
		if (AniObject *surf = scene->aniById(4107, 0)) {
			Ani::stopAnimPlain(surf);
			Ani::hide(surf);
		}
	}

	placePicture(scene, 774, 0, 240);

	for (int i = 0; i < 18; i++)
		placePicture(scene, kMapHidden[i], -2000, 0);

	const int map = game._progressState._levelRiddle[game._progressState._levelDone];

	for (int i = 0; i < kMapPictures; i++) {
		if (kMapIds[map][i])
			placePicture(scene, kMapIds[map][i], kMapPlaces[map][i][0], g_ngi->_sceneRect.top + kMapPlaces[map][i][1]);
	}

	s._floor = 1;
}

namespace {

// the parrot of the island flies along the shore
void parrotAtIsland(Game &game) {
	game._parrot.setRightLimit(500);
	game._parrot.setLeftLimit(460);
}

// the parrot is put on the island at the first visit
void parrotPlaced(Game &game) {
	game._parrot.place(39, 410, 580);
	game._parrot.setLeftEdgeFree(0);
	game._parrot.setFollowDistance(200);
	game._parrot.setTopLimit(600);
	s._parrotSet = 1;
}

// the walk of the hero to a compass sector, ending with the message 2000; none when there is no way
MessageQueue *sectorWalk(Game &game, int sector) {
	const Common::Point pos = compassPos(game._scene, sector);
	MessageQueue *queue = buildWalkQueue(game, 0, pos.x, pos.y - 85, -1, -1);

	if (!queue)
		return nullptr;

	if (sector == 5 || sector < 2) {
		int count = 0;

		while (queue->getCommandByIndex(count))
			count++;

		// crash guard: the original removes the commands of a queue that may be too short
		if (count > 0)
			queue->removeCommand(count - 1, true);

		if (count > 1 && queue->getCommandByIndex(count - 2) && queue->getCommandByIndex(count - 2)->_messageNum == 259)
			queue->removeCommand(count - 2, true);
	}

	queue->addCommandToEnd(walkEnd());

	return queue;
}

// the walk of the hero to the compass sector that shows, or the end of the walk at once
void clickOnCompass(Game &game, Scene *scene) {
	const int sector = visibleCompass(scene);

	if (sector == -1)
		return;

	MessageQueue *queue = sectorWalk(game, sector);

	if (!queue) {
		game.post(new Message(0, 2000, 0, 0, 0, 1, 0, 0, 0));

		return;
	}

	runOnObject(game._hero, queue);
	s._compassWalkPending = 1;
}

// the click 1001
void click(Game &game, Message *message) {
	Scene *scene = game._scene;
	const int x = message->_x + g_ngi->_sceneRect.left;
	const int y = message->_y + g_ngi->_sceneRect.top;
	const int id = static_cast<uint16>(scene->clickHit(x, y));

	if (id > 775) {
		if (id != 4107) {
			if (id == 34846 && s._cursorOn) {
				MessageQueue *queue = buildWalkQueue(game, 0, x, y - 85, -1, -1);

				if (queue)
					runOnObject(game._hero, queue);
			}

			return;
		}
	} else if (id != 775 && id) {
		return;
	}

	if (scene->_sceneId == 702)
		clickOnCompass(game, scene);
}

// the mouse pointer that Quiz_getCursor chooses
int cursorOfQuiz(Quiz::Cursor cursor) {
	switch (cursor) {
	case Quiz::kCursorQuestion:
		return kCursorQst;

	case Quiz::kCursorExclamation:
		return kCursorExcl;

	default:
		return kCursorPointer;
	}
}

// the compass follows the mouse and the pointer shows what it is over
void updatePointer(Game &game, Scene *scene) {
	hideCompass(scene);

	if (!game._active)
		return;

	const Common::Rect &view = g_ngi->_sceneRect;
	const int x = game._mouse.x + view.left;
	const int y = game._mouse.y + view.top;
	int copy = 0;
	const int id = scene->hitTest(x, y, &copy);

	if ((!id || id == 775 || id == 4107) && s._cursorOn)
		updateCompass(scene, x, y);

	const int kind = cursorOfQuiz(game._quiz->cursorOf(id));

	if (kind != game._cursors.current() && kind == kCursorExcl) {
		// crash guard: the original reads the movement of the turtle without a test
		AniObject *turtle = scene->aniById(730, copy);
		const int movement = turtle && turtle->currMovement() ? turtle->currMovement()->_id : 0;
		bool idle;

		if (movement > 216)
			idle = movement != 625 && movement != 629 && movement != 766;
		else
			idle = movement != 216 && (movement < 213 || movement > 214);

		if (idle && s._creatureReactOn)
			turtleIdle(game, copy);
	}

	game.setCursor(kind);
}

// the picture of the sea and what stands on it slide with the scrolling of the view
void parallax(Game &game) {
	Scene *scene = game._scene;
	PictureObject *sea = picture(scene, 774);

	if (!sea)
		return;

	sea->setPos(sea->pivotX() - 1, sea->pivotY());

	const int scroll = static_cast<int>(scene->_y);

	if (!scroll)
		return;

	const int sign = scroll <= 0 ? 1 : -1;
	const int dy = 4 * g_ngi->_scrollSpeed * sign;

	// crash guard: the original moves the pictures and the objects without a test
	if (PictureObject *pic = picture(scene, 775))
		pic->setPos(pic->pivotX(), pic->pivotY() + dy);

	if (PictureObject *pic = picture(scene, 776))
		pic->setPos(pic->pivotX(), pic->pivotY() + dy);

	for (int i = 0; i < 3; i++) {
		if (AniObject *turtle = scene->aniById(730, i))
			turtle->setPos(turtle->pivotX(), turtle->pivotY() + dy);
	}

	game._hero->setPos(game._hero->pivotX(), game._hero->pivotY() + dy);

	if (AniObject *asker = scene->aniById(703, 0))
		asker->setPos(asker->pivotX(), asker->pivotY() - sign * (g_ngi->_scrollSpeed + 1));
}

// the step of the stage 17 (the island after the sea)
void stepIsland(Game &game) {
	game._scene = game.sceneById(702);

	Scene *scene = game._scene;

	if (!game._progressState._lateGame) {
		static const int kPlaces[2][2] = { { 290, 560 }, { 210, 590 } };

		AniObject *first = scene->aniById(730, 0);

		for (int i = 0; i < 2; i++) {
			AniObject *turtle = scene->aniById(730, i + 1);

			if (!turtle) {
				turtle = new AniObject(first);
				scene->enterAni(turtle, true);
			}

			Ani::setStaticsAt(turtle, kPlaces[i][0], kPlaces[i][1], 259, 0);
			turtle->_z = 40;
		}
	}

	startQueue(scene, 2178);
	scene->update(1);
}

// the step of the stage 19
void stepReturn(Game &game) {
	game._scene = game.sceneById(702);

	Scene *scene = game._scene;

	s._cleanup2177 = 1;

	if (game._progressState._lateGame)
		return;

	startQueue(scene, 740);

	for (int i = 0; i < 3; i++) {
		Message *message = new Message(730, 2000, 0, 0, 0, 1, 0, 0, 0);

		message->_param = i;
		message->_z = 1;
		game.post(message);
	}
}

// the step of the stage 22
void stepCreature(Game &game) {
	// crash guard: the original removes the animation without a test
	if (AniObject *robber = game._scene->aniById(593, 0))
		game._scene->removeAni(robber);

	game._scene = game.sceneById(702);

	Scene *scene = game._scene;
	AniObject *asker = scene->aniById(703, 0);

	// crash guard: the original reads the flags of the asker without a test
	startQueue(scene, asker && (asker->_flags & 8) ? 2202 : 2168);
}

// the stage that the last 2004 asked for
void changeStageStep(Game &game) {
	if (s._stageStep) {
		game.dropMenu();

		switch (s._stageStep) {
		case 17:
			stepIsland(game);
			game.setScenePalette(game._scene, false, true);

			break;

		case 19:
			stepReturn(game);
			game.setScenePalette(game._scene, false, true);

			break;

		case 22:
			stepCreature(game);
			game.setScenePalette(game._scene, false, true);

			break;

		default:
			break;
		}

		s._stageStep = 0;
	}
}

// the scene that the last 2004 asked for
void changeScene(Game &game) {
	Scene *scene = game._scene;

	game.dropMenu();

	AniObject *asker = scene->aniById(703, 0);
	Scene *shore = game.sceneById(2177);
	int queue = 0;

	switch (s._sceneSwitchStep) {
	case 18:
		game._scene = shore;
		queue = 2180;

		break;

	case 21:
		game._scene = shore;
		queue = asker && (asker->_flags & 4) ? 2201 : 2199;

		break;

	case 25: {
		game._scene = shore;

		// crash guard: the original adds the animation of the library without a test
		if (AniObject *robber = game.sceneById(429)->aniById(593, 0))
			shore->enterAni(robber, true);

		queue = 2194;

		break;
	}

	default:
		break;
	}

	// crash guard: the original runs a queue that it may not have made
	if (queue)
		startQueue(shore, queue);

	s._sceneSwitchStep = 0;
}

// the timer 1008
void step12(Game &game) {
	Scene *scene = game._scene;

	if (s._cleanup2177) {
		Scene *shore = game.sceneById(2177);

		// crash guard: the original removes the animations without a test
		if (AniObject *creature = shore->aniById(4014, 0))
			shore->removeAni(creature);

		if (AniObject *robber = shore->aniById(593, 0))
			shore->removeAni(robber);

		s._cleanup2177 = 0;
	}

	changeStageStep(game);

	if (s._endDelay) {
		if (!--s._endDelay)
			game.sceneEnd();
	}

	toSeashore(game);

	scene = game._scene;

	if (scene->_sceneId == 702)
		updatePointer(game, scene);

	if (s._sceneSwitchStep)
		changeScene(game);

	parallax(game);
}

// the end of a walk or of a movement 2000
void walkEnded(Game &game, Message *message) {
	Scene *scene = game._scene;

	if (message->_parentId != 730) {
		floorEdge(game);

		return;
	}

	AniObject *turtle = scene->aniById(730, message->_param);

	// crash guard: the original reads the turtle without a test
	if (!turtle)
		return;

	MessageQueue *queue = Ani::moveToStaticOrIdle(turtle, (turtle->_flags & 8) ? 16777 : 393);

	if (queue && queue->_id == 3333 && !queue->getCommandByIndex(0) && !turtle->currMovement())
		delete queue;
}

// the turtles take the movements after the riddle (2004 40)
void startTurtles(Game &game, Scene *scene) {
	for (int i = 0; i < 3; i++) {
		AniObject *turtle = scene->aniById(730, i);
		MessageQueue *queue = copyQueue(scene, 2215 - (i != 0), 1);

		// crash guard: the original sets the command of a queue that it may not have made
		if (!queue || !turtle)
			continue;

		queue->getCommandByIndex(0)->_messageNum = kTurtleStart[i];
		Ani::setQueueObject(queue, 730, i);
		Ani::queueMessageQueue(turtle, queue);
	}

	s._creatureIdleOn = 0;
}

// the message 2004 of the animations: what happens next on the island
void messageEnd(Game &game, Message *message) {
	Scene *scene = game._scene;

	switch (message->_z) {
	case 13:
		s._cursorOn = 1;
		game.showCursor(true);

		break;

	case 17:
	case 19:
	case 22:
		s._stageStep = message->_z;

		break;

	case 18:
	case 21:
	case 25:
		s._sceneSwitchStep = message->_z;

		break;

	case 20:
		game.dropMenu();
		game._scene = game.sceneById(702);
		startQueue(game._scene, 2198);
		game.setScenePalette(game._scene, false, true);

		break;

	case 23:
		game.sceneEnd();

		break;

	case 30:
		if (!game.playMovie("obr3", false, true, true)) {
			game.showCursor(true);
			s._cursorOn = 1;
			game._parrot.setSpeechList(2, kParrotSpeechLate, kParrotGate);
		}

		break;

	case 40:
		startTurtles(game, scene);

		break;

	case 50:
		parrotAtIsland(game);
		parrotPlaced(game);
		game._parrot.setSpeechList(2, kParrotSpeech, kParrotGate);

		break;

	default:
		break;
	}
}

// the message 2100: the turtle flag or the mouse pointer
void messageFlag(Game &game, Message *message) {
	if (message->_parentId) {
		if (message->_parentId == 730)
			s._creatureFlag[message->_param] = !s._creatureFlag[message->_param];

		return;
	}

	s._cursorOn = message->_z;
	game.showCursor(s._cursorOn != 0);
}

// the message 2102 of a timer: an object of the scene does something of its own
void timerTick(Game &game, Message *message) {
	Scene *scene = game._scene;
	const int parent = message->_parentId;
	AniObject *ani = scene->aniById(parent, message->_param);

	if (!ani)
		return;

	if (parent > 703) {
		if (parent == 730) {
			if (!s._creatureIdleOn)
				return;

			const int copy = randomNumber() % 3;

			message->_param = copy;

			AniObject *turtle = scene->aniById(730, copy);

			// crash guard: the original reads the flags of the turtle without a test
			if (!turtle || (turtle->_flags & 1))
				return;

			int id;

			if (turtle->_flags & 8)
				id = randomNumber() % 2 ? randomNumber() % 3 + 770 : 773;
			else
				id = randomNumber() % 2 ? randomNumber() % 3 + 752 : 763;

			MessageQueue *queue = copyQueue(scene, id, 1);

			// crash guard: the original sets the object of a queue that it may not have made
			if (queue) {
				Ani::setQueueObject(queue, 730, copy);
				Ani::queueMessageQueue(turtle, queue);
			}
		} else if (parent == 2160 && !(randomNumber() % 3)) {
			if (ani->currStatics() && ani->currStatics()->_id == 77)
				startQueue(scene, 2165);
		}
	} else if (parent == 703) {
		if (ani->currStatics() && !(ani->_flags & 1)) {
			const int statics = ani->currStatics()->_id;

			if (statics == 123)
				Ani::startAnim(ani, 712, 0);
			else if (statics == 16507)
				Ani::startAnim(ani, 713, 0);
		}
	} else if (parent == 196 && randomNumber() % 2) {
		MessageQueue *queue = copyQueue(scene, 794, 1);

		// crash guard: the original changes the commands of a queue that it may not have made
		if (!queue)
			return;

		queue->removeCommand(1, true);
		queue->removeCommand(1, true);
		queue->addCommandToEnd(new Command(792, 1, 2093, 0, 0, 0, 1, 0, 0, 0));

		Command *hide = new Command(792, 6, 0, 0, 0, 0, 1, 0, 0, 0);

		hide->_wait = 0;
		queue->addCommandToEnd(hide);

		const int top = g_ngi->_sceneRect.top - 50;
		int x;

		if (randomNumber() % 2)
			x = randomNumber() % 200;
		else
			x = randomNumber() % 200 + 600;

		queue->getCommandByIndex(0)->_x = x;
		queue->getCommandByIndex(0)->_y = top;
		queue->next();
	}
}

// the message 2103 of an object that was clicked
void messageClick(Game &game, Message *message) {
	const int parent = message->_parentId;

	if (parent > 703) {
		if (parent == 730) {
			s._quizDone = game._quiz->onOptionClicked(message);

			return;
		}

		if (parent != 2160)
			return;
	} else if (parent != 703) {
		if (parent == 151) {
			MessageQueue *queue = buildWalkQueue(game, 0, message->_x, message->_y, -1, -1);

			if (queue) {
				if (s._compassWalkPending)
					queue->addCommandToEnd(walkEnd());

				runOnObject(game._hero, queue);
			}
		}

		return;
	}

	if (game._quiz->playQuestion()) {
		s._creatureIdleOn = 0;
		s._creatureReactOn = 0;
	}
}

// the boy walks out of the island at the edge of a floor: the parrot comes along (1011)
void movementStarted(Game &game, Message *message) {
	Scene *scene = game._scene;
	const int parent = message->_parentId;
	const int z = message->_z;

	if (parent == 731) {
		if (z <= 2056 && (z >= 2054 || z == 811 || z == 813 || z == 815)) {
			AniObject *parrot = scene->aniById(560, 0);

			if (parrot && (parrot->_flags & 4)) {
				if (!s._parrotSet) {
					parrotAtIsland(game);
					Ani::queueMessageQueue(parrot, nullptr);
					parrotPlaced(game);
				}

				game._parrot.activate();

				if (z >= 2054) {
					game._parrot.setRightLimit(-800);
					game._parrot.setLeftLimit(-800);
					game._parrot.setRightEdgeFree(0);
					game._parrot.setLeftEdgeFree(1);
				} else {
					game._parrot.setRightLimit(1000);
					game._parrot.setLeftLimit(1000);
					game._parrot.setRightEdgeFree(1);
					game._parrot.setLeftEdgeFree(0);
				}

				game._parrot.setFollowDistance(1000);
			}
		}
	} else if (parent == 2160 && z == 2162) {
		game._statusBar->removeCells(5);
	}
}

// the boy leaves the island (the end of the movements 811 to 815 and 2054 to 2056)
void leaveIsland(Game &game, bool west) {
	Scene *scene = game._scene;
	Progress &progress = game._progressState;

	if (west) {
		progress._riddleResult = 0;
	} else {
		progress._riddleResult = 1;
		progress._extraCount = 0;
	}

	s._cursorOn = 0;

	if (progress._lateGame) {
		if (s._stage4Queue && (s._firstVisit || !(randomNumber() % 3))) {
			MessageQueue *queue = copyQueue(scene, 2207);
			AniObject *creature = scene->aniById(4014, 0);

			game._borrow.borrowMovementsFor(kCreatureStatics, kCreatureMovements, kCreaturePrev, kCreatureNext, creature);

			if (queue)
				queue->next();

			s._firstVisit = 0;
			Ani::hide(game._hero);

			return;
		}

		s._endDelay = 6;
		Ani::hide(game._hero);

		return;
	}

	s._exitFlag = 1;
	Ani::hide(game._hero);
}

// the end of a movement of the parrot (1012 560)
void parrotMovementEnd(Game &game, Message *message, AniObject *parrot) {
	const int z = message->_z;

	if (z == 23) {
		if (!s._parrotSet) {
			if (parrot->pivotX() <= 400) {
				Ani::startAnim(parrot, 23, 0);
			} else {
				Ani::setStepMove(parrot, 0, 0, 0, 0);
				Ani::startAnim(parrot, 1039, 0);
			}

			return;
		}
	} else if (z == 1039) {
		queueCopy(game._scene, parrot, 2217);

		return;
	}

	game._parrot.onMovementEnd(message);
}

// the end of a movement of the asker of the riddle (1012 703)
void askerMovementEnd(Game &game, Message *message) {
	Scene *scene = game._scene;
	const int z = message->_z;
	Statics *statics = game._hero->currStatics();
	const int heroStatics = statics ? statics->_id : 0;

	if (z > 707) {
		if (z == 709 || z == 735) {
			if (heroStatics == 737)
				startQueue(scene, 755);

			game._quiz->setQueues(743, 746, 123, 741);
		}
	} else if (z == 707 || z == 253) {
		if (heroStatics == 733)
			startQueue(scene, 756);

		game._quiz->setQueues(745, 747, 16507, 742);
	}
}

// the message 1012: the end of a movement
void movementEnd12(Game &game, Message *message) {
	Scene *scene = game._scene;
	const int parent = message->_parentId;
	AniObject *ani = scene->aniById(parent, message->_param);

	if (parent <= 703) {
		if (parent == 703)
			askerMovementEnd(game, message);
		else if (parent == 560 && ani)
			parrotMovementEnd(game, message, ani);

		return;
	}

	if (parent != 731) {
		// crash guard: the original restarts the animation without a test
		if (ani && (parent == 2181 || parent == 4107)) {
			Ani::queueMessageQueue(ani, nullptr);
			Ani::startAnimEx(ani, parent == 2181 ? 866 : 4107, 0);
		}

		return;
	}

	const int z = message->_z;

	if (z > 811) {
		if (z > 2056)
			return;

		if (z >= 2054) {
			leaveIsland(game, true);

			return;
		}

		if (z != 813 && z != 815)
			return;
	} else if (z != 811) {
		if (z >= 807 && z <= 808)
			updateFloor(game);

		return;
	}

	leaveIsland(game, false);
}

// the message 484: an object of the scene appears
void appear(Game &game, Message *message) {
	Scene *scene = game._scene;
	const int parent = message->_parentId;
	AniObject *ani = scene->aniById(parent, message->_param);

	switch (parent) {
	case 560:
		// crash guard: the original reads the parrot without a test
		if (!ani)
			return;

		Ani::setStaticsAt(ani, -300, 540, 23, 0);
		ani->_z = 39;
		Ani::startAnim(ani, 23, 0);
		Ani::setStepMove(ani, 0, 0, 8, 0);

		break;

	case 703:
		if (message->_z == 1) {
			s._creatureReactOn = 1;
		} else if (message->_z == 2) {
			MessageQueue *queue = copyQueue(game.sceneById(429), 599);

			Ani::setQueueObject(queue, 731, 0);
			Ani::queueMessageQueue(game._hero, queue);
		} else if (!message->_z) {
			// crash guard: the original reads the asker without a test
			if (!ani)
				return;

			if (!s._quizDone) {
				game._status = game.sceneById(965);
				game.showCursor(true);
				game._quiz->_needsOptions = 1;

				MessageQueue *queue = copyQueue(scene, (ani->_flags & 8) ? 741 : 742);
				const int question = static_cast<uint16>(game._quiz->start());

				// crash guard: the original sets the command of a queue that it may not have made
				if (queue) {
					queue->getCommandByIndex(1)->_z = question;
					Ani::queueMessageQueue(ani, queue);
				}

				s._creatureIdleOn = 0;
				s._creatureReactOn = 0;
			} else {
				MessageQueue *queue = copyQueue(scene, 2174);

				s._creatureIdleOn = 0;
				Ani::queueMessageQueue(ani, queue);
				game.showCursor(false);
			}
		}

		break;

	case 730:
		if (!message->_z)
			s._creatureIdleOn = 1;

		break;

	case 731:
		if (game._progressState._lateGame) {
			s._cursorOn = 1;
			game.showCursor(true);
		}

		break;

	default:
		break;
	}
}

// Scene0702_handleMessage_stage12 (416C10)
void handleMessage12(Game &game, Message *message) {
	Game::globalHandler(game, message);

	switch (message->_cmd) {
	case 484:
		appear(game, message);

		break;

	case 1001:
		click(game, message);

		break;

	case 1008:
		step12(game);

		break;

	case 1011:
		movementStarted(game, message);

		break;

	case 1012:
		movementEnd12(game, message);

		break;

	case 2000:
		walkEnded(game, message);

		break;

	case 2001:
		parallax(game);

		break;

	case 2004:
		messageEnd(game, message);

		break;

	case 2100:
		messageFlag(game, message);

		break;

	case 2102:
		timerTick(game, message);

		break;

	case 2103:
		messageClick(game, message);

		break;

	default:
		break;
	}
}

// a timer of the scene that sends the message 2102 to the object
TimedCommand *timerFor(Game &game, int id, int limit) {
	TimedCommand *timer = game.addTimedCommand(new Message(id, 2102, 0, 0, 0, 1, 0, 0, 0), limit, 1008, false, 0);

	timer->startAt(-1);

	return timer;
}

// the queue of the later visit, patched by how the sea was left
void startLateQueue(Game &game, Scene *scene) {
	Progress &progress = game._progressState;
	MessageQueue *queue = copyQueue(scene, 2175);

	// crash guard: the original changes the commands of a queue that it may not have made
	if (!queue)
		return;

	if (progress._exitSide) {
		if (progress._creatureCaught) {
			queue->getCommandByIndex(5)->_messageNum = 2204;
			s._stage4Queue = 2208;
		} else {
			queue->getCommandByIndex(5)->_messageNum = 1998;

			// the commands of the queue of the scene change, not those of the copy
			if (MessageQueue *original = scene->queueById(1998)) {
				original->getCommandByIndex(5)->_messageNum = 0;
				original->getCommandByIndex(6)->_messageNum = 0;
			}
		}
	} else if (progress._shipSkipIntro) {
		queue->getCommandByIndex(5)->_messageNum = 2203;
		game._parrot.setRightLimit(500);
		game._parrot.setLeftLimit(300);
		game._parrot.place(40, 250, 580);
		game._parrot.setLeftEdgeFree(0);
		game._parrot.setFollowDistance(200);
		progress._shipSkipIntro = 0;
	} else {
		queue->getCommandByIndex(5)->_messageNum = 2058;
	}

	queue->next();
}

// Scene0702_init_stage12 (4192A0)
void init12(Game &game) {
	Scene *scene = game._scene;
	Progress &progress = game._progressState;

	progress._levelDone = Progress::kLevels - 1;
	scene->reset();
	game._hero = scene->aniById(731, 0);
	game._borrow.borrowMovements(kBoyStatics, kBoyMovements, kBoyPrev, kBoyNext);

	AniObject *parrot = game.sceneById(429)->aniById(560, 0);

	if (!scene->aniById(560, 0))
		scene->enterAni(parrot, true);

	setObjectFlags(scene->_pictureObjects[0], false, true);

	if (PictureObject *sea = picture(scene, 774)) {
		setObjectFlags(sea, true, false);
		setObjectFlags2(sea, true, false);
	}

	game._handler = handleMessage12;

	static const int kShip[kCompassSectors] = { 1, 0, 0, 0, 0, 0 };
	static const int kSea[kCompassSectors] = { 0, 0, 0, 1, 0, 0 };

	setCompassCenter(scene, progress._shipSkipIntro || (progress._exitSide && progress._lateGame) ? kShip : kSea);

	if (progress._lateGame) {
		s._toSeashorePending = 0;
		startLateQueue(game, scene);
	} else {
		startQueue(scene, 1977);
		startQueue(scene, 4037);
		s._toSeashorePending = 1;
		s._firstVisit = 1;
	}

	if (!progress._lateGame) {
		s._timers[1] = timerFor(game, 730, 40);
		game._quiz->init(0, 3, 227, 703, 743, 746, 123, 741, -1);
		s._timers[0] = timerFor(game, 703, 39);
		s._timers[3] = timerFor(game, 2160, 36);
	}

	s._timers[2] = timerFor(game, 196, 60);

	scene->update(1);
	g_ngi->_scrollSpeed = 2;
	updateMapPictures(game, 1);

	game._status = game.sceneById(965);

	if (!progress._lateGame)
		game._statusBar->setup(1030, 5, 200, 1823, 0, 0, 5, 0, 0);

	game._status = nullptr;

	if (!progress._lateGame)
		placePicture(scene, 775, -10000, 0);

	s._compassWalkPending = 0;
	s._endDelay = 0;
	s._cursorOn = 0;
	s._creatureIdleOn = 0;
	s._parrotSet = 0;
	s._exitFlag = 0;
	s._sceneSwitchStep = 0;

	if (game._sound.list(scene->_sceneId)) {
		// crash guard: the original sets the sound of the sea without a test
		if (Sound *sea = sceneSound(game, scene, 4223)) {
			sea->setAniId(0);

			if (sea->buffer())
				sea->buffer()->setVolume(0);
		}

		if (!progress._lateGame)
			game._sound._music = sceneSound(game, game.sceneById(1673), 1712);
	}

	s._creatureReactOn = 1;
	s._cleanup2177 = 0;
	s._stageStep = 0;
	game._quiz->setAnswerAni(730);
}

// the copies of the stones that the tables of the stage keep
const int kStoneCopies = 32;

// unk_4E1088, word_4E1090, unk_4E10B0, word_4E10D0: what the boy takes over on the cliff
const uint16 kBoyStatics13[4] = { 317, 16701, 212, 0 };
const uint16 kBoyMovements13[14] = { 316, 320, 253, 259, 319, 318, 322, 321, 807, 808, 1031, 309, 213, 0 };
const uint16 kBoyPrev13[13] = { 77, 0, 77, 16461, 0, 16461, 0, 0, 77, 77, 77, 77, 0 };
const uint16 kBoyNext13[13] = { 0, 77, 16461, 77, 0, 0, 16461, 0, 77, 77, 77, 0, 0 };

// the state of the stage 13, the climb up the cliff (4E8010 to 4E80B0 and the flags of the stage)
struct Climb {
	int _inputEnabled;
	int _climbReady;
	int _climbMode;
	int _climbActive;
	int _birdFlying;
	int _heroTrack;
	int _pendingTrack;
	int _stoneCounter;
	int _stoneRow;
	int _stonesEnabled;
	int _endRequested;
	int _returnedFromPrecipice;
	int _enterPrecipice;
	int _playPrecipiceMovie;
	// Scene0702_stoneTrack (4E7FC8), indexed by the copy of the stone
	int _stoneTrack[kStoneCopies];
	// Scene0702_stoneList (4E8010)
	AniObject *_stones[kStoneCopies];
	int _stoneCount;
	// Scene0702_savedViewRect (4E8038)
	Common::Rect _savedView;
	// Scene0702_decoStoneTimer (4E8060), Scene0702_trackStoneTimer (4E8064)
	TimedCommand *_decoTimer;
	TimedCommand *_trackTimer;
};

Climb climb = {};

// Scene0702_stonePattern (4CE8C0): the track of the stones that fall in a row
const int kStonePattern[4][3] = { { 2, 1, 3 }, { 1, 2, 3 }, { 3, 1, 2 }, { 1, 3, 2 } };
// Scene0702_stoneTimerPeriod (4CE8AC), by the difficulty
const int kStonePeriod[4] = { 0, 10, 7, 5 };
// Scene0702_walkPointAX (4E8078), Scene0702_walkPointBX (4E8070)
const int kWalkA[2] = { 387, 517 };
const int kWalkB[2] = { 335, 517 };

// PtrList_Find and PtrList_RemoveAt of Scene0702_stoneList
void removeStone(AniObject *ani) {
	for (int i = 0; i < climb._stoneCount; i++) {
		if (climb._stones[i] == ani) {
			climb._stones[i] = climb._stones[--climb._stoneCount];

			return;
		}
	}
}

// PtrList_AddTail of Scene0702_stoneList
void addStone(AniObject *ani) {
	// crash guard: the original keeps the stones in a list of any length
	if (climb._stoneCount < kStoneCopies)
		climb._stones[climb._stoneCount++] = ani;
}

// the stone track of the copy of a stone
int &trackOf(AniObject *ani) {
	static int none = 0;

	// crash guard: the original writes the track of any copy into its table
	if (ani->_copyId < 0 || ani->_copyId >= kStoneCopies)
		return none;

	return climb._stoneTrack[ani->_copyId];
}

// Scene0702_cryPicker (4E8048)
RandomPicker &cryPicker() {
	static RandomPicker picker(7);

	return picker;
}

// the height of the picture of the cliff, from its top to the bottom
int cliffBottom(Scene *scene) {
	PictureObject *cliff = picture(scene, 776);

	return cliff->pivotY() + cliff->getFullSize().y;
}

// Scene0702_moveParrot_stage13 (43C2D0)
void moveParrot13(Game &game) {
	Scene *scene = game._scene;
	AniObject *parrot = scene->aniById(560, 0);

	if (!parrot || !parrot->currMovement() || parrot->currMovement()->_id != 23)
		return;

	int x = parrot->pivotX();
	int y = parrot->pivotY();

	if (abs(x - 200) > 30)
		x += x <= 200 ? 6 : -6;

	const int heroY = game._hero->pivotY();
	int target = heroY + Ani::currentSize(game._hero).y / 2;
	PictureObject *ground = picture(scene, 775);

	if (target > ground->pivotY() - 50)
		target = ground->pivotY() - 50;

	if (abs(y - target) > 30)
		y += y <= target ? 6 : -6;

	parrot->setPos(x, y);
}

// Scene0702_updateScrollSpeed_stage13 (43BD00)
void updateScrollSpeed13(Game &game) {
	Scene *scene = game._scene;
	AniObject *hero = game._hero;
	Movement *movement = hero->currMovement();
	const Common::Rect &view = g_ngi->_sceneRect;

	if (movement) {
		const int id = static_cast<uint16>(movement->_id);

		if (hero->pivotY() >= view.top + 300) {
			if (hero->pivotY() > view.bottom - 150) {
				bool down;

				if (id > 0x30F)
					down = id == 0x311 || (id >= 0x314 && id <= 0x317) || id == 0x31C || id == 0x3E8;
				else
					down = id >= 0x30E || id == 116;

				scene->_y = down ? 40 : 0;
			}
		} else {
			switch (id) {
			case 0x30D:
			case 0x30F:
			case 0x311:
			case 0x312:
			case 0x313:
			case 0x316:
			case 0x317:
			case 0x31F:
			case 0x321:
				scene->_y = -40;

				if (!climb._birdFlying) {
					// crash guard: the original starts the bird without a test
					if (AniObject *bird = scene->aniById(703, 0))
						Ani::startAnim(bird, 705, 0);

					climb._birdFlying = 1;
				}

				break;

			default:
				scene->_y = 0;

				break;
			}
		}
	}

	PictureObject *cliff = picture(scene, 776);

	if (cliff->pivotY() <= -600 && scene->_y > 0) {
		scene->_x = 0;
		scene->_y = 0;
	} else if (cliff->pivotY() >= -3 && scene->_y < 0) {
		scene->_x = 0;
		scene->_y = 0;
	}
}

// Scene0702_checkLevelEnd_stage13 (43C070)
void checkLevelEnd13(Game &game) {
	Scene *scene = game._scene;

	if (climb._heroTrack && game._hero->pivotY() - picture(scene, 776)->pivotY() < 400) {
		climb._stonesEnabled = 0;
		climb._heroTrack = 0;
		climb._inputEnabled = 0;
		climb._climbActive = 0;

		// crash guard: the original stops the bird without a test
		if (AniObject *bird = scene->aniById(703, 0))
			Ani::queueMessageQueue(bird, nullptr);

		Ani::queueMessageQueue(game._hero, copyQueue(scene, 795));
		game.showCursor(false);
	} else if (climb._endRequested) {
		climb._endRequested = 0;
		game.showCursor(false);

		if (!game.playMovie("isl1", false, true, true)) {
			g_system->delayMillis(2000);

			if (Sound *sea = sceneSound(game, scene, 4223))
				sea->setAniId(792);

			game.sceneEnd();
		}
	}
}

// the hero stops on the track and the stone that hit him goes away (the 1008 loop of the stones)
void stoneHitsHero(Game &game, AniObject *stone) {
	Scene *scene = game._scene;
	AniObject *hero = game._hero;
	int movement = 0;

	climb._climbActive = 0;
	Ani::queueMessageQueue(hero, nullptr);

	switch (climb._heroTrack) {
	case 1:
		Ani::moveToStaticWait(hero, 780);
		movement = 782;
		Ani::startAnim(stone, 2062, 0);

		break;

	case 2:
		Ani::moveToStaticWait(hero, 784);
		movement = 788;
		Ani::startAnim(stone, 2062, 0);

		break;

	case 3:
		Ani::moveToStaticWait(hero, 17168);
		movement = 789;
		Ani::startAnim(stone, 2081, 0);

		break;

	default:
		break;
	}

	// crash guard: the original starts a movement that it did not choose when no track is set
	if (hero->pivotY() - cliffBottom(scene) <= -260 && movement) {
		Ani::startAnim(hero, movement, 0);
		climb._climbActive = 1;
		climb._pendingTrack = 0;
		climb._inputEnabled = 0;
	} else {
		Ani::gotoMovementEnd(hero);
		Ani::queueMessageQueue(hero, copyQueue(scene, 798));
		climb._heroTrack = 0;
		climb._climbActive = 0;
		climb._pendingTrack = 0;
		climb._inputEnabled = 0;
	}
}

// the stones of the climb fall, hit the hero or reach the ground (1008)
void checkStones(Game &game) {
	Scene *scene = game._scene;
	AniObject *hero = game._hero;
	PictureObject *cliff = picture(scene, 776);
	const int ground = cliff->pivotY() + cliff->getFullSize().y - 20;
	AniObject *stones[kStoneCopies];
	const int count = climb._stoneCount;

	memcpy(stones, climb._stones, sizeof(stones));

	for (int i = 0; i < count; i++) {
		AniObject *stone = stones[i];

		if (climb._heroTrack != trackOf(stone) || !Ani::pixelOverlap(stone, hero)) {
			if (stone->pivotY() > ground) {
				Ani::queueMessageQueue(stone, nullptr);

				// crash guard: the original moves the first stone without a test
				if (AniObject *first = scene->aniById(792, 0))
					first->setPos(stone->pivotX(), stone->pivotY());

				if (stone->pivotX() <= 180 || stone->pivotX() >= 620)
					Ani::startAnim(stone, 2093, 0);
				else
					Ani::startAnim(stone, 796, 0);
			}

			continue;
		}

		Ani::queueMessageQueue(stone, nullptr);

		if (hero->pivotY() - cliffBottom(scene) < -150)
			stoneHitsHero(game, stone);
	}
}

// the sea and the cliff slide with the scrolling of the view (2001 and the end of 1008)
void parallax13(Game &game) {
	Scene *scene = game._scene;

	if (scene->_sceneId != 702)
		return;

	PictureObject *sea = picture(scene, 774);

	sea->setPos(sea->pivotX() - 1, sea->pivotY());

	if (!static_cast<int>(scene->_y))
		return;

	const int dy = 3 * g_ngi->_scrollSpeed * (scene->_y <= 0 ? 1 : -1);
	static const int kMoved[5] = { 775, 776, 797, 2094, 4109 };

	for (int i = 0; i < 5; i++) {
		PictureObject *pic = picture(scene, kMoved[i]);

		// crash guard: the original moves the picture without a test
		if (pic)
			pic->setPos(pic->pivotX(), pic->pivotY() + dy);
	}

	for (int i = 0; i < climb._stoneCount; i++) {
		AniObject *stone = climb._stones[i];

		if (stone->currMovement() && stone->currMovement()->_id == 796)
			stone->setPos(stone->pivotX(), stone->pivotY() + dy);
	}

	game._hero->setPos(game._hero->pivotX(), game._hero->pivotY() + dy);

	static const int kMovedAnis[2] = { 4018, 4107 };

	for (int i = 0; i < 2; i++) {
		AniObject *ani = scene->aniById(kMovedAnis[i], 0);

		// crash guard: the original moves the animation without a test
		if (ani)
			ani->setPos(ani->pivotX(), ani->pivotY() + dy);
	}

	AniObject *bird = scene->aniById(703, 0);

	// crash guard: the original moves the bird without a test
	if (!bird)
		return;

	const int x = bird->pivotX();
	const int y = bird->pivotY();
	const int offset = bird->getSomeXY().y;
	const int edge = picture(scene, 776)->pivotX() + 100;
	const int top = g_ngi->_sceneRect.top - 5;

	if (!climb._birdFlying || y - offset >= edge) {
		const int limit = MAX(top, edge);

		if (y - offset <= limit)
			return;

		bird->setPos(x, offset + limit);
	} else {
		bird->setPos(x, edge + offset);
	}
}

// the music of the precipice scene: the scenes 2060 and 702 take turns (1008)
void enterPrecipice(Game &game) {
	game.dropMenu();
	climb._enterPrecipice = 0;

	Scene *scene = game.sceneById(2060);

	climb._savedView = g_ngi->_sceneRect;
	game._scene = scene;
	scene->reset();

	Scene *library = game.sceneById(429);
	MessageQueue *queue = copyQueue(library, 4201);
	Command *end = new Command(0, 17, 2004, 0, 0, 4, 1, 0, 0, 0);

	end->_wait = 0;

	// crash guard: the original adds the command to a queue that it may not have made
	if (queue)
		queue->addCommandToEnd(end);
	else
		delete end;

	static const int kShown[3] = { 593, 4209, 1163 };

	for (int i = 0; i < 3; i++) {
		// crash guard: the original adds the animation without a test
		if (AniObject *ani = library->aniById(kShown[i], 0))
			scene->enterAni(ani, true);
	}

	if (queue)
		queue->next();

	scene->update(1);
	game.setScenePalette(scene, false, true);
}

// the movie of the precipice and the return to the cliff (1008)
void playPrecipice(Game &game) {
	game.dropMenu();
	climb._playPrecipiceMovie = 0;

	if (game.playMovie("obr1", false, true, true))
		return;

	climb._returnedFromPrecipice = 1;
	game._scene = game.sceneById(702);
	g_ngi->_sceneRect = climb._savedView;
	game._parrot.setRightLimit(500);
	game._parrot.setLeftLimit(300);
	game._parrot.place(40, 250, 580);
	game._parrot.setLeftEdgeFree(0);
	game._parrot.setFollowDistance(200);
	climb._inputEnabled = 1;
	game.showCursor(true);
}

// the mouse pointer: the hand over the cliff and the bird, the arrows on the cliff
void updatePointer13(Game &game, Scene *scene) {
	if (!game._active)
		return;

	const Common::Rect &view = g_ngi->_sceneRect;
	const int x = game._mouse.x + view.left;
	const int y = game._mouse.y + view.top;
	int copy = 0;
	const int id = static_cast<uint16>(scene->hitTest(x, y, &copy));

	if (id == 776 || id == 817)
		game.setCursor(kCursorHand);
	else if (climb._climbMode == 2)
		game.setCursor(x <= 400 ? kCursorLeft : kCursorRight);
	else
		game.setCursor(kCursorPointer);
}

// the message 1008 of the stage 13
void step13(Game &game) {
	if (climb._returnedFromPrecipice) {
		Scene *scene = game.sceneById(2060);
		static const int kRemoved[3] = { 4209, 593, 1163 };

		for (int i = 0; i < 3; i++) {
			// crash guard: the original removes the animation without a test
			if (AniObject *ani = scene->aniById(kRemoved[i], 0))
				scene->removeAni(ani);
		}

		climb._returnedFromPrecipice = 0;
	}

	if (climb._enterPrecipice)
		enterPrecipice(game);
	else if (climb._playPrecipiceMovie)
		playPrecipice(game);

	game.clearTempList();
	updatePointer13(game, game._scene);

	Scene *scene = game._scene;

	if (scene->_sceneId != 702)
		return;

	moveParrot13(game);
	checkStones(game);
	updateScrollSpeed13(game);
	checkLevelEnd13(game);
	parallax13(game);
}

// the hero walks away from the track to the place; the queue ends with the message
MessageQueue *walkTo(Game &game, const int *place) {
	MessageQueue *queue = buildWalkQueue(game, 0, place[0], place[1], -1, -1);

	if (!queue)
		queue = new MessageQueue(1717);

	return queue;
}

// the hero goes to the track that was asked for: the next movement ends where it stands
void changeTrack(Game &game, int staticsId, int pending) {
	AniObject *hero = game._hero;

	if (climb._heroTrack) {
		climb._climbActive = 0;

		// crash guard: the original reads the statics at the end of the movement without a test
		if (hero->currMovement() && hero->currMovement()->_nextStatic) {
			const int y = hero->pivotY();

			Ani::moveToStaticWait(hero, hero->currMovement()->_nextStatic->_id);
			hero->setPos(hero->pivotX(), y);
		}

		climb._climbActive = 1;
	}

	dropIdleQueue(Ani::moveToStaticOrIdle(hero, staticsId));
	climb._pendingTrack = pending;
}

// the click 1001 of the stage 13
void click13(Game &game, Message *message) {
	if (!climb._inputEnabled)
		return;

	Scene *scene = game._scene;
	const int x = message->_x + g_ngi->_sceneRect.left;
	const int y = message->_y + g_ngi->_sceneRect.top;

	if (scene->clickHit(x, y) == 775) {
		MessageQueue *queue = buildWalkQueue(game, 0, x, y - 85, -1, -1);

		if (queue)
			runOnObject(game._hero, queue);

		return;
	}

	if (climb._climbMode != 2)
		return;

	if (x <= 400 || climb._heroTrack == 3 || climb._pendingTrack == 3) {
		if (x >= 400 || climb._heroTrack == 2 || climb._pendingTrack == 2)
			return;

		changeTrack(game, 784, 2);
	} else {
		changeTrack(game, 17168, 3);
	}

	climb._heroTrack = 0;
}

// the click of the hero on the ground of the stage 13 (2103 of the cliff picture)
void clickGround(Game &game) {
	AniObject *hero = game._hero;

	if (climb._climbMode == 1) {
		Ani::startAnim(hero, 804, 0);

		return;
	}

	if (climb._climbMode == 2 && climb._heroTrack != 1 && climb._pendingTrack != 1) {
		changeTrack(game, 780, 1);
		climb._heroTrack = 0;

		return;
	}

	if (climb._climbMode)
		return;

	MessageQueue *queue = walkTo(game, kWalkA);

	g_ngi->_globalMessageQueueList->addMessageQueue(queue);

	if (climb._climbReady) {
		queue->addCommandToEnd(new Command(0, 18, 819, 0, 0, 0, 1, 0, 0, 0));
	} else {
		queue->addCommandToEnd(new Command(0, 18, 2090, 0, 0, 0, 1, 0, 0, 0));
		game._parrot.release();

		// crash guard: the original moves the parrot without a test
		if (AniObject *parrot = game._scene->aniById(560, 0))
			dropIdleQueue(Ani::moveToStaticOrIdle(parrot, 40));

		game.showCursor(false);
	}

	Ani::queueMessageQueue(hero, queue);
	climb._inputEnabled = 0;
}

// the message 2103 of an object that was clicked
void messageClick13(Game &game, Message *message) {
	if (!climb._inputEnabled)
		return;

	const int parent = static_cast<uint16>(message->_parentId);

	if (parent > 731) {
		if (parent == 776 || parent == 797) {
			clickGround(game);
		} else if (parent == 817 && !climb._climbMode) {
			MessageQueue *queue = walkTo(game, kWalkB);

			queue->addCommandToEnd(new Command(0, 18, 820, 0, 0, 0, 1, 0, 0, 0));
			runOnObject(game._hero, queue);
		}

		return;
	}

	if (parent == 731) {
		if (climb._climbMode == 1)
			Ani::startAnim(game._hero, 804, 0);
	} else if (parent == 151) {
		MessageQueue *queue = buildWalkQueue(game, 0, message->_x, message->_y, -1, -1);

		if (queue)
			runOnObject(game._hero, queue);
	}
}

// a stone falls: a copy of the stone starts at the top of the view
AniObject *newStone(Game &game, MessageQueue *&queue) {
	Scene *scene = game._scene;
	AniObject *first = scene->aniById(792, 0);

	// crash guard: the original copies the stone without a test
	if (!first)
		return nullptr;

	AniObject *stone = new AniObject(first);

	scene->enterAni(stone, true);
	queue = copyQueue(scene, 794, 1);

	// crash guard: the original sets the place of a queue that it may not have made
	if (!queue)
		return stone;

	queue->getCommandByIndex(0)->_y = g_ngi->_sceneRect.top;

	return stone;
}

// the stone starts to fall: the end of its queue is the message 2021
void startStone(AniObject *stone, MessageQueue *queue) {
	Command *end = new Command(0, 17, 2021, 0, 0, 0, 1, 0, 0, 0);

	end->_wait = 0;

	if (queue) {
		queue->addCommandToEnd(end);
		Ani::setQueueObject(queue, 792, stone->_copyId);
		Ani::queueMessageQueue(stone, queue);
	} else {
		delete end;
	}

	addStone(stone);
}

// the message 2102 of the timer of the stones and of the bird
void timerTick13(Game &game, Message *message) {
	Scene *scene = game._scene;
	const int parent = static_cast<uint16>(message->_parentId);

	if (parent == 703) {
		AniObject *bird = scene->aniById(703, message->_param);
		MessageQueue *queue = copyQueue(scene, 805);

		// crash guard: the original changes the commands of a queue that it may not have made
		if (!queue || !bird)
			return;

		queue->getCommandByIndex(1)->_z = cryPicker().pick() + 2637;
		queue->getCommandByIndex(5)->_z = cryPicker().pick() + 2637;
		Ani::queueMessageQueue(bird, queue);

		return;
	}

	if (parent == 792) {
		AniObject *hero = game._hero;

		if (!climb._stonesEnabled || climb._climbMode != 2 || climb._heroTrack <= -1 || hero->pivotY() >= 520)
			return;

		MessageQueue *queue = nullptr;
		AniObject *stone = newStone(game, queue);

		if (!stone)
			return;

		int x = 0;

		if (queue) {
			const int track = kStonePattern[climb._stoneRow][climb._stoneCounter % 3];

			climb._stoneCounter++;
			trackOf(stone) = track;

			switch (track) {
			case 1:
				x = 400;

				break;

			case 2:
				x = 342;

				break;

			case 3:
				x = 458;

				break;

			default:
				break;
			}

			queue->getCommandByIndex(0)->_x = x;
		}

		startStone(stone, queue);

		return;
	}

	if (parent != 1994)
		return;

	MessageQueue *queue = nullptr;
	AniObject *stone = newStone(game, queue);

	if (!stone)
		return;

	trackOf(stone) = -1;

	if (queue) {
		int x;

		switch (randomNumber() % 4) {
		case 0:
			x = randomNumber() % 100;

			break;

		case 1:
			x = 800 - randomNumber() % 100;

			break;

		case 2:
			x = randomNumber() % 100 + 190;

			break;

		default:
			x = 610 - randomNumber() % 100;

			break;
		}

		queue->getCommandByIndex(0)->_x = x;
	}

	startStone(stone, queue);
}

// the bird and the parrot of the cliff start to fly (1011 of the hero)
void movementStarted13(Game &game, Message *message) {
	Scene *scene = game._scene;
	AniObject *hero = game._hero;

	if (static_cast<uint16>(message->_parentId) != 731)
		return;

	switch (message->_z) {
	case 116:
	case 796: {
		const int bottom = cliffBottom(scene);
		AniObject *bird = scene->aniById(703, 0);

		hero->setPos(hero->pivotX(), bottom - (message->_z == 116 ? 230 : 110));

		// crash guard: the original starts the queue on the bird without a test
		if (bird && (message->_z == 796 || climb._climbReady))
			Ani::queueMessageQueue(bird, copyQueue(scene, 816));

		climb._birdFlying = 0;

		break;
	}

	case 801:
		// crash guard: the original starts the movement of the parrot without a test
		if (AniObject *parrot = scene->aniById(560, 0))
			Ani::startAnim(parrot, 1042, 0);

		break;

	default:
		break;
	}
}

// the end of a movement of the hero on the cliff (1012 of the hero)
void heroMovementEnd(Game &game, Message *message) {
	Scene *scene = game._scene;
	AniObject *hero = game._hero;
	const int z = message->_z;
	int track = climb._climbActive;
	int movement = z;

	if (z == 782 || (z > 787 && z <= 789)) {
		if (climb._climbActive && hero->pivotY() - cliffBottom(scene) > -260) {
			Ani::queueMessageQueue(hero, copyQueue(scene, 798));
			track = 0;
			movement = 0;
			climb._pendingTrack = 0;
			climb._heroTrack = 0;
			climb._climbActive = 0;

			return;
		}

		climb._inputEnabled = 1;
	}

	if (movement > 777) {
		switch (movement) {
		case 779:
		case 782:
		case 785:
		case 791:
			if (track) {
				Ani::queueMessageQueue(hero, nullptr);
				Ani::startAnimEx(hero, 781, 0);

				if (climb._climbMode == 2)
					climb._inputEnabled = 1;

				climb._pendingTrack = 1;
				climb._heroTrack = 1;
			}

			break;

		case 783:
		case 788:
			if (track) {
				Ani::queueMessageQueue(hero, nullptr);
				Ani::startAnimEx(hero, 786, 0);
				climb._heroTrack = 2;
			}

			break;

		case 789:
		case 790:
			if (track) {
				Ani::queueMessageQueue(hero, nullptr);
				Ani::startAnimEx(hero, 787, 0);
				climb._heroTrack = 3;
			}

			break;

		case 796:
		case 1000:
			climb._heroTrack = 0;
			climb._pendingTrack = 0;

			if (climb._climbReady) {
				climb._inputEnabled = 1;
				climb._decoTimer->startAt(-1);
				climb._stoneCounter = 0;
				climb._climbMode = 0;
			} else {
				climb._climbReady = 1;
				climb._stoneCounter = 0;
				climb._climbMode = 0;
			}

			break;

		case 804:
			if (MessageQueue *queue = copyQueue(scene, 818))
				queue->next();

			break;

		case 806:
			climb._climbMode = 0;

			break;

		case 807:
		case 808:
			updateFloor(game);

			break;

		default:
			break;
		}
	} else if (movement == 777) {
		if (!(hero->_flags & 0x40)) {
			if (climb._climbReady) {
				climb._climbMode = 2;
				climb._climbActive = 1;
				climb._stoneRow = randomNumber() % 4;
			} else {
				climb._climbMode = 3;
			}
		}
	} else if (movement == 362) {
		climb._climbMode = 1;
	}
}

// the message 1012 of the stage 13
void movementEnd13(Game &game, Message *message) {
	Scene *scene = game._scene;
	const int parent = static_cast<uint16>(message->_parentId);
	AniObject *ani = scene->aniById(parent, message->_param);

	if (parent <= 703) {
		if (parent == 703) {
			if (climb._climbMode == 2 && message->_z == 705 && climb._birdFlying) {
				game.post(new Message(703, 2102, 0, 0, 0, 1, 0, 0, 0));
			}
		} else if (parent == 560) {
			game._parrot.onMovementEnd(message);

			// crash guard: the original restarts the parrot without a test
			if (ani && (message->_z == 564 || message->_z == 1037)) {
				Ani::queueMessageQueue(ani, nullptr);
				Ani::startAnimEx(ani, 23, 0);
			}
		}

		return;
	}

	if (parent == 731) {
		heroMovementEnd(game, message);
	} else if (parent == 792) {
		const int z = message->_z;

		if (ani && (z == 2062 || z == 796 || z == 2081 || z == 2093)) {
			removeStone(ani);
			game._tempAnis.push_back(ani);
			Ani::hide(ani);
		}
	} else if (parent == 4107 && ani) {
		Ani::queueMessageQueue(ani, nullptr);
		Ani::startAnimEx(ani, 4107, 0);
	}
}

// the music of the stage goes to the sound of a scene and starts when it is loud enough
void changeMusic(Game &game, int sceneId, int soundId, bool volumeFirst) {
	Sound *music = sceneSound(game, game.sceneById(sceneId), soundId);

	game._sound._music = music;

	// crash guard: the original starts the music without a test
	if (!music)
		return;

	music->load();

	if (volumeFirst && music->buffer())
		music->buffer()->setVolume(game._sound._musicVolume);

	if (game._sound._musicVolume > game._sound._minVolume)
		music->play(1);

	if (!volumeFirst && music->buffer())
		music->buffer()->setVolume(game._sound._musicVolume);
}

// the message 2004 of the stage 13
void messageEnd13(Game &game, Message *message) {
	Scene *scene = game._scene;

	switch (message->_z) {
	case 3:
		if (game._sound._music) {
			game._sound._music->release();
			changeMusic(game, 429, 1507, true);
		}

		climb._enterPrecipice = 1;

		break;

	case 4:
		climb._playPrecipiceMovie = 1;

		break;

	case 5:
		climb._endRequested = 1;

		break;

	case 10:
		// crash guard: the original stops the parrot without a test
		if (AniObject *parrot = scene->aniById(560, 0))
			Ani::stopAnimPlain(parrot);

		break;

	case 11:
		// crash guard: the original starts the parrot without a test
		if (AniObject *parrot = scene->aniById(560, 0))
			Ani::startAnimEx(parrot, 23, 0);

		break;

	default:
		break;
	}
}

// the message 2100 of the stage 13: the mouse is on or off
void messageFlag13(Game &game, Message *message) {
	climb._inputEnabled = message->_z;

	if (static_cast<uint16>(message->_parentId) == 731 && game._sound._music) {
		if (game._sound._music->buffer())
			game._sound._music->buffer()->stop();

		changeMusic(game, 9, 1500, false);
	}

	game.showCursor(climb._inputEnabled != 0);
}

// Scene0702_handleMessage_stage13 (43C400)
void handleMessage13(Game &game, Message *message) {
	Game::globalHandler(game, message);

	switch (message->_cmd) {
	case 284:
		// crash guard: the original hides the animation without a test
		if (AniObject *ani = game._scene->aniById(4018, 0))
			Ani::hide(ani);

		break;

	case 1001:
		click13(game, message);

		break;

	case 1005:
		climb._climbReady = 1;

		break;

	case 1008:
		step13(game);

		break;

	case 1011:
		movementStarted13(game, message);

		break;

	case 1012:
		movementEnd13(game, message);

		break;

	case 2001:
		parallax13(game);

		break;

	case 2004:
		messageEnd13(game, message);

		break;

	case 2021:
		if (message->_param) {
			AniObject *ani = game._scene->aniById(static_cast<uint16>(message->_parentId), message->_param);

			// crash guard: the original frees the animation without a test
			if (ani) {
				game._tempAnis.push_back(ani);
				removeStone(ani);
			}
		}

		break;

	case 2100:
		messageFlag13(game, message);

		break;

	case 2102:
		timerTick13(game, message);

		break;

	case 2103:
		messageClick13(game, message);

		break;

	case 3340:
		if (climb._climbMode == 1)
			Ani::startAnim(game._hero, 806, 0);

		break;

	default:
		break;
	}
}

// Scene0702_init_stage13 (43EBF0)
void init13(Game &game) {
	Scene *scene = game._scene;

	game._hero = scene->aniById(731, 0);
	game._handler = handleMessage13;
	game._borrow.borrowMovements(kBoyStatics13, kBoyMovements13, kBoyPrev13, kBoyNext13);

	AniObject *parrot = game.sceneById(429)->aniById(560, 0);

	if (!scene->aniById(560, 0))
		scene->enterAni(parrot, true);

	climb._decoTimer = timerFor(game, 1994, 17);
	climb._trackTimer = game.addTimedCommand(new Message(792, 2102, 0, 0, 0, 1, 0, 0, 0), kStonePeriod[game._difficulty], 1008, false, 0);
	climb._trackTimer->startAt(-1);
	g_ngi->_scrollSpeed = 2;
	setObjectFlags(scene->_pictureObjects[0], false, true);

	if (PictureObject *sea = picture(scene, 774)) {
		setObjectFlags(sea, true, false);
		setObjectFlags2(sea, true, false);
	}

	game._startQueue = copyQueue(scene, 793);

	MessageQueue *queue = game._startQueue ? new MessageQueue(game._startQueue, 0, 0) : nullptr;

	if (queue)
		queue->next();

	scene->update(1);
	scene->update(1);
	updateMapPictures(game, 1);
	climb._climbReady = 0;
	climb._inputEnabled = 0;

	if (game._sound.list(scene->_sceneId)) {
		game._sound._music = sceneSound(game, game.sceneById(842), 2111);

		// crash guard: the original sets the sound of the sea without a test
		if (Sound *sea = sceneSound(game, scene, 4223))
			sea->setAniId(792);
	}

	game._status = nullptr;
	climb._returnedFromPrecipice = 0;
	climb._enterPrecipice = 0;
	climb._playPrecipiceMovie = 0;
	climb._climbMode = 0;
	climb._birdFlying = 0;
	climb._heroTrack = 0;
	climb._pendingTrack = 0;
	climb._endRequested = 0;
	climb._stonesEnabled = 1;
}

// Movement_setPhaseDelays (471E10): the same delay for every phase of a plain movement
void setPhaseDelays(Movement *movement, int delay) {
	if (movement->_currMovement)
		return;

	for (uint i = 0; i < movement->_phases.size(); i++)
		movement->_phases[i]->_delay = delay;
}

// the places of the markers of the answers (dword_4E8378 to dword_4E839C)
const int kMarkerPlaces[5][2] = { { 145, 574 }, { 614, 574 }, { 659, 459 }, { 614, 347 }, { 145, 347 } };
// word_4CEA28: the movements of the markers
const int kMarkerMovements[5] = { 595, 233, 233, 233, 595 };
// word_4CEA18: the queues of the answers
const int kAnswerQueues[5] = { 2151, 2149, 2149, 2149, 2151 };
// word_4CEA08: the pictures of the levels
const int kLevelPictures[5] = { 2156, 2155, 2154, 2153, 2152 };
// dword_4CEA38: the frame of the bottle where the riddle is asked, by the hero of the level
const int kBottleFrames[5] = { 56, 58, 62, 67, 70 };
// word_4CEA50: the movement of the hero that is the right answer, by the hero of the level
const int kRightMovements[5] = { 813, 811, 2054, 2056, 815 };
// word_4CEA60, word_4CEA70: the queues to the precipice, of the extra run and of the level
const int kExtraPrecipice[5] = { 4183, 4186, 4187, 4189, 4190 };
const int kLevelPrecipice[6] = { 4191, 4194, 4195, 4197, 4198, 0 };
// word_4CEA80: the answers of the marker
const int kMarkerAnswers[7] = { 2625, 2626, 2627, 2628, 2629, 2630, 2631 };
// dword_4E125C: the markers of the difficulties
const int kMarkerCounts[4] = { 0, 5, 5, 5 };
// asc_4E1270, unk_4E1280: what the parrot says
const uint16 kParrotSpeech21[7] = { 2601, 2602, 2603, 2604, 2605, 2606, 2607 };
const int kParrotGate21[7] = { 1, 1, 1, 1, 1, 1, 1 };
// unk_4E12A0 to unk_4E12D8: what the boy takes over; unk_4E12F0 to unk_4E1300: the robber
const uint16 kBoyStatics21[3] = { 317, 16701, 0 };
const uint16 kBoyMovements21[12] = { 316, 320, 253, 259, 319, 318, 322, 321, 807, 808, 1031, 0 };
const uint16 kBoyPrev21[12] = { 77, 0, 77, 16461, 0, 16461, 0, 0, 77, 77, 77, 0 };
const uint16 kBoyNext21[12] = { 0, 77, 16461, 77, 0, 0, 16461, 0, 77, 77, 77, 0 };
const uint16 kRobberStatics21[1] = { 0 };
const uint16 kRobberMovements21[4] = { 213, 579, 210, 0 };
const uint16 kRobberPrev21[4] = { 278, 278, 278, 0 };
const uint16 kRobberNext21[4] = { 278, 278, 278, 0 };

// the state of the stage 21, the riddle of the robber (4E8338 to 4E83D0)
struct Riddle {
	int _markerCount;
	int _markerMax;
	int _markerSel;
	int _riddleHero;
	int _robberIdle;
	int _walkQueued;
	int _python;
	int _bottleTaken;
	int _toPrecipice;
	int _backFromPrecipice;
	int _inputEnabled;
	int _endCountdown;
	int _robberReady;
	AniObject *_robber;
	Sound *_bottleSound;
	// g_savedRect (4E8348): the view while the scene 2060 shows
	// dword_4E8358, dword_4E835C: the place of the picture 4087
	Common::Rect _savedView;
	Common::Point _savedPicture;
};

Riddle riddle = {};

// Scene0702_startAnswerQueue (44D430)
void startAnswerQueue(Game &game, int copy) {
	if (copy <= -1)
		return;

	Scene *scene = game._scene;
	AniObject *marker = scene->aniById(2145, copy);
	MessageQueue *queue = copyQueue(scene, kAnswerQueues[copy]);

	// crash guard: the original sets the commands of a queue that it may not have made
	if (!queue || !marker)
		return;

	queue->getCommandByIndex(0)->_z = static_cast<uint16>(game._quiz->optionQueue(copy));
	Ani::setQueueObject(queue, 2145, copy);
	Ani::queueMessageQueue(marker, queue);
}

// the hand over the bottle and the turtle, the arrows of the riddle over the answers
void updatePointer21(Game &game, Scene *scene) {
	if (!game._active)
		return;

	const Common::Rect &view = g_ngi->_sceneRect;
	const int x = game._mouse.x + view.left;
	const int y = game._mouse.y + view.top;
	int copy = 0;
	const int id = static_cast<uint16>(scene->hitTest(x, y, &copy));

	if (id == 2018 || id == 730) {
		game.setCursor(kCursorHand);

		return;
	}

	if ((!id || id == 775 || id == 4107) && riddle._inputEnabled)
		updateCompass(scene, x, y);

	const int kind = cursorOfQuiz(game._quiz->cursorOf(id));

	if (kind != game._cursors.current() && kind == kCursorExcl) {
		AniObject *marker = scene->aniById(2145, copy);
		const int movement = marker && marker->currMovement() ? marker->currMovement()->_id : 0;

		if (movement != 233 && movement != 595 && riddle._robberReady)
			startAnswerQueue(game, copy);
	}

	game.setCursor(kind);
}

// the bottle keeps its phase while the mouse is on the scene (the end of 1008 and of 2001)
void keepBottlePhase(Game &game) {
	AniObject *bottle = game._scene->aniById(2018, 0);
	Movement *movement = bottle ? bottle->currMovement() : nullptr;
	Phase *phase = movement ? movement->getPhase(movement->_curFrame) : nullptr;

	if (phase && phase->_delay)
		phase->_countdown = 100;
}

// the pointer, the compass and the sea of the scene 702 (2001 and the end of 1008)
void sceneStep21(Game &game) {
	Scene *scene = game._scene;

	if (scene->_sceneId != 702)
		return;

	PictureObject *sea = picture(scene, 774);

	sea->setPos(sea->pivotX() - 1, sea->pivotY());
	hideCompass(scene);
	updatePointer21(game, scene);
	keepBottlePhase(game);
}

// the boy returns from the precipice (1008)
void returnFromPrecipice(Game &game) {
	Progress &progress = game._progressState;
	const int level = progress._levelDone;

	riddle._backFromPrecipice = 0;

	if (game._scene->_sceneId == 2060) {
		// crash guard: the original removes the animation without a test
		if (AniObject *ani = game._scene->aniById(593, 0))
			game._scene->removeAni(ani);

		game.dropMenu();
		game._scene = game.sceneById(702);
		g_ngi->_sceneRect = riddle._savedView;
	}

	riddle._inputEnabled = 1;

	const bool start = progress._extraRun ? progress._bottleCaught != 0 : (progress._levelState[level] == 1 && !progress._levelScroll[level]);

	if (start) {
		Ani::queueMessageQueue(game._hero, nullptr);
		Ani::startAnim(game._hero, 1988, 0);

		if (!progress._extraRun)
			progress._levelScroll[level] = 1;
	}

	if (!progress._scrollLevel) {
		AniObject *parrot = game._scene->aniById(560, 0);

		// crash guard: the original starts the queue on the parrot without a test
		if (parrot) {
			Ani::queueMessageQueue(parrot, copyQueue(game._scene, 2099));
			Ani::setStepMove(parrot, 0, 0, 2, 12);
		}

		progress._scrollLevel = 0;
		game._parrot.setSpeechList(0, kParrotSpeech21, kParrotGate21);
	}

	game.showCursor(true);
}

// the boy goes to the precipice scene (1008)
void goToPrecipice(Game &game) {
	Progress &progress = game._progressState;
	int queueId = kLevelPrecipice[progress._levelDone];

	riddle._toPrecipice = 0;

	if (progress._extraRun)
		queueId = kExtraPrecipice[randomNumber() % 5];

	game.dropMenu();

	Scene *scene = game.sceneById(2060);

	riddle._savedView = g_ngi->_sceneRect;
	game._scene = scene;
	scene->reset();

	Scene *library = game.sceneById(429);
	MessageQueue *queue = copyQueue(library, queueId);
	Command *end = new Command(0, 17, 2004, 0, 0, 13, 1, 0, 0, 0);

	end->_wait = 0;

	// crash guard: the original adds the command to a queue that it may not have made
	if (queue)
		queue->addCommandToEnd(end);
	else
		delete end;

	// crash guard: the original adds the animation without a test
	if (AniObject *robber = library->aniById(593, 0))
		scene->enterAni(robber, true);

	if (queue)
		queue->next();

	game.setScenePalette(scene, false, true);
	game._status = nullptr;
}

// the message 1008 of the stage 21
void step21(Game &game) {
	if (riddle._endCountdown && !--riddle._endCountdown)
		game.sceneEnd();

	if (riddle._toPrecipice) {
		goToPrecipice(game);
	} else {
		if (riddle._backFromPrecipice)
			returnFromPrecipice(game);

		game._status = nullptr;
	}

	sceneStep21(game);
}

// the click 1001 of the stage 21
void click21(Game &game, Message *message) {
	Scene *scene = game._scene;
	const int x = message->_x + g_ngi->_sceneRect.left;
	const int y = message->_y + g_ngi->_sceneRect.top;
	const int id = static_cast<uint16>(scene->clickHit(x, y));

	if (id <= 775) {
		if (id != 775 && id)
			return;
	} else if (id == 4107) {
		// the compass
	} else if (id == 34846 || (id >= 1959 && id <= 1976 && id != 1961 && id != 1964 && id != 1969 && id != 1972 && id != 1974 && id != 1975)) {
		if (riddle._inputEnabled) {
			MessageQueue *queue = buildWalkQueue(game, 0, x, y - 85, -1, -1);

			if (queue)
				runOnObject(game._hero, queue);
		}

		return;
	} else {
		return;
	}

	if (scene->_sceneId != 702)
		return;

	const int sector = visibleCompass(scene);

	if (sector == -1)
		return;

	MessageQueue *queue = sectorWalk(game, sector);

	if (!queue) {
		game.post(new Message(0, 2000, 0, 0, 0, 1, 0, 0, 0));

		return;
	}

	runOnObject(game._hero, queue);
	riddle._walkQueued = 1;
}

// the movement of the bottle or of the sea that goes on after the boy took the bottle (1011)
void movementStarted21(Game &game, Message *message) {
	Scene *scene = game._scene;
	const int parent = static_cast<uint16>(message->_parentId);
	AniObject *ani = scene->aniById(parent, message->_param);

	if (parent == 560) {
		// crash guard: the original sets the step of the parrot without a test
		if (message->_z == 1039 && ani)
			Ani::setStepMove(ani, 0, 0, 0, 0);
	} else if (parent == 2018 && message->_z == 2019) {
		if (!game._progressState._scrollLevel) {
			AniObject *parrot = scene->aniById(560, 0);

			game._parrot.release();

			// crash guard: the original moves the parrot without a test
			if (parrot)
				dropIdleQueue(Ani::moveToStaticOrIdle(parrot, 16461));
		}

		if (riddle._bottleSound)
			riddle._bottleSound->play(1);
	}
}

// the riddle starts: the markers and the robber are put on the scene (1012 of the asker, 2024)
void startRiddle(Game &game) {
	Scene *scene = game._scene;
	AniObject *first = scene->aniById(2145, 0);

	Ani::setStaticsAt(riddle._robber, 405, 377, 2142, 0);
	riddle._robber->_z = 30;
	Ani::setStaticsAt(first, kMarkerPlaces[0][0], kMarkerPlaces[0][1], 595, 0);
	first->_z = 30;

	for (int k = 1; k < riddle._markerCount; k++) {
		AniObject *marker = scene->aniById(2145, k);

		if (!marker) {
			marker = new AniObject(first);
			scene->enterAni(marker, true);
		}

		Ani::setStaticsAt(marker, kMarkerPlaces[k][0], kMarkerPlaces[k][1], kMarkerMovements[k], 0);
		marker->_z = 30;
	}

	game._quiz->_needsOptions = 1;

	MessageQueue *queue = copyQueue(scene, 2029);
	const int question = static_cast<uint16>(game._quiz->start());

	// crash guard: the original sets the commands of a queue that it may not have made
	if (queue) {
		queue->getCommandByIndex(1)->_messageNum = 2142;
		queue->getCommandByIndex(1)->_z = question;
		Ani::queueMessageQueue(riddle._robber, queue);
	}

	riddle._robberReady = 0;

	// crash guard: the original hides the animation without a test
	if (AniObject *hidden = scene->aniById(4107, 0))
		Ani::hide(hidden);

	PictureObject *sea = picture(scene, 774);

	sea->setPos(sea->pivotX(), sea->pivotY() - 1000);
	game._parrot.setSpeechList(0, kParrotSpeech21, kParrotGate21);

	PictureObject *board = picture(scene, 4087);

	riddle._savedPicture = Common::Point(board->pivotX(), board->pivotY());
	board->setPos(346, 542);
	board->_z = 3;
}

// the bottle is taken or the riddle ends: the sea comes back (the end of 1012 of the bottle)
void endRiddle(Game &game) {
	Scene *scene = game._scene;

	// crash guard: the original sets the flags of the animation without a test
	if (AniObject *hidden = scene->aniById(4107, 0))
		Ani::setStaticsAt(hidden, 0, 0, -1, 0);

	PictureObject *sea = picture(scene, 774);

	setObjectFlags(sea, true, false);
	setObjectFlags2(sea, true, false);
	sea->setPos(sea->pivotX(), sea->pivotY() + 1000);
	game._parrot.setSpeechList(7, kParrotSpeech21, kParrotGate21);
}

// the end of a movement of the hero after the answer (1012 of the hero)
void heroMovementEnd21(Game &game, Message *message) {
	Progress &progress = game._progressState;
	const int z = message->_z;

	if (z > 811) {
		if (z > 2054) {
			if (z == 2055) {
				progress._riddleResult = 0;
				riddle._inputEnabled = 0;
				riddle._endCountdown = 6;
				Ani::hide(game._hero);

				return;
			}

			if (z != 2056)
				return;
		} else if (z != 2054 && z != 813 && z != 815) {
			return;
		}
	} else if (z != 811) {
		if (z >= 807 && z <= 808)
			updateFloor(game);

		return;
	}

	if (z == kRightMovements[riddle._riddleHero]) {
		progress._riddleResult = 1;
		progress._extraCount = 0;
	} else {
		progress._riddleResult = 2;
	}

	riddle._inputEnabled = 0;
	riddle._endCountdown = 6;
	Ani::hide(game._hero);
}

// the message 1012 of the stage 21
void movementEnd21(Game &game, Message *message) {
	Scene *scene = game._scene;
	const int parent = static_cast<uint16>(message->_parentId);
	AniObject *ani = scene->aniById(parent, message->_param);

	if (parent > 731) {
		if (parent == 2023) {
			if (message->_z == 2024) {
				// crash guard: the original reads the flags of the animation without a test
				if (ani && !(ani->_flags & 0x40)) {
					startRiddle(game);

					return;
				}

				game._progressState._levelState[game._progressState._levelDone] = 2;
				game._progressState._levelScroll[game._progressState._levelDone] = 0;
			} else if (message->_z != 2025) {
				return;
			}

			endRiddle(game);

			return;
		}

		if (parent == 4014) {
			const int z = message->_z;

			// crash guard: the original starts the robber without a test
			if (ani && (z == 210 || z == 2006 || z == 2144) && ++riddle._robberIdle <= 1 && randomNumber() % 2)
				Ani::startAnim(ani, z, 0);
		} else if (parent == 4107 && ani) {
			Ani::queueMessageQueue(ani, nullptr);
			Ani::startAnimEx(ani, 4107, 0);
		}

		return;
	}

	if (parent == 731) {
		heroMovementEnd21(game, message);
	} else if (parent == 560) {
		game._parrot.onMovementEnd(message);

		if (message->_z == 1039) {
			// crash guard: the original restarts the parrot without a test
			if (ani)
				Ani::queueMessageQueue(ani, nullptr);

			game._parrot.setRightLimit(500);
			game._parrot.setLeftLimit(460);
			game._parrot.place(50, 410, 580);
			game._parrot.setLeftEdgeFree(0);
			game._parrot.setFollowDistance(200);
			game._parrot.setTopLimit(600);
			game._parrot.setSpeechList(7, kParrotSpeech21, kParrotGate21);
		}
	}
}

// the message 484 of the stage 21: an object appears
void appear21(Game &game, Message *message) {
	Scene *scene = game._scene;
	const int parent = static_cast<uint16>(message->_parentId);
	AniObject *ani = scene->aniById(parent, 0);

	if (parent == 4014) {
		if (message->_z == 2) {
			riddle._robberReady = 1;
		} else if (message->_z == 17) {
			static const int kHidden[5] = { 2143, 2146, 2148, 2147, 2150 };

			for (int k = 0; k < riddle._markerCount; k++) {
				// crash guard: the original stops and hides the marker without a test
				if (AniObject *marker = scene->aniById(2145, k)) {
					Ani::queueMessageQueue(marker, nullptr);
					Ani::hide(marker);
				}
			}

			for (int i = 0; i < 5; i++)
				placePicture(scene, kHidden[i], -100, 100);

			placePicture(scene, 4087, riddle._savedPicture.x, riddle._savedPicture.y);

			if (PictureObject *board = picture(scene, 4087))
				board->_z = 300;
		}
	} else if (parent == 2018) {
		Movement *movement = ani ? ani->currMovement() : nullptr;

		if (movement && kBottleFrames[riddle._riddleHero] == movement->_curFrame) {
			Progress &progress = game._progressState;
			Phase *phase = movement->getPhase(movement->_curFrame);

			// crash guard: the original sets the delay of a phase that may not exist
			if (phase)
				phase->_delay = 10;

			movement->gotoPrevFrame();

			if (riddle._bottleSound && riddle._bottleSound->buffer())
				riddle._bottleSound->buffer()->stop();

			game.post(new Message(0, 4160, 0, 0, 0, 1, 0, 0, 0));
			riddle._inputEnabled = 1;
			game._parrot.attach();
			game._parrot.activate();

			switch (riddle._riddleHero) {
			case 0:
			case 1:
			case 4:
				game._parrot.setRightLimit(1000);
				game._parrot.setLeftLimit(1000);
				game._parrot.setRightEdgeFree(1);
				game._parrot.setLeftEdgeFree(0);

				break;

			case 2:
			case 3:
				game._parrot.setRightLimit(-800);
				game._parrot.setLeftLimit(-800);
				game._parrot.setRightEdgeFree(0);
				game._parrot.setLeftEdgeFree(1);

				break;

			default:
				break;
			}

			game._parrot.setFollowDistance(1000);
			progress._scrollLevel = progress._levelDone + 1;
		}
	} else if (parent == 731) {
		riddle._toPrecipice = 1;
	}
}

// the message 285 of the stage 21
void placed21(Game &game, Message *message) {
	Scene *scene = game._scene;
	const int parent = static_cast<uint16>(message->_parentId);

	if (parent == 731) {
		AniObject *bottle = scene->aniById(2018, 0);

		// crash guard: the original places the animation without a test
		if (bottle) {
			Ani::setStaticsAt(bottle, game._hero->pivotX() + 32, game._hero->pivotY() + 52, 2020, 0);
			bottle->_z = 55;
		}
	} else if (parent == 2018) {
		AniObject *bottle = scene->aniById(2018, 0);
		AniObject *target = scene->aniById(2023, 0);
		MessageQueue *queue = copyQueue(scene, 2092);

		// crash guard: the original sets the place of a queue that it may not have made
		if (!queue || !bottle || !target)
			return;

		queue->getCommandByIndex(0)->_x = bottle->pivotX() - 4;
		queue->getCommandByIndex(0)->_y = bottle->pivotY() - 60;
		Ani::queueMessageQueue(target, queue);
	}
}

// the message 2004 of the stage 21
void messageEnd21(Game &game, Message *message) {
	switch (message->_z) {
	case 10: {
		MessageQueue *queue = sectorWalk(game, message->_y + 1);

		if (queue) {
			runOnObject(game._hero, queue);
			riddle._walkQueued = 1;
			game.showCursor(false);
		}

		break;
	}

	case 11:
		riddle._toPrecipice = 1;

		break;

	case 13:
		riddle._backFromPrecipice = 1;

		break;

	default:
		break;
	}
}

// the message 2102 of the timers of the stage 21
void timerTick21(Game &game, Message *message) {
	Scene *scene = game._scene;
	const int parent = static_cast<uint16>(message->_parentId);
	AniObject *ani = scene->aniById(parent, message->_param);

	if (parent == 2069) {
		if (!riddle._python && !riddle._bottleTaken && scene->_sceneId == 702 && !(randomNumber() % 5)) {
			const int pick = randomNumber() % 3 + 2122;
			MessageQueue *queue = copyQueue(scene, pick, 1);

			// crash guard: the original changes the commands of a queue that it may not have made
			if (queue && ani) {
				queue->getCommandByIndex(0)->_x += randomNumber() % 60 - 30;
				Ani::queueMessageQueue(ani, queue);
			}

			riddle._python = 1;
		}
	} else if (parent == 4014 && ani) {
		if ((ani->_flags & 4) && !(ani->_flags & 1) && !(randomNumber() % 5)) {
			Ani::startAnim(ani, 2144, 0);
			riddle._robberIdle = 0;
		}
	}
}

// the bottle is clicked (2103 of 2018)
void clickBottle(Game &game, AniObject *bottle) {
	if (riddle._bottleTaken || (bottle->_flags & 1))
		return;

	Scene *scene = game._scene;
	const int statics = bottle->currStatics() ? bottle->currStatics()->_id : 0;
	const int queueId = game._hero->pivotX() >= bottle->pivotX() ? 2157 : 2039;

	if (statics != 77) {
		if (statics != 2022)
			return;

		Ani::startAnim(bottle, 116, 0);
		Ani::queueMessageQueue(game._hero, copyQueue(scene, queueId));
		riddle._bottleTaken = 1;

		return;
	}

	Ani::startAnim(bottle, 2020, 0);
	Ani::queueMessageQueue(game._hero, copyQueue(scene, queueId));
	riddle._inputEnabled = 0;
}

// the message 2103 of the stage 21
void messageClick21(Game &game, Message *message) {
	Scene *scene = game._scene;
	const int parent = static_cast<uint16>(message->_parentId);
	AniObject *ani = scene->aniById(parent, message->_param);

	if (parent <= 730) {
		if (parent == 730) {
			// crash guard: the original reads the flags of the animation without a test
			if (ani && !(ani->_flags & 1)) {
				MessageQueue *queue = copyQueue(scene, 750);

				// crash guard: the original sets the commands of a queue that it may not have made
				if (!queue)
					return;

				queue->getCommandByIndex(3)->_z = kMarkerAnswers[riddle._markerSel];
				riddle._markerSel = riddle._markerSel == riddle._markerMax ? riddle._markerSel - 2 : riddle._markerSel + 1;
				Ani::setQueueObject(queue, 730, 0);
				Ani::queueMessageQueue(ani, queue);
			}
		} else if (parent == 151) {
			MessageQueue *queue = buildWalkQueue(game, 0, message->_x, message->_y, -1, -1);

			if (queue) {
				if (riddle._walkQueued)
					queue->addCommandToEnd(walkEnd());

				runOnObject(game._hero, queue);
			}
		}

		return;
	}

	if (parent == 2018) {
		// crash guard: the original reads the bottle without a test
		if (ani)
			clickBottle(game, ani);
	} else if (parent == 2145) {
		game._quiz->onOptionClicked(message);
	} else if (parent == 4014) {
		if (game._quiz->playQuestion())
			riddle._robberReady = 0;
	}
}

// the message 2100 of the stage 21: the mouse is on or off
void messageFlag21(Game &game, Message *message) {
	riddle._inputEnabled = message->_z;
	game.showCursor(riddle._inputEnabled != 0);
}

// the message 608 of the stage 21: the robber asks
void askRiddle(Game &game) {
	Scene *scene = game._scene;

	game._quiz->_needsOptions = 1;

	MessageQueue *queue = copyQueue(scene, 2029);
	const int question = static_cast<uint16>(game._quiz->start());

	// crash guard: the original sets the commands of a queue that it may not have made
	if (queue) {
		queue->getCommandByIndex(1)->_messageNum = 2142;
		queue->getCommandByIndex(1)->_z = question;
		Ani::queueMessageQueue(riddle._robber, queue);
	}

	riddle._robberReady = 0;
}

// Scene0702_handleMessage_stage21 (44B390)
void handleMessage21(Game &game, Message *message) {
	Game::globalHandler(game, message);

	switch (message->_cmd) {
	case 285:
		placed21(game, message);

		break;

	case 484:
		appear21(game, message);

		break;

	case 608:
		askRiddle(game);

		break;

	case 1001:
		click21(game, message);

		break;

	case 1008:
		step21(game);

		break;

	case 1011:
		movementStarted21(game, message);

		break;

	case 1012:
		movementEnd21(game, message);

		break;

	case 2000: {
		if (static_cast<uint16>(message->_parentId) == 730) {
			AniObject *marker = game._scene->aniById(730, 0);

			// crash guard: the original moves the animation without a test
			if (marker)
				dropIdleQueue(Ani::moveToStaticOrIdle(marker, 393));
		} else {
			floorEdge(game);
		}

		break;
	}

	case 2001:
		sceneStep21(game);

		break;

	case 2004:
		messageEnd21(game, message);

		break;

	case 2100:
		messageFlag21(game, message);

		break;

	case 2102:
		timerTick21(game, message);

		break;

	case 2103:
		messageClick21(game, message);

		break;

	default:
		break;
	}
}

// Scene0702_init_stage21 (44D540)
void init21(Game &game) {
	Scene *scene = game._scene;
	Progress &progress = game._progressState;
	const int level = progress._levelDone;

	game._hero = scene->aniById(731, 0);
	game._handler = handleMessage21;
	game._borrow.borrowMovements(kBoyStatics21, kBoyMovements21, kBoyPrev21, kBoyNext21);
	riddle._robber = scene->aniById(4014, 0);
	game._borrow.borrowMovementsFor(kRobberStatics21, kRobberMovements21, kRobberPrev21, kRobberNext21, riddle._robber);
	g_ngi->_scrollSpeed = 2;
	setObjectFlags(scene->_pictureObjects[0], false, true);

	if (PictureObject *sea = picture(scene, 774)) {
		setObjectFlags(sea, true, false);
		setObjectFlags2(sea, true, false);
	}

	int queueId = progress._levelQueue[level];

	if (progress._extraRun && progress._exitSide)
		queueId = progress._extraQueue;

	game._startQueue = copyQueue(scene, queueId);

	MessageQueue *start = game._startQueue;

	// crash guard: the original changes the commands of a queue that it may not have made
	if (start) {
		int count = 0;

		while (start->getCommandByIndex(count))
			count++;

		const int last = count - 1;

		if (progress._creatureCaught) {
			start->getCommandByIndex(last)->_messageNum = 2074;
		} else if (progress._exitSide) {
			start->getCommandByIndex(last)->_messageNum = 1998;

			// the commands of the queue of the scene change, not those of the copy
			if (MessageQueue *original = scene->queueById(1998)) {
				original->getCommandByIndex(5)->_messageNum = progress._extraRun ? 12 : 0;
				original->getCommandByIndex(6)->_messageNum = progress._extraRun ? 0 : 1031;
			}
		} else {
			start->getCommandByIndex(last)->_messageNum = 2058;
		}
	}

	MessageQueue *queue = start ? new MessageQueue(start, 0, 0) : nullptr;

	if (queue)
		queue->next();

	scene->update(1);

	if (progress._extraRun && progress._exitSide) {
		progress._extraCount++;
	} else {
		progress._extraRun = 0;
		progress._extraCount = 0;

		if (PictureObject *board = picture(scene, kLevelPictures[level]))
			board->setPos(435, board->pivotY());

		if (progress._levelScroll[level]) {
			// crash guard: the original places the animation without a test
			if (AniObject *bottle = scene->aniById(2018, 0)) {
				Ani::setStaticsAt(bottle, 292, 574, 2020, 0);
				bottle->_z = 55;
			}
		}
	}

	game._status = nullptr;
	updateMapPictures(game, 1);
	riddle._markerCount = kMarkerCounts[game._difficulty];
	riddle._riddleHero = progress._levelHero[level];
	game._quiz->init(0, riddle._markerCount, 77, 4014, 2038, 2038, 146, 2029, (riddle._riddleHero + 2) % 5);
	timerFor(game, 4014, 12);

	if (!progress._creatureCaught && !(randomNumber() % 3))
		timerFor(game, 2069, 24);

	// crash guard: the original reads the movement of the animation without a test
	if (AniObject *bottle = scene->aniById(2018, 0)) {
		if (Movement *movement = bottle->getMovement(2019))
			setPhaseDelays(movement, 0);
	}

	progress._riddleResult = 1;
	riddle._bottleTaken = 0;

	if ((progress._extraRun && !(randomNumber() % 3)) || !level) {
		AniObject *marker = scene->aniById(730, 0);

		// crash guard: the original places the animation without a test
		if (marker) {
			Ani::setStaticsAt(marker, progress._markers[level].x, progress._markers[level].y, 705, 0);
			marker->_z = 198;
		}
	}

	riddle._endCountdown = 0;
	setCompassCenter(scene, nullptr);
	riddle._walkQueued = 0;

	AniObject *parrot = game.sceneById(429)->aniById(560, 0);

	if (!scene->aniById(560, 0))
		scene->enterAni(parrot, true);

	if (progress._scrollLevel) {
		if (progress._scrollLevel == level && !progress._extraRun) {
			game._parrot.setRightLimit(500);
			game._parrot.setLeftLimit(460);
			game._parrot.place(50, 410, 580);
			game._parrot.setLeftEdgeFree(0);
			game._parrot.setFollowDistance(200);
			progress._scrollLevel = 0;
			game._parrot.setSpeechList(7, kParrotSpeech21, kParrotGate21);
		}
	} else {
		game._parrot.release();
	}

	game._parrot.setTopLimit(600);

	if (level) {
		riddle._markerSel = 4;
		riddle._markerMax = 6;
	} else {
		riddle._markerMax = 3;
		riddle._markerSel = progress._levelState[0] == 1;
	}

	game._parrot.setSpeed(15);

	if (game._sound.list(scene->_sceneId)) {
		riddle._bottleSound = sceneSound(game, scene, 2118);
		game._sound._music = sceneSound(game, game.sceneById(842), 2111);
	} else {
		riddle._bottleSound = nullptr;
	}

	riddle._python = 0;
	riddle._toPrecipice = 0;
	game._quiz->setAnswerAni(2145);
}
} // End of anonymous namespace

// g_stage4Queue (4E7744)
int &stage4Queue() {
	return s._stage4Queue;
}

void registerScene0702(Game &game) {
	game.registerStage(12, init12);
	game.registerStage(13, init13);
	game.registerStage(21, init21);
}

} // End of namespace Newbarmalei

} // End of namespace NGI
