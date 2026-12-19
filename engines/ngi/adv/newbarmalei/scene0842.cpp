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
#include "ngi/adv/newbarmalei/newbarmalei.h"
#include "ngi/adv/newbarmalei/motion.h"
#include "ngi/adv/newbarmalei/scene0842.h"
#include "ngi/adv/newbarmalei/scene0702.h"
#include "ngi/adv/newbarmalei/scenetools.h"
#include "ngi/adv/newbarmalei/sound.h"
#include "ngi/adv/newbarmalei/statusbar.h"
#include "ngi/adv/newbarmalei/scenes.h"

namespace NGI {

namespace Newbarmalei {

namespace Sea {

const int kReturnIcons[5] = {0, 6, 5, 4, 0};
const int kCrabMode[6] = {0, 0, 2, 3, 1, 4};
const int kCrabDelay[5] = {4, 60, 40, 30, 0};
const int kMineBudget[5] = {0, 1, 2, 3, 0};
const int kMinePush[12] = {0, 2, 4, 8, 10, 12, 16, 20, 15, 10, 5, 0};
const int kKnockback[13] = {0, 1, 2, 3, 4, 8, 16, 18, 23, 25, 23, 18, 16};
const int kBottleReach[5] = {13, 70, 70, 70, 0};
const int kMinesAtLevel[13] = {0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
const int kRespawnDistance[4] = {0, 2400, 1500, 1100};
const int kMessageDistance[4] = {0, 300, 250, 200};
const int kReturnIconsStage4[4] = {0, 6, 5, 4};
const int kMineBudgetStage4[6] = {0, 0, 0, 1, 0, 0};
const int kReturnIconsShip[5] = {0, 6, 5, 4, 0};
const int kShipBoyPush[14] = {0, 1, 2, 3, 4, 5, 10, 15, 20, 25, 20, 15, 10, 5};
const int kShipObstaclePushX[12] = {0, 2, 4, 8, 10, 12, 16, 20, 15, 10, 5, 0};
const int kShipObstaclePushY[16] = {0, 1, 2, 4, 5, 6, 8, 10, 8, 5, 3, 0, 0, 0, 0, 0};
const uint16 kFishIds[8] = {900, 906, 909, 916, 917, 2083, 2084, 0};
const int kFishMinLevel[8] = {1, 2, 2, 1, 2, 4, 4, 1};
const int kFishLevelLimit[8] = {1, 1, 3, 3, 4, 4, 1, 1};
const int kObstacleCount[4] = {0, 1, 1, 2};
const int kObstacleSpread[4] = {0, 100, 200, 100};

State &state() {
	static State s_state;

	return s_state;
}

// levelMapIndex (4E8A00)
int levelIndex(Game &game) {
	return game._progressState._levelDone;
}

// GetCursorPos
Common::Point cursorPosition(Game &game) {
	return Common::Point(game._mouse.x, game._mouse.y + 40);
}

namespace {

} // End of anonymous namespace

// Scene0842_leaveToMap (401C50)
void leaveToMap(Game &game, int animationId) {
	State &s = state();
	AniObject *hero = game._hero;

	game.stopSound2709();
	game.showCursor(false);
	s._levelOver = 1;

	AniObject *rider = game._scene->aniById(14, 0);

	if (rider)
		Ani::hide(rider);

	s._savedView = g_ngi->_sceneRect;
	s._savedHero = Common::Point(hero->pivotX(), hero->pivotY() + 20);
	s._savedMovement = (hero->_flags & 8) ? 21 : 849;

	MessageQueue *leave = copyQueue(game.sceneById(842), 1999, 0);
	const int offset = hero->pivotX() - s._savedView.left;
	const int movement = (hero->_flags & 8) ? 2027 : 2032;

	leave->getCommandByIndex(1)->_x = offset;
	leave->getCommandByIndex(1)->_messageNum = movement;
	leave->getCommandByIndex(2)->_messageNum = (hero->_flags & 8) ? 2027 : 2032;

	game._scene = game.sceneById(702);
	Ani::queueMessageQueue(hero, nullptr);
	s._waitStatics = 0;
	s._moveLock = 0;
	Ani::stopAnimPlain(hero);
	Ani::hide(hero);
	s._moveLock = 1;
	leave->next();
	game._status = nullptr;

	AniObject *parrot = game.sceneById(429)->aniById(560, 0);

	if (animationId) {
		if (!game._scene->aniById(560, 0))
			game._scene->enterAni(parrot, true);

		MessageQueue *animation = copyQueue(game._scene, 2747, 0);

		animation->getCommandByIndex(0)->_x = offset;
		animation->getCommandByIndex(1)->_z = animationId;
		animation->next();
	} else if (parrot) {
		Ani::hide(parrot);
	}

	game._status = nullptr;
	game._bottom->rectangle(0, 0, 0, 800, 600);
	game.flush(*game._bottom);
	game.setScenePalette(game._scene, false, true);
}

// Scene0842_returnFromMap (402030)
void returnFromMap(Game &game, int icons, int sceneId) {
	State &s = state();

	s._levelOver = 0;
	game.removeAniById(560);
	game._scene = game.sceneById((uint16)sceneId);
	game._status = game.sceneById(965);
	g_ngi->_sceneRect = s._savedView;
	Ani::setStaticsAt(game._hero, s._savedHero.x, s._savedHero.y, s._savedMovement, 0);
	Ani::update(game._hero);
	Ani::startAnim(game._hero, s._savedMovement, 0);
	game.setScenePalette(game._scene, false, true);

	for (int i = 0; i < icons + 1; i++)
		game._statusBar->placeIcon(0);

	setSteering(false);
	game.showCursor(true);

	if (game._menu)
		game.showCursor(true);
}

// Scene0842_setSteeringEnabled (456C20)
void setSteering(bool enabled) {
	state()._steering = enabled;
}

// Scene0842_onClick (456C40)
void onClick(Game &game) {
	State &s = state();
	uint16 statics = 0;
	uint16 movement = 0;
	Movement *current = game._hero->currMovement();

	if (current) {
		const uint16 id = current->_id;

		if (id > 16) {
			if (id == 859) {
				statics = 852;
				movement = 2046;
			} else if (id == 860) {
				statics = 17236;
				movement = 2053;
			}
		} else if (id == 16) {
			statics = 17;
			movement = 2040;
		} else if (id == 3) {
			statics = 16401;
			movement = 2052;
		}
	}

	if (statics) {
		s._moveLock = 0;
		Ani::moveToStaticWait(game._hero, statics);
		Ani::startAnim(game._hero, movement, 0);
		s._moveLock = 1;
	}
}

// Scene0842_updateScroll (454B00)
void updateScroll(Game &game, bool flipped) {
	State &s = state();
	Common::Rect &view = g_ngi->_sceneRect;
	AniObject *hero = game._hero;
	const int right = view.right;
	const int scrollMax = s._scrollMax;
	const int scrollMin = s._scrollMin;
	const int step = g_ngi->_scrollSpeed;
	int direction = 0;

	if (!flipped) {
		if (view.right < scrollMax - step)
			direction = hero->pivotX() > view.left + 100;
	} else if (view.left > scrollMin + step) {
		if (hero->pivotX() < view.right - 100)
			direction = -1;
	}

	if (direction == 1 && view.right >= scrollMax)
		direction = 0;
	else if (direction == -1 && view.left <= scrollMin)
		direction = 0;

	Scene *scene = game._scene;

	if (direction == -1)
		scene->_x = -20;
	else if (direction)
		scene->_x = 20;
	else
		scene->_x = 0;

	if (right > scrollMax) {
		if (scene->_x > 0)
			scene->_x = 0;

		view.translate(scrollMax - 4 * step - right, 0);
	} else if (view.left < scrollMin) {
		if (scene->_x < 0)
			scene->_x = 0;

		view.translate(scrollMin - 4 * step - view.left, 0);
	}

	Movement *current = hero->currMovement();
	const Common::Point some = hero->getSomeXY();

	if (hero->pivotY() - some.y >= view.top || !current || current->_id == 859 || current->_id == 860 || current->_id == 849 || current->_id == 21) {
		if (hero->pivotY() <= view.bottom - 280)
			game._scene->_y = 0;
		else
			game._scene->_y = 20;
	} else {
		game._scene->_y = -2 * step;
	}
}

// Scene0842_applyScrollToHero (455110)
void applyScrollToHero(Game &game) {
	AniObject *hero = game._hero;
	const int speed = (int)game._scene->_x;

	if (speed > 0)
		hero->setPos(g_ngi->_scrollSpeed + hero->pivotX(), hero->pivotY());
	else if (speed < 0)
		hero->setPos(hero->pivotX() - g_ngi->_scrollSpeed, hero->pivotY());
}

// Scene0842_checkSeaBounds (451900)
bool checkSeaBounds(Game &game) {
	State &s = state();
	AniObject *hero = game._hero;
	Progress &progress = game._progressState;

	if (s._riding)
		return s._levelOver;

	Movement *current = hero->currMovement();
	const int x = hero->pivotX();
	const int y = hero->pivotY();

	if (((x >= s._scrollMin + 250 || y >= -70) && x >= s._scrollMin - 50) || !current || current->_id == 849) {
		if (((x <= s._scrollMax - 250 || y >= -70) && x <= s._scrollMax + 50) || !current || current->_id == 21) {
			if (y < -70) {
				int animation = 0;

				if ((!progress._scrollLevel || (progress._scrollLevel == levelIndex(game) && !progress._extraRun)) && !(randomNumber() % 3))
					animation = randomNumber() % 3 + 2598;

				s._sharkActive = 0;
				leaveToMap(game, animation);
			}
		} else {
			progress._exitSide = 1;
			game.sceneEnd();
		}
	} else {
		progress._exitSide = 0;
		game.sceneEnd();
	}

	return s._levelOver;
}

namespace {

// The step of the messages 1008 and 2001: the map picture moves, or the level goes on
void stepLevel(Game &game, bool fish) {
	State &s = state();

	if (s._levelOver) {
		PictureObject *map = game._scene->pictureById(774, 0);

		// crash guard: the original moves the picture without a test
		if (map)
			map->setPos(map->pivotX() - 1, map->pivotY());

		return;
	}

	if (fish)
		updateFish(game);

	updateMines(game);
	scrollLayers(game, 1);
	applyScrollToHero(game);

	StatusBar *bar = game._statusBar.get();

	int timeLeft = 0;

	if (bar->_icons[0])
		timeLeft = bar->_timers[0] + static_cast<uint16>(bar->_icons[0]->_copyId) * bar->_ticks;

	if (timeLeft)
		bar->tick(0);
}

// The fish at the end of a movement (the end of Scene0842_handleMessageStage15, 1012)
void fishMovementEnd(Game &game, Message *message, AniObject *fish) {
	const int id = message->_parentId;

	// crash guard: the original reads the fish without a test
	if (!fish)
		return;

	const int fishX = fish->pivotX();
	const int fishY = fish->pivotY();
	const int heroX = game._hero->pivotX();
	const int heroY = game._hero->pivotY();
	const Common::Rect &view = g_ngi->_sceneRect;

	if (fishX < view.left - 100 || fishX > view.right + 100) {
		Ani::queueMessageQueue(fish, nullptr);
		Ani::hide(fish);

		if (id == 2083 || id == 2084)
			state()._largeFish = 1;

		return;
	}

	if (id == 2083 || id == 2084 || ABS(heroY - fishY) >= 80)
		return;

	Scene *scene = game._scene;
	MessageQueue *queue = nullptr;
	const int movement = message->_z;

	if (movement == 903 || movement == 3) {
		if (fishX > heroX && fishX < heroX + 300) {
			int queueId = 913 - (randomNumber() % 2 != 0);

			if (id == 906)
				queueId = 913;

			queue = new MessageQueue(scene->queueById(queueId), 0, 1);

			if (id == 906)
				queue->addCommand(0, new Command(0, 19, 17196, 0, 0, 0, 1, 0, 0, 0));

			state()._fishState[5 * fishTypeIndex(id) + message->_param] = 1;
		}
	} else if (movement == 902 || movement == 16) {
		if (fishX < heroX && fishX > heroX - 300) {
			int queueId = (id == 909 || randomNumber() % 2) ? 910 : 911;

			if (id == 906)
				queueId = 911;

			queue = new MessageQueue(scene->queueById(queueId), 0, 1);

			if (id == 906)
				queue->addCommand(0, new Command(0, 19, 812, 0, 0, 0, 1, 0, 0, 0));

			state()._fishState[5 * fishTypeIndex(id) + message->_param] = 1;
		}
	}

	if (queue) {
		Ani::setQueueObject(queue, id, message->_param);
		Ani::queueMessageQueue(fish, queue);
	}
}

// The bottle at the end of a movement (1012, ANI 1994)
void bottleMovementEnd(Game &game, Message *message, AniObject *bottle) {
	const Common::Rect &view = g_ngi->_sceneRect;

	if (!(bottle->_flags & 4))
		return;

	if (message->_z == 3) {
		if (bottle->pivotX() <= view.right + 100) {
			Ani::startAnim(bottle, 3, 0);
		} else {
			const int x = bottle->pivotX();
			const int y = randomNumber() % 250 + 250;

			Ani::setStaticsAt(bottle, x, y, 16, 0);
			Ani::startAnim(bottle, 16, 0);
		}
	} else if (message->_z == 16) {
		if (bottle->pivotX() >= view.left - 100) {
			Ani::startAnim(bottle, 16, 0);
		} else {
			const int x = bottle->pivotX();
			const int y = randomNumber() % 250 + 250;

			Ani::setStaticsAt(bottle, x, y, 3, 0);
			Ani::startAnim(bottle, 3, 0);
		}
	}
}

// The crab at the end of a movement (1012, ANI 923)
void crabMovementEnd(Game &game, Message *message, AniObject *crab) {
	State &s = state();
	const int movement = message->_z;
	AniObject *hero = game._hero;

	if (s._crabMode != 1) {
		if (s._crabMode != 4)
			return;

		if (movement > 866) {
			switch (movement) {
			case 925:
				Ani::queueMessageQueue(crab, nullptr);

				if (crab->pivotX() >= hero->pivotX() - 100)
					Ani::startAnim(crab, 927, 0);
				else
					Ani::startAnim(crab, 925, 0);

				break;
			case 926:
				Ani::startAnim(crab, 1, 0);
				break;
			case 927:
				Ani::startAnim(crab, 928, 0);
				break;
			case 928:
				s._crabDelay = randomNumber() % 24 + 36;
				break;
			default:
				break;
			}
		} else if (movement == 866) {
			Ani::queueMessageQueue(crab, nullptr);

			if (crab->pivotX() <= hero->pivotX() + 100)
				Ani::startAnim(crab, 926, 0);
			else
				Ani::startAnim(crab, 866, 0);
		} else if (movement == 1) {
			s._crabDelay = randomNumber() % 24 + 36;
		}

		return;
	}

	if (movement == 1) {
		s._crabReady = 1;
	} else if (movement != 259) {
		if (movement == 928)
			s._crabReady = 1;

		return;
	}

	if (s._crabReady)
		Ani::queueMessageQueue(crab, copyQueue(game._scene, 929, 0));
}

// The fish of the timer at the start of a swim (2102 of ANI 900)
void startFish(Game &game, AniObject *timerFish) {
	State &s = state();
	Scene *scene = game._scene;
	const Common::Rect &view = g_ngi->_sceneRect;
	const uint16 type = pickFishType(game);

	if (!type)
		return;

	bool flipped;

	if (type == 2083 || type == 2084)
		flipped = randomNumber() % 2;
	else
		flipped = game._hero->_flags & 8;

	MessageQueue *queue;
	uint16 queueId;

	if (flipped) {
		queueId = (type == 909 || randomNumber() % 2) ? 901 : 921;
		queue = new MessageQueue(scene->queueById(queueId), 0, 1);
		queue->getCommandByIndex(0)->_x = view.left - 120;

		if ((type != 2084 && type != 906) || queueId == 921) {
			Command *first = new Command(0, 1, 131, 0, 0, 0, 1, 0, 0, 0);

			queue->addCommand(randomNumber() % 4 + 5, first);

			if (type == 909 || randomNumber() % 3) {
				Command *second = new Command(0, 1, 131, 0, 0, 0, 1, 0, 0, 0);

				queue->addCommand(4, second);
			}
		}
	} else {
		queueId = (type == 909 || randomNumber() % 2) ? 905 : 922;
		queue = new MessageQueue(scene->queueById(queueId), 0, 1);
		queue->getCommandByIndex(0)->_x = view.right + 120;

		if ((type != 2084 && type != 906) || queueId == 922) {
			Command *first = new Command(0, 1, 904, 0, 0, 0, 1, 0, 0, 0);

			queue->addCommand(randomNumber() % 4 + 5, first);

			if (type == 909 || randomNumber() % 3) {
				Command *second = new Command(0, 1, 904, 0, 0, 0, 1, 0, 0, 0);

				queue->addCommand(4, second);
			}
		}
	}

	queue->getCommandByIndex(0)->_y = randomNumber() % 430 + 100;

	if (type == 900 || type == 916) {
		queue->getCommandByIndex(0)->_z = 120;

		for (int i = 1; i < 5; i++) {
			MessageQueue *copy = new MessageQueue(queue, 0, 1);
			const int moveY = randomNumber() % 40;
			const int moveX = randomNumber() % 70;
			Command *start = copy->getCommandByIndex(0);

			start->_x += moveX;
			start->_y += moveY;
			copy->addCommand(0, new Command(0, 2, 2 * i, 0, 0, 0, 1, 0, 0, 0));
			Ani::setQueueObject(copy, type, i);
			copy->next();
			s._fishState[5 * fishTypeIndex(type) + i] = 0;
			s._fishSpeed[5 * fishTypeIndex(type) + i] = 4;
		}
	} else {
		queue->getCommandByIndex(0)->_z = 90;
	}

	Ani::setQueueObject(queue, type, 0);
	Ani::queueMessageQueue(timerFish, queue);
	s._fishState[5 * fishTypeIndex(type)] = 0;
	s._fishSpeed[5 * fishTypeIndex(type)] = 4;
}

// The marker picture of the status bar after the boy has moved
void boyMovementEnd(Game &game, Message *message) {
	onBoyMovementEnd(game, message);

	if (message->_z == 857)
		game._statusBar->setMarkerPicture(2127);
	else if (message->_z == 858)
		game._statusBar->setMarkerPicture(2096);
}

} // End of anonymous namespace

// Scene0842_handleMessageStage15 (44DDE0)
void handleMessageStage15(Game &game, Message *message) {
	State &s = state();
	Scene *scene = game._scene;

	Game::globalHandler(game, message);

	switch (message->_cmd) {
	case 130:
		if (message->_z == 2) {
			setSteering(true);
			game.resumeSound2709();
		}

		break;
	case 284:
		if (message->_parentId == 843)
			Ani::hide(scene->aniById(1994, 0));

		break;
	case 1001:
		onClick(game);
		break;
	case 1008:
		if (!s._levelOver && !checkSeaBounds(game)) {
			AniObject *rider = s._riding ? scene->aniById(14, 0) : game._hero;

			updateScroll(game, rider->_flags & 8);
			followCursor(game);
			updateCrab(game);
			checkMineHits(game, 938);
			updateShark(game);
			game._statusBar->setMarker(360 * game._hero->pivotX() / s._scrollMax + 400, 0);
		}

		stepLevel(game, true);
		break;
	case 2001:
		stepLevel(game, true);
		break;
	case 1011:
		if (message->_parentId == 843) {
			int movement = message->_z;
			AniObject *crab = scene->aniById(923, 0);
			const int distance = ABS(game._hero->pivotX() - crab->pivotX());

			if (movement == 0x7F8 || movement == 0x804) {
				if ((crab->_flags & 4) && (s._crabMode == 2 || (s._crabMode == 3 && distance <= 200)))
					crabStartAttack(game, crab);
			} else if (movement == 0x7FE || movement == 0x805) {
				if ((crab->_flags & 4) && s._crabMode == 3 && distance < 200)
					crabStartAttack(game, crab);
			}
		}

		break;
	case 1012: {
		const int id = message->_parentId;
		AniObject *ani = scene->aniById(id, message->_param);

		if (id <= 0x34B) {
			if (id == 843) {
				if (!s._levelOver)
					boyMovementEnd(game, message);
			} else if (id == 14) {
				onSharkMovementEnd(game, message);
			}
		} else if (id <= 0x38A) {
			if (id == 906 || id == 900)
				fishMovementEnd(game, message, ani);
		} else if (id <= 0x395) {
			if (id >= 0x394 || id == 909)
				fishMovementEnd(game, message, ani);
		} else if (id > 0x7CA) {
			if (id >= 0x823 && id <= 0x824)
				fishMovementEnd(game, message, ani);
		} else if (id == 1994) {
			bottleMovementEnd(game, message, ani);
		} else if (id == 923) {
			crabMovementEnd(game, message, ani);
		}

		break;
	}
	case 2004:
		if (message->_z == 10)
			returnFromMap(game, kReturnIcons[game._difficulty], 842);

		break;
	case 2102: {
		AniObject *ani = scene->aniById(message->_parentId, message->_param);

		if (message->_parentId == 900 && !s._levelOver)
			startFish(game, ani);

		break;
	}
	case 2103:
		if (message->_parentId == 151)
			game.post(new Message(0, 2000, 0, 0, 0, 1, 0, 0, 0));

		break;
	default:
		break;
	}
}

// Scene0842_handleMessageStage4 (456D10)
void handleMessageStage4(Game &game, Message *message) {
	State &s = state();
	Scene *scene = game._scene;
	Progress &progress = game._progressState;

	Game::globalHandler(game, message);

	switch (message->_cmd) {
	case 130:
		if (message->_z == 2) {
			game.resumeSound2709();
			setSteering(true);
		}

		break;
	case 1001:
		scene->clickHit(g_ngi->_sceneRect.left + message->_x, g_ngi->_sceneRect.top + message->_y);
		break;
	case 2001:
		stepLevel(game, false);
		break;
	case 2004:
		if (message->_z != 10)
			break;

		if (s._stage4Flag) {
			s._stage4Flag = 0;
		} else if (s._sharkFirst && s._stage4Queue && !(randomNumber() % 3)) {
			copyQueue(scene, s._stage4Queue, 0)->next();
			s._sharkFirst = 0;
			s._stage4Queue = (s._stage4Queue == 2208) + 2208;
		} else {
			returnFromMap(game, kReturnIconsStage4[game._difficulty], 842);
			s._sharkFirst = 1;
		}

		break;
	case 2103:
		if (message->_parentId == 151)
			game.post(new Message(0, 2000, 0, 0, 0, 1, 0, 0, 0));

		break;
	case 1008: {
		if (s._levelOver) {
			stepLevel(game, false);
			break;
		}

		AniObject *hero = game._hero;
		bool over = false;

		if (!s._riding) {
			const int x = hero->pivotX();
			const int y = hero->pivotY();
			Movement *current = hero->currMovement();

			if ((x >= s._scrollMin + 150 || y >= -70) && x >= s._scrollMin - 50) {
				if (((x <= s._scrollMax - 150 || y >= -70) && x <= s._scrollMax + 50) || !current || current->_id == 21) {
					if (y < -70) {
						AniObject *rider = scene->aniById(14, 0);
						uint16 queueId = 0;

						if (!(rider->_flags & 4) || rider->pivotX() < g_ngi->_sceneRect.left - 100 || rider->pivotX() > g_ngi->_sceneRect.right + 100) {
							const int value = randomNumber();

							s._stage4Flag = 1;
							queueId = 2141 - (value & 1);
						}

						leaveToMap(game, 0);
						s._stage4Active = 0;

						if (queueId)
							copyQueue(game._scene, queueId, 0)->next();
					}
				} else {
					progress._exitSide = 1;
					game.sceneEnd();
				}

				over = s._levelOver;
			} else {
				progress._exitSide = 0;
				game.showCursor(false);
				game._status = nullptr;
				game.drawStatusBar(true);

				if (game._sound.list(scene->_sceneId)) {
					game.sceneById(429);
					game._sound._lists.push_back(game._sound.list(429));
				}

				game.stopSound2709();

				if (!game.playMovie("obr4", false, true, true)) {
					game._status = game.sceneById(965);
					game.sceneEnd();
				}

				over = true;
			}
		}

		if (!over) {
			updateSharkStage4(game);

			AniObject *rider = s._riding ? scene->aniById(14, 0) : hero;

			updateScroll(game, rider->_flags & 8);
			followCursor(game);

			if (!s._riding)
				checkMineHits(game, 938);

			const int marker = 350 * (hero->pivotX() - s._scrollMin) / (s._scrollMax - s._scrollMin) + 400;

			game._statusBar->setMarker(marker, 0);
		}

		stepLevel(game, false);
		break;
	}
	case 1012:
		if (message->_parentId == 14) {
			onSharkMovementEnd(game, message);
		} else if (message->_parentId == 843) {
			boyMovementEnd(game, message);
		}

		break;
	default:
		break;
	}
}

// Scene0842_initStage15 (452560)
void initStage15(Game &game) {
	State &s = state();
	Progress &progress = game._progressState;
	const int level = levelIndex(game);

	game._hero = game._scene->aniById(843, 0);
	game._hero->setPos(0, 0);
	game._hero->setPos(10, 10);
	game._handler = handleMessageStage15;
	game._status = game.sceneById(965);

	Scene *sea = game._scene;

	game._scene = game.sceneById(702);
	game._scene->reset();
	g_ngi->_sceneRect.translate(0, 240);
	copyQueue(game._scene, 1977, 0)->next();
	updateMapPictures(game, 0);

	PictureObject *map = game._scene->pictureById(774, 0);

	setObjectFlags(map, true, false);
	setObjectFlags2(map, true, false);
	game._scene = sea;

	PictureObject *picture = sea->pictureById(randomNumber() % 3 + 918, 0);

	picture->setPos(-35, 130);

	for (int i = 0; i < 3; i++)
		sea->pictureById(i + 24, 0)->setPos(-1000, 0);

	picture = sea->pictureById(randomNumber() % 3 + 24, 0);
	picture->setPos(3000, 130);
	s._scrollMin = 0;
	s._scrollMax = picture->getFullSize().x + 2961;
	game._startQueue = copyQueue(sea, 874, 0);

	AniObject *bottle = sea->aniById(1994, 0);
	MessageQueue *start = game._startQueue;

	if ((((!progress._extraRun && progress._levelState[level] == 2) || level == Progress::kLevels - 2) && progress._levelQueue[level]) || (progress._extraRun && !progress._levelQueue[level])) {
		const int half = (s._scrollMax - s._scrollMin) / 2;
		const int x = half + randomNumber() % (half - 500);
		const int y = randomNumber() % 250 + 250;

		Ani::setStaticsAt(bottle, x, y, 16, 0);
		bottle->_z = 123;
		Ani::startAnim(bottle, 16, 0);
		start->getCommandByIndex(2)->_x = bottle->pivotX();
	} else if (((progress._extraRun && progress._riddleResult) || (!progress._extraRun && !progress._levelState[level])) && progress._levelQueue[level]) {
		const int half = (s._scrollMax - s._scrollMin) / 2;
		const int x = half + randomNumber() % (half - 500);

		Ani::setStaticsAt(bottle, x, 540, 866, 0);
		bottle->_z = 123;
		start->getCommandByIndex(2)->_x = bottle->pivotX();
	} else {
		Ani::hide(bottle);
		start->getCommandByIndex(2)->_x = randomNumber() % (s._scrollMax - 1000) + 500;
	}

	if (progress._riddleResult) {
		game._statusBar->setup(2080, kReturnIcons[game._difficulty], 50, 2097, 2161, 2096, 0, 0, 0);
		start->getCommandByIndex(1)->_x = s._scrollMin;
		start->getCommandByIndex(1)->_y = 0;
		start->getCommandByIndex(3)->_messageNum = 849;
		start->getCommandByIndex(3)->_x = s._scrollMin + 50;
		start->getCommandByIndex(3)->_y = 20;
		start->getCommandByIndex(4)->_messageNum = 849;
	} else {
		start->getCommandByIndex(1)->_x = s._scrollMax - 800;
		start->getCommandByIndex(1)->_y = 0;
		start->getCommandByIndex(3)->_messageNum = 21;
		start->getCommandByIndex(3)->_x = s._scrollMax - 50;
		start->getCommandByIndex(3)->_y = 20;
		start->getCommandByIndex(4)->_messageNum = 21;
		game._statusBar->setup(2080, kReturnIcons[game._difficulty], 50, 2097, 2161, 2127, 0, 0, 0);
	}

	setObjectFlags(sea->_pictureObjects[0], true, false);
	(new MessageQueue(start, 0, 0))->next();

	for (int i = 0; i < 2; i++)
		sea->update(1);

	setupLayers(game, 1, 1);

	for (int i = 1; i < 5; i++) {
		if (!sea->aniById(900, i))
			sea->enterAni(new AniObject(sea->aniById(900, 0)), true);

		if (!sea->aniById(916, i))
			sea->enterAni(new AniObject(sea->aniById(916, 0)), true);
	}

	s._fishTimer = game.addTimedCommand(new Message(900, 2102, 0, 0, 0, 1, 0, 0, 0), 40, 1008, false, 0);
	s._fishTimer->startAt(-1);

	game._hero->getMovement(2042)->_link = 0;
	game._hero->getMovement(2043)->_link = 0;
	game._hero->getMovement(2049)->_link = 0;
	game._hero->getMovement(2050)->_link = 0;
	progress._exitSide = 1;
	progress._creatureCaught = 0;
	s._sharkActive = 0;
	s._crabMode = kCrabMode[level];

	if (s._crabMode) {
		if (s._crabMode == 1)
			copyQueue(sea, 929, 0)->next();
	} else {
		AniObject *crab = sea->aniById(923, 0);

		Ani::queueMessageQueue(crab, nullptr);
		Ani::hide(crab);
	}

	s._crabDelay = 0;
	s._largeFish = 1;

	SoundList *list = game._sound.list(sea->_sceneId);

	if (list)
		game._sound._music = list->byId(2111);
}

// Scene0842_initStage4 (457E90)
void initStage4(Game &game) {
	State &s = state();
	Progress &progress = game._progressState;

	game._hero = game._scene->aniById(843, 0);
	game._handler = handleMessageStage4;

	Scene *sea = game._scene;

	game._scene = game.sceneById(702);
	game._scene->reset();
	g_ngi->_sceneRect.translate(0, 240);
	copyQueue(game._scene, 1977, 0)->next();
	updateMapPictures(game, 0);

	PictureObject *map = game._scene->pictureById(774, 0);

	setObjectFlags(map, true, false);
	setObjectFlags2(map, true, false);
	game._scene = sea;
	game._startQueue = copyQueue(sea, 15, 0);
	(new MessageQueue(game._startQueue, 0, 0))->next();

	for (int i = 0; i < 2; i++)
		sea->update(1);

	progress._levelDone = 2;
	setupLayers(game, 1, 1);

	for (int i = 918; i <= 920; i++)
		sea->pictureById(i, 0)->setPos(1000, 130);

	for (int i = 24; i <= 26; i++)
		sea->pictureById(i, 0)->setPos(1000, 130);

	PictureObject *picture = sea->pictureById(randomNumber() % 3 + 24, 0);

	picture->setPos(802 - picture->getFullSize().x, 130);
	s._scrollMax = 800;
	s._scrollMin = -4000;
	s._firstRunLimit = -1600;
	sea->pictureById(randomNumber() % 3 + 918, 0)->setPos(s._scrollMin - 20, 130);
	g_ngi->_scrollSpeed = 4;
	game._status = game.sceneById(965);
	game._statusBar->setup(2080, kReturnIconsStage4[game._difficulty], 50, 2097, 2117, 2127, 0, 0, 0);
	s._stage4Flag = 0;
	progress._exitSide = 0;
	progress._creatureCaught = 0;
	s._mineBudget = kMineBudgetStage4[game._difficulty];
	s._sharkFirst = 1;

	if (game._sound.list(sea->_sceneId)) {
		game.sceneById(106);

		SoundList *list = game._sound.list(106);

		if (list)
			game._sound._music = list->byId(1492);
	}
}

} // End of namespace Sea

void registerScene0842(Game &game) {
	game.registerStage(4, Sea::initStage4);
	game.registerStage(15, Sea::initStage15);
}

} // End of namespace Newbarmalei

} // End of namespace NGI
