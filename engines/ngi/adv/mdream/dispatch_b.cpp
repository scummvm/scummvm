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
#include "ngi/adv/mdream/inert_env.h"
#include "ngi/adv/mdream/rules.h"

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

// MSG_CHANGE_POUSE (428573)
void Dispatcher::onChangePouse(Message *msg) {
	AniObject *ani = objectById(msg->_parentId);

	if (ani)
		ani->_initialCounter = 0;
}

// MSG_NOTHING (4220A6)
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

// MSG_CAREFULL (422503)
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

			moveToStaticChecked(hero, (uint16)state);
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
		const int id = (hero->_flags & 8) ? 453 : 452;

		// crash guard: the exe copies the queue of the scene without a test
		if (!queueById(id)) {
			warning("Dispatcher::onCarefull: the scene has no queue %d", id);
			return;
		}

		_env->aniSetMessageQueue(hero, copyQueue(id));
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

// MSG_MOUSE (4227DA)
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
		if (_albumSolvedCount >= albumGamesNeeded() && _chapter != 255 && !_basketApproachWatch) {
			if (czechRules()) {
				if (mouseBasketGate(msg))
					return;
			} else if (hero->pivotX() > _click.x && _click.x < 1910) {
				AniObject *basket = objectById(188);

				if (!basket || !basket->currMovement() || basket->currMovement()->_id != 210)
					return;
			}
		}
	}

	if (_click.x < 200 && msg->_z != 17 && !(czechRules() && msg->_z == 21))
		_click.x = 200;

	if (_heroStateId == 71) {
		const int dx = _click.x - hero->pivotX();

		if (dx > _pt50_20.x)
			_click = Common::Point(hero->pivotX() + _pt50_20.x, hero->pivotY() + _pt50_20.y);
		else if (dx < _ptm50_20.x)
			_click = Common::Point(hero->pivotX() + _ptm50_20.x, hero->pivotY() + _ptm50_20.y);
	}

	if (czechRules() && mouseKeyStep(msg))
		return;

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

// MSG_START_GAME (422BD2)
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

		if (softDeathOnRaven())
			_env->timerRearm(_timers.msg3333);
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
				moveToStaticChecked(hero, (uint16)_heroStateId);
			} else if (hero->_id == 2) {
				_env->aniSetMessageQueue(hero, nullptr);
				moveToStaticChecked(hero, (uint16)(_heroStateId | 0x4000));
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
		if (czechRules())
			_env->queueNext(copyQueue(202));
		else
			queueToObject(188, copyQueue(202));

		_basketSwingReady = 1;

		if (_stageBasketDone) {
			if (czechRules()) {
				startGameBasketAgain();
			} else {
				_env->cdQueueTrack(3);
				postKept(188, 1006);
			}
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
		if (czechRules()) {
			startGameGoatCzech();
			break;
		}

		_env->cdQueueTrack(14);
		_inputEnabled = 0;
		_hero = nullptr;
		_env->clearAniMovements();
		_env->enterScene(288);

		if (_albumSolvedCount < albumGamesNeeded())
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

	if (czechRules()) {
		startGameWolfCzech();
		return;
	}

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

// MSG_END_START (423891)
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

		if (czechRules())
			post(0, 781);

		break;
	case 163:	// BEAR
		_walkRightAllowed = 1;
		_inputEnabled = 1;
		_walkLeftAllowed = 0;

		// the build of 1999 does not queue the track that plays already
		if (!czechRules() || _env->cdCurrentTrack() != 15)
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

// MSG_HIT of the boy, the pot of the hero is taken near the pot (423DAE)
void Dispatcher::hitTakePot(AniObject *hero, MessageQueue *&queue) {
	AniObject *pot = objectById(305);

	if (!pot)
		return;

	const bool mirrored = (hero->_flags & 8) != 0;
	const int potX = pot->pivotX();
	const int heroX = hero->pivotX();

	if (!(ABS(potX - heroX) < 96 || _chapter == 188))
		return;

	if (mirrored ? !(heroX < potX) : !(heroX > potX))
		return;

	queue = copyQueue(mirrored ? 603 : 602);

	Command *command = queue->getCommandByIndex(0);
	const Common::Point potPivot = pot->getSomeXY();
	const Common::Point heroPivot = hero->getSomeXY();
	const int widthDiff = currSize(pot).x - currSize(hero).x;
	const int heightDiff = static_cast<int>(pot->getFullSize().y) - static_cast<int>(hero->getFullSize().y);

	if (command) {
		if (mirrored)
			command->_x = potX + heroPivot.x - 56 + (widthDiff - potPivot.x);
		else
			command->_x = potX + heroPivot.x - potPivot.x + 56;

		command->_y = pot->pivotY() + heroPivot.y + (heightDiff - potPivot.y) + 6;
	}

	heroPose(276, 272, 272);
	_stanceGoDefault = 272;
	_stanceStopDefault = 272;
	_stanceStateDefault = 276;

	if (_chapter == 188) {
		_basketEndArmed = 1;

		AniObject *basket = objectById(188);

		if (basket && !(basket->_flags & 1))
			post(188, 1012);

		_env->timerRearm(_timers.basketEnd);
		_env->timerDisarm(_timers.mushroomBeat);
	}
}

// MSG_HIT of the boy with the pot at hand (4247F1)
void Dispatcher::hitPutPot(AniObject *hero, MessageQueue *&queue) {
	const bool mirrored = (hero->_flags & 8) != 0;

	if (mirrored && ABS(hero->pivotX() - _pt2320_380.x) < 50) {
		_env->timerDisarm(_timers.bearDefault);
		queue = copyQueue(310);
		addCommand(queue, 20, newCommand(163, kCmdMessage, 1068, 0, 0, 0, 0));
		addCommand(queue, 16, newCommand(0, kCmdMessage, 745, 0, 0, 0, 0));
		addCommand(queue, 13, newCommand(0, kCmdMessage, 744, 0, 0, 0, 0));
		_inputEnabled = 0;

		// the build of 2004 counts the basket stage as done
		if (rules2004()) {
			_bearGivePotWatch = 0;
			_stageBasketDone = 1;
		}
	} else {
		queue = copyQueue(mirrored ? 601 : 600);

		AniObject *basket = objectById(188);

		if (!startsBasketOnStop() && basket && hero->pivotX() - currSize(basket).x / 2 - basket->pivotX() < 200
				&& hero->pivotX() - basket->pivotX() > 0 && !_basketStartBlocked) {
			queue->addCommandToEnd(newCommand(305, kCmdHide, 0, 0, 0, 0, 0));
			queue->addCommandToEnd(newCommand(188, kCmdMessage, 1004, 0, 0, 0, 0));
		}
	}

	heroPose(11, 3, 7);
	_stanceGoDefault = 7;
	_stanceStopDefault = 3;
	_stanceStateDefault = 11;
}

// MSG_HIT of the boy (423B1D)
void Dispatcher::hitHero(Message *msg) {
	AniObject *hero = _hero;

	if (!hero)
		return;

	if (_chapter == 163 || _bearClimbArmed) {
		post(163, 1007);
		return;
	}

	if (_chapter == 188) {
		if (_heroStateId == 71) {
			post(2, 2003);
			return;
		}

		if (!msg->_z) {
			post(246, 1007);
			return;
		}
	}

	if (hero->_id == 163) {
		if ((hero->_flags & 1) && hero->currMovement() && hero->currMovement()->_id == 119)
			return;

		_env->aniSetStepMotion(hero, 0, 0, 0, 0, 0);
		_env->aniMoveToStaticChain(hero, 318);
		_env->aniSetMessageQueue(hero, copyQueue(461));
		return;
	}

	const Common::Rect view = viewport();

	if (hero->pivotX() < 400 && !view.left && _stageWolfStarted && _chapter != 255 && _heroStateId != 276
			&& !_cottageEnterWatch && !_stickWalkStarted && !_potPickWatch && _heroStateId != 11) {
		_env->clickStick();
		return;
	}

	const int flags = hero->_flags;

	if ((flags & 1) && (!_stickLatch || (_heroStateId != 71 && _heroStateId != 31)))
		return;

	MessageQueue *queue = nullptr;

	if (_heroStateId == 11) {
		Movement *move = hero->currMovement();

		if (move && (move->_id == 504 || move->_id == 505))
			return;

		if (_stageWolfStarted && _albumSolvedCount >= albumGamesNeeded())
			hitTakePot(hero, queue);

		if (!queue) {
			if (hero->pivotX() < 400 && !view.left && _stageWolfStarted && _chapter != 255 && _heroStateId != 276
					&& !_cottageEnterWatch && !_stickWalkStarted && !_potPickWatch && _env->clickStick())
				return;

			queue = copyQueue((hero->_flags & 8) ? 619 : 618);

			AniObject *mushman = objectById(649);

			if (mushman && (mushman->_flags & 4)) {
				const int mushX = mushman->pivotX();
				const int heroX = hero->pivotX();

				if (ABS(mushX - heroX) < 150 && ABS(mushX - heroX) > 40) {
					if ((mushX < heroX && !(hero->_flags & 8)) || (mushX > heroX && (hero->_flags & 8))) {
						_env->aniGotoMovementEnd(mushman);
						setQueueTail(mushman, copyQueue((mushman->_flags & 8) ? 679 : 678));
					}
				}
			}
		}
	} else if (_heroStateId == 31) {
		Movement *move = (flags & 1) ? hero->currMovement() : nullptr;

		if (move && (move->_id == 424 || move->_id == 425))
			return;

		if (flags & 8) {
			_env->aniMoveToStaticChain(hero, (uint16)(_heroStateId | 0x4000));
			queue = copyQueue(458);
			_lastWalkTarget = Common::Point(hero->pivotX() + _pt30_0.x, hero->pivotY() + _pt30_0.y);
		} else {
			if (hero->pivotX() <= 100)
				return;

			_env->aniMoveToStaticChain(hero, _heroStateId);
			queue = copyQueue(457);
			_lastWalkTarget = Common::Point(hero->pivotX() - _pt30_0.x, hero->pivotY() - _pt30_0.y);
		}
	} else if (_heroStateId == 71) {
		Movement *move = (flags & 1) ? hero->currMovement() : nullptr;

		if (move && (move->_id == 69 || move->_id == 72))
			return;

		if (flags & 8) {
			_env->aniMoveToStaticChain(hero, (uint16)(_heroStateId | 0x4000));
			queue = copyQueue(460);
			_lastWalkTarget = Common::Point(hero->pivotX() + _pt30_0.x, hero->pivotY() + _pt30_0.y);
		} else {
			if (hero->pivotX() <= 100)
				return;

			_env->aniMoveToStaticChain(hero, _heroStateId);
			queue = copyQueue(459);
			_lastWalkTarget = Common::Point(hero->pivotX() - _pt30_0.x, hero->pivotY() - _pt30_0.y);
		}
	} else if (_heroStateId == 276) {
		hitPutPot(hero, queue);
	} else {
		return;
	}

	if (queue) {
		_env->aniSetMessageQueue(hero, queue);
		_stickLatch = 0;
	}
}

// MSG_HIT of the mushroom (4252C2)
void Dispatcher::hitMushroom() {
	AniObject *hero = _hero;

	if (!hero || (hero->_flags & 1))
		return;

	const int staticsId = staticsIdOf(hero);
	bool throwIt = false;

	if (staticsId > 482) {
		if (staticsId > 512) {
			if (staticsId > 16395) {
				if (staticsId == 16866 || staticsId == 16893 || staticsId == 16896 || staticsId == 16899)
					throwIt = true;
			} else if (staticsId == 16395) {
				takeMushroom(hero, 1);
			} else if (staticsId == 515) {
				throwIt = true;
			}
		} else if (staticsId == 512 || staticsId == 509) {
			throwIt = true;
		}
	} else if (staticsId == 482) {
		throwIt = true;
	} else if (staticsId == 11) {
		takeMushroom(hero, -1);
	}

	if (!throwIt)
		return;

	MessageQueue *queue;
	int throwId = 0;
	const bool inRange = _carriedMushroom >= 0 && _carriedMushroom < 4;

	if (hero->_flags & 8) {
		queue = copyQueue(500);

		if (inRange)
			throwId = kThrowMushIdsRight[_carriedMushroom];
	} else {
		queue = copyQueue(490);

		if (inRange)
			throwId = kThrowMushIds[_carriedMushroom];
	}

	Command *command = queue->getCommandByIndex(0);

	if (command)
		command->_messageNum = throwId;

	_env->aniSetMessageQueue(hero, queue);
	_heroStateId = 11;
}

// MSG_HIT of the boy beside a mushroom: the take queue stands on the neighbour (425350 and 425501)
void Dispatcher::takeMushroom(AniObject *hero, int dir) {
	AniObject *neighbour = _env->findNeighbourMushroom(dir);
	MessageQueue *queue = copyQueue(dir < 0 ? 576 : 577);
	Command *command = queue->getCommandByIndex(0);

	if (command) {
		if (neighbour) {
			const int index = mushroomIndexOfId(neighbour->_id & 0xFFFF);
			const int offset = index >= 0 ? kMushroomXOffsets[index] : 0;
			const int neighbourX = neighbour->pivotX();
			const Common::Point heroPivot = hero->getSomeXY();
			const Common::Point neighbourPivot = neighbour->getSomeXY();

			if (dir < 0)
				command->_x = neighbourX + offset + heroPivot.x - neighbourPivot.x;
			else
				command->_x = neighbourX + heroPivot.x + (currSize(neighbour).x - currSize(hero).x - neighbourPivot.x) - offset;
		} else {
			command->_x = hero->pivotX();
		}
	}

	_env->aniSetMessageQueue(hero, queue);
}

// MSG_HIT of a mushroom object (425600)
void Dispatcher::hitMushroomObject(int mushId) {
	AniObject *hero = _hero;

	if (!hero || (hero->_flags & 1) || _heroStateId != 11)
		return;

	AniObject *mushroom = objectById(mushId);
	const int staticsId = staticsIdOf(hero);

	if (mushroom) {
		if (staticsId == 11) {
			if (mushroom->pivotX() > hero->pivotX())
				_env->aniMoveToStaticChain(hero, 16395);
		} else if (staticsId == 16395) {
			if (mushroom->pivotX() < hero->pivotX())
				_env->aniMoveToStaticChain(hero, 11);
		}
	}

	post(246, 1007);
}

// MSG_HIT of the basket (425149)
void Dispatcher::hitBasket() {
	if (_heroStateId == 482 || _heroStateId == 509 || _heroStateId == 512 || _heroStateId == 515) {
		if (_hero && (_hero->_flags & 8))
			post(2, 1018);
		else
			post(246, 1007);

		return;
	}

	AniObject *basket = objectById(188);

	if (!basket || (basket->_flags & 1) || staticsIdOf(basket) != 209)
		return;

	AniObject *first = objectById(464);
	AniObject *second = objectById(470);

	if (first && first->currStatics() && first->currStatics()->_id == 606)
		return;

	if (second && second->currStatics() && second->currStatics()->_id == 606)
		return;

	_env->aniStartMovement(basket, 194, 0, -1, -1);
}

// MSG_HIT of the bear (424E3A)
void Dispatcher::hitBear(Message *msg) {
	AniObject *hero = _hero;

	if (!hero)
		return;

	if (_chapter != 163 || (hero->_flags & 1)) {
		if (_bearClimbArmed && !_walkRightAllowed) {
			_bearClimbArmed = 0;

			MessageQueue *queue = copyQueue(329);

			addCommand(queue, 9, newCommand(0, kCmdMessage, 747, 0, 0, 0, 0));
			addCommand(queue, 4, newCommand(0, kCmdMessage, 746, 0, 0, 0, 0));
			queue->addCommandToEnd(newCommand(0, kCmdMessage, 1069, 0, 0, 0, 0));
			_env->aniGotoMovementEnd(hero);
			_env->aniSetMessageQueue(hero, queue);
			_walkRightAllowed = 1;
			_walkLeftAllowed = 1;
			_inputEnabled = 0;

			// the build of 2004 lets the boy walk on and the camera follow him
			if (rules2004()) {
				_bearPassAllowed = 1;
				_cameraFollowOn = 1;
			}

			// the build of 1999 starts the music at the end of the movement
			if (!czechRules())
				_env->cdQueueTrack(7);
		}

		return;
	}

	_env->timerRearm(_timers.bearDefault);

	MessageQueue *queue;

	if (msg->_z == -1) {
		queue = copyQueue(182);
	} else if (msg->_z != 201) {
		queue = copyQueue(_bearSleepState);

		if (_bearSleepState == 182) {
			_env->timerFire(_timers.bearRelie);
			_env->timerRearm(_timers.bearRelie2);
		}
	} else {
		queue = copyQueue(179);
	}

	_env->aniSetMessageQueue(hero, queue);
	_bearPokes++;
}

// MSG_HIT (423B00)
void Dispatcher::onHit(Message *msg) {
	if (!_inputEnabled && msg->_parentId != 188)
		return;

	const int parent = msg->_parentId;

	if (parent <= 54) {
		if (parent == 54) {
			if (_chapter == 54 && _hero && !(_hero->_flags & 1))
				_env->aniStartMovement(_hero, 119, 0, -1, -1);
		} else if (parent == 2) {
			hitHero(msg);
		}

		return;
	}

	if (parent > 188) {
		if (parent == 246)
			hitMushroom();
		else if (parent == 464 || parent == 470 || parent == 474 || parent == 476)
			hitMushroomObject(parent);

		return;
	}

	if (parent == 188)
		hitBasket();
	else if (parent == 163)
		hitBear(msg);
}

// MSG_END_GAME of the voron (425737)
void Dispatcher::endGameVoron() {
	_inputEnabled = 0;

	if (softDeathOnRaven())
		_env->timerDisarm(_timers.msg3333);

	MessageQueue *queue = new MessageQueue(555);

	if (_ravenSitEnabled)
		queue->addCommandToEnd(newCommand(54, kCmdSetAniQueue, 40, 0, 0, 0, 1));
	else if (czechRules())
		queue->addCommandToEnd(newCommand(54, kCmdSetAniQueue, 1, 0, 0, 0, 1));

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

			if (czechRules())
				heroPose(31, 24, 27);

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
		if (czechRules()) {
			queue = endGameWolfBear(msg);
		} else {
			post(0, 1023);
			queue = copyQueue(593);
			queue->addCommandToEnd(newCommand(255, kCmdMessage, 1010, 0, 0, 0, 0));
			_chapter = 0;
			_env->timerDisarm(_timers.wolfBeat);
		}
	}

	if (wolf)
		_env->aniSetMessageQueue(wolf, queue);
	else
		delete queue;
}

// MSG_END_GAME (4256F9)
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

		if (czechRules())
			queue->addCommandToEnd(newCommand(0, kCmdMessage, 3334, 0, 0, 0, 0));

		if (squirrel) {
			_env->aniGotoMovementEnd(squirrel);
			_env->aniSetMessageQueue(squirrel, queue);
		} else {
			delete queue;
		}

		if (_stageWolfStarted) {
			if (!czechRules())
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
		if (czechRules()) {
			endGameGoatCzech();
			_chapter = 0;
			return;
		}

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

			if (_albumSolvedCount < albumGamesNeeded()) {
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

	if (command && (_hero || czechRules())) {
		// the build of 1999 lets the raven come from the left edge of the screen
		command->_x = czechRules() ? viewport().left - 170 : _hero->pivotX() - 817;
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
	if (_finishedOnce || _potGiven || _albumSolvedCount < albumGamesNeeded()) {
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

// MSG_BEAT (4261FD)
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

// MSG_END_END_GAME (426EC7)
void Dispatcher::onEndEndGame(Message *msg) {
	if (!czechRules() || msg->_parentId != 255 || !_hero || _hero->_id != 163)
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

// MSG_START_MOVE (42703F)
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

	if (squirrelCallOnStop())
		return;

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
	} else if (czechRules() || z < 73 || z > 74 || _heroStateId != 11) {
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

	if (startsBasketOnStop() && (nextId == 11 || nextId == 16395))
		stopMoveStartBasket(_hero);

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

	if (czechRules() && !_wolfBeatAllowed)
		return;

	sendOwned(new Message(255, 1009, 0, 0, 0, 1, 0, 0, 0));

	if (czechRules())
		_inputEnabled = 1;
}

// MSG_STOP_MOVE of the basket (4275B2)
void Dispatcher::stopMoveBasket() {
	if (czechRules()) {
		stopMoveBasketCzech();
		return;
	}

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

// MSG_STOP_MOVE (42722C)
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

		if (czechRules() || _chapter != 115)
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
		else if (czechRules() && z == 317)
			_env->cdPlayTrack(7);
		break;
	}
	case 188:	// BASKET
		stopMoveBasket();
		break;
	case 216: {	// SQUIRREL_1
		if (squirrelCallOnStop()) {
			stopMoveSquirrelCzech();
			break;
		}

		AniObject *squirrel = objectById(228);

		if (!_squirrelCallPending || (squirrel && (squirrel->_flags & 4)))
			break;

		_squirrelCallPending = 0;
		sendOwned(new Message(0, 2910, 0, 0, 0, 1, 0, 0, 0));
		break;
	}
	case 255:	// WOLF
		if (czechRules() && z == 120 && ++_wolfAttackCount >= 4) {
			_wolfAttackWatch = 1;
			_wolfChasesBear = 1;
		}
		break;
	default:
		break;
	}
}

// MSG_LONG_TIME_CAREFULL (42794F)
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

// MSG_LONG_TIME_STICK (427A44)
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

// MSG_DEFAULT (427B39)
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

// MSG_LEFT (427E8C)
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
			moveToStaticChecked(hero, 11);
		}
	}

	_keyReleased = 0;
}

// MSG_RIGHT (4280CB)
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

// MSG_LEFT_END, MSG_RIGHT_END (42833E)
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

// the self test of the handlers of the kinds 999 to 1026

namespace {

const char *const kTimerNames[] = {
	"carefull", "voronFall", "stick", "bearDefault", "mushroomBeat", "stump24", "basketEnd",
	"bearRelie2", "bearRelie", "wolfBeat", "raven3x1050", "stump72", "idle"
};

// An environment that writes down what the handlers ask for
class RecordingEnv : public InertEnv {
public:
	Common::String _log;
	Common::Array<int> _rands;
	Common::Array<int> _bag;
	uint _randPos = 0;
	uint _bagPos = 0;
	MessageQueue *_walk = nullptr;
	AniObject *_neighbour = nullptr;
	int _counters[13] = {};
	char _timerMemory[13] = {};
	int _stageWord = 5;

	TimedCommand *timer(int index) {
		return reinterpret_cast<TimedCommand *>(&_timerMemory[index]);
	}

	void rec(const Common::String &text) {
		if (!_log.empty())
			_log += ";";

		_log += text;
	}

	Common::String timerName(TimedCommand *timer) const {
		const int index = reinterpret_cast<char *>(timer) - _timerMemory;

		return index >= 0 && index < 13 ? kTimerNames[index] : "?";
	}

	static Common::String describe(MessageQueue *queue) {
		if (!queue)
			return "-";

		Common::String text = "[";

		for (uint i = 0; i < queue->getCount(); i++) {
			Command *command = queue->getCommandByIndex(i);

			if (i)
				text += ";";

			text += Common::String::format("%d:%d:%d", command->_cmd, command->_messageNum, command->_parentId);
		}

		return text + "]";
	}

	void tickTimersAndSounds(Message *msg) override {
	}
	void timerRearm(TimedCommand *t) override {
		rec("rearm(" + timerName(t) + ")");
	}
	void timerDisarm(TimedCommand *t) override {
		rec("disarm(" + timerName(t) + ")");
	}
	void timerSetCounter(TimedCommand *t, int value) override {
		rec(Common::String::format("counter(%s,%d)", timerName(t).c_str(), value));
	}
	void timerFire(TimedCommand *t) override {
		rec("fire(" + timerName(t) + ")");
	}
	int timerCounter(TimedCommand *t) override {
		return _counters[reinterpret_cast<char *>(t) - _timerMemory];
	}
	void timerSetCount(TimedCommand *t, int count) override {
		rec(Common::String::format("count(%s,%d)", timerName(t).c_str(), count));
	}
	int crtRand() override {
		return _randPos < _rands.size() ? _rands[_randPos++] : 0;
	}
	int randomBagNext(RandomBag *bag) override {
		return _bagPos < _bag.size() ? _bag[_bagPos++] : 0;
	}
	void releaseIdleSounds(Scene *scene) override {
		rec("sounds");
	}
	void cdQueueTrack(int track) override {
		rec(Common::String::format("cd(%d)", track));
	}
	void saveStage(int stage) override {
		rec(Common::String::format("save(%d)", stage));
	}
	bool restoreStage(int stage) override {
		rec(Common::String::format("restore(%d)", stage));
		return true;
	}
	bool onClick(const Common::Point &pos) override {
		return false;
	}
	void playLoss() override {
		rec("loss");
	}
	void playBearCatch() override {
		rec("catch");
	}
	void setPalette(int fade) override {
		rec(Common::String::format("pal(%d)", fade));
	}
	void enterScene(int sceneId) override {
		rec(Common::String::format("enter(%d)", sceneId));
	}
	MessageQueue *makeWalkQueue(int x, int y) override {
		MessageQueue *queue = _walk;

		_walk = nullptr;
		rec(Common::String::format("walk(%d,%d)", x, y));
		return queue;
	}
	bool clickStick() override {
		rec("stick");
		return false;
	}
	AniObject *findNeighbourMushroom(int dir) override {
		rec(Common::String::format("neighbour(%d)", dir));
		return _neighbour;
	}
	void aniGotoMovementEnd(AniObject *ani) override {
		rec(Common::String::format("gotoend(%d)", ani->_id));
	}
	void aniMoveToStaticChain(AniObject *ani, int staticId) override {
		rec(Common::String::format("chain(%d,%d)", ani->_id, staticId));
	}
	void aniSetMessageQueue(AniObject *ani, MessageQueue *queue) override {
		rec(Common::String::format("setq(%d,%s)", ani->_id, describe(queue).c_str()));
		delete queue;
	}
	void aniMoveToStatic(AniObject *ani, int staticId) override {
		rec(Common::String::format("move(%d,%d)", ani->_id, staticId));
	}
	void aniStartMovement(AniObject *ani, int movementId, int queueId, int x, int y) override {
		rec(Common::String::format("start(%d,%d)", ani->_id, movementId));
	}
	void aniSetStepMotion(AniObject *ani, int x, int y, int stepX, int stepY, int flag) override {
		rec(Common::String::format("step(%d)", ani->_id));
	}
	void aniStopMovementClearAnimEx(AniObject *ani) override {
		rec(Common::String::format("stopclear(%d)", ani->_id));
	}
	void aniShow2(AniObject *ani, int x, int y, int movementId) override {
		rec(Common::String::format("show2(%d,%d,%d,%d)", ani->_id, x, y, movementId));
	}
	void aniUpdate(AniObject *ani) override {
		rec(Common::String::format("update(%d)", ani->_id));
	}
	void aniUnloadMovements(AniObject *ani) override {
		rec(Common::String::format("unload(%d)", ani->_id));
	}
	void queueNext(MessageQueue *queue) override {
		rec("next" + describe(queue));
		delete queue;
	}
	void selectScene(int sceneId) override {
		rec(Common::String::format("select(%d)", sceneId));
	}
	void clearAniMovements() override {
		rec("clearmoves");
	}
	void resetScene() override {
		rec("reset");
	}
	int loadStageWord() override {
		return _stageWord;
	}
	void createFinishedMarker() override {
		rec("marker");
	}
};

// A scene of the test with the objects and the queues the handlers look for
class SceneFixture {
public:
	SceneFixture() {
		_saved = g_ngi->_currentScene;
		_savedRect = g_ngi->_sceneRect;
		_savedSpeed = g_ngi->_scrollSpeed;
		_scene = new Scene(1, nullptr);
		g_ngi->_currentScene = _scene;
		g_ngi->_sceneRect = Common::Rect(0, 0, 639, 479);
		g_ngi->_scrollSpeed = 16;
	}

	~SceneFixture() {
		g_ngi->_currentScene = _saved;
		g_ngi->_sceneRect = _savedRect;
		g_ngi->_scrollSpeed = _savedSpeed;
		delete _scene;
	}

	AniObject *addAni(int id, int x = 0, int y = 0, int flags = 0) {
		AniObject *ani = new AniObject();

		ani->_id = id;
		ani->_flags = flags;
		ani->setPos(x, y);
		_scene->_aniObjects.push_back(ani);
		return ani;
	}

	static Statics *setStatics(AniObject *ani, int id) {
		Statics *statics = new Statics();

		statics->_id = id;
		ani->_staticsList.push_back(statics);
		ani->_staticsId = id;
		return statics;
	}

	static Movement *addMovement(AniObject *ani, int id, bool current, Statics *next = nullptr) {
		Movement *move = new Movement();

		move->_id = id;
		move->_nextStatic = next;
		ani->_movements.push_back(move);

		if (current) {
			ani->_kind = 1;
			ani->_lastMovementId = id;
		}

		return move;
	}

	// a queue of the scene with count message commands, the parameters are 100, 101 ...
	MessageQueue *addQueue(int id, int count) {
		MessageQueue *queue = new MessageQueue(_scene, false, 0);

		queue->_sceneKey = id;

		for (int i = 0; i < count; i++) {
			queue->addCommandToEnd(new Command(0, kCmdMessage, 100 + i, 0, 0, 0, 0, 0, 0, 0));
		}

		_scene->_messageQueues.push_back(queue);
		return queue;
	}

	Scene *_scene;

private:
	Scene *_saved;
	Common::Rect _savedRect;
	int _savedSpeed;
};

struct Run {
	Run() : _fixture(), _dispatcher(&_env) {
		for (int i = 0; i < 13; i++)
			setTimer(i);
	}

	void setTimer(int index) {
		TimedCommand **slots[13] = {
			&_dispatcher.timers().carefull, &_dispatcher.timers().voronFall, &_dispatcher.timers().stick,
			&_dispatcher.timers().bearDefault, &_dispatcher.timers().mushroomBeat, &_dispatcher.timers().stump24,
			&_dispatcher.timers().basketEnd, &_dispatcher.timers().bearRelie2, &_dispatcher.timers().bearRelie,
			&_dispatcher.timers().wolfBeat, &_dispatcher.timers().raven3x1050, &_dispatcher.timers().stump72,
			&_dispatcher.timers().idle
		};

		*slots[index] = _env.timer(index);
	}

	void send(int parent, int kind, int x = 0, int y = 0, int z = 0) {
		Message message(parent, kind, x, y, z, 1, 0, 0, 0);

		_dispatcher.handle(&message, false);
	}

	SceneFixture _fixture;
	RecordingEnv _env;
	Dispatcher _dispatcher;
};

class Checker {
public:
	void expectLog(const char *name, Run &run, const char *expected) {
		if (run._env._log != expected) {
			warning("DT dispatcher B: %s: log <%s>, expected <%s>", name, run._env._log.c_str(), expected);
			_failures++;
		}

		run._env._log.clear();
	}

	void expect(const char *name, bool condition) {
		if (!condition) {
			warning("DT dispatcher B: %s", name);
			_failures++;
		}
	}

	int _failures = 0;
};

} // End of anonymous namespace

bool selfTestDispatchB() {
	Checker check;

	// MSG_CHANGE_POUSE
	{
		Run run;
		AniObject *ani = run._fixture.addAni(7);

		ani->_initialCounter = 5;
		run.send(7, 1026);
		check.expect("change pouse clears the counter", ani->_initialCounter == 0);
		run.send(8, 1026);
		check.expectLog("change pouse of a missing object", run, "");
	}

	// MSG_NOTHING
	{
		Run run;
		AniObject *hero = run._fixture.addAni(2, 100, 380);

		run._fixture.addQueue(582, 2);
		run._fixture.addQueue(892, 1);
		run._dispatcher._hero = hero;
		run._fixture.setStatics(hero, 11);
		run._env._rands.push_back(0);
		run.send(0, 1001);
		check.expectLog("nothing, pockets", run, "setq(2,[17:100:0;17:101:0])");
		run._env._rands.push_back(1);
		run.send(0, 1001);
		check.expectLog("nothing, comb", run, "setq(2,[1:52:2])");
		hero->_flags = 8;
		run._env._rands.push_back(1);
		run.send(0, 1001);
		check.expectLog("nothing, comb to the right", run, "setq(2,[1:53:2])");
		hero->_flags = 1;
		run.send(0, 1001);
		check.expectLog("nothing while the boy walks", run, "");
	}

	// MSG_CAREFULL
	{
		Run run;
		AniObject *hero = run._fixture.addAni(2, 100, 380);

		run._fixture.addQueue(452, 1);
		run._dispatcher._hero = hero;
		run._dispatcher._heroStateId = 11;
		run._dispatcher._stanceStateDefault = 11;
		hero->_flags = 1;
		run.send(2, 1002);
		check.expectLog("careful on the walk", run, "move(2,31)");
		check.expect("careful takes the stance of the stick", run._dispatcher._heroStateId == 31 && run._dispatcher._heroStopId == 24 && run._dispatcher._heroGoId == 27);
		hero->_flags = 1 | 8;
		run._dispatcher._heroStateId = 11;
		run.send(2, 1002);
		check.expectLog("careful on the walk to the right", run, "move(2,16415)");
		hero->_flags = 0;
		run._dispatcher._heroStateId = 31;
		run._env._rands.push_back(0);
		run.send(2, 1002);
		check.expectLog("careful standing", run, "setq(2,[19:11:2])");
		check.expect("careful gives the stance back", run._dispatcher._heroStateId == 11 && run._dispatcher._heroGoId == 7);
		run._dispatcher._stanceStateDefault = 31;
		run._dispatcher._heroStateId = 31;
		run._env._rands.push_back(3);
		run.send(2, 1002);
		check.expectLog("careful stands on the default", run, "setq(2,[19:31:2])");
	}

	// MSG_MOUSE
	{
		Run run;
		AniObject *hero = run._fixture.addAni(2, 500, 380);

		run._dispatcher._hero = hero;
		run._dispatcher._inputEnabled = 1;

		MessageQueue *walk = new MessageQueue(555);

		walk->addCommandToEnd(Dispatcher::newCommand(0, kCmdStartMovement, 9, 0, 0, 0, 1));
		run._env._walk = walk;
		run.send(0, 1003, 100, 50, 1);
		check.expectLog("click walks", run, "walk(200,50);setq(2,[1:9:0])");
		check.expect("click keeps the target", run._dispatcher._lastWalkTarget == Common::Point(200, 50));
		check.expect("click keeps the scroll", run._fixture._scene->_x == 0.0f);

		walk = new MessageQueue(555);
		walk->addCommandToEnd(Dispatcher::newCommand(0, kCmdStartMovement, 9, 0, 0, 0, 1));
		run._env._walk = walk;
		run.send(0, 1003, 30, 50, 1);
		check.expectLog("click at the left edge", run, "walk(200,50);setq(2,[1:9:0])");
		check.expect("click scrolls to the left", run._fixture._scene->_x == -320.0f);

		walk = new MessageQueue(555);
		walk->addCommandToEnd(Dispatcher::newCommand(0, kCmdStartMovement, 9, 0, 0, 0, 1));
		run._env._walk = walk;
		run.send(0, 1003, 600, 50, 1);
		check.expectLog("click at the right edge", run, "walk(600,50);setq(2,[1:9:0])");
		check.expect("click scrolls to the right", run._fixture._scene->_x == 320.0f);

		run._dispatcher._inputEnabled = 0;
		run.send(0, 1003, 100, 50, 1);
		check.expectLog("click without input", run, "");
	}

	// MSG_START_GAME and MSG_END_START
	{
		Run run;
		AniObject *hero = run._fixture.addAni(2, 500, 380);

		run._dispatcher._hero = hero;
		run.send(163, 1004);
		check.expectLog("start of the bear", run, "count(carefull,12)");
		check.expect("start of the bear takes the input", run._dispatcher._inputEnabled == 0);

		run._fixture.addAni(188);
		run._fixture.addAni(216);
		run._fixture.addAni(228);
		run._fixture.addQueue(202, 1);
		run.send(188, 1004);
		check.expectLog("start of the basket", run, "setq(188,[17:100:0]);setq(216,-);setq(228,-);walk(1775,380)");
		check.expect("start of the basket walks", run._dispatcher._lastWalkTarget == Common::Point(1775, 380) && run._dispatcher._inputEnabled == 0);

		run._dispatcher._inputEnabled = 0;
		run._dispatcher._hero = hero;
		run.send(188, 1006);
		check.expectLog("end of the start of the basket", run, "counter(mushroomBeat,-1);disarm(carefull);count(carefull,12)");
		check.expect("end of the start of the basket state", run._dispatcher._chapter == 188 && run._dispatcher._stageBasketDone == 1
				&& run._dispatcher._heroStateId == 11 && run._dispatcher._cameraFollowOn == 0 && run._dispatcher._inputEnabled == 1);
		run.send(54, 1006);
		check.expectLog("end of the start of the stump", run, "rearm(stump72);rearm(stump24)");
		check.expect("end of the start of the stump chapter", run._dispatcher._chapter == 54);
	}

	// MSG_START_MOVE
	{
		Run run;
		AniObject *pot = run._fixture.addAni(305);

		run.send(305, 1011, 0, 0, 306);
		check.expect("the pot shadow", pot->_shadowsOn == 377);
		run.send(305, 1011, 0, 0, 307);
		check.expectLog("start of other movements", run, "");
	}

	// MSG_STOP_MOVE
	{
		Run run;
		AniObject *hero = run._fixture.addAni(2, 500, 380);
		AniObject *bear = run._fixture.addAni(163);
		Statics *stick = run._fixture.setStatics(hero, 71);
		Statics *stand = new Statics();

		stand->_id = 31;
		hero->_staticsList.push_back(stand);
		run._fixture.addMovement(hero, 72, false, stick);
		run._fixture.addMovement(hero, 314, false, stand);
		run._dispatcher._hero = hero;
		run._dispatcher._chapter = 54;
		run.send(54, 1012, 0, 0, 454);
		check.expectLog("stop of the stump", run, "rearm(stump24);rearm(stump72)");
		run.send(2, 1012, 0, 0, 72);
		check.expectLog("stop of the stick hit", run, "rearm(stump72);counter(stick,0)");
		check.expect("stop of the stick hit latch", run._dispatcher._stickLatch == 1);
		run._dispatcher._chapter = 0;
		run._dispatcher._opponentObject = hero;
		run.send(2, 1012, 0, 0, 314);
		check.expectLog("stop of the pot jump", run, "counter(carefull,0)");
		check.expect("stop of the pot jump state", run._dispatcher._potJumpDone == 1 && run._dispatcher._opponentObject == nullptr);
		run.send(163, 1012, 0, 0, 301);
		check.expect("stop of the bear", bear->_shadowsOn == 1);
	}

	// MSG_LONG_TIME_CAREFULL, MSG_LONG_TIME_STICK
	{
		Run run;
		AniObject *hero = run._fixture.addAni(2, 500, 380);

		run._fixture.setStatics(hero, 31);
		run._dispatcher._hero = hero;
		run._dispatcher._heroStateId = 31;
		run._env._rands.push_back(0);
		run.send(0, 1013);
		check.expectLog("long time careful", run, "setq(2,[19:11:2])");
		run._dispatcher._rectListA.push_back(Common::Rect(0, 0, 1000, 1000));
		run._dispatcher._heroStateId = 31;
		run.send(0, 1013);
		check.expectLog("long time careful in a rect", run, "");
		run._dispatcher._rectListA.clear();
		run._dispatcher._heroStateId = 11;
		run.send(0, 1013);
		check.expectLog("long time careful in another state", run, "");
		run.send(0, 1014);
		check.expectLog("long time stick in another state", run, "");
	}

	// MSG_LEFT, MSG_RIGHT, MSG_LEFT_END
	{
		Run run;
		AniObject *hero = run._fixture.addAni(2, 500, 380);

		run._dispatcher._hero = hero;
		run._dispatcher._heroStateId = 11;
		run.send(2, 1018);
		check.expectLog("left", run, "walk(370,400)");
		check.expect("left blocks the key repeat", run._dispatcher._keyReleased == 0);
		run.send(2, 1019);
		check.expectLog("right", run, "walk(630,400)");
		run._dispatcher._walkRightAllowed = 0;
		run.send(2, 1019);
		check.expectLog("right not allowed", run, "");
		run.send(2, 1020);
		check.expect("left end allows the key", run._dispatcher._keyReleased == 1);
		run._fixture.addMovement(hero, 5, true);
		hero->_flags = 8;
		run.send(2, 1021);
		check.expectLog("right end", run, "gotoend(2);move(2,16395)");
	}

	// MSG_DEFAULT
	{
		Run run;
		AniObject *stump = run._fixture.addAni(54);

		run._fixture.addQueue(594, 1);
		run._fixture.addQueue(595, 2);
		run._fixture.addQueue(596, 3);
		run._env._rands.push_back(1);
		run.send(54, 1017);
		check.expectLog("default of the stump", run, "setq(54,[17:100:0;17:101:0])");
		run._env._rands.push_back(0);
		run.send(54, 1017, 0, 0, 1);
		check.expectLog("default of the stump on a beat", run, "");
		(void)stump;
	}

	// MSG_HIT
	{
		Run run;
		AniObject *hero = run._fixture.addAni(2, 500, 380);

		run._fixture.addQueue(457, 1);
		run._fixture.addQueue(458, 2);
		run._fixture.addQueue(618, 1);
		run._fixture.addQueue(576, 1);
		run._dispatcher._hero = hero;
		run._dispatcher._inputEnabled = 1;
		run._dispatcher._chapter = 54;
		run.send(54, 1007);
		check.expectLog("hit of the stump", run, "start(2,119)");
		run._dispatcher._chapter = 0;
		run._dispatcher._heroStateId = 31;
		run._fixture.setStatics(hero, 31);
		run.send(2, 1007);
		check.expectLog("hit of the boy with the stone", run, "chain(2,31);setq(2,[17:100:0])");
		check.expect("hit of the boy target", run._dispatcher._lastWalkTarget == Common::Point(470, 380) && run._dispatcher._stickLatch == 0);
		hero->_flags = 8;
		run.send(2, 1007);
		check.expectLog("hit of the boy to the right", run, "chain(2,16415);setq(2,[17:100:0;17:101:0])");
		check.expect("hit of the boy target to the right", run._dispatcher._lastWalkTarget == Common::Point(530, 380));
		hero->_flags = 0;
		run._dispatcher._heroStateId = 11;
		run.send(2, 1007);
		check.expectLog("hit of the boy bends down", run, "setq(2,[17:100:0])");
		run.send(246, 1007);
		check.expectLog("hit of the mushroom without a mushroom", run, "");
		run._fixture.setStatics(hero, 11);
		run.send(246, 1007);
		check.expectLog("hit of the mushroom takes one", run, "neighbour(-1);setq(2,[17:100:0])");
		check.expect("hit of the mushroom takes the position", run._fixture._scene->findMessageQueue(576)->getCommandByIndex(0)->_x == 500);
	}

	// MSG_BEAT
	{
		Run run;
		AniObject *stump = run._fixture.addAni(54);

		run._fixture.addQueue(68, 2);
		run._dispatcher._chapter = 54;
		run._env._rands.push_back(5);
		run.send(54, 1009);
		check.expectLog("beat of the stump", run, "setq(54,[2:17:54;17:100:0;17:101:0])");
		run.send(54, 1009, 0, 0, 1);
		check.expectLog("beat of the stump with a pause", run, "setq(54,-);setq(54,[2:0:54;17:100:0;17:101:0])");
		stump->_flags = 1;
		run._fixture.addMovement(stump, 62, true);
		run.send(54, 1009);
		check.expectLog("beat of the stump while it strikes", run, "");

		AniObject *hero = run._fixture.addAni(2, 300, 380);

		run._fixture.addQueue(266, 1);
		run._fixture.addQueue(588, 1);
		run._fixture.addAni(255);
		run._dispatcher._hero = hero;
		run._dispatcher._chapter = 255;
		run._dispatcher._attackDone = 1;
		run.send(255, 1009);
		check.expectLog("beat of the wolf", run, "setq(255,[17:100:0;17:1009:255])");
		check.expect("beat of the wolf clears the attack", run._dispatcher._attackDone == 0);
		hero->setPos(2100, 380);
		run.send(255, 1009);
		check.expectLog("beat of the wolf from the right", run, "setq(255,[17:100:0;17:1009:255])");
	}

	// the goats
	{
		Run run;

		run._fixture._scene->_sceneId = 288;
		run._fixture.addQueue(376, 2);
		run._fixture.addQueue(341, 2);
		run._fixture.addQueue(350, 2);
		run._dispatcher._finishedOnce = 1;
		run._env._rands.push_back(7);
		run._env._rands.push_back(0);
		run._env._bag.push_back(4);
		run._env._bag.push_back(2);
		run.send(340, 1009);
		check.expectLog("beat of the goats", run, "next[18:368:0;17:10:0;17:375:0;17:1009:340]");
		check.expect("beat of the goats parents", run._fixture._scene->findMessageQueue(341)->getCommandByIndex(0)->_parentId == Dispatcher::kGoatIds[2]
				&& run._fixture._scene->findMessageQueue(350)->getCommandByIndex(1)->_parentId == Dispatcher::kGoatIds[4]);
		check.expect("beat of the goats are clickable", run._dispatcher._goatsClickable == 1);
	}

	// MSG_END_GAME and MSG_END_END_GAME
	{
		Run run;
		AniObject *hero = run._fixture.addAni(2, 500, 380);

		run._fixture.addAni(54);
		run._fixture.addQueue(67, 2);
		run._dispatcher._hero = hero;
		run._dispatcher._chapter = 54;
		run.send(54, 1008);
		check.expectLog("end of the stump", run, "disarm(stump72);disarm(stump24);setq(54,[17:40:0;17:101:0])");
		check.expect("end of the stump state", run._dispatcher._stumpRound == 1 && run._dispatcher._chapter == 0
				&& run._dispatcher._heroStateId == 31 && run._dispatcher._inputEnabled == 0);
		run._dispatcher._chapter = 54;
		run.send(54, 1008, 0, 0, 1);
		check.expectLog("end of the stump on a catch", run, "disarm(stump72);disarm(stump24);setq(54,[17:0:0;17:62:0;17:1010:54])");
		check.expect("end of the stump on the second round", run._dispatcher._stumpRound == 2);
		run._dispatcher._chapter = 163;
		run.send(163, 1008);
		check.expectLog("end of the bear", run, "save(163);count(carefull,36)");
		check.expect("end of the bear state", run._dispatcher._bearPassed == 1 && run._dispatcher._rectListA.size() == 1
				&& run._dispatcher._rectListB.size() == 2);
		run._dispatcher._chapter = 188;
		run.send(188, 1010);
		check.expectLog("end of the end of the basket", run, "rearm(idle);count(idle,340);cd(12)");
		check.expect("end of the end of the basket state", run._dispatcher._walkLeftAllowed == 1 && run._dispatcher._mushroomsDropped == 0);
		run._dispatcher._chapter = 0;
		run.send(54, 1008);
		check.expectLog("end of an inactive chapter", run, "");
	}

	// the house of the goats
	{
		Run run;
		run._fixture.addAni(2, 500, 380);
		run._fixture.addQueue(762, 1);
		run._dispatcher._hero = nullptr;
		run._dispatcher._chapter = 340;
		run._dispatcher._finishedOnce = 1;
		run.send(340, 1008);
		check.expectLog("end of the goats", run, "select(1);restore(5);pal(1)");
		check.expect("end of the goats state", run._dispatcher._finishedOnce == 0 && run._dispatcher._chapter == 0);
	}

	// MSG_START_GAME of the wolf and MSG_STOP_MOVE of the basket
	{
		Run run;
		AniObject *hero = run._fixture.addAni(2, 500, 380);

		run._fixture.addAni(649);
		run._fixture.addAni(255);
		run._fixture.addQueue(678, 1);
		run._fixture.addQueue(264, 6);
		run._dispatcher._hero = hero;
		run.send(255, 1004);
		check.expectLog("start of the wolf", run, "cd(6);setq(649,[17:100:0]);walk(450,380);setq(2,[18:269:2]);"
				"setq(255,[17:100:0;17:1090:2;17:101:0;17:102:0;17:103:0;17:104:0;17:1006:255;17:105:0;17:1009:255])");
		check.expect("start of the wolf state", run._dispatcher._stageWolfStarted == 1 && run._dispatcher._inputEnabled == 0
				&& run._dispatcher._chapter == 255 && run._dispatcher._wolfAttackWatch == 1 && run._dispatcher._heroStateId == 31
				&& !run._dispatcher._followList.empty() && run._dispatcher._followList.front()->_id == 255);

		run._fixture.addAni(188);
		run._dispatcher._basketEndArmed = 1;
		run._dispatcher._basketEnding = 0;
		run.send(188, 1012);
		check.expectLog("stop of the basket", run, "stopclear(188);setq(188,-);rearm(idle);count(idle,340);cd(11)");
		check.expect("stop of the basket state", run._dispatcher._basketEndArmed == 0 && run._dispatcher._chapter == 0);

		run._fixture.addAni(464);
		run._fixture.addAni(470);
		run._fixture.addAni(216);
		run._fixture.addQueue(217, 14);
		run._dispatcher._basketEndArmed = 1;
		run._dispatcher._basketEnding = 1;
		run.send(188, 1012);
		check.expectLog("stop of the basket with the mushrooms", run, "stopclear(188);setq(188,-);stopclear(464);stopclear(470);setq(216,-);"
				"next[17:100:0;17:101:0;17:102:0;17:639:0;17:103:0;17:104:0;17:105:0;17:106:0;17:107:0;17:108:0;17:109:0;17:872:0;"
				"17:110:0;17:111:0;17:112:0;17:642:0;17:113:0;17:1063:188;17:1010:188]");
		check.expect("stop of the basket sets the flag", run._dispatcher._heroRightOfLookZone == 1);
	}

	debug("DT dispatcher B handlers: %d failures", check._failures);

	return check._failures == 0;
}

} // End of namespace Mdream

} // End of namespace NGI
