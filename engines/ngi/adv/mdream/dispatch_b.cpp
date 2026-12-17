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

// MSG_END_GAME (4256F9) 5336-5710
void Dispatcher::onEndGame(Message *msg) {
	warning("STUB/untested: Dispatcher::onEndGame (kind %d) not ported", msg->_cmd);
}

// MSG_BEAT (4261FD) 5711-6150
void Dispatcher::onBeat(Message *msg) {
	warning("STUB/untested: Dispatcher::onBeat (kind %d) not ported", msg->_cmd);
}

// MSG_END_END_GAME (426EC7) 6151-6209
void Dispatcher::onEndEndGame(Message *msg) {
	warning("STUB/untested: Dispatcher::onEndEndGame (kind %d) not ported", msg->_cmd);
}

// MSG_START_MOVE (42703F) 6210-6252
void Dispatcher::onStartMove(Message *msg) {
	warning("STUB/untested: Dispatcher::onStartMove (kind %d) not ported", msg->_cmd);
}

// MSG_STOP_MOVE (42722C) 6253-6499
void Dispatcher::onStopMove(Message *msg) {
	warning("STUB/untested: Dispatcher::onStopMove (kind %d) not ported", msg->_cmd);
}

// MSG_LONG_TIME_CAREFULL (42794F) 6500-6525
void Dispatcher::onLongTimeCarefull(Message *msg) {
	warning("STUB/untested: Dispatcher::onLongTimeCarefull (kind %d) not ported", msg->_cmd);
}

// MSG_LONG_TIME_STICK (427A44) 6526-6551
void Dispatcher::onLongTimeStick(Message *msg) {
	warning("STUB/untested: Dispatcher::onLongTimeStick (kind %d) not ported", msg->_cmd);
}

// MSG_DEFAULT (427B39) 6552-6674
void Dispatcher::onDefault(Message *msg) {
	warning("STUB/untested: Dispatcher::onDefault (kind %d) not ported", msg->_cmd);
}

// MSG_LEFT (427E8C) 6675-6750
void Dispatcher::onLeft(Message *msg) {
	warning("STUB/untested: Dispatcher::onLeft (kind %d) not ported", msg->_cmd);
}

// MSG_RIGHT (4280CB) 6751-6843
void Dispatcher::onRight(Message *msg) {
	warning("STUB/untested: Dispatcher::onRight (kind %d) not ported", msg->_cmd);
}

// MSG_LEFT_END, MSG_RIGHT_END (42833E) 6844-6920
void Dispatcher::onLeftEnd(Message *msg) {
	warning("STUB/untested: Dispatcher::onLeftEnd (kind %d) not ported", msg->_cmd);
}

} // End of namespace Mdream

} // End of namespace NGI
