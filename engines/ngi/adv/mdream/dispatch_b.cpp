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

#include "common/system.h"
#include "common/util.h"

#include "ngi/ngi.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/mdream/dispatcher.h"

namespace NGI {

namespace Mdream {

// The router of kinds 999 to 1026
bool Dispatcher::partB(Message *msg) {
	switch (msg->_cmd) {
	case 1026:	// MSG_CHANGE_POUSE
		return run(&Dispatcher::onChangePouse, "onChangePouse", msg);
	case 1001:	// MSG_NOTHING
		return run(&Dispatcher::onNothing, "onNothing", msg);
	case 1002:	// MSG_CAREFULL
		return run(&Dispatcher::onCarefull, "onCarefull", msg);
	case 1003:	// MSG_MOUSE
		return run(&Dispatcher::onMouse, "onMouse", msg);
	case 1004:	// MSG_START_GAME
		return run(&Dispatcher::onStartGame, "onStartGame", msg);
	case 1006:	// MSG_END_START
		return run(&Dispatcher::onEndStart, "onEndStart", msg);
	case 1007:	// MSG_HIT
		return run(&Dispatcher::onHit, "onHit", msg);
	case 1008:	// MSG_END_GAME
		return run(&Dispatcher::onEndGame, "onEndGame", msg);
	case 1009:	// MSG_BEAT
		return run(&Dispatcher::onBeat, "onBeat", msg);
	case 1010:	// MSG_END_END_GAME
		return run(&Dispatcher::onEndEndGame, "onEndEndGame", msg);
	case 1011:	// MSG_START_MOVE
		return run(&Dispatcher::onStartMove, "onStartMove", msg);
	case 1012:	// MSG_STOP_MOVE
		return run(&Dispatcher::onStopMove, "onStopMove", msg);
	case 1013:	// MSG_LONG_TIME_CAREFULL
		return run(&Dispatcher::onLongTimeCarefull, "onLongTimeCarefull", msg);
	case 1014:	// MSG_LONG_TIME_STICK
		return run(&Dispatcher::onLongTimeStick, "onLongTimeStick", msg);
	case 1017:	// MSG_DEFAULT
		return run(&Dispatcher::onDefault, "onDefault", msg);
	case 1018:	// MSG_LEFT
		return run(&Dispatcher::onLeft, "onLeft", msg);
	case 1019:	// MSG_RIGHT
		return run(&Dispatcher::onRight, "onRight", msg);
	case 1020:	// MSG_LEFT_END
	case 1021:	// MSG_RIGHT_END
		return run(&Dispatcher::onLeftEnd, "onLeftEnd", msg);
	default:
		return false;
	}
}

// MSG_CHANGE_POUSE (428573) 3380-3385
void Dispatcher::onChangePouse(Message *msg) {
	AniObject *ani = objectById(msg->_parentId);

	if (ani)
		ani->_initialCounter = 0;
}

// MSG_NOTHING (4220A6) 3389-3577
void Dispatcher::onNothing(Message *msg) {
	MessageQueue *queue = new MessageQueue(555);
	bool own = true;
	AniObject *hero = _hero;

	if (!hero || (hero->_flags & 1) || scene()->_sceneId != 1 || hero->_id != 2) {
		delete queue;
		return;
	}

	const int flags = hero->_flags;
	const int staticsId = staticsIdOf(hero);

	if (_heroStateId == 276 && hero->currStatics() && (staticsId == 287 || staticsId == 16671)) {
		queue->addCommandToEnd(newCommand(2, kCmdQueue, (flags & 8) ? 336 : 335, 0, 0, 0, 1));
	} else if (hero->currStatics()) {
		if (staticsId == 11 || staticsId == 16395) {
			if (flags & 8) {
				if (_env->crtRand() % 2 == 0) {
					delete queue;
					own = false;
					queue = copyQueue(583);
				} else {
					queue->addCommandToEnd(newCommand(2, kCmdStartMovement, 53, 0, 0, 0, 1));
				}
			} else {
				if (_env->crtRand() % 2 == 0) {
					delete queue;
					own = false;
					queue = copyQueue(582);
				} else {
					queue->addCommandToEnd(newCommand(2, kCmdStartMovement, 52, 0, 0, 0, 1));
				}
			}
		} else if (staticsId == 31 || staticsId == 16415) {
			delete queue;
			own = false;
			queue = copyQueue((flags & 8) ? 892 : 893);
		}
	}

	if (own)
		registerQueue(queue);

	setQueueTail(hero, queue);
}

// MSG_CAREFULL (422503) 3578-3677
void Dispatcher::onCarefull(Message *msg) {
	if (_stanceStateDefault == _heroStateId)
		heroPose(31, 24, 27);
	else
		heroPose(_stanceStateDefault, _stanceStopDefault, _stanceGoDefault);

	AniObject *hero = _hero;

	if (!hero)
		return;

	if (hero->_flags & 1) {
		Movement *move = hero->currMovement();

		if ((_lastWalkTarget.x == 0 && _lastWalkTarget.y == 0) || (move && reachedX(_lastWalkTarget.x, move->pivotX(), 300))) {
			int state = _heroStateId;

			if (hero->_flags & 8)
				state |= 0x4000;

			_env->aniMoveToStatic(hero, (uint16)state);
			return;
		}

		const int walkLeft = _walkLeftAllowed;
		const int walkRight = _walkRightAllowed;

		_walkLeftAllowed = 1;
		_walkRightAllowed = 1;

		MessageQueue *walk = _env->makeWalkQueue(_lastWalkTarget.x, _lastWalkTarget.y);

		_walkLeftAllowed = walkLeft;
		_walkRightAllowed = walkRight;

		if (walk) {
			registerQueue(walk);
			_env->aniSetMessageQueue(hero, walk);
		}
		return;
	}

	if (_heroStateId == 11 && _env->crtRand() % 4 > 1) {
		MessageQueue *queue = copyQueue((hero->_flags & 8) ? 453 : 452);

		_env->aniSetMessageQueue(hero, queue);
		return;
	}

	MessageQueue *queue = new MessageQueue(555);
	int state = _heroStateId;

	if (hero->_flags & 8)
		state |= 0x4000;

	queue->addCommandToEnd(newCommand(2, kCmdMoveToStatic, state, 0, 0, 0, 1));
	registerQueue(queue);
	_env->aniSetMessageQueue(hero, queue);
}

// MSG_MOUSE (4227DA) 3678-3815
void Dispatcher::onMouse(Message *msg) {
	if (_debugClickBox)
		debug("Click x %d y %d", _click.x, _click.y);

	if (_overlayObject) {
		if (_overlayObject->mouseDown(_click))
			return;

		sendOwned(new Message(0, 1079, 0, 0, 0, 1, 0, 0, 0));
		return;
	}

	if ((msg->_z == 0 && _env->onClick(_click)) || !_inputEnabled)
		return;

	if (msg->_z != 17) {
		_cottageEnterWatch = 0;
		_stickWalkStarted = 0;
	}

	AniObject *hero = _hero;

	if (!hero)
		return;

	if (_chapter == 163) {
		if (hero->pivotX() < _click.x)
			sendOwned(new Message(163, 1008, 0, 0, 1, 1, 0, 0, 0));
	}

	if (_stageWolfStarted) {
		if (_albumSolvedCount >= 3 && _chapter != 255 && !_basketApproachWatch) {
			if (hero->pivotX() > _click.x && _click.x < 1910) {
				AniObject *basket = objectById(188);

				if (!basket || !basket->currMovement() || basket->currMovement()->_id != 210)
					return;
			}
		}
	}

	if (_click.x < 200 && msg->_z != 17)
		_click.x = 200;

	if (_heroStateId == 71) {
		const int dx = _click.x - hero->pivotX();

		if (dx > _pt50_20.x)
			_click = Common::Point(hero->pivotX() + _pt50_20.x, hero->pivotY() + _pt50_20.y);
		else if (dx < _ptm50_20.x)
			_click = Common::Point(hero->pivotX() + _ptm50_20.x, hero->pivotY() + _ptm50_20.y);
	}

	MessageQueue *walk = _env->makeWalkQueue(_click.x, _click.y);

	if (!walk)
		return;

	registerQueue(walk);
	_env->aniSetMessageQueue(hero, walk);
	_lastWalkTarget = _click;

	// the original reads a stack word that nothing has set here: the scroll step stays as it is
	int scroll = static_cast<int>(scene()->_x);
	const Common::Rect view = viewport();

	if (_cameraFollowOn && !(_chapter == 54 && view.right - 300 <= _click.x)) {
		int step = static_cast<int>(scene()->_x);

		if (msg->_x >= 50) {
			if (msg->_x > 590)
				step = 320;
		} else if (_scrollLeftAllowed) {
			step = -320;
		}

		scroll = step - step % g_ngi->_scrollSpeed;
		scene()->_x = scroll;
	}

	if (_ravenSitEnabled && scroll + view.left < 3110 && scroll + view.left + 640 > 3110)
		_env->queueNext(copyQueue(177));
}

// MSG_START_GAME (422BD2) 3816-4292
void Dispatcher::onStartGame(Message *msg) {
	AniObject *hero = _hero;

	switch (msg->_parentId) {
	case 115: {	// VORON
		if (!hero)
			break;

		if (_pt3650_380.x - 10 < hero->pivotX()) {
			MessageQueue *walk = _env->makeWalkQueue(_pt3650_380.x, _pt3650_380.y);

			if (walk) {
				registerQueue(walk);
				_env->aniSetMessageQueue(hero, walk);
			}
		}

		_inputEnabled = 0;
		_opponentObject = objectById(115);

		MessageQueue *queue = copyQueue(123);

		queue->addCommandToEnd(newCommand(115, kCmdMessage, 1006, 0, 0, 0, 0));
		queueToObject(115, queue);
		break;
	}
	case 54:	// STUMP
		_opponentObject = objectById(54);

		if (!hero || !_opponentObject)
			break;

		if (hero->_id == 2)
			_click = Common::Point(_opponentObject->pivotX() - 400, 0);
		else if (hero->_id == 163)
			_click = Common::Point(_opponentObject->pivotX() - 313, 0);

		if (_click.x - 10 <= hero->pivotX()) {
			if (hero->_id == 163) {
				_env->aniSetMessageQueue(hero, nullptr);
				_env->aniMoveToStatic(hero, (uint16)_heroStateId);
			} else if (hero->_id == 2) {
				_env->aniSetMessageQueue(hero, nullptr);
				_env->aniMoveToStatic(hero, (uint16)(_heroStateId | 0x4000));
			}
		} else {
			MessageQueue *walk = _env->makeWalkQueue(_click.x, _click.y);

			if (walk) {
				registerQueue(walk);
				_env->aniSetMessageQueue(hero, walk);
			}
		}

		{
			MessageQueue *queue;

			if (_stumpRound == -1) {
				queue = copyQueue(331);
				_stumpScareCamera = 1;
			} else if (_stumpRound == 0) {
				queue = copyQueue(64);
			} else if (_stumpRound == 1) {
				queue = copyQueue(65);
			} else {
				queue = copyQueue(80);
			}

			addCommand(queue, 3, newCommand(54, kCmdMessage, 1006, 0, 0, 0, 0));
			queueToObject(54, queue);
			_chapter = 54;
		}
		break;
	case 163:	// BEAR
		_inputEnabled = 0;
		_env->timerSetCount(_timers.carefull, 12);
		break;
	case 188:	// BASKET
		queueToObject(188, copyQueue(202));
		_basketSwingReady = 1;

		if (_stageBasketDone) {
			_env->cdQueueTrack(3);
			postKept(188, 1006);
		} else {
			queueToObject(216, nullptr);
			queueToObject(228, nullptr);
			_basketApproachWatch = 1;
			_lastWalkTarget = Common::Point(_pt1875_380.x - 100, _pt1875_380.y);

			MessageQueue *walk = _env->makeWalkQueue(_lastWalkTarget.x, _lastWalkTarget.y);

			if (walk && hero) {
				registerQueue(walk);
				_env->aniSetMessageQueue(hero, walk);
			}

			_inputEnabled = 0;
		}

		_basketEnding = 0;
		_walkLeftAllowed = 0;
		_walkRightAllowed = 0;
		break;
	case 255:	// WOLF
		startGameWolf();
		break;
	case 340:	// GOAT1
		_env->cdQueueTrack(14);
		_inputEnabled = 0;
		_hero = nullptr;
		_env->clearAniMovements();
		_env->enterScene(288);

		if (_albumSolvedCount < 3)
			_env->queueNext(copyQueue(676));

		{
			MessageQueue *queue = copyQueue(368);

			queue->addCommandToEnd(newCommand(340, kCmdMessage, 1009, 0, 0, 0, 0));
			_env->queueNext(queue);
		}

		_env->setPalette(1);

		if (!_finishedOnce)
			_env->createFinishedMarker();

		_env->saveStage(340);
		break;
	default:
		break;
	}
}

void Dispatcher::queueToObject(int id, MessageQueue *queue) {
	AniObject *ani = objectById(id);

	if (ani)
		setQueueTail(ani, queue);
	else
		delete queue;
}

// MSG_START_GAME of the wolf (4231A9)
void Dispatcher::startGameWolf() {
	AniObject *hero = _hero;

	_opponentObject = objectById(255);

	if (!hero)
		return;

	if (_followList.empty() || _followList.front()->_id != 255)
		_followList.push_front(_opponentObject);

	if (hero->_id != 2) {
		if (hero->_id == 163) {
			MessageQueue *queue = copyQueue(590);

			queue->addCommandToEnd(newCommand(255, kCmdMessage, 1009, 0, 0, 0, 0));
			queueToObject(255, queue);
			_env->aniSetMessageQueue(hero, nullptr);
			_env->aniMoveToStatic(hero, 318);
			_bearWolfStarted = 1;
			_env->timerSetCounter(_timers.wolfBeat, -1);
			_wolfHitEnabled = 1;
		}

		_chapter = 255;
		return;
	}

	_wolfHitEnabled = 0;

	if (_stageWolfStarted) {
		queueToObject(255, nullptr);
		_env->aniSetMessageQueue(hero, nullptr);
		_env->cdQueueTrack(6);
		_env->aniMoveToStatic(hero, 16415);
		_stickLatch = 0;
		queueToObject(255, copyQueue(590));
	} else {
		post(0, 845);
		_env->cdQueueTrack(6);

		AniObject *mushman = objectById(649);

		queueToObject(649, copyQueue((mushman && (mushman->_flags & 8)) ? 679 : 678));

		MessageQueue *walk = _env->makeWalkQueue(_pt600_380.x - 150, _pt600_380.y);

		if (!walk)
			walk = new MessageQueue(555);

		walk->addCommandToEnd(newCommand(2, kCmdQueue, 269, 0, 0, 0, 1));
		registerQueue(walk);
		_env->aniSetMessageQueue(hero, walk);

		MessageQueue *queue = copyQueue(264);

		addCommand(queue, 5, newCommand(255, kCmdMessage, 1006, 0, 0, 0, 0));
		addCommand(queue, 1, newCommand(2, kCmdMessage, 1090, 0, 0, 0, 0));
		queue->addCommandToEnd(newCommand(255, kCmdMessage, 1009, 0, 0, 0, 0));
		queueToObject(255, queue);
		_stageWolfStarted = 1;
		_inputEnabled = 0;
	}

	_wolfAttackWatch = 1;
	heroPose(31, 24, 27);
	_chapter = 255;
}

// MSG_END_START (423891) 4293-4384
void Dispatcher::onEndStart(Message *msg) {
	_inputEnabled = 1;
	_chapter = msg->_parentId;

	switch (msg->_parentId) {
	case 54:	// STUMP
		if (_hero && _hero->_id == 163)
			_env->cdQueueTrack(6);
		else
			_opponentObject = objectById(54);

		_env->timerRearm(_timers.stump72);
		_env->timerRearm(_timers.stump24);
		break;
	case 115:	// VORON
		if (_heroStateId == 11)
			post(2, 1002);

		post(115, 1009);
		_opponentObject = objectById(msg->_parentId);
		break;
	case 163:	// BEAR
		_walkRightAllowed = 1;
		_inputEnabled = 1;
		_walkLeftAllowed = 0;
		_env->cdQueueTrack(15);
		break;
	case 188:	// BASKET
		_stageBasketDone = 1;
		heroPose(11, 3, 7);
		post(246, 1009);
		_env->timerSetCounter(_timers.mushroomBeat, -1);
		_cameraFollowOn = 0;
		_env->timerDisarm(_timers.carefull);
		_env->timerSetCount(_timers.carefull, 12);
		break;
	case 255:	// WOLF
		_opponentObject = objectById(msg->_parentId);
		_wolfHitEnabled = 1;
		break;
	default:
		break;
	}
}

// MSG_HIT (423B00) 4385-5335
void Dispatcher::onHit(Message *msg) {
	warning("STUB/untested: Dispatcher::onHit (kind %d) not ported", msg->_cmd);
}

// MSG_END_GAME of the voron (425737)
void Dispatcher::endGameVoron() {
	_inputEnabled = 0;

	MessageQueue *queue = new MessageQueue(555);

	if (_ravenSitEnabled)
		queue->addCommandToEnd(newCommand(54, kCmdSetAniQueue, 40, 0, 0, 0, 1));

	queue->addCommandToEnd(newCommand(115, kCmdMessage, 1010, 0, 0, 0, 0));
	registerQueue(queue);
	queueToObject(54, queue);

	if (_hero && _hero->pivotX() < 3900)
		_stumpPassed = 1;

	if (_stumpPassed)
		_env->saveStage(115);
}

// MSG_END_GAME of the stump (425770)
void Dispatcher::endGameStump(Message *msg) {
	_env->timerDisarm(_timers.stump72);
	_env->timerDisarm(_timers.stump24);

	AniObject *hero = _hero;

	if (!hero)
		return;

	if (hero->_id == 2) {
		_inputEnabled = 0;
		_stumpRound++;

		MessageQueue *queue = copyQueue(67);
		Command *first = queue->getCommandByIndex(0);

		if (msg->_z) {
			if (first)
				first->_messageNum = 0;

			queue->addCommandToEnd(newCommand(54, kCmdMessage, 1010, 0, 0, 0, 0));
		} else if (first) {
			first->_messageNum = 40;
		}

		Command *second = queue->getCommandByIndex(1);

		if (_stumpRound > 1 && second)
			second->_messageNum = 62;

		heroPose(31, 24, 27);
		queueToObject(54, queue);
	} else if (hero->_id == 163) {
		_finalRun = 1;
		_chapter = 0;
		_env->playBearCatch();
	}
}

// MSG_END_GAME of the wolf (425D37)
void Dispatcher::endGameWolf(Message *msg) {
	AniObject *wolf = objectById(255);
	AniObject *hero = _hero;
	MessageQueue *queue = nullptr;

	if (wolf)
		_env->aniGotoMovementEnd(wolf);

	if (!hero) {
		if (wolf)
			_env->aniSetMessageQueue(wolf, nullptr);

		return;
	}

	if (hero->_id == 2) {
		if (msg->_z) {
			_chapter = 0;
			_env->playLoss();
			_env->cdQueueTrack(11);
			_env->setPalette(0);
		} else {
			_inputEnabled = 0;
			_wolfAttackWatch = 0;
			_env->aniGotoMovementEnd(hero);
			_env->aniSetMessageQueue(hero, nullptr);
			queue = copyQueue(268);
			queue->addCommandToEnd(newCommand(255, kCmdMessage, 1010, 0, 0, 0, 0));
			_env->cdQueueTrack(12);
			_env->saveStage(255);
		}

		_opponentObject = nullptr;
		_mushmanAppearStarted = 0;
	} else if (hero->_id == 163) {
		post(0, 1023);
		queue = copyQueue(593);
		queue->addCommandToEnd(newCommand(255, kCmdMessage, 1010, 0, 0, 0, 0));
		_chapter = 0;
		_env->timerDisarm(_timers.wolfBeat);
	}

	if (wolf)
		_env->aniSetMessageQueue(wolf, queue);
	else
		delete queue;
}

// MSG_END_GAME (4256F9) 5336-5710
void Dispatcher::onEndGame(Message *msg) {
	const int parent = msg->_parentId;

	if (_chapter != (uint16)parent && parent != 340)
		return;

	_opponentObject = nullptr;

	if (scene()->_soundList)
		_env->releaseIdleSounds(scene());

	if (parent <= 115) {
		if (parent == 115) {
			endGameVoron();
		} else if (parent == 54) {
			endGameStump(msg);
		}

		_chapter = 0;
		return;
	}

	switch (parent) {
	case 163:	// BEAR
		_walkLeftAllowed = 1;
		_inputEnabled = 1;

		if (msg->_z) {
			_bearEncounterStarted = 0;
		} else {
			_bearPassed = 1;
			_rectListA.push_back(Common::Rect(2200, 350, 3100, 480));

			if (!_rectListB.empty())
				_rectListB.front().left = 2880;
			else
				_rectListB.push_back(Common::Rect(2880, 350, 6000, 480));

			_rectListB.push_back(Common::Rect(0, 350, 2430, 480));
			_basketApproachWatch = 1;
			heroPose(31, 24, 27);
			_env->saveStage(163);
		}

		_env->timerSetCount(_timers.carefull, 36);
		break;
	case 188: {	// BASKET
		_basketEndArmed = 1;
		_basketEnding = 1;
		_inputEnabled = 0;
		_env->timerRearm(_timers.idle);
		_env->timerSetCount(_timers.idle, 720);

		AniObject *mushman = objectById(649);

		if (mushman)
			_followList.push_back(mushman);

		AniObject *squirrel = objectById(228);
		MessageQueue *queue = copyQueue(671);

		addCommand(queue, 2, newCommand(0, kCmdMessage, 640, 0, 0, 0, 0));

		if (squirrel) {
			_env->aniGotoMovementEnd(squirrel);
			_env->aniSetMessageQueue(squirrel, queue);
		} else {
			delete queue;
		}

		if (_stageWolfStarted) {
			_basketStartBlocked = 1;

			AniObject *pot = objectById(305);

			if (pot)
				_env->aniShow2(pot, pot->pivotX(), pot->pivotY(), 306);
		} else {
			_env->saveStage(188);
		}

		_env->timerSetCount(_timers.carefull, 36);
		break;
	}
	case 255:	// WOLF
		endGameWolf(msg);
		break;
	case 340:	// GOAT1
		_hoverObject = nullptr;
		_env->selectScene(1);
		_hero = objectById(2);
		_stickWalkStarted = 0;
		_inputEnabled = 1;

		if (_finishedOnce) {
			_finishedOnce = 0;
			_env->restoreStage(_env->loadStageWord());
			// 426084: the code goes on at the fade (4261DE), the queue of the boy is not set
			_env->setPalette(1);
			_chapter = 0;
			return;
		}

		{
			MessageQueue *queue;

			if (_albumSolvedCount < 3) {
				_stanceGoDefault = 7;
				_stanceStopDefault = 3;
				_stanceStateDefault = 11;
				queue = copyQueue(762);
			} else {
				_stanceStateDefault = 276;
				_stanceGoDefault = 272;
				_stanceStopDefault = 272;
				_basketApproachWatch = 1;
				_bearApproachWatch = 1;

				for (Common::List<Common::Rect>::iterator it = _rectListA.begin(); it != _rectListA.end();) {
					if (it->left == 2200)
						it = _rectListA.erase(it);
					else
						++it;
				}

				_env->cdQueueTrack(11);
				queue = copyQueue(670);
			}

			heroPose(_stanceStateDefault, _stanceStopDefault, _stanceGoDefault);
			_env->resetScene();

			if (_hero)
				_env->aniSetMessageQueue(_hero, queue);
			else
				delete queue;
		}

		_env->setPalette(1);
		_chapter = 0;
		return;
	default:
		break;
	}

	_chapter = 0;
}

// MSG_BEAT of the voron (42638E)
void Dispatcher::beatVoron() {
	if (_chapter != 115)
		return;

	MessageQueue *queue = copyQueue(124);
	Command *command = queue->getCommandByIndex(1);

	if (command && _hero) {
		command->_x = _hero->pivotX() - 817;
		command->_y = 200;

		if (_ravenDiveRandom) {
			if (_env->crtRand() % 2) {
				command->_y = -100;
				_ravenGlidePending = 1;
			} else {
				command->_y = 200;
				_ravenGlidePending = 0;
			}
		}

		if (_env->timerCounter(_timers.raven3x1050) == 2 && !_env->timerCounter(_timers.voronFall)) {
			command->_y = -100;
			_ravenGlidePending = 1;
			_ravenDiveRandom = 1;
		}
	}

	queueToObject(115, queue);
}

// MSG_BEAT of the stump (42624F)
void Dispatcher::beatStump(Message *msg) {
	AniObject *stump = objectById(54);

	if (!stump)
		return;

	if (stump->_flags & 1) {
		if (stump->currMovement() && stump->currMovement()->_id == 62)
			return;

		_env->aniSetMessageQueue(stump, nullptr);

		while (stump->_flags & 1)
			_env->aniUpdate(stump);
	}

	int pause;

	if (msg->_z) {
		pause = 0;
		_env->aniSetMessageQueue(stump, nullptr);
	} else {
		pause = _env->crtRand() % (_stumpPauseMax - _stumpPauseMin) + _stumpPauseMin;
	}

	MessageQueue *queue = copyQueue(68);

	addCommand(queue, 0, newCommand(54, kCmdSetAniQueue, pause, 0, 0, 0, 1));
	_env->aniSetMessageQueue(stump, queue);
}

// MSG_BEAT of the mushroom (4264A5)
void Dispatcher::beatMushroom() {
	AniObject *hero = _hero;

	if (!_inputEnabled || _chapter != 188 || _mushroomsDropped >= 3 || (_mushroomLeftOfHero && _mushroomRightOfHero))
		return;

	if (!hero || !hero->currMovement())
		return;

	const int heroX = hero->pivotX();

	if (_mushroomRightOfHero && heroX - phaseWidth(hero->currMovement()) / 2 - 25 < 1950)
		return;

	if (_mushroomLeftOfHero && phaseWidth(hero->currMovement()) / 2 + heroX + 25 > 2080)
		return;

	int index;

	do {
		index = _env->crtRand() % 4;
	} while (_mushroomUsed[index]);

	const int mushId = kMushroomIds[index];

	_mushroomsDropped++;
	_mushroomUsed[index] = 1;

	AniObject *mushroom = objectById(mushId);
	MessageQueue *queue = copyQueue(kMushShowQueues[index]);
	Command *command = queue->getCommandByIndex(1);

	if (!command) {
		delete queue;
		return;
	}

	for (;;) {
		do {
			command->_x = _env->crtRand() % 230 + 1900;
		} while (hero->pivotX() > command->_x && _mushroomLeftOfHero);

		if (command->_x <= hero->pivotX() || !_mushroomRightOfHero) {
			if (phaseWidth(hero->currMovement()) / 2 + 25 <= ABS(command->_x - hero->pivotX()))
				break;
		}
	}

	queue->addCommandToEnd(newCommand(mushId, kCmdMessage, 2105, 0, 0, 0, 0));
	queue->addCommandToEnd(newCommand(mushId, kCmdMessage, 2104, 0, 0, 0, 0));

	if (mushroom) {
		_env->aniSetMessageQueue(mushroom, queue);
		mushroom->_shadowsOn = 1;
	} else {
		delete queue;
	}

	if (hero->pivotX() <= command->_x) {
		if (hero->pivotX() < command->_x) {
			_mushroomRightOfHero = 1;
			_mushroomSide[index] = 0;
		}
	} else {
		_mushroomLeftOfHero = 1;
		_mushroomSide[index] = 1;
	}
}

// MSG_BEAT of the goats (426C2A)
void Dispatcher::beatGoats() {
	if (_finishedOnce || _potGiven || _albumSolvedCount < 3) {
		MessageQueue *queue = copyQueue(376);
		Command *first = queue->getCommandByIndex(0);
		Command *second = queue->getCommandByIndex(1);
		int goat = 0;

		if (first)
			first->_messageNum = _env->crtRand() % 20 + 3;

		if (_env->crtRand() % 2) {
			if (second)
				second->_messageNum = 341;
		} else {
			if (second)
				second->_messageNum = 375;

			goat = _env->randomBagNext(_randomBag7);
		}

		const int parentOne = kGoatIds[_env->randomBagNext(_randomBag7)];

		debugC(3, kDebugEvents, "goats at %u: %d %d (second %d) solved %d mask %d", g_system->getMillis(), parentOne, kGoatIds[goat], second ? second->_messageNum : 0,
			_albumSolvedCount, _albumSolvedMask);
		setParentIdAll(queueById(341), parentOne);
		setParentIdAll(queueById(350), kGoatIds[goat]);
		addCommand(queue, 0, newCommand(0, kCmdQueue, 368, 0, 0, 0, 1));
		queue->addCommandToEnd(newCommand(340, kCmdMessage, 1009, 0, 0, 0, 0));
		_env->queueNext(queue);
		_goatsClickable = 1;
	} else {
		MessageQueue *queue = copyQueue(677);

		queue->addCommandToEnd(newCommand(340, kCmdMessage, 1008, 0, 0, 0, 0));
		_potGiven = 1;
		_env->queueNext(queue);
	}
}

// MSG_BEAT of the wolf (426800)
void Dispatcher::beatWolf(Message *msg) {
	if (_chapter != 255)
		return;

	AniObject *wolf = objectById(255);
	AniObject *hero = _hero;

	if (!hero)
		return;

	if (hero->_id != 2) {
		if (hero->_id == 163)
			queueToObject(255, copyQueue(588));

		_attackDone = 0;
		return;
	}

	const int heroX = hero->pivotX();
	MessageQueue *queue = nullptr;

	if (heroX >= 2000) {
		if (wolf && wolf->pivotX() - currSize(wolf).x / 2 - 20 > currSize(hero).x / 2 + heroX) {
			queue = copyQueue(894);
			queue->addCommandToEnd(newCommand(0, kCmdQueue, 588, 0, 0, 0, 1));
		} else {
			queue = copyQueue(588);
		}
	} else {
		_wolfLeaveWatch = 0;
		_stoneMayHitWolf = 1;

		if (!msg->_z)
			_wolfHitEnabled = 1;

		if (wolf && wolf->currMovement() && hero->currMovement() &&
				wolf->pivotX() + phaseWidth(wolf->currMovement()) / 2 + 20 < heroX - phaseWidth(hero->currMovement()) / 2) {
			queue = copyQueue(267);
			queue->addCommandToEnd(newCommand(0, kCmdQueue, 266, 0, 0, 0, 1));
		} else {
			queue = copyQueue(266);
		}
	}

	queue->addCommandToEnd(newCommand(255, kCmdMessage, 1009, 0, 0, 0, 0));

	if (wolf)
		_env->aniSetMessageQueue(wolf, queue);
	else
		delete queue;

	_attackDone = 0;
}

// MSG_BEAT (4261FD) 5711-6150
void Dispatcher::onBeat(Message *msg) {
	const int parent = msg->_parentId;

	if (parent <= 115) {
		if (parent == 115) {
			beatVoron();
		} else if (parent == 54 && _chapter == 54) {
			beatStump(msg);
		}

		return;
	}

	if (parent == 246) {
		beatMushroom();
	} else if (parent == 255) {
		beatWolf(msg);
	} else if (parent == 340 && scene()->_sceneId == 288) {
		beatGoats();
	}
}

// MSG_END_END_GAME (426EC7) 6151-6209
void Dispatcher::onEndEndGame(Message *msg) {
	_inputEnabled = 1;

	switch (msg->_parentId) {
	case 54:	// STUMP
		_stumpCarefullEnabled = 1;
		break;
	case 115:	// VORON
		if (_ravenSitEnabled) {
			queueToObject(115, copyQueue(176));
			_walkLeftAllowed = 1;
			_walkRightAllowed = 1;
		}
		break;
	case 188:	// BASKET
		_walkLeftAllowed = 1;
		_walkRightAllowed = 1;
		_cameraFollowOn = 1;
		_env->timerRearm(_timers.idle);
		_env->timerSetCount(_timers.idle, 340);
		_chapter = 0;
		_mushroomsDropped = 0;
		_mushroomUsed[0] = 0;
		_mushroomUsed[1] = 0;
		_mushroomUsed[2] = 0;
		_mushroomUsed[3] = 0;

		if (_stageWolfStarted)
			_env->cdQueueTrack(11);
		else
			_env->cdQueueTrack(12);
		break;
	case 255:	// WOLF
		if (_hero) {
			if (_hero->_id == 2)
				_walkLeftAllowed = 1;
			else if (_hero->_id == 163)
				_cameraFollowOn = 1;
		}

		if (AniObject *wolf = objectById(255))
			_env->aniUnloadMovements(wolf);
		break;
	default:
		break;
	}
}

// MSG_START_MOVE (42703F) 6210-6252
void Dispatcher::onStartMove(Message *msg) {
	if (msg->_parentId != 2) {
		if (msg->_parentId == 305 && msg->_z == 306) {
			AniObject *pot = objectById(305);

			if (pot)
				pot->_shadowsOn = 377;
		}

		return;
	}

	Movement *move = _hero ? _hero->getMovement(msg->_z) : nullptr;

	if (!move)
		return;

	if (move->_flipFlag && ((move->_currMovement && scene()->_x > 0) || (!move->_currMovement && scene()->_x < 0)))
		scene()->_x = 0;

	if (!_potJumpDone)
		return;

	_potJumpDone = 0;

	if (!move->_currMovement || move->_flipFlag || msg->_z == 292)
		return;

	AniObject *squirrel2 = objectById(228);

	if (squirrel2 && (squirrel2->_flags & 3)) {
		_squirrelCallPending = 1;
		return;
	}

	AniObject *squirrel1 = objectById(216);

	if (squirrel1 && (squirrel1->_flags & 3)) {
		_squirrelCallPending = 1;
		return;
	}

	postKept(0, 2910);
}

// MSG_STOP_MOVE of the hero (427232)
void Dispatcher::stopMoveHero(int z) {
	bool afterHit = false;

	if (z > 91) {
		if (z == 314)
			_potJumpDone = 1;
		else if (z == 425)
			afterHit = true;
		else
			_stickLatch = 1;
	} else if (z == 91) {
		if (_chapter == 54 && _env->crtRand() % 3 == 1)
			queueToObject(54, copyQueue(617));
	} else if (z == 72) {
		afterHit = true;
	} else if (z < 73 || z > 74 || _heroStateId != 11) {
		_stickLatch = 1;
	}

	if (afterHit) {
		if (_chapter == 54)
			_env->timerRearm(_timers.stump72);

		_stickLatch = 1;
	}

	if (!_hero)
		return;

	Movement *move = _hero->getMovement(z);

	if (!move || !move->_nextStatic)
		return;

	const int nextId = move->_nextStatic->_id & 0xFFFF;

	if (nextId == 71 || nextId == 16455) {
		_env->timerSetCounter(_timers.stick, 0);
		return;
	}

	if (nextId != 31 && nextId != 16415) {
		_env->timerDisarm(_timers.carefull);
		_env->timerDisarm(_timers.stick);
		return;
	}

	_env->timerSetCounter(_timers.carefull, 0);

	if (!_chapter) {
		_opponentObject = nullptr;
		return;
	}

	if (_chapter != 255)
		return;

	if (_hero->pivotX() <= 2000)
		return;

	sendOwned(new Message(255, 1009, 0, 0, 0, 1, 0, 0, 0));
}

// MSG_STOP_MOVE of the basket (4275B2)
void Dispatcher::stopMoveBasket() {
	if (!_basketEndArmed)
		return;

	_basketEndArmed = 0;

	AniObject *basket = objectById(188);

	if (basket) {
		_env->aniStopMovementClearAnimEx(basket);
		_env->aniSetMessageQueue(basket, nullptr);
	}

	if (!_basketEnding) {
		Message *end = new Message(188, 1010, 0, 0, 0, 0, 0, 0, 0);

		handle(end, false);
		delete end;
		return;
	}

	if (AniObject *mushroom = objectById(464))
		_env->aniStopMovementClearAnimEx(mushroom);

	if (AniObject *mushroom = objectById(470))
		_env->aniStopMovementClearAnimEx(mushroom);

	MessageQueue *queue = copyQueue(217);

	addCommand(queue, 13, newCommand(0, kCmdMessage, 642, 0, 0, 0, 0));
	addCommand(queue, 10, newCommand(0, kCmdMessage, 872, 0, 0, 0, 0));
	addCommand(queue, 3, newCommand(0, kCmdMessage, 639, 0, 0, 0, 0));
	queueToObject(216, nullptr);
	queue->addCommandToEnd(newCommand(188, kCmdMessage, 1063, 0, 0, 0, 0));
	queue->addCommandToEnd(newCommand(188, kCmdMessage, 1010, 0, 0, 0, 0));
	_env->queueNext(queue);
	_heroRightOfLookZone = 1;
}

// MSG_STOP_MOVE (42722C) 6253-6499
void Dispatcher::onStopMove(Message *msg) {
	const int z = msg->_z;

	switch (msg->_parentId) {
	case 2:	// the hero
		stopMoveHero(z);
		break;
	case 54:	// STUMP
		if (_chapter == 54) {
			_env->timerRearm(_timers.stump24);

			if (z == 454)
				_env->timerRearm(_timers.stump72);
		}
		break;
	case 115:	// VORON
		if (z != 116 && z != 143) {
			if (z == 149)
				_env->timerRearm(_timers.raven3x1050);
			break;
		}

		if (_chapter != 115)
			break;

		{
			AniObject *voron = objectById(115);

			if (!voron || voron->pivotX() + voron->getSomeXY().x + 20 >= viewport().left)
				break;
		}

		sendOwned(new Message(115, 1009, 0, 0, 0, 1, 0, 0, 0));
		break;
	case 163: {	// BEAR
		AniObject *bear = objectById(163);

		if (z == 301 && bear)
			bear->_shadowsOn = 1;
		break;
	}
	case 188:	// BASKET
		stopMoveBasket();
		break;
	case 216: {	// SQUIRREL_1
		AniObject *squirrel = objectById(228);

		if (!_squirrelCallPending || (squirrel && (squirrel->_flags & 4)))
			break;

		_squirrelCallPending = 0;
		sendOwned(new Message(0, 2910, 0, 0, 0, 1, 0, 0, 0));
		break;
	}
	default:
		break;
	}
}

// MSG_LONG_TIME_CAREFULL (42794F) 6500-6525
void Dispatcher::onLongTimeCarefull(Message *msg) {
	AniObject *hero = _hero;

	if (_heroStateId != 31 || !hero)
		return;

	const int staticsId = staticsIdOf(hero);

	if (staticsId != 31 && staticsId != 16415)
		return;

	if ((hero->_flags & 1) || (_chapter && _chapter != 163 && _chapter != 188))
		return;

	if (containsPoint(_rectListA, Common::Point(hero->pivotX(), hero->pivotY())))
		return;

	sendOwned(new Message(2, 1002, 0, 0, 0, 1, 0, 0, 0));
}

// MSG_LONG_TIME_STICK (427A44) 6526-6551
void Dispatcher::onLongTimeStick(Message *msg) {
	AniObject *hero = _hero;

	if (_heroStateId != 71 || !hero)
		return;

	const int staticsId = staticsIdOf(hero);

	if (staticsId != 71 && staticsId != 16455)
		return;

	if ((hero->_flags & 1) || (_chapter && _chapter != 163 && _chapter != 188))
		return;

	if (containsPoint(_rectListA, Common::Point(hero->pivotX(), hero->pivotY())))
		return;

	sendOwned(new Message(2, 2003, 0, 0, 0, 1, 0, 0, 0));
}

// MSG_DEFAULT (427B39) 6552-6674
void Dispatcher::onDefault(Message *msg) {
	if (msg->_parentId != 54) {
		if (msg->_parentId == 163) {
			AniObject *bear = objectById(163);

			if (bear && bear != _hero && !(bear->_flags & 1)) {
				const int staticsId = staticsIdOf(bear);

				if (staticsId == 165)
					_env->aniStartMovement(bear, 164, 0, -1, -1);
				else if (staticsId == 297)
					_env->aniStartMovement(bear, 168, 0, -1, -1);
			}
		}

		return;
	}

	AniObject *stump = objectById(54);

	if (!stump)
		return;

	if (!msg->_z || !(_env->crtRand() % 2) || ((stump->_flags & 1) && stump->currMovement() && stump->currMovement()->_id != 575)) {
		if (msg->_z || (stump->_flags & 1))
			return;

		MessageQueue *queue;
		const int pick = _env->crtRand() % 3;

		if (pick == 0)
			queue = copyQueue(594);
		else if (pick == 1)
			queue = copyQueue(595);
		else
			queue = copyQueue(596);

		_env->aniSetMessageQueue(stump, queue);
		return;
	}

	_env->aniSetMessageQueue(stump, nullptr);

	while (stump->_flags & 1)
		_env->aniUpdate(stump);

	if (_hero && _hero->currMovement()) {
		const int moveId = _hero->currMovement()->_id;

		if (moveId == 72 || moveId == 425)
			return;
	}

	if (_env->crtRand() % 2)
		_env->aniSetMessageQueue(stump, copyQueue(528));
	else
		sendOwned(new Message(54, 1009, 0, 0, 1, 1, 0, 0, 0));
}

// MSG_LEFT (427E8C) 6675-6750
void Dispatcher::onLeft(Message *msg) {
	AniObject *hero = _hero;

	if (!hero)
		return;

	if (_walkLeftAllowed || hero->_id == 163) {
		if (msg->_parentId == 2) {
			const Common::Rect view = viewport();
			const int heroX = hero->pivotX();
			const int heroY = hero->pivotY();

			if (_heroStateId == 71)
				_click = Common::Point(heroX + _ptm50_20.x - view.left, heroY + _ptm50_20.y - view.top);
			else
				_click = Common::Point(heroX + _ptm130_20.x - view.left, heroY + _ptm130_20.y - view.top);

			if (_heroStateId == 276 && _keyReleased && _inputEnabled && _walkLeftAllowed)
				_env->aniMoveToStaticChain(hero, (hero->_flags & 8) ? 16660 : 276);

			sendOwned(new Message(0, 1003, _click.x, _click.y, 1, 1, 0, 0, 0));
		}
	} else if (_chapter == 188 && !(hero->_flags & 1)) {
		const int staticsId = staticsIdOf(hero);

		if (staticsId > 16866) {
			if (staticsId == 16893)
				_env->aniStartMovement(hero, 560, 0, 0, 0);
			else if (staticsId == 16896)
				_env->aniStartMovement(hero, 563, 0, 0, 0);
			else if (staticsId == 16899)
				_env->aniStartMovement(hero, 565, 0, 0, 0);
		} else if (staticsId == 16866) {
			_env->aniStartMovement(hero, 487, 0, 0, 0);
		} else if (staticsId == 16395) {
			_env->aniMoveToStatic(hero, 11);
		}
	}

	_keyReleased = 0;
}

// MSG_RIGHT (4280CB) 6751-6843
void Dispatcher::onRight(Message *msg) {
	AniObject *hero = _hero;

	if (!hero)
		return;

	if (!_walkRightAllowed) {
		if (_chapter == 188 && !(hero->_flags & 1)) {
			const int staticsId = staticsIdOf(hero);

			if (staticsId > 482) {
				if (staticsId == 509)
					_env->aniStartMovement(hero, 559, 0, 0, 0);
				else if (staticsId == 512)
					_env->aniStartMovement(hero, 562, 0, 0, 0);
				else if (staticsId == 515)
					_env->aniStartMovement(hero, 564, 0, 0, 0);
			} else if (staticsId == 482) {
				_env->aniStartMovement(hero, 486, 0, 0, 0);
			} else if (staticsId == 11) {
				_env->aniStartMovement(hero, 20, 0, 0, 0);
			}
		}

		_keyReleased = 0;
		return;
	}

	if (msg->_parentId != 2) {
		_keyReleased = 0;
		return;
	}

	const Common::Rect view = viewport();
	const int heroX = hero->pivotX();
	const int heroY = hero->pivotY();

	if (_heroStateId == 71) {
		_click = Common::Point(heroX + _pt50_20.x - view.left, heroY + _pt50_20.y - view.top);
	} else if (hero->_id == 2) {
		_click = Common::Point(heroX + _pt130_20.x - view.left, heroY + _pt130_20.y - view.top);
	} else if (hero->_id == 163) {
		_click = Common::Point(heroX + _pt260_20.x - view.left, heroY + _pt260_20.y - view.top);
	}

	if (_heroStateId == 276 && _keyReleased && _inputEnabled && _walkRightAllowed)
		_env->aniMoveToStaticChain(hero, (hero->_flags & 8) ? 16660 : 276);

	sendOwned(new Message(0, 1003, _click.x, _click.y, 1, 1, 0, 0, 0));
	_keyReleased = 0;
}

// MSG_LEFT_END, MSG_RIGHT_END (42833E) 6844-6920
void Dispatcher::onLeftEnd(Message *msg) {
	AniObject *hero = _hero;

	if (!hero)
		return;

	_keyReleased = 1;

	if (msg->_parentId != 2 || !_inputEnabled)
		return;

	Movement *move = hero->currMovement();

	if (!move)
		return;

	static const uint16 kKeepMovements[] = {
		66, 70, 73, 74, 69, 72, 127, 129, 130, 131, 424, 425, 481, 483, 484, 485, 508, 510, 517, 518,
		511, 513, 519, 520, 514, 516, 521, 522, 119, 187, 314
	};
	bool keep = false;

	for (uint i = 0; i < ARRAYSIZE(kKeepMovements); i++)
		keep |= (uint16)move->_id == kKeepMovements[i];

	if (!keep)
		_env->aniGotoMovementEnd(hero);

	if (_heroStateId == 276) {
		_env->aniSetMessageQueue(hero, copyQueue((hero->_flags & 8) ? 446 : 445));
		return;
	}

	int state = _heroStateId;

	if (hero->_flags & 8)
		state ^= 0x4000;

	_env->aniMoveToStatic(hero, (uint16)state);
}

} // End of namespace Mdream

} // End of namespace NGI
