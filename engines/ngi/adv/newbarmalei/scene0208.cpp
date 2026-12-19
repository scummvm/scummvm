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
#include "ngi/statics.h"
#include "ngi/adv/newbarmalei/newbarmalei.h"
#include "ngi/adv/newbarmalei/borrow.h"
#include "ngi/adv/newbarmalei/cursor.h"
#include "ngi/adv/newbarmalei/flock.h"
#include "ngi/adv/newbarmalei/menu.h"
#include "ngi/adv/newbarmalei/motion.h"
#include "ngi/adv/newbarmalei/scene.h"
#include "ngi/adv/newbarmalei/scenes.h"
#include "ngi/adv/newbarmalei/scenetools.h"
#include "ngi/adv/newbarmalei/scroll.h"
#include "ngi/adv/newbarmalei/sound.h"
#include "ngi/adv/newbarmalei/statusbar.h"

namespace NGI {

namespace Newbarmalei {

namespace {

// the animations of the scene
const int kLionId = 209;
const int kAnimalIds[4] = {209, 223, 224, 225};
const int kAnimalMonkeyId = 223;
const int kAnimalBirdId = 224;
const int kAnimalCubId = 225;
const int kCubSecondId = 988;
const int kPursuerId = 249;
const int kGateId = 282;
const int kPursuerHelperId = 290;
const int kStrikerId = 292;
const int kThiefId = 301;
const int kEscapeeId = 238;
const int kHeroId = 306;
const int kParrotId = 560;
const int kPigeonId = 1537;
const int kBirdId = 1164;
const int kStationId = 977;
const int kLibraryScene = 429;
const int kParrotFlightScene = 106;

// the data of the exe at 4E1160 .. 4E11F0
const uint16 kAnimalReady[4] = {77, 77, 77, 234};
const uint16 kReactQueues[4] = {247, 248, 41, 246};
const uint16 kSpawnQueues[4] = {375, 374, 373, 372};
const int kMarkerTicks[4] = {0, 150, 150, 150};
const int kLives[4] = {0, 8, 8, 8};
const int kMarkerX[3] = {530, 650, 770};
const uint16 kHideQueues[3][3] = {{0, 0, 0}, {1136, 1137, 1138}, {1133, 1134, 1135}};
const uint16 kHidingPlaces[6] = {355, 356, 357, 365, 366, 1076};
const uint16 kNoStatics[1] = {0};
const uint16 kHeroMovements[3] = {807, 808, 0};
const uint16 kHeroPrevStatics[3] = {77, 77, 0};
const uint16 kHeroNextStatics[3] = {77, 77, 0};

// the state of the scene, it stays when the scene restarts
struct Level {
	// 4E1180 ..
	bool _inputEnabled = false;
	bool _animalsActive = false;
	bool _heroDropping = false;
	bool _parrotBusy = false;
	bool _robberLock = true;
	int _hideX = 1330;
	uint16 _lionQueue = 1117;
	// 4E81E8 ..
	uint16 _hideUsed[3] = {0, 0, 0};
	TimedCommand *_timerLion = nullptr;
	TimedCommand *_timerCub = nullptr;
	TimedCommand *_timerMonkey = nullptr;
	TimedCommand *_timerBird = nullptr;
	TimedCommand *_timerSpawn = nullptr;
	TimedCommand *_timerPigeon = nullptr;
	int _parrotStreak = 0;
	// 4E81F8 .. 4E8234: the stops, set by the initializers 441E70 .. 441F00
	int _zoneStopX = 1350;
	int _zoneStopY = 320;
	int _leftStopX = 1635;
	int _leftStopY = 320;
	int _endStopX = 1920;
	int _endStopY = 320;
	int _stopX = 0;
	int _stopY = 0;
	int _pigeonSide = 0;
	int _parrotStartX = 1735;
	int _parrotStartY = 400;
	MessageQueue *_parrotRight = nullptr;
	MessageQueue *_parrotLeft = nullptr;
	Common::Array<VisibleObject *> _parallax;
	int _parrotSide = 2;
	bool _markerPending = false;
	bool _reachedStation = false;
	bool _fromRight = false;
	bool _robberOut = false;
	bool _robberCame = false;
	bool _parrotFollow = false;
	bool _hidden = false;
	int _zone = 0;
	int _walkMode = 0;
	MessageQueue *_intro = nullptr;
};

Level &state() {
	static Level level;

	return level;
}

void handleMessage(Game &game, Message *message);

// the animation of the scene, the original takes it without a test
AniObject *aniOf(Game &game, int id, int copy = 0) {
	return game._scene->aniById(id, copy);
}

// AniObject_queueMessageQueue of an animation that may be missing
void giveQueue(AniObject *ani, MessageQueue *queue) {
	// crash guard: the original takes the animation without a test
	if (!ani) {
		delete queue;

		return;
	}

	Ani::queueMessageQueue(ani, queue);
}

void hideAni(AniObject *ani) {
	// crash guard: the original takes the animation without a test
	if (ani)
		Ani::hide(ani);
}

// AniObject_placeAtMovement(x, y, -1, 0): the animation stands where it is
void freezeAni(AniObject *ani) {
	// crash guard: the original takes the animation without a test
	if (ani)
		Ani::setStaticsAt(ani, ani->pivotX(), ani->pivotY(), -1, 0);
}

// the animations stop and do not step back by the frames
void clearAnimal(AniObject *ani) {
	// crash guard: the original takes the animation without a test
	if (!ani)
		return;

	Ani::queueMessageQueue(ani, nullptr);
	Ani::setFlags40(ani, false);
	ani->_callback2 = nullptr;
}

void commandAt(MessageQueue *queue, int index, int x, int y) {
	Command *command = queue ? queue->getCommandByIndex(index) : nullptr;

	// crash guard: the original edits the command without a test
	if (command) {
		command->_x = x;
		command->_y = y;
	}
}

void commandZ(MessageQueue *queue, int index, int z) {
	Command *command = queue ? queue->getCommandByIndex(index) : nullptr;

	// crash guard: the original edits the command without a test
	if (command)
		command->_z = z;
}

void commandNumber(MessageQueue *queue, int index, int number) {
	Command *command = queue ? queue->getCommandByIndex(index) : nullptr;

	// crash guard: the original edits the command without a test
	if (command)
		command->_messageNum = number;
}

void setMovementLink(AniObject *ani, int id, int link) {
	Movement *movement = ani ? ani->getMovement(id) : nullptr;

	// crash guard: the original takes the movement without a test
	if (movement)
		movement->_link = link;
}

// the movement of a command that starts one: ExCommand_ctor(id, 1, movement, 0, 0, 0, 1, 0, 0, 0)
Command *movementCommand(int aniId, int movementId) {
	return new Command(aniId, 1, movementId, 0, 0, 0, 1, 0, 0, 0);
}

// the second half of a message of the queue: ExCommand_ctor(0, 17, 376, 0, 0, z, 0, 0, 0, 0)
Command *animalsCommand(int z) {
	Command *command = new Command(0, 17, 376, 0, 0, z, 0, 0, 0, 0);

	command->_wait = 0;

	return command;
}

// CPoint(DWORD): the low word is x and the high one y, both signed
void setScroll(Scene *scene, int value) {
	scene->_x = static_cast<int16>(value & 0xFFFF);
	scene->_y = static_cast<int16>((value >> 16) & 0xFFFF);
}

// the queue of an animation is dropped and the parrot stands where it is
void dropParrotQueue(Game &game, AniObject *parrot) {
	state()._parrotFollow = false;

	// crash guard: the original takes the parrot without a test
	if (!parrot)
		return;

	Ani::queueMessageQueue(parrot, nullptr);

	MessageQueue *queue = Ani::moveToStaticOrIdle(parrot, 16596);

	// crash guard: the original takes the queue without a test
	if (queue && !queue->getCommandByIndex(0) && queue->_id == 3333 && !(parrot->_flags & 1))
		delete queue;
}

// the number of repeats of the movement 233 that fill the sound, the more the longer the sound
int soundRepeats(Game &game, int soundId, AniObject *ani) {
	Sound *sound = game._sound.findSound(soundId);

	if (!sound)
		return 1;

	Movement *movement = ani ? ani->getMovement(233) : nullptr;

	// crash guard: the original takes the movement without a test
	if (!movement)
		return 1;

	const double duration = static_cast<double>(sound->durationTicks());
	const double length = static_cast<double>(movement->calcDuration());
	const double ratio = duration / length;
	const double rounding = ratio < 0.0 ? -0.5 : 0.5;

	return static_cast<int>(static_cast<int64>(duration / length + rounding));
}

// the hero faces right: a standing movement or statics that is not turned over
bool facesRight(AniObject *hero) {
	Movement *movement = hero->currMovement();

	if (movement) {
		const uint16 id = static_cast<uint16>(movement->_id);

		if (id != 307 && (id <= 0x326 || id > 0x328))
			return movement->_currMovement == nullptr;

		return true;
	}

	Statics *statics = hero->currStatics();

	if (!statics)
		return true;

	const uint16 id = static_cast<uint16>(statics->_id);

	if (id != 308)
		return ((~id >> 14) & 1) != 0;

	return true;
}

// the statics at the end of a walk, by the part of the scene
int stopStatics(int zone, bool turned) {
	if (!turned) {
		switch (zone) {
		case 0:
			return 77;

		case 1:
			return 138;

		case 2:
			return 269;

		default:
			return 0;
		}
	}

	switch (zone) {
	case 0:
		return 77 | 0x4000;

	case 1:
		return 16522;

	case 2:
		return 16653;

	default:
		return 0x4000;
	}
}

// Scene0208_sendParrotEvent (447930)
void sendParrotEvent(Game &game) {
	Level &level = state();

	if (level._parrotFollow || !level._inputEnabled)
		return;

	AniObject *parrot = aniOf(game, kParrotId);

	// crash guard: the original takes the parrot without a test
	if (!parrot)
		return;

	postMessage(game, kParrotId, 2102, 0, 0, parrot->pivotX() <= 2000 ? 1 : 2);
}

// Scene0208_pickHideQueue (447810)
int pickHideQueue(Game &game, int zone) {
	Level &level = state();
	const int used = level._hideUsed[0] + level._hideUsed[1] + level._hideUsed[2];

	if (used >= 3 || (!level._animalsActive && level._hideUsed[0])) {
		const int id = kHideQueues[zone][0];

		commandZ(game._scene->queueById(id), 1, randomNumber() % 2 + 1318);

		return id;
	}

	while (true) {
		const int index = randomNumber() % 3;

		if (!level._hideUsed[index] && (!index || level._animalsActive)) {
			level._hideUsed[index] = 1;

			return kHideQueues[zone][index];
		}
	}
}

// Scene0208_resetState (4476B0)
void resetState(Game &game) {
	Level &level = state();

	level._hidden = false;
	level._inputEnabled = false;
	level._walkMode = 0;
	level._zone = 0;
	level._animalsActive = true;
	level._heroDropping = true;
	level._markerPending = false;
	level._reachedStation = false;
	level._fromRight = false;
	level._robberOut = false;
	level._robberCame = false;
	level._hideX = 1330;
	level._parrotFollow = false;
	level._parrotBusy = false;
	level._robberLock = true;

	AniObject *parrot = aniOf(game, kParrotId);

	setMovementLink(parrot, 1037, 0);
	setMovementLink(parrot, 1038, 0);
	level._lionQueue = 1117;
	commandNumber(game._scene->queueById(354), 7, 1127);
	commandZ(game._scene->queueById(1124), 1, 1447);
	level._hideUsed[0] = 0;
	level._hideUsed[1] = 0;
	game._hero->_shadowsOn = 0;
	level._hideUsed[2] = 0;
}

// Scene0208_makeHeroWalkQueue (441F80); the second argument of the original is never read
MessageQueue *makeHeroWalkQueue(Game &game, int firstStatics, int destX, int destY, int startX, int startY) {
	Level &level = state();
	Scene *scene = game._scene;
	AniObject *hero = game._hero;
	const Common::Rect &view = g_ngi->_sceneRect;
	MessageQueue *sub = nullptr;
	MessageQueue *queue = nullptr;
	uint16 movement[2] = {0, 0};
	int endStatics = 0;
	int mode = 0;
	int startId = static_cast<uint16>(firstStatics);
	int fromX = (startX == -1 && startY == -1) ? hero->pivotX() : startX;
	int targetX = destX;
	bool fit = destX == level._hideX - 1;

	if (destX >= level._leftStopX - 20 && !level._fromRight) {
		targetX = level._leftStopX;
		fit = true;

		if (fromX >= level._leftStopX)
			return nullptr;
	}

	if (targetX == level._endStopX)
		fit = true;

	if (ABS(targetX - level._zoneStopX) < 20) {
		targetX = level._zoneStopX;
		fit = true;
	}

	if (ABS(targetX - fromX) > 60 || hero->currMovement() || fit) {
		bool made = false;

		if (targetX >= level._hideX) {
			if (level._zone == 2) {
				AniObject *pursuer = aniOf(game, kPursuerId);

				// crash guard: the original takes the animation without a test
				if (pursuer && pursuer->pivotX() > view.left - 30) {
					targetX = level._hideX;

					if (view.left < 1030)
						scene->_x = 1030 - view.left;
				}

				if (targetX > fromX) {
					movement[0] = 340;
					queue = Ani::makeRunQueue(hero, targetX, destY, 1, movement, 269, false, startId, startX, startY, fit);
					made = true;
				} else {
					movement[0] = 341;
					endStatics = 16653;
				}
			} else {
				level._zone = 0;

				if (targetX <= fromX) {
					movement[0] = 321;
					endStatics = 16461;
				} else {
					movement[0] = 319;
					endStatics = 77;
				}

				if (fromX < level._hideX - 30) {
					startX = level._hideX - 1;
					sub = makeHeroWalkQueue(game, 0, level._hideX - 1, startY, -1, -1);
					level._zone = 0;
					startId = 138;
				}
			}
		} else {
			bool pick = true;

			if (level._zone) {
				if (level._zone != 1) {
					pick = false;

					if (level._zone == 2) {
						if (targetX <= fromX) {
							movement[0] = 341;
							endStatics = 16653;
						} else {
							movement[0] = 340;
							endStatics = 269;
						}
					}
				}
			} else {
				level._zone = 1;
			}

			if (pick) {
				if (targetX <= fromX) {
					movement[0] = 255;
					endStatics = 16522;
				} else {
					movement[0] = 109;
					endStatics = 138;
				}
			}

			if (targetX < level._hideX - 1) {
				if (fromX < targetX) {
					level._stopX = targetX;
					level._stopY = destY;
					targetX += 250;
					mode = 1;
				} else if (fromX > targetX) {
					level._stopX = targetX;
					level._stopY = destY;
					targetX -= 250;
					mode = 2;
				}
			}

			if (fromX > level._hideX + 30) {
				startX = level._hideX;
				sub = makeHeroWalkQueue(game, 0, level._hideX, startY, -1, -1);
				level._zone = 1;
				startId = 16461;
			}
		}

		if (!made)
			queue = Ani::makeRunQueue(hero, targetX, destY, 1, movement, endStatics, false, startId, startX, startY, fit);

		const int scrollX = static_cast<int>(scene->_x);

		if ((targetX > fromX && scrollX < 0) || (targetX < fromX && scrollX > 0))
			scene->_x = 0;

		// crash guard: the original takes the queue without a test
		if (sub && queue) {
			for (uint i = 0; i < queue->getCount(); i++)
				sub->addCommandToEnd(new Command(queue->getCommandByIndex(i)));

			delete queue;
			queue = sub;
		} else if (sub) {
			queue = sub;
		}
	}

	level._walkMode = mode;

	return queue;
}

// the speech of the sound is played by the cubs, the extra repeats of the movement fill it
void startLion(Game &game) {
	Level &level = state();
	AniObject *cub = aniOf(game, kAnimalCubId);
	MessageQueue *queue = copyQueue(game._scene, 344, false);
	const int first = soundRepeats(game, 0x58E, cub);

	if (queue && first > 3) {
		for (int i = first - 3; i > 0; i--)
			queue->addCommand(41, movementCommand(kAnimalCubId, 233));
	}

	const int second = soundRepeats(game, 0x588, cub);

	if (queue && second > 3) {
		for (int i = second - 3; i > 0; i--)
			queue->addCommand(9, movementCommand(kAnimalCubId, 233));
	}

	if (queue)
		queue->next();

	MessageQueue *cubQueue = game._scene->queueById(992);

	// crash guard: the original takes the queue without a test
	if (cubQueue && second > 3) {
		for (int i = second - 3; i > 0; i--) {
			Command *command = movementCommand(kCubSecondId, 233);

			command->_freeWithQueue = 0;
			cubQueue->addCommand(0, command);
		}
	}

	level._heroDropping = false;
}

// the hero stands where the walk to the stop ended
void stopWalk(Game &game, bool marker) {
	Level &level = state();
	AniObject *hero = game._hero;

	Ani::queueMessageQueue(hero, nullptr);

	Movement *movement = hero->currMovement();
	// crash guard: the original takes the movement without a test
	const bool turned = movement && movement->_currMovement;

	Ani::setStatic(hero, stopStatics(level._zone, turned));
	hero->setPos(level._stopX, hero->pivotY());
	level._walkMode = 0;

	if (marker && level._markerPending && !level._robberCame) {
		Ani::queueMessageQueue(hero, copyQueue(game._scene, 364, false));
		level._markerPending = false;
	}
}

// the cursor under the mouse: the hand over what answers a click, arrows at the scroll edges
void chooseCursor(Game &game) {
	Level &level = state();
	const Common::Rect &view = g_ngi->_sceneRect;
	const int x = game._mouse.x + view.left;
	const int y = game._mouse.y + view.top;
	const int id = game._scene->hitTest(x, y, nullptr) & 0xFFFF;
	bool known = true;
	bool hand = false;

	if (id <= 225) {
		if (id < 223 && id != 209)
			known = false;
		else
			hand = level._animalsActive && level._inputEnabled;
	} else if (id > 282) {
		if (id > 306) {
			if (id == kParrotId)
				hand = level._parrotFollow && !level._parrotBusy;
			else if (id == kStationId)
				hand = level._inputEnabled && !level._reachedStation;
			else if (id == kCubSecondId)
				hand = level._animalsActive && level._inputEnabled;
			else
				known = false;
		} else if (id != 306 && id != 301) {
			known = false;
		} else {
			hand = level._inputEnabled;
		}
	} else if (id != 282 && id != 238) {
		known = false;
	} else {
		hand = level._inputEnabled;
	}

	if (!known)
		game.setCursor(game._scrollLimits.cursorAt(x));
	else
		game.setCursor(hand ? kCursorHand : kCursorPointer);
}

// the parrot that follows the hero turns at the end of its flight
void followParrot(Game &game) {
	AniObject *parrot = aniOf(game, kParrotId);

	// crash guard: the original takes the parrot without a test
	if (!parrot)
		return;

	Movement *movement = parrot->currMovement();
	const int id = movement ? static_cast<uint16>(movement->_id) : 0;
	int side = 0;

	if (id == 1057) {
		if (parrot->pivotX() > 2100)
			side = 2;
	} else if (id == 1058) {
		side = parrot->pivotX() < 1710;
	}

	if (side) {
		Ani::gotoMovementEnd(parrot);
		postMessage(game, kParrotId, 2102, 0, 0, side);
	}
}

// the end of 1008 and the message 2001: the scroll follows the hero, the background moves
void scrollScene(Game &game) {
	Level &level = state();
	Scene *scene = game._scene;
	AniObject *hero = game._hero;
	const Common::Rect &view = g_ngi->_sceneRect;
	const int heroX = hero->pivotX();
	AniObject *parrot = aniOf(game, kParrotId);
	Movement *movement = hero->currMovement();

	if (facesRight(hero)) {
		if (heroX <= 1600) {
			if (heroX > 1400 && level._robberCame) {
				setScroll(scene, 1400 - view.left);
			} else if (heroX <= view.right - 200 || !movement || movement->_id == 334 || movement->_id == 974) {
				if (static_cast<int>(scene->_x) < 0)
					scene->_x = 0;
			} else {
				scene->_x = 300;
			}
		} else {
			setScroll(scene, 1600 - view.left);

			// crash guard: the original takes the parrot without a test
			if (parrot && parrot->pivotX() < 2200 && !level._robberCame)
				sendParrotEvent(game);
		}
	} else {
		if (heroX >= 800) {
			if (heroX >= view.left + 200) {
				if (static_cast<int>(scene->_x) > 0)
					scene->_x = 0;
			} else {
				scene->_x = -300;
			}
		} else {
			setScroll(scene, -view.left);
		}

		if (heroX < 1700)
			dropParrotQueue(game, parrot);
	}

	int shiftX = 0;
	const int step = g_ngi->_scrollSpeed;

	if (static_cast<int>(scene->_x) >= step) {
		// crash guard: the scene has a picture
		const int width = scene->_pictureObjects.empty() ? 0 : scene->_pictureObjects[0]->getFullSize().x;

		if (view.right < width - step)
			shiftX = step / 2;
	} else if (!(static_cast<int>(scene->_x) > -step || view.left <= 0)) {
		shiftX = step / -2;
	}

	shiftObjects(level._parallax, shiftX, 0);
}

// Scene0208_handleMessage (442430), the message 1008
void tick(Game &game) {
	Level &level = state();
	AniObject *hero = game._hero;

	if (hero->_flags & 1) {
		if (level._walkMode == 1) {
			if (hero->pivotX() >= level._stopX)
				stopWalk(game, false);
		} else if (level._walkMode == 2) {
			if (hero->pivotX() <= level._stopX)
				stopWalk(game, true);
		}
	}

	if (level._heroDropping) {
		if (hero->pivotY() <= 250)
			hero->setPos(hero->pivotX(), hero->pivotY() + 10);
		else
			startLion(game);
	}

	if (game._active)
		chooseCursor(game);

	if (level._parrotFollow)
		followParrot(game);

	scrollScene(game);
}

// the hero and the animals get their queues of the clicks
void clickAnimal(Game &game, int id) {
	Level &level = state();

	if (!level._inputEnabled || !level._animalsActive)
		return;

	AniObject *animal = aniOf(game, id);
	int queueId = 244;

	if (id == kLionId)
		queueId = 1071;
	else if (id == kAnimalBirdId)
		queueId = 243;

	MessageQueue *queue = copyQueue(game._scene, queueId, true);

	if (id == kLionId)
		commandZ(queue, 1, 1430);

	if (queue) {
		queue->addCommand(0, animalsCommand(0));
		queue->addCommandToEnd(animalsCommand(1));
	}

	giveQueue(animal, queue);
}

// the click on the cub or on the second one: the lions roar after the sound
void clickCub(Game &game) {
	Level &level = state();

	if (!level._inputEnabled || !level._animalsActive)
		return;

	AniObject *cub = aniOf(game, kAnimalCubId);
	MessageQueue *queue = copyQueue(game._scene, level._lionQueue, true);
	Command *command = queue ? queue->getCommandByIndex(1) : nullptr;
	int repeats = 1;

	// crash guard: the original takes the command without a test
	if (command)
		repeats = soundRepeats(game, command->_messageNum, cub);
	else
		repeats = soundRepeats(game, 0, cub);

	if (queue && repeats > 3) {
		for (int i = repeats - 3; i > 0; i--)
			queue->addCommand(2, movementCommand(kAnimalCubId, 233));
	}

	// crash guard: the original takes the animation without a test
	if (cub)
		Ani::setStatic(cub, 234);

	giveQueue(cub, queue);

	AniObject *second = aniOf(game, kCubSecondId);
	MessageQueue *own = game._scene->queueById(992);

	// crash guard: the original takes the queue without a test
	if (own) {
		while (own->getCommandByIndex(3))
			own->removeCommand(0, true);
	}

	MessageQueue *copy = own ? new MessageQueue(own, 0, 1) : nullptr;

	if (copy && repeats > 3) {
		for (int i = repeats - 3; i > 0; i--)
			copy->addCommand(0, movementCommand(kCubSecondId, 233));
	}

	if (second)
		Ani::setStatic(second, 234);

	giveQueue(second, copy);

	if (level._lionQueue < 0x461) {
		level._lionQueue++;

		if (level._lionQueue == 1119)
			level._lionQueue = 1120;
	}
}

// the pursuer comes in: the hero walks away from it or hides
void pursuerComes(Game &game) {
	Level &level = state();
	AniObject *hero = game._hero;
	AniObject *pursuer = aniOf(game, kPursuerId);

	// crash guard: the original takes the animation without a test
	if (!pursuer || !level._inputEnabled)
		return;

	const Common::Rect &view = g_ngi->_sceneRect;

	if (pursuer->pivotX() >= view.left - 100)
		return;

	MessageQueue *queue = nullptr;

	if (hero->pivotX() < level._leftStopX - 3)
		queue = makeHeroWalkQueue(game, 0, level._leftStopX, level._leftStopY, -1, -1);

	if (queue) {
		if (level._zone) {
			queue->addCommandToEnd(new Command(0, 18, 985, 0, 0, 0, 1, 0, 0, 0));
			aniOf(game, kParrotId)->_shadowsOn = 0;
			Ani::queueMessageQueue(pursuer, nullptr);
			Ani::hide(pursuer);
			pursuer->_shadowsOn += 20;
			level._inputEnabled = false;
		} else if (level._hidden) {
			MessageQueue *hideQueue = game._scene->queueById(354);
			Command *command = hideQueue ? hideQueue->getCommandByIndex(7) : nullptr;

			// crash guard: the original takes the command without a test
			if (command)
				command->_messageNum = command->_messageNum == 1127 ? 1122 : 1123;

			queue->addCommandToEnd(new Command(0, 18, 1125, 0, 0, 0, 1, 0, 0, 0));
			commandZ(game._scene->queueById(1124), 1, 1450);
			level._hidden = true;
		} else {
			queue->addCommandToEnd(new Command(0, 18, 1126, 0, 0, 0, 1, 0, 0, 0));
			level._hidden = true;
		}
	} else if (level._zone) {
		queue = copyQueue(game._scene, 985, false);
		Ani::queueMessageQueue(pursuer, nullptr);
		pursuer->_shadowsOn += 20;
		aniOf(game, kParrotId)->_shadowsOn = 0;
		level._inputEnabled = false;
	} else if (level._hidden) {
		MessageQueue *hideQueue = game._scene->queueById(354);
		Command *command = hideQueue ? hideQueue->getCommandByIndex(7) : nullptr;

		// crash guard: the original takes the command without a test
		if (command)
			command->_messageNum = command->_messageNum == 1127 ? 1122 : 1123;

		commandZ(game._scene->queueById(1124), 1, 1450);
		queue = copyQueue(game._scene, 1125, false);
		level._hidden = true;
	} else {
		queue = copyQueue(game._scene, 1126, false);
		level._hidden = true;
	}

	giveQueue(hero, queue);

	dropParrotQueue(game, aniOf(game, kParrotId));
	level._inputEnabled = false;
	game.showCursor(false);
	level._animalsActive = false;
}

// the picture of a hiding place or of the station: the hero walks to its middle
void clickPicture(Game &game, int id) {
	Level &level = state();

	if (!level._inputEnabled)
		return;

	PictureObject *picture = game._scene->pictureById(id, 0);

	// crash guard: the original takes the picture without a test
	if (!picture)
		return;

	MessageQueue *queue = makeHeroWalkQueue(game, 0, picture->pivotX() + picture->getFullSize().x / 2, picture->pivotY(), -1, -1);

	if (!queue)
		return;

	Ani::queueMessageQueue(game._hero, queue);
}

// the click on the pursuer's gate: the hero goes to the second hiding place
void clickGate(Game &game) {
	Level &level = state();
	AniObject *pursuer = aniOf(game, kPursuerId);
	const Common::Rect &view = g_ngi->_sceneRect;

	// crash guard: the original takes the animation without a test
	if (!level._inputEnabled || !pursuer)
		return;

	if (pursuer->pivotX() <= view.right + 40)
		return;

	PictureObject *picture = game._scene->pictureById(356, 0);

	// crash guard: the original takes the picture without a test
	if (!picture)
		return;

	MessageQueue *queue = makeHeroWalkQueue(game, 0, picture->getFullSize().x / 2 + picture->pivotX(), picture->pivotY(), -1, -1);

	if (!queue)
		queue = copyQueue(game._scene, 364, false);

	level._markerPending = true;
	game._statusBar->setMarker(kMarkerX[1], 0);
	giveQueue(game._hero, queue);
	level._zone = 2;
	level._inputEnabled = false;
	level._animalsActive = false;
	level._hideX = 1430;
}

// the pursuer fights: the way out of the scene, or the animals are stopped
void pursuerFights(Game &game) {
	Level &level = state();
	AniObject *pursuer = aniOf(game, kPursuerId);

	if (!level._robberCame) {
		giveQueue(pursuer, copyQueue(game._scene, 379, false));

		return;
	}

	MessageQueue *queue = copyQueue(game._scene, 1016, false);

	game._groups->fadeOut(593);
	g_ngi->_globalMessageQueueList->_deleteParent = true;

	// crash guard: the original takes the animation without a test
	if (pursuer) {
		Ani::moveToStaticWait(pursuer, 251);
		pursuer->setPos(1700, 350);
	}

	freezeAni(aniOf(game, kPursuerHelperId));
	freezeAni(aniOf(game, kEscapeeId));
	freezeAni(aniOf(game, kThiefId));

	AniObject *striker = aniOf(game, kStrikerId);

	giveQueue(striker, nullptr);
	hideAni(striker);

	clearAnimal(aniOf(game, kLionId));
	clearAnimal(aniOf(game, kAnimalMonkeyId));
	clearAnimal(aniOf(game, kAnimalCubId));
	clearAnimal(aniOf(game, kCubSecondId));
	clearAnimal(aniOf(game, kAnimalBirdId));
	g_ngi->_globalMessageQueueList->_deleteParent = false;

	MessageQueue *fight = copyQueue(game._scene, 305, false);

	if (fight)
		fight->next();

	giveQueue(pursuer, queue);
}

// the hero reaches a station: the queue of the end of the scene waits for it
void heroStation(Game &game) {
	Level &level = state();
	AniObject *hero = game._hero;

	if ((!level._zone && level._inputEnabled) || !level._inputEnabled || !level._reachedStation)
		return;

	const bool right = facesRight(hero);

	if (level._robberCame) {
		if (!(hero->_flags & 1) && hero->pivotX() > 1300) {
			MessageQueue *queue = copyQueue(game._scene, right ? 1019 : 1020, false);

			commandAt(queue, 1, hero->pivotX(), hero->pivotY());
			commandZ(queue, 1, static_cast<int>(hero->_z));
			commandAt(queue, 3, hero->pivotX(), hero->pivotY());
			commandZ(queue, 3, static_cast<int>(hero->_z));
			game._statusBar->setMarker(kMarkerX[2], 0);
			giveQueue(hero, queue);

			return;
		}

		Ani::queueMessageQueue(hero, nullptr);

		return;
	}

	giveQueue(hero, copyQueue(game._scene, right ? 979 : 980, false));
}

// the message 2103
void clicked(Game &game, Message *message) {
	Level &level = state();
	const int id = message->_parentId & 0xFFFF;

	switch (id) {
	case 209:
	case 223:
	case 224:
		clickAnimal(game, id);
		break;

	case 225:
	case 988:
		clickCub(game);
		break;

	case 238:
	case 301:
		pursuerComes(game);
		break;

	case 249:
		if (message->_z)
			pursuerFights(game);

		break;

	case 282:
		clickGate(game);
		break;

	case 306:
		heroStation(game);
		break;

	case 355:
	case 356:
	case 357:
	case 365:
	case 366:
	case 1076:
		clickPicture(game, id);
		break;

	case 560:
		if (!level._parrotFollow || level._parrotBusy)
			break;

		giveQueue(aniOf(game, kParrotId), copyQueue(game.sceneById(kLibraryScene), randomNumber() % 2 ? 1116 : 1115, false));
		level._parrotBusy = true;
		break;

	case 977: {
		if (!level._inputEnabled || level._reachedStation)
			break;

		MessageQueue *queue = makeHeroWalkQueue(game, 0, level._zoneStopX, level._zoneStopY, -1, -1);

		if (!queue)
			queue = new MessageQueue(0xD59);

		Command *command = new Command(kHeroId, 17, 2000, 0, 0, 17, 1, 0, 0, 0);

		command->_wait = 0;
		queue->addCommandToEnd(command);
		giveQueue(game._hero, queue);
		break;
	}

	case 1164: {
		AniObject *bird = aniOf(game, kBirdId);
		MessageQueue *queue = copyQueue(game._scene, 1506, false);

		// crash guard: the original takes the animation without a test
		if (bird) {
			if (bird->_flags & 8) {
				Ani::setStatic(bird, 16461);
				commandNumber(queue, 0, 461);
			} else {
				Ani::setStatic(bird, 77);
				commandNumber(queue, 0, 112);
			}
		}

		giveQueue(bird, queue);
		break;
	}

	default:
		break;
	}
}

// the parrot flies in from a side: the queue is chosen by where it sat and what the hero does
void parrotFlight(Game &game, Message *message, AniObject *parrot) {
	Level &level = state();
	int queueId = 0;

	level._parrotFollow = true;
	level._parrotBusy = false;

	const int side = message->_z - 1;

	if (side == 0 || side == 1) {
		const bool right = side == 1;
		bool advance = true;
		const int sameSide = right ? 1070 : 1069;
		const int otherSide = right ? 1074 : 1075;
		const int hideZone = right ? 2 : 1;
		const int hideStill = right ? 1113 : 1114;

		if (level._parrotStreak > 0 && (!(randomNumber() % 4) || level._parrotStreak >= 2)) {
			if (level._parrotSide == 1)
				queueId = sameSide;
			else if (level._parrotSide == 2)
				queueId = otherSide;

			level._parrotStreak--;
			advance = false;
		} else if (level._parrotSide != 1) {
			if (level._parrotSide == 2) {
				queueId = sameSide;
				level._parrotStreak = 3;
			}

			advance = false;
		} else if (level._inputEnabled && level._animalsActive) {
			queueId = level._hidden ? pickHideQueue(game, hideZone) : hideStill;
			level._parrotStreak = 0;
			advance = false;
		} else {
			queueId = otherSide;
		}

		if (advance)
			level._parrotStreak = 1;
	}

	if (!queueId)
		return;

	switch (queueId) {
	case 0x42D:
	case 0x42E:
		level._parrotSide = 1;
		giveQueue(parrot, copyQueue(game.sceneById(kLibraryScene), queueId, false));
		break;

	case 0x432:
	case 0x433: {
		MessageQueue *queue = copyQueue(game.sceneById(kLibraryScene), queueId, true);
		Command *first = queue ? queue->getCommandByIndex(1) : nullptr;

		// crash guard: the original takes the command without a test
		if (first)
			first->_messageNum += randomNumber() % 24;

		Command *second = queue ? queue->getCommandByIndex(4) : nullptr;

		// crash guard: the original takes the command without a test
		if (second)
			second->_messageNum += randomNumber() % 24;

		if (queue && randomNumber() % 3)
			queue->removeCommand(5, true);

		if (queue && randomNumber() % 3)
			queue->removeCommand(3, true);

		level._parrotSide = 2;
		giveQueue(parrot, queue);
		break;
	}

	case 0x459:
	case 0x45A: {
		MessageQueue *queue = copyQueue(game.sceneById(kLibraryScene), queueId, true);

		commandZ(queue, 2, randomNumber() % 3 + 1424);
		level._parrotSide = 2;
		giveQueue(parrot, queue);
		break;
	}

	case 0x46D:
	case 0x46E:
	case 0x46F:
	case 0x470:
	case 0x471:
	case 0x472:
		level._parrotSide = 2;
		giveQueue(parrot, copyQueue(game._scene, queueId, true));
		break;

	default:
		break;
	}
}

// the timers of the animals: a reaction of the animal that stands
void animalReacts(Game &game, int id, AniObject *animal) {
	Level &level = state();
	int index = -1;

	switch (id) {
	case 209:
		index = 0;
		break;

	case 223:
		index = 1;
		break;

	case 224:
		index = 2;
		break;

	case 225:
		index = 3;
		break;

	default:
		break;
	}

	// crash guard: the original takes the animal and its statics without a test
	if (index < 0 || !animal || !animal->currStatics())
		return;

	if (!level._inputEnabled || !level._animalsActive || (animal->_flags & 1)
			|| static_cast<uint16>(animal->currStatics()->_id) != kAnimalReady[index])
		return;

	giveQueue(animal, copyQueue(game._scene, kReactQueues[index], true));

	if (id == kAnimalCubId) {
		MessageQueue *queue = copyQueue(game._scene, kReactQueues[index], true);

		if (queue)
			Ani::setQueueObject(queue, kCubSecondId, 0);

		giveQueue(aniOf(game, kCubSecondId), queue);
	}
}

// the message 2102: the timers send it to the animals and to the pursuer
void timerFired(Game &game, Message *message) {
	Level &level = state();
	const int id = message->_parentId & 0xFFFF;
	AniObject *ani = aniOf(game, id, message->_param);

	switch (id) {
	case 107:
		if (!level._inputEnabled || !level._animalsActive || level._robberCame)
			break;

		// crash guard: the scene has a picture
		if (game._scene->_pictureObjects.empty()
				|| g_ngi->_sceneRect.right <= game._scene->_pictureObjects[0]->getFullSize().x - 50)
			break;

		{
			const int index = randomNumber() % 4;

			giveQueue(aniOf(game, index == 3 ? kCubSecondId : kAnimalIds[index]), copyQueue(game._scene, kSpawnQueues[index], true));
		}

		break;

	case 209:
	case 223:
	case 224:
	case 225:
		animalReacts(game, id, ani);
		break;

	case 249: {
		MessageQueue *queue;

		if (level._robberCame) {
			const int pick = randomNumber() % 3;

			queue = copyQueue(game._scene, pick == 0 ? 1015 : pick == 1 ? 1130 : 1131, false);
		} else {
			queue = copyQueue(game._scene, 378, false);
		}

		giveQueue(ani, queue);
		level._robberOut = false;
		break;
	}

	case 560:
		parrotFlight(game, message, ani);
		break;

	case 1164:
		if (randomNumber() % 2) {
			MessageQueue *queue = copyQueue(game._scene, 1505, false);

			// crash guard: the original starts the queue without a test
			if (queue)
				queue->next();
		}

		break;

	case 1537:
		if (level._zone && randomNumber() % 2) {
			MessageQueue *queue = copyQueue(game.sceneById(kLibraryScene), level._pigeonSide ? 1538 : 1539, false);
			const int x = level._pigeonSide ? g_ngi->_sceneRect.left - 70 : g_ngi->_sceneRect.right + 70;

			commandAt(queue, 0, x, 50);
			level._pigeonSide = level._pigeonSide == 0;

			// crash guard: the original starts the queue without a test
			if (queue)
				queue->next();
		}

		break;

	default:
		break;
	}
}

// the message 1012 of the hero: the movements that end change the scene
void heroMovementEnded(Game &game, Message *message, AniObject *hero) {
	Level &level = state();
	const int movementId = message->_z;

	if (movementId <= 315) {
		if (movementId < 314) {
			if (movementId == 307) {
				AniObject *parrot = aniOf(game, kParrotId);
				MessageQueue *queue = copyQueue(game.sceneById(kLibraryScene), 1068, false);

				if (parrot)
					Ani::queueMessageQueue(parrot, queue);

				hero->_shadowsOn = 1;

				return;
			}

			if (movementId != 309)
				return;
		}

		if (hero->_flags & 0x40)
			sendParrotEvent(game);

		return;
	}

	switch (movementId) {
	case 973:
		level._reachedStation = true;
		game._statusBar->setMarker(kMarkerX[0], 0);
		break;

	case 974:
	case 975: {
		if (level._robberOut)
			break;

		AniObject *pursuer = aniOf(game, kPursuerId);
		const Common::Rect &view = g_ngi->_sceneRect;

		// crash guard: the original takes the animation without a test
		if (!pursuer)
			break;

		if (pursuer->pivotX() + pursuer->getSomeXY().x <= view.left - 200) {
			if (view.left <= 1400) {
				MessageQueue *queue = copyQueue(game._scene, 981, false);
				Command *command = queue ? queue->getCommandByIndex(1) : nullptr;

				// crash guard: the original takes the command without a test
				if (command)
					command->_x = view.left - 100;

				level._inputEnabled = false;
				game._scene->_x = 0;
				Ani::queueMessageQueue(pursuer, queue);
				level._robberOut = true;
				break;
			}

			postMessage(game, kEscapeeId, 2103);
		} else {
			postMessage(game, kPursuerId, 2103, 0, 0, 1);
		}

		level._robberOut = true;
		break;
	}

	case 976: {
		Sound *music = game._sound._music;

		if (music && music->buffer() && game._sound._musicVolume > game._sound._minVolume) {
			SoundList *list = game._sound.list(kParrotFlightScene);
			Sound *next = list ? list->byId(1492) : nullptr;

			// crash guard: the original takes the sound without a test
			if (!next)
				break;

			next->load();

			// crash guard: the sound has a buffer after it is loaded
			if (next->buffer())
				next->buffer()->setVolume(game._sound._musicVolume);

			music->release();
			game._sound._music = next;
			next->play(1);
		}

		break;
	}

	default:
		break;
	}
}

// the message 1012 of the parrot
void parrotMovementEnded(Game &game, Message *message, AniObject *parrot) {
	Level &level = state();

	switch (message->_z) {
	case 1037:
	case 1038:
		Ani::setStepMove(parrot, 0, 0, 16, -2);
		parrot->_shadowsOn = 0;
		break;

	case 1039:
	case 1040:
		Ani::setStepMove(parrot, 0, 0, 0, 0);
		parrot->_shadowsOn = 1;
		break;

	case 1057:
		if (parrot->pivotX() < 2050 && level._parrotFollow && !level._parrotBusy)
			Ani::queueMessageQueue(parrot, level._parrotRight ? new MessageQueue(level._parrotRight, 0, 0) : nullptr);

		break;

	case 1058:
		if (parrot->pivotX() > 1700 && level._parrotFollow && !level._parrotBusy)
			Ani::queueMessageQueue(parrot, level._parrotLeft ? new MessageQueue(level._parrotLeft, 0, 0) : nullptr);

		break;

	default:
		break;
	}
}

// the message 1012
void movementEnded(Game &game, Message *message) {
	Level &level = state();

	if (game._flock.rebounce(message))
		return;

	const int id = message->_parentId & 0xFFFF;
	AniObject *ani = aniOf(game, id, message->_param);

	if (id <= 225) {
		if (id != kLionId || message->_z != 109)
			return;

		level._zone = 0;
		level._fromRight = true;

		MessageQueue *queue = makeHeroWalkQueue(game, 0, level._endStopX, level._endStopY, -1, -1);

		if (!queue)
			queue = new MessageQueue(0x6C7);

		queue->addCommandToEnd(new Command(0, 18, 1145, 0, 0, 0, 1, 0, 0, 0));
		Ani::queueMessageQueue(game._hero, queue);

		return;
	}

	if (id > 249) {
		// crash guard: the original takes the animation without a test
		if (!ani)
			return;

		if (id == kHeroId)
			heroMovementEnded(game, message, ani);
		else if (id == kParrotId)
			parrotMovementEnded(game, message, ani);

		return;
	}

	if (id != kPursuerId) {
		if (id != kEscapeeId)
			return;

		for (int i = 0; i < 4; i++)
			giveQueue(aniOf(game, kAnimalIds[i]), nullptr);

		giveQueue(aniOf(game, kCubSecondId), nullptr);
		level._animalsActive = false;
		level._inputEnabled = false;
		hideAni(ani);
		hideAni(aniOf(game, kPursuerHelperId));

		return;
	}

	if (message->_z == 1013) {
		// crash guard: the original takes the animation without a test
		if (ani) {
			const int x = ani->pivotX();
			const int y = ani->pivotY();

			if (x < g_ngi->_sceneRect.left - 100)
				ani->setPos(g_ngi->_sceneRect.left - 100, y);
		}

		level._inputEnabled = true;
	}
}

// the message 1011: a movement of an animation started
void movementStarted(Game &game, Message *message) {
	Level &level = state();
	const int id = message->_parentId & 0xFFFF;

	if (id == kPursuerId) {
		AniObject *hero = game._hero;

		if (message->_z == 267 && level._zone == 1 && !(hero->_flags & 1) && randomNumber() % 2)
			Ani::queueMessageQueue(hero, copyQueue(game._scene, 367 + ((hero->_flags & 8) != 0), false));

		return;
	}

	if (id == kHeroId && (message->_z == 213 || message->_z == 216 || message->_z == 313) && !level._robberLock)
		dropParrotQueue(game, aniOf(game, kParrotId));
}

// the message 2000: the queue of an animation sent it
void queueMessage(Game &game, Message *message) {
	Level &level = state();
	const int id = message->_parentId & 0xFFFF;
	AniObject *ani = aniOf(game, id, message->_param);

	if (id == kHeroId) {
		MessageQueue *queue = copyQueue(game._scene, 978, false);

		commandZ(queue, 1, static_cast<int>(game._hero->_z));

		if (queue) {
			queue->addCommand(8, movementCommand(kHeroId, 808));
			queue->addCommand(1, movementCommand(kHeroId, 807));
		}

		giveQueue(game._hero, queue);
	} else if (id == kCubSecondId) {
		const int repeats = soundRepeats(game, 0x58E, ani);
		MessageQueue *queue = game._scene->queueById(992);

		// crash guard: the original takes the queue without a test
		if (queue) {
			while (queue->getCommandByIndex(3))
				queue->removeCommand(0, true);

			if (repeats > 3) {
				for (int i = repeats - 3; i > 0; i--) {
					Command *command = movementCommand(kCubSecondId, 233);

					command->_freeWithQueue = 0;
					queue->addCommand(0, command);
				}
			}
		}
	} else if (id == kStrikerId) {
		clearAnimal(aniOf(game, kLionId));
		clearAnimal(aniOf(game, kAnimalMonkeyId));
		clearAnimal(aniOf(game, kAnimalCubId));
		clearAnimal(aniOf(game, kCubSecondId));
		clearAnimal(aniOf(game, kAnimalBirdId));
	} else if (id == kPursuerId) {
		giveQueue(ani, copyQueue(game._scene, 380 + randomNumber() % 6, false));
	}

	(void)level;
}

// ShowCursor of the messages 360 and 2100
void setInput(Game &game, int value) {
	state()._inputEnabled = value != 0;
	game.showCursor(state()._inputEnabled);
}

// the restart after all the lives are lost
void restart(Game &game) {
	Level &level = state();
	Scene *scene = game._scene;

	game.showCursor(false);
	game.fadePalette(0, 256, -1, true);
	resetState(game);
	game._menu.reset();
	scene->reset();

	MessageQueue *queue = level._intro ? new MessageQueue(level._intro, 0, 0) : nullptr;

	// crash guard: the original starts the queue without a test
	if (queue)
		queue->next();

	for (int i = 0; i < 10; i++)
		scene->update(0);

	AniObject *parrot = game.sceneById(kLibraryScene)->aniById(kParrotId, 0);

	level._parrotSide = 2;
	level._parrotStreak = 0;

	// crash guard: the original takes the parrot without a test
	if (parrot) {
		Ani::setStaticsAt(parrot, level._parrotStartX, level._parrotStartY, 1045, 0);
		Ani::update(parrot);
	}

	level._timerLion->start();
	level._timerCub->start();
	level._timerMonkey->start();
	level._timerBird->start();
	level._timerSpawn->start();
	postMessage(game, kPursuerId, 2102);
	game._statusBar->setMarker(400, 0);

	for (int i = 0; i < kLives[game._difficulty]; i++)
		game._statusBar->placeIcon(0);

	game.drawStatusBar(false);
	game.setScenePalette(true, true);
	game.showCursor(true);
}

// the click of the mouse
void click(Game &game, Message *message) {
	Level &level = state();
	const Common::Rect &view = g_ngi->_sceneRect;
	const int x = view.left + message->_x;
	const int y = view.top + message->_y;

	// Hook_returnZero (45B630) is the test of a hook that never takes the click
	if (game._scene->clickHit(x, y) || !level._inputEnabled)
		return;

	MessageQueue *queue = nullptr;

	if (x <= level._hideX) {
		int best = 1000;
		int bestX = 0;

		for (int i = 0; i < 6; i++) {
			PictureObject *picture = game._scene->pictureById(kHidingPlaces[i], 0);

			// crash guard: the original takes the picture without a test
			if (!picture)
				continue;

			const int centre = picture->pivotX() + picture->getFullSize().x / 2;

			if (ABS(centre - x) < best) {
				best = ABS(centre - x);
				bestX = centre;
			}
		}

		queue = makeHeroWalkQueue(game, 0, bestX, y, -1, -1);
	} else if (!level._robberCame) {
		queue = makeHeroWalkQueue(game, 0, x, y, -1, -1);
	}

	if (!queue)
		return;

	Ani::queueMessageQueue(game._hero, queue);
}

// Scene0208_handleMessage (442430)
void handleMessage(Game &game, Message *message) {
	Game::globalHandler(game, message);

	Level &level = state();
	AniObject *hero = game._hero;
	const int id = message->_parentId & 0xFFFF;

	switch (message->_cmd) {
	case 130:
		if (message->_z == 2)
			restart(game);
		else
			game.sceneEnd();

		break;

	case 284:
		switch (id) {
		case 225:
			Ani::hide(hero);
			break;

		case 249:
		case 306: {
			AniObject *ani = aniOf(game, id);
			Movement *movement = ani ? ani->currMovement() : nullptr;
			AniObject *target = nullptr;

			// crash guard: the original takes the movement without a test
			if (movement) {
				switch (static_cast<uint16>(movement->_id)) {
				case 0x10C:
				case 0x150:
					target = aniOf(game, kGateId);
					break;

				case 0x112:
					target = aniOf(game, kPursuerHelperId);
					break;

				default:
					break;
				}
			}

			hideAni(target);
			break;
		}

		case 292:
			hideAni(aniOf(game, kThiefId));
			hideAni(aniOf(game, kEscapeeId));
			break;

		default:
			break;
		}

		break;

	case 285:
		switch (id) {
		case 249: {
			AniObject *pursuer = aniOf(game, kPursuerId);
			Movement *movement = pursuer ? pursuer->currMovement() : nullptr;
			AniObject *target = nullptr;

			// crash guard: the original takes the movement without a test
			if (movement) {
				if (static_cast<uint16>(movement->_id) == 273)
					target = aniOf(game, kGateId);
				else if (static_cast<uint16>(movement->_id) == 277)
					target = aniOf(game, kPursuerHelperId);
			}

			freezeAni(target);
			break;
		}

		case 292:
			freezeAni(aniOf(game, kThiefId));
			freezeAni(aniOf(game, kEscapeeId));
			break;

		case 306: {
			Movement *movement = hero->currMovement();

			// crash guard: the original takes the movement without a test
			if (!movement)
				break;

			if (movement->_curFrame == 14) {
				AniObject *escapee = aniOf(game, kEscapeeId);

				// crash guard: the original takes the animation without a test
				if (escapee)
					Ani::startAnim(escapee, 239, 0);

				hideAni(aniOf(game, kThiefId));
			} else if (movement->_curFrame == 33) {
				AniObject *gate = aniOf(game, kGateId);

				// crash guard: the original takes the animation without a test
				if (gate) {
					Ani::setStaticsAt(gate, 1515, 417, 866, 0);
					gate->_z = 2;
				}

				for (int i = 0; i < 4; i++)
					giveQueue(aniOf(game, kAnimalIds[i]), nullptr);
			}

			break;
		}

		default:
			break;
		}

		break;

	case 359:
		if (id == kPursuerId) {
			AniObject *pursuer = aniOf(game, kPursuerId);

			// crash guard: the original takes the animation without a test
			if (pursuer)
				pursuer->_z = message->_z;
		} else if (id == kHeroId) {
			Movement *movement = hero->currMovement();

			if (movement && static_cast<uint16>(movement->_id) == 238)
				hero->_z = 260;
			else
				hero->_z = message->_z;
		}

		break;

	case 360:
	case 2100:
		setInput(game, message->_z);
		break;

	case 361: {
		AniObject *ani = aniOf(game, id);

		// crash guard: the original takes the animation without a test
		if (ani) {
			if (id == kParrotId && message->_z == 600)
				Ani::setStepMove(ani, 10000, 10, message->_x, message->_y);
			else
				Ani::setStepMove(ani, 10, message->_z, message->_x, message->_y);
		}

		if (message->_z == 410) {
			AniObject *parrot = aniOf(game, kParrotId);

			level._parrotFollow = true;
			giveQueue(parrot, copyQueue(game.sceneById(kLibraryScene), 1073, false));
		}

		break;
	}

	case 376:
		level._animalsActive = message->_z != 0;
		break;

	case 377: {
		MessageQueue *leave = copyQueue(game._scene, 304, false);

		// crash guard: the original starts the queue without a test
		if (leave)
			leave->next();

		giveQueue(aniOf(game, kPursuerId), nullptr);

		AniObject *lion = aniOf(game, kLionId);

		giveQueue(lion, nullptr);

		// crash guard: the original takes the animation without a test
		if (lion)
			Ani::setStaticsAt(lion, 1960, 153, 210, 0);

		MessageQueue *roar = copyQueue(game._scene, 1071, true);

		commandZ(roar, 1, 1460);
		giveQueue(lion, roar);

		AniObject *parrot = aniOf(game, kParrotId);

		level._parrotFollow = false;
		setMovementLink(parrot, 1037, 1);
		setMovementLink(parrot, 1038, 1);
		giveQueue(parrot, copyQueue(game.sceneById(kLibraryScene), 1072, false));
		setMovementLink(parrot, 1037, 0);
		setMovementLink(parrot, 1038, 0);
		break;
	}

	case 520: {
		AniObject *pursuer = aniOf(game, kPursuerId);

		if (g_ngi->_sceneRect.left >= 400) {
			MessageQueue *queue = copyQueue(game._scene, 984, false);
			Command *command = queue ? queue->getCommandByIndex(0) : nullptr;

			// crash guard: the original takes the command without a test
			if (command)
				command->_x = g_ngi->_sceneRect.right + 100;

			game._scene->_x = 0;
			giveQueue(pursuer, queue);
		} else {
			giveQueue(pursuer, copyQueue(game._scene, 982, false));
		}

		break;
	}

	case 608: {
		AniObject *gate = aniOf(game, kGateId);
		MessageQueue *queue;

		// crash guard: the original takes the animation without a test
		if (gate && (gate->_flags & 4)) {
			queue = copyQueue(game._scene, 983, false);
		} else {
			AniObject *parrot = aniOf(game, kParrotId);

			level._parrotFollow = false;
			setMovementLink(parrot, 1037, 1);
			setMovementLink(parrot, 1038, 1);
			giveQueue(parrot, copyQueue(game.sceneById(kLibraryScene), 1072, false));
			setMovementLink(parrot, 1037, 0);
			setMovementLink(parrot, 1038, 0);
			queue = copyQueue(game._scene, 1014, false);
			level._robberCame = true;
		}

		giveQueue(aniOf(game, kPursuerId), queue);
		break;
	}

	case 1001:
		click(game, message);
		break;

	case 1008:
		tick(game);
		break;

	case 1011:
		movementStarted(game, message);
		break;

	case 1012:
		movementEnded(game, message);
		break;

	case 1112:
		level._robberLock = false;
		break;

	case 2000:
		queueMessage(game, message);
		break;

	case 2001:
		scrollScene(game);
		break;

	case 2004:
		break;

	case 2102:
		timerFired(game, message);
		break;

	case 2103:
		clicked(game, message);
		break;

	default:
		break;
	}
}

// the movement of the library animation goes to the scene animation with its end statics
void takeMovement(AniObject *source, AniObject *target, int id, Statics *prev, Statics *next, bool setPrev, bool setNext) {
	Movement *movement = source->getMovement(id);

	// crash guard: the original takes the movement without a test
	if (!movement)
		return;

	if (setPrev)
		movement->_prevStatic = prev;

	if (setNext)
		movement->_nextStatic = next;

	Ani::addMovement(target, movement);
}

// the pursuer takes the movements of the library animation
void borrowPursuer(Game &game, AniObject *pursuer) {
	AniObject *library = game.sceneById(kLibraryScene)->aniById(593, 0);

	// crash guard: the original takes the animations without a test
	if (!pursuer || !library)
		return;

	Ani::addStatics(pursuer, library->getStatic(234));

	Statics *rest = pursuer->getStatic(278);

	takeMovement(library, pursuer, 575, rest, nullptr, true, false);
	takeMovement(library, pursuer, 576, nullptr, rest, false, true);
	takeMovement(library, pursuer, 233, nullptr, nullptr, false, false);
	takeMovement(library, pursuer, 579, rest, rest, true, true);
	takeMovement(library, pursuer, 213, rest, rest, true, true);

	Statics *stand = pursuer->getStatic(77);

	takeMovement(library, pursuer, 623, stand, stand, true, true);
	takeMovement(library, pursuer, 250, stand, pursuer->getStatic(251), true, true);

	Statics *turned = pursuer->getStatic(16461);

	takeMovement(library, pursuer, 257, turned, pursuer->getStatic(16635), true, true);
}

// the animation of the library that the scene shows too
AniObject *borrowAni(Game &game, int id) {
	AniObject *ani = game.sceneById(kLibraryScene)->aniById(id, 0);

	// crash guard: the original takes the animation without a test
	if (ani && !game._scene->aniById(ani->_id, 0))
		game._scene->enterAni(ani, true);

	return ani;
}

// the timer that sends the message 2102 to the animation every limit ticks
TimedCommand *makeTimer(Game &game, int id, int limit) {
	TimedCommand *timer = game.addTimedCommand(new Message(id, 2102, 0, 0, 0, 1, 0, 0, 0), limit, 1008, false, 0);

	timer->startAt(-1);

	return timer;
}

// Scene0208_init (447A60)
void init(Game &game) {
	Level &level = state();
	Scene *scene = game._scene;

	game._hero = aniOf(game, kHeroId);
	game._handler = handleMessage;
	game._borrow.borrowMovements(kNoStatics, kHeroMovements, kHeroPrevStatics, kHeroNextStatics);
	borrowPursuer(game, aniOf(game, kPursuerId));

	AniObject *pigeon = borrowAni(game, kPigeonId);

	// crash guard: the original takes the animation without a test
	if (pigeon)
		pigeon->_shadowsOn = 0;

	AniObject *parrot = borrowAni(game, kParrotId);

	if (!aniOf(game, kGateId)) {
		AniObject *gate = game.sceneById(kLibraryScene)->aniById(kGateId, 0);

		// crash guard: the original takes the animation without a test
		if (gate)
			scene->enterAni(gate, true);
	}

	level._parrotSide = 2;
	level._parrotStreak = 0;

	// crash guard: the original takes the parrot without a test
	if (parrot) {
		Ani::setStaticsAt(parrot, level._parrotStartX, level._parrotStartY, 1045, 0);
		parrot->_z = 10;
		Ani::update(parrot);
	}

	level._intro = copyQueue(scene, 240, false);

	MessageQueue *queue = level._intro ? new MessageQueue(level._intro, 0, 0) : nullptr;

	// crash guard: the original starts the queue without a test
	if (queue)
		queue->next();

	for (int i = 0; i < 10; i++)
		scene->update(0);

	resetState(game);
	level._timerLion = makeTimer(game, 209, 55);
	level._timerCub = makeTimer(game, 225, 50);
	level._timerMonkey = makeTimer(game, 223, 80);
	level._timerBird = makeTimer(game, 224, 40);
	level._timerSpawn = makeTimer(game, 107, 300);
	level._timerPigeon = makeTimer(game, kPigeonId, 480);
	g_ngi->_scrollSpeed = 4;
	postMessage(game, kPursuerId, 2102);

	const int difficulty = game._difficulty;

	game._statusBar->setup(1030, kLives[difficulty], kMarkerTicks[difficulty], 1025, 1029, 1023, 0, 0, 0);
	game._flock.spawnArea(3, -10, 0, 900, 300, true, 0, 256);

	SoundList *sounds = game._sound.list(scene->_sceneId);

	if (sounds) {
		static const int kPursuerSounds[8] = {1613, 1614, 1611, 1612, 1615, 1616, 1618, 1656};

		for (int i = 0; i < 8; i++) {
			Sound *sound = sounds->byId(kPursuerSounds[i]);

			if (sound)
				sound->setAniId(kPursuerId);
		}
	}

	game._hero->_shadowsOn = 0;

	static const int kPlainIds[9] = {kEscapeeId, 209, 223, 224, 225, 988, 290, 292, 301};

	// crash guard: the original takes the animations without a test
	for (int i = 0; i < 9; i++) {
		AniObject *ani = aniOf(game, kPlainIds[i]);

		if (ani)
			ani->_shadowsOn = 0;
	}

	if (aniOf(game, kPursuerId))
		aniOf(game, kPursuerId)->_shadowsOn = 420;

	MessageQueue *library1069 = game.sceneById(kLibraryScene)->queueById(1069);
	MessageQueue *library1070 = game.sceneById(kLibraryScene)->queueById(1070);

	level._parrotRight = library1069;
	level._parrotLeft = library1070;
	setMovementLink(game._hero, 976, 0);

	level._parallax.clear();

	static const int kParallaxIds[6] = {1522, 1523, 1524, 1525, 1526, 1636};

	for (int i = 0; i < 6; i++) {
		PictureObject *picture = scene->pictureById(kParallaxIds[i], 0);

		// crash guard: the original lists the picture without a test
		if (picture)
			level._parallax.push_back(picture);
	}

	if (sounds)
		game._sound._music = sounds->byId(1498);

	game._scrollLimits._right = 2100;
	game._scrollLimits._left = 500;
}

}

void registerScene0208(Game &game) {
	game.registerStage(8, init);
}

} // End of namespace Newbarmalei

} // End of namespace NGI
