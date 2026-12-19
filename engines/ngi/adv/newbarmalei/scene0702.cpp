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

// the walk of the hero to the compass sector that shows, or the end of the walk at once
void clickOnCompass(Game &game, Scene *scene) {
	const int sector = visibleCompass(scene);

	if (sector == -1)
		return;

	const Common::Point pos = compassPos(scene, sector);
	MessageQueue *queue = buildWalkQueue(game, 0, pos.x, pos.y - 85, -1, -1);

	if (!queue) {
		game.post(new Message(0, 2000, 0, 0, 0, 1, 0, 0, 0));

		return;
	}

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
			queue->getCommandByIndex(5)->_messageNum = 0;
			queue->getCommandByIndex(6)->_messageNum = 0;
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

} // End of anonymous namespace

// g_stage4Queue (4E7744)
int &stage4Queue() {
	return s._stage4Queue;
}

void registerScene0702(Game &game) {
	game.registerStage(12, init12);
}

} // End of namespace Newbarmalei

} // End of namespace NGI
