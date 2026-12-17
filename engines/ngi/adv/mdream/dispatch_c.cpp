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

#include "common/textconsole.h"

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/gfx.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/mdream/dispatcher.h"

namespace NGI {

namespace Mdream {

// The router of kinds from 1027
bool Dispatcher::partC(Message *msg) {
	switch (msg->_cmd) {
	case 1034:	// MSG_BOY_FALL_STUMP
		return run(&Dispatcher::onBoyFallStump, "onBoyFallStump", msg);
	case 1035:	// MSG_ADD_SHADOW
		return run(&Dispatcher::onAddShadow, "onAddShadow", msg);
	case 1040:	// MSG_TEST_HIT
		return run(&Dispatcher::onTestHit, "onTestHit", msg);
	case 1090:	// MSG_REACT
		return run(&Dispatcher::onReact, "onReact", msg);
	case 1049:	// MSG_VORON_ATTACK
		return run(&Dispatcher::onVoronAttack, "onVoronAttack", msg);
	case 1050:	// MSG_VORON_FALL
		return run(&Dispatcher::onVoronFall, "onVoronFall", msg);
	case 1051:	// MSG_BOY_FALL
		return run(&Dispatcher::onBoyFall, "onBoyFall", msg);
	case 1052:	// MSG_BOY_LOOSE
		return run(&Dispatcher::onBoyLoose, "onBoyLoose", msg);
	case 1060:	// MSG_BASKET_START_FALL
		return run(&Dispatcher::onBasketStartFall, "onBasketStartFall", msg);
	case 1063:	// MSG_BOY_Z
		return run(&Dispatcher::onBoyZ, "onBoyZ", msg);
	case 1065:	// MSG_WOLF_FALL
		return run(&Dispatcher::onWolfFall, "onWolfFall", msg);
	case 1068:	// MSG_END_POT
		return run(&Dispatcher::onEndPot, "onEndPot", msg);
	case 1069:	// MSG_END_CLIMB
		return run(&Dispatcher::onEndClimb, "onEndClimb", msg);
	case 1070:	// MSG_INGAME_START_CONSTRUCT
		return run(&Dispatcher::onIngameStartConstruct, "onIngameStartConstruct", msg);
	case 1071:	// MSG_INGAME_START_15
		return run(&Dispatcher::onIngameStart15, "onIngameStart15", msg);
	case 1072:	// MSG_INGAME_START_PAINT
		return run(&Dispatcher::onIngameStartPaint, "onIngameStartPaint", msg);
	case 1073:	// MSG_INGAME_START_PUZZLE
		return run(&Dispatcher::onIngameStartPuzzle, "onIngameStartPuzzle", msg);
	case 1079:	// MSG_INGAME_STOP
		return run(&Dispatcher::onIngameStop, "onIngameStop", msg);
	case 1080:	// MSG_INGAME_FINISH
		return run(&Dispatcher::onIngameFinish, "onIngameFinish", msg);
	case 1112:	// -
		return run(&Dispatcher::onCdTrack3, "onCdTrack3", msg);
	case 1107:	// MSG_BEAR_CHOOSE_HRR
		return run(&Dispatcher::onBearChooseHrr, "onBearChooseHrr", msg);
	case 2020:	// MSG_GOTO_POT
		return run(&Dispatcher::onGotoPot, "onGotoPot", msg);
	case 2021:	// MSG_GOTO_WOLF
		return run(&Dispatcher::onGotoWolf, "onGotoWolf", msg);
	case 2022:	// MSG_GOTO_BEAR
		return run(&Dispatcher::onGotoBear, "onGotoBear", msg);
	case 2023:	// MSG_GOTO_BASKET
		return run(&Dispatcher::onGotoBasket, "onGotoBasket", msg);
	case 2024:	// MSG_GOTO_GIVE_POT
		return run(&Dispatcher::onGotoGivePot, "onGotoGivePot", msg);
	case 2025:	// MSG_GOTO_BEAR_WOLF
		return run(&Dispatcher::onGotoBearWolf, "onGotoBearWolf", msg);
	case 2026:	// MSG_GOTO_BEAR_STUMP
		return run(&Dispatcher::onGotoBearStump, "onGotoBearStump", msg);
	case 2027:	// MSG_GOTO_MUSHMAN
		return run(&Dispatcher::onGotoMushman, "onGotoMushman", msg);
	case 2028:	// MSG_GOTO_END_BASKET
		return run(&Dispatcher::onGotoEndBasket, "onGotoEndBasket", msg);
	case 2029:	// MSG_GOTO_END_WOLF
		return run(&Dispatcher::onGotoEndWolf, "onGotoEndWolf", msg);
	case 2101:	// MSG_MUSH_BAD
	case 2102:	// MSG_MUSH_GOOD
		return run(&Dispatcher::onMushBadGood, "onMushBadGood", msg);
	case 2110:	// MSG_RELIE
		return run(&Dispatcher::onRelie, "onRelie", msg);
	case 2104:	// MSG_UNUSED
		return run(&Dispatcher::onMushUnused, "onMushUnused", msg);
	case 2105:	// MSG_UNUSED_SIDE
		return run(&Dispatcher::onMushUnusedSide, "onMushUnusedSide", msg);
	case 2900:	// MSG_GETOUT_COTTAGE
		return run(&Dispatcher::onGetoutCottage, "onGetoutCottage", msg);
	case 2910:	// MSG_SQ_CALL
		return run(&Dispatcher::onSqCall, "onSqCall", msg);
	case 2987:	// MSG_SHOW_FINAL
		return run(&Dispatcher::onShowFinal, "onShowFinal", msg);
	case 2999:	// MSG_HIDE_GOATS
		return run(&Dispatcher::onHideGoats, "onHideGoats", msg);
	case 3100:	// MSG_SHOW_INGAME_END
		return run(&Dispatcher::onShowIngameEnd, "onShowIngameEnd", msg);
	case 2111:	// MSG_RESTART_RELIE
		return run(&Dispatcher::onRestartRelie, "onRestartRelie", msg);
	case 2880:	// MSG_CHANGE_STATE
		return run(&Dispatcher::onChangeState, "onChangeState", msg);
	case 2010:	// MSG_RESTART_GAME_TOTAL
		return run(&Dispatcher::onRestartGameTotal, "onRestartGameTotal", msg);
	case 2000:	// MSG_MOUSE_MOVE
		return run(&Dispatcher::onMouseMove, "onMouseMove", msg);
	case 2001:	// MSG_MOUSE_UP
		return run(&Dispatcher::onMouseUp, "onMouseUp", msg);
	case 2002:	// MSG_CLICK_OBJECT
		return run(&Dispatcher::onClickObject, "onClickObject", msg);
	case 2003:	// MSG_CHANGE_STICK
		return run(&Dispatcher::onChangeStick, "onChangeStick", msg);
	default:
		return false;
	}
}

namespace {

// MessageQueue_ctor (40A640): an empty queue of the code, put in the global list by the caller
MessageQueue *newEmptyQueue(int id) {
	MessageQueue *queue = new MessageQueue(id);

	Dispatcher::registerQueue(queue);

	return queue;
}

} // End of anonymous namespace

// AniObject_moveToStaticChain (413910), then AniObject_moveToStatic (413820)
void Dispatcher::heroToStatic(int chain, int target) {
	_env->aniMoveToStaticChain(_hero, chain);
	_env->aniMoveToStatic(_hero, target);
}

// MSG_BOY_FALL_STUMP (42859D)
void Dispatcher::onBoyFallStump(Message *msg) {
	if (!_inputEnabled || !_hero)
		return;

	if (_hero->_flags & 1)
		_env->aniGotoMovementEnd(_hero);

	MessageQueue *queue = copyQueue(77);	// BOY_FALL_STUMP
	Command *first = queue->getCommandByIndex(0);
	Command *second = queue->getCommandByIndex(1);

	first->_x = _hero->pivotX();

	if (_chapter == 255)	// WOLF
		first->_y = 361;

	// 82 rProtect, 293 rProtectStick
	const int movement = (_heroStateId == 31 || _heroStateId == 11) ? 82 : 293;

	first->_messageNum = movement;
	second->_messageNum = movement;

	heroPose(31, 24, 27);
	addCmdMsg(queue, 2, 0, 1090);	// MSG_REACT
	_env->aniSetMessageQueue(_hero, queue);
	_inputEnabled = 0;
}

// MSG_ADD_SHADOW (4286EF)
void Dispatcher::onAddShadow(Message *msg) {
	AniObject *ani = objectById(static_cast<uint16>(msg->_parentId));

	if (ani)
		ani->_shadowsOn = 1;
}

// MSG_TEST_HIT (428715): the five blocks run in this order for one message
void Dispatcher::onTestHit(Message *msg) {
	const int parent = static_cast<uint16>(msg->_parentId);

	if (!_hero)
		return;

	if (parent == 426)	// STONE
		testHitStoneTargets();

	testHitRaven(parent);
	testHitWolf(parent);

	if (testHitBearStump())
		return;

	testHitMushroom(parent);
}

// MSG_TEST_HIT, block A: the stone flies over an object it can hit
void Dispatcher::testHitStoneTargets() {
	AniObject *stone = objectById(426);	// STONE
	AniObject *target = nullptr;
	int index = 0;

	if (!stone)
		return;

	for (; index < 4; index++) {
		AniObject *candidate = objectById(kStoneTargets[index]);

		// the bear counts only while it sleeps (S_Sleep)
		if (kStoneTargets[index] == 163 && staticsIdOf(candidate) != 165)
			continue;

		if (candidate && _env->aniPixelOverlap(candidate, stone)) {
			target = candidate;
			break;
		}
	}

	if (!target)
		return;

	_env->startStoneFall(_hero->pivotX() <= target->pivotX() ? -1 : 1);

	switch (kStoneTargets[index]) {
	case 54:	// STUMP
	case 188:	// BASKET
		post(0, 841);	// MSGW_STICK_HIT_STUMP
		break;

	case 163:	// BEAR
	case 255:	// WOLF
		post(0, 842);	// MSGW_STICK_HIT_WOLF
		break;

	default:
		break;
	}
}

// MSG_TEST_HIT, block B: the raven
void Dispatcher::testHitRaven(int parent) {
	if (_chapter != 115 && parent != 115)	// VORON
		return;

	if (parent == 2) {
		post(115, 79);	// MSG_TEST_HIT_BOY
	} else if (parent == 115) {
		AniObject *raven = objectById(115);
		int cell = 0;

		// the raven hurts the boy outside the protect cells of the boy
		if (raven && !_attackDone && _env->aniPixelOverlap(_hero, raven) && !_env->aniPixelOverlapGrid(_hero, raven, cell)) {
			MessageQueue *queue = copyQueue(172);	// VORON_WIN

			cmdMsg(queue, 115, 1009);	// MSG_BEAT
			_env->aniSetMessageQueue(raven, queue);
			post(2, 1051);	// MSG_BOY_FALL
		}
	} else if (parent == 426) {
		AniObject *raven = objectById(115);
		AniObject *stone = objectById(426);

		// rAttack
		if (raven && stone && movementIdOf(raven) == 120 && _env->aniPixelOverlap(raven, stone))
			post(115, 1050);	// MSG_VORON_FALL
	}
}

// MSG_TEST_HIT, block C: the wolf
void Dispatcher::testHitWolf(int parent) {
	if (_chapter != 255)	// WOLF
		return;

	if (parent <= 163) {
		if ((parent == 163 || parent == 2) && _wolfHitEnabled)
			post(255, 79);	// MSG_TEST_HIT_BOY

		return;
	}

	if (parent == 255) {
		wolfTouchesHero();
	} else if (parent == 426 && _wolfHitEnabled) {	// STONE
		AniObject *wolf = objectById(255);
		AniObject *stone = objectById(426);

		if (wolf && stone && _stoneMayHitWolf && _env->aniPixelOverlap(wolf, stone)) {
			_stoneMayHitWolf = 0;
			_env->startStoneFall(1);
			post(0, 842);	// MSGW_STICK_HIT_WOLF
			post(255, 1065);	// MSG_WOLF_FALL
		}
	}
}

// MSG_TEST_HIT, block C: the wolf itself moves
void Dispatcher::wolfTouchesHero() {
	AniObject *wolf = objectById(255);

	if (!wolf || _attackDone)
		return;

	const int heroId = _hero->_id;

	if (heroId == 2) {
		const int heroX = _hero->pivotX();
		const int wolfX = wolf->pivotX();
		MessageQueue *queue;

		if (heroX >= 2000) {
			// the wolf comes from the right
			if (wolfX - _env->aniPivotXY(wolf).x - 15 >= heroX + _env->aniPivotXY(_hero).x)
				return;

			post(2, 1034);	// MSG_BOY_FALL_STUMP
			queue = newEmptyQueue(555);
			queue->addCommandToEnd(newCommand(255, kCmdSetAniQueue, 12, 0, 0, 0, 1));	// rNormStartGo
		} else {
			if (wolfX + _env->aniPivotXY(wolf).x + 15 <= heroX - _env->aniPivotXY(_hero).x)
				return;

			post(2, 1051);	// MSG_BOY_FALL
			queue = newEmptyQueue(555);
			queue->addCommandToEnd(newCommand(255, kCmdSetAniQueue, 24, 0, 0, 0, 1));	// OstGoL
		}

		cmdMsg(queue, 255, 1009);	// MSG_BEAT
		_env->aniSetMessageQueue(wolf, queue);
	} else if (heroId == 163 && _env->aniPixelOverlap(wolf, _hero)	// BEAR
			&& (!(_hero->_flags & 1) || movementIdOf(_hero) != 187)) {	// Protect
		_env->aniMoveToStaticChain(_hero, 318);	// S_BearBoyStop
		_env->aniSetMessageQueue(_hero, copyQueue(592));	// BEAR_PROTECT
		_env->aniSetStepMotion(_hero, 0, 0, -12, 0, 0);
	}
}

// MSG_TEST_HIT, block D: the bear meets the stump, true ends the handler
bool Dispatcher::testHitBearStump() {
	if (_chapter != 54 || _hero->_id != 163)	// STUMP, BEAR
		return false;

	AniObject *stump = objectById(54);

	if (stump && _env->aniPixelOverlap(stump, _hero))
		post(54, 1008);	// MSG_END_GAME

	return true;
}

// MSG_TEST_HIT, block E: a mushroom falls on the basket
void Dispatcher::testHitMushroom(int parent) {
	if (parent != 464 && parent != 470 && parent != 474 && parent != 476)	// MUSH1 to MUSH4
		return;

	AniObject *basket = objectById(188);
	AniObject *mushroom = objectById(parent);
	int cell = 0;

	if (!basket || !mushroom || !_env->aniPixelOverlapGrid(basket, mushroom, cell))
		return;

	if (cell == 495) {	// G_Opening
		testHitMushroomCaught(parent, basket, mushroom);
		return;
	}

	if (cell != 524 && cell != 525)	// G_LeftEdge, G_RightEdge
		return;

	MessageQueue *queue;

	if (cell == 524) {
		queue = copyQueue(526);	// MUSH_FALL_LEFT

		if (_basketSwingReady)
			_env->aniStartMovement(basket, 194, 0, -1, -1);	// Swing
	} else {
		queue = copyQueue(527);	// MUSH_FALL_RIGHT

		if (_basketSwingReady) {
			_env->aniStartAnimEx(basket, 462, 0, -1, -1);	// SwingPlay
			_basketSwingReady = 0;
		}
	}

	setParentIdAll(queue, parent);
	cmdMsg(queue, parent, 2104);	// MSG_UNUSED

	Command *first = queue->getCommandByIndex(0);

	first->_x = mushroom->pivotX();
	first->_y = mushroom->pivotY();
	_env->aniGotoMovementEnd(mushroom);
	_env->aniSetMessageQueue(mushroom, queue);
	post(188, 1062);	// MSG_MUSHROOM_FALL
}

// MSG_TEST_HIT, block E: the mushroom reaches the opening of the basket
void Dispatcher::testHitMushroomCaught(int parent, AniObject *basket, AniObject *mushroom) {
	_env->aniSetMessageQueue(mushroom, nullptr);
	_env->aniHide(mushroom);
	_env->aniStopMovement(mushroom);

	if (_basketSwingReady) {
		_env->aniStartAnimEx(basket, 462, 0, -1, -1);	// SwingPlay
		_basketSwingReady = 0;
	}

	if (parent == 474 || parent == 476) {	// MUSH3, MUSH4
		_badMushId = parent;
		return;
	}

	post(188, 1061);	// MSG_MUSHROOM_IN

	// the timer of 7 x MSG_MUSHROOM_IN: only the first and the sixth mushroom are shown on the swing
	const int count = _env->timerCounter(_timers.basketEnd);

	if (count && count != 6) {
		post(parent, 2104);	// MSG_UNUSED
		return;
	}

	Common::Point pos = _click;

	if (parent == 464)	// MUSH1
		pos = _pt1615_42 + _pt133_244;
	else if (parent == 470)	// MUSH2
		pos = _pt1615_42 + _pt157_244;

	Statics *swing = mushroom->getStatic(606);	// S_Swing

	if (swing)
		pos += swing->getSomeXY();

	_env->aniShow2(mushroom, pos.x, pos.y, 462);
	mushroom->_z = static_cast<int>(basket->_z) - 1;
	_env->aniStartAnimEx(mushroom, 462, 0, -1, -1);

	// the mushroom runs its animation up to the frame of the basket
	int step = 0;

	if (_env->aniMovementFrame(basket) > 0) {
		do {
			step++;
			_env->aniUpdate(mushroom);
		} while (_env->aniMovementFrame(basket) > step);
	}
}

// MSG_REACT (42A7F4)
void Dispatcher::onReact(Message *msg) {
	_inputEnabled = 1;
}

// MSG_VORON_ATTACK (42973C): the offset of rAttack and a point of the raven are not used
void Dispatcher::onVoronAttack(Message *msg) {
	AniObject *raven = objectById(115);	// VORON

	if (!raven)
		return;

	_env->aniSetStepMotion(raven, 0, 0, 0, 0, 0);
	_env->aniGotoMovementEnd(raven);

	MessageQueue *queue = copyQueue(137);	// VORON_ATTACK

	cmdMsg(queue, 115, 1009);	// MSG_BEAT
	_env->aniSetMessageQueue(raven, queue);
	_attackDone = 0;
}

// MSG_VORON_FALL (429865)
void Dispatcher::onVoronFall(Message *msg) {
	AniObject *raven = objectById(115);	// VORON

	if (!raven)
		return;

	MessageQueue *queue = copyQueue(125);	// VORON_FALL

	cmdMsg(queue, 115, 1009);	// MSG_BEAT
	_env->aniGotoMovementEnd(raven);
	_env->aniSetStepMotion(raven, 0, 0, 0, 0, 0);
	_env->aniSetMessageQueue(raven, queue);
	_walkLeftAllowed = 1;
}

// MSG_BOY_FALL (42995C)
void Dispatcher::onBoyFall(Message *msg) {
	if (_inputEnabled && _hero) {
		if (_hero->_flags & 1)
			_env->aniGotoMovementEnd(_hero);

		MessageQueue *queue = copyQueue(126);	// BOY_FALL
		Command *first = queue->getCommandByIndex(0);
		Command *second = queue->getCommandByIndex(1);

		first->_x = _hero->pivotX();

		// 187 Protect, 78 ProtectStick
		const int movement = _heroStateId == 31 ? 187 : 78;

		first->_messageNum = movement;
		second->_messageNum = movement;
		_env->aniSetMessageQueue(_hero, queue);
		heroPose(31, 24, 27);

		if (_chapter == 115)	// VORON
			_walkLeftAllowed = 1;
	}

	_attackDone = 1;
}

// MSG_BOY_LOOSE (429A57)
void Dispatcher::onBoyLoose(Message *msg) {
	if (!_hero)
		return;

	if (_chapter == 54) {	// STUMP
		post(54, 1008);	// MSG_END_GAME
		_env->aniGotoMovementEnd(_hero);

		MessageQueue *queue = copyQueue(345);	// BOY_LOOSE_STUMP

		addCmdMsg(queue, 4, 54, 1010);	// MSG_END_END_GAME
		_env->aniSetMessageQueue(_hero, queue);
		return;
	}

	if (_chapter == 115) {	// VORON
		_env->aniSetMessageQueue(_hero, copyQueue(136));	// BOY_LOOSE_VORON
		_inputEnabled = 0;
		_walkLeftAllowed = 1;
		post(115, 1008);	// MSG_END_GAME
		heroPose(31, 24, 27);
		return;
	}

	if (_chapter != 255 || static_cast<uint16>(msg->_parentId) != 255)	// WOLF
		return;

	AniObject *wolf = objectById(255);

	if (!wolf)
		return;

	_env->aniGotoMovementEnd(wolf);
	_env->aniSetMessageQueue(wolf, nullptr);

	MessageQueue *queue;

	if (_hero->pivotX() >= 2000) {
		_env->aniSetMessageQueue(wolf, copyQueue(898));	// WOLF_WIN_LEFT
		queue = copyQueue(897);	// BOY_LOOSE_WOLF_POT
		cmdMsg(queue, 0, 1090);	// MSG_REACT
		queue->addCommandToEnd(newCommand(255, kCmdMessage, 1008, 0, 0, 1));	// MSG_END_GAME

		// the fifth command shows the boy: the start moves right while the basket is down
		Command *show = queue->getCommandByIndex(4);
		AniObject *basket = objectById(188);

		if (basket && staticsIdOf(basket) == 209) {	// S_BasketLow
			show->_x = 2000;
			show->_y = 368;
			queue->getCommandByIndex(3)->_x = 1600;
		}

		// three solved album games give the pot, 70 pixels right of the boy
		if (_albumSolvedCount >= 3)
			queue->addCommandToEnd(newCommand(305, kCmdShow, 306, show->_x + 70, 376, 50));	// POT, Expand
	} else {
		queue = copyQueue(270);	// BOY_LOOSE_WOLF
		cmdMsg(queue, 0, 2010);	// MSG_RESTART_GAME_TOTAL
	}

	_env->aniGotoMovementEnd(_hero);
	_env->aniSetMessageQueue(_hero, queue);
	_attackDone = 1;
	_inputEnabled = 0;
}

// MSG_BASKET_START_FALL (429FFB)
void Dispatcher::onBasketStartFall(Message *msg) {
	AniObject *basket = objectById(188);	// BASKET

	if (!basket)
		return;

	_env->aniStartMovement(basket, 189, 0, -1, -1);	// Fall

	if (_stageBasketDone)
		return;

	AniObject *squirrel1 = objectById(216);	// SQUIRREL_1
	AniObject *squirrel2 = objectById(228);	// SQUIRREL_2

	if (squirrel1)
		_env->aniSetMessageQueue(squirrel1, nullptr);

	if (squirrel2)
		_env->aniSetMessageQueue(squirrel2, nullptr);

	_inputEnabled = 0;
	_basketEnding = 0;
	_walkLeftAllowed = 0;
	_walkRightAllowed = 0;
	_basketSwingReady = 1;
}

// MSG_BOY_Z (42A093)
void Dispatcher::onBoyZ(Message *msg) {
	if (_hero)
		_hero->_z = msg->_z;
}

// MSG_WOLF_FALL (42A09E)
void Dispatcher::onWolfFall(Message *msg) {
	AniObject *wolf = objectById(255);	// WOLF

	if (!wolf || !_hero)
		return;

	MessageQueue *queue = nullptr;

	if (_hero->_id == 2) {	// BOY
		_env->aniMoveToStaticChain(wolf, 259);	// S_Stop
		queue = copyQueue(265);	// WOLF_FALL
		_wolfLeaveWatch = 1;
		_walkLeftAllowed = 1;
	} else if (_hero->_id == 163) {	// BEAR
		_env->aniMoveToStaticChain(wolf, 16643);	// S_Stop, mirrored
		queue = copyQueue(589);	// WOLF_FALL_RIGHT
		_wolfLeaveWatch = 1;
	}

	_env->aniSetMessageQueue(wolf, queue);

	// the original appends to the missing queue of another hero and crashes
	if (queue)
		cmdMsg(queue, 255, 1009);	// MSG_BEAT
}

// MSG_END_POT (42A227)
void Dispatcher::onEndPot(Message *msg) {
	_stanceStopDefault = 3;
	_stanceStateDefault = 11;
	_inputEnabled = 1;
	_heroStopId = 3;
	_bearApproachWatch = 1;
	_heroStateId = 11;
	_bearClimbArmed = 1;
	_stanceGoDefault = 7;
	_heroGoId = 7;
	_env->saveStage(305);	// POT
}

// MSG_END_CLIMB (42A27C): the bear takes the place of the boy
void Dispatcher::onEndClimb(Message *msg) {
	AniObject *basket = objectById(188);	// BASKET

	if (basket)
		_env->aniUnloadMovements(basket);

	if (_hero)
		_env->aniUnloadMovements(_hero);

	_hero = objectById(163);	// BEAR
	_stanceStateDefault = 318;
	_stanceGoDefault = 320;
	_inputEnabled = 1;
	_stanceStopDefault = 320;
	_stumpRound = -1;
	_heroGoId = 320;
	_heroStopId = 320;
	_heroStateId = 318;
	_walkLeftAllowed = 0;
	_scrollLeftAllowed = 0;
}

// MSG_INGAME_START_CONSTRUCT (42A30F)
void Dispatcher::onIngameStartConstruct(Message *msg) {
	if (_overlayObject)
		return;

	int picture;
	int bits;
	int startKind;

	_hoverObject = nullptr;
	_env->cdQueueRandomTrack();

	switch (msg->_z) {
	case 1:
		picture = 233;	// CONSTR_NUMBERS
		bits = 8;
		startKind = 902;	// MSQW_START_CONSTR_NUM
		break;

	case 2:
		picture = 645;	// CONSTR_LETTERS
		bits = 16;
		startKind = 901;	// MSQW_START_CONSTR_ABC
		break;

	case 3:
		picture = 646;	// CONSTR_NOTES
		bits = 32;
		startKind = 903;	// MSQW_START_CONSTR_NOTES
		break;

	case 4:
		picture = 0;
		bits = 64;
		startKind = 904;	// MSQW_START_CONSTR_ONLY
		break;

	default:
		return;
	}

	AlbumOverlay *overlay = _env->createAlbumOrder(_env->crtRand() % 9, picture);

	_overlayObject = overlay;

	if (overlay)
		_env->albumSetKind(overlay, bits);

	post(0, startKind);
}

// MSG_INGAME_START_15 (42A624)
void Dispatcher::onIngameStart15(Message *msg) {
	_hoverObject = nullptr;

	if (_overlayObject)
		return;

	_env->cdQueueRandomTrack();
	_overlayObject = _env->createAlbumPuzzle15(_env->crtRand() % 9, 3);
}

// MSG_INGAME_START_PAINT (42A694)
void Dispatcher::onIngameStartPaint(Message *msg) {
	_hoverObject = nullptr;

	if (_overlayObject)
		return;

	_env->cdQueueRandomTrack();
	_overlayObject = _env->createAlbumPaint(_env->crtRand() % 9);
}

// MSG_INGAME_START_PUZZLE (42A70C)
void Dispatcher::onIngameStartPuzzle(Message *msg) {
	if (_overlayObject)
		return;

	_hoverObject = nullptr;
	_env->cdQueueRandomTrack();
	_overlayObject = _env->createAlbumJigsaw(_env->crtRand() % 9);
}

// MSG_INGAME_STOP (42A77A)
void Dispatcher::onIngameStop(Message *msg) {
	if (!_overlayObject)
		return;

	_env->cdQueueTrack(14);

	AlbumOverlay *overlay = _overlayObject;

	_overlayDying = overlay;
	_overlayObject = nullptr;
	delete overlay;

	Scene *construct = g_ngi->findScene(232);	// CONSTRUCT

	if (construct && construct->_soundList)
		_env->releaseIdleSounds(construct);
}

// MSG_INGAME_FINISH (42A7DC)
void Dispatcher::onIngameFinish(Message *msg) {
	_albumSolvedCount = 3;
	_albumSolvedMask = 127;
}

// kind 1112 (42A884): the music of the jump into the basket
void Dispatcher::onCdTrack3(Message *msg) {
	_env->cdPlayTrack(3);
}

// MSG_BEAR_CHOOSE_HRR (42A808): the snore sound 1103 to 1106 of the count of the bear timer
void Dispatcher::onBearChooseHrr(Message *msg) {
	const int count = _env->timerCounter(_timers.bearRelie);

	if (!count)
		return;

	post(0, count + 1102);
}

// MSG_GOTO_POT (42BCCC): the stage jumps are not posted by the game
void Dispatcher::onGotoPot(Message *msg) {
	if (scene()->_sceneId != 1)	// FOREST
		return;

	_stageWolfStarted = 1;
	_stageBasketDone = 1;
	_bearPassed = 1;
	_stanceStateDefault = 276;
	_stumpPassed = 1;
	_heroStateId = 276;
	_stanceGoDefault = 272;
	_stanceStopDefault = 272;
	_heroGoId = 272;
	_heroStopId = 272;
	g_ngi->_sceneRect = Common::Rect(0, 0, 639, 479);
	scene()->_x = 0;
	scene()->_y = 0;
	_env->queueNext(copyQueue(268));	// WOLF_END
	_albumSolvedMask = 127;
	post(340, 1004);	// GOAT1, MSG_START_GAME
	_albumSolvedCount = 3;
}

// MSG_GOTO_WOLF (42BE4D)
void Dispatcher::onGotoWolf(Message *msg) {
	if (scene()->_sceneId != 1)	// FOREST
		return;

	_stageBasketDone = 1;
	_bearPassed = 1;
	_stumpPassed = 1;
	_env->queueNext(copyQueue(449));	// WOLF_TO
}

// MSG_GOTO_BEAR (42BECC)
void Dispatcher::onGotoBear(Message *msg) {
	if (scene()->_sceneId != 1)	// FOREST
		return;

	_stumpPassed = 1;
	_env->queueNext(copyQueue(447));	// BEAR_TO
}

// MSG_GOTO_BASKET (42BF43)
void Dispatcher::onGotoBasket(Message *msg) {
	if (scene()->_sceneId != 1)	// FOREST
		return;

	_bearPassed = 1;
	_stumpPassed = 1;
	_env->queueNext(copyQueue(448));	// BASKET_TO
}

// MSG_GOTO_GIVE_POT (42BFBE)
void Dispatcher::onGotoGivePot(Message *msg) {
	if (scene()->_sceneId != 1)	// FOREST
		return;

	_stageWolfStarted = 1;
	_stageBasketDone = 1;
	_bearPassed = 1;
	_stumpPassed = 1;
	_bearApproachWatch = 1;
	_stanceStateDefault = 276;
	_basketApproachWatch = 0;
	_stanceGoDefault = 272;
	_stumpRound = -1;
	_stanceStopDefault = 272;
	_heroGoId = 272;
	_heroStopId = 272;
	_heroStateId = 276;
	_env->queueNext(copyQueue(479));	// GIVE_POT_TO
}

// MSG_GOTO_BEAR_WOLF (42C08B)
void Dispatcher::onGotoBearWolf(Message *msg) {
	if (scene()->_sceneId != 1)	// FOREST
		return;

	_stageWolfStarted = 1;
	_stageBasketDone = 1;
	_bearPassed = 1;
	_stumpPassed = 1;
	post(0, 1069);	// MSG_END_CLIMB
	_env->queueNext(copyQueue(591));	// BEAR_WOLF_TO
}

// MSG_GOTO_BEAR_STUMP (42C174)
void Dispatcher::onGotoBearStump(Message *msg) {
	if (scene()->_sceneId != 1)	// FOREST
		return;

	_bearWolfStarted = 1;
	_stageWolfStarted = 1;
	_stageBasketDone = 1;
	_bearPassed = 1;
	_stumpPassed = 1;
	post(0, 1069);	// MSG_END_CLIMB
	_env->queueNext(copyQueue(480));	// BEAR_STUMP_TO
}

// MSG_GOTO_MUSHMAN (42C263): the basket plays its animation to the end before the queue starts
void Dispatcher::onGotoMushman(Message *msg) {
	if (scene()->_sceneId != 1)	// FOREST
		return;

	_stageBasketDone = 1;
	_bearPassed = 1;
	_stageWolfStarted = 0;
	_stumpPassed = 1;

	AniObject *basket = objectById(188);	// BASKET

	if (!basket || !_hero)
		return;

	_env->aniSetMessageQueue(basket, nullptr);
	_env->aniShow2(basket, 1730, 304, 210);
	_env->aniStartMovement(basket, 210, 0, -1, -1);	// Vira
	_env->cdQueueTrack(12);

	while (basket->_flags & 1)
		_env->aniUpdate(basket);

	_env->aniSetMessageQueue(_hero, nullptr);
	_heroStateId = 11;
	_heroStopId = 3;
	_heroGoId = 7;
	_env->queueNext(copyQueue(659));	// MUSHMAN_TO
}

// MSG_GOTO_END_BASKET (42C383): the timer of the mushrooms fires until it wraps
void Dispatcher::onGotoEndBasket(Message *msg) {
	if (_chapter != 188)	// BASKET
		return;

	if (!_env->timerCounter(_timers.basketEnd))
		_env->timerFire(_timers.basketEnd);

	while (_env->timerCounter(_timers.basketEnd))
		_env->timerFire(_timers.basketEnd);
}

// MSG_GOTO_END_WOLF (42C3D3)
void Dispatcher::onGotoEndWolf(Message *msg) {
	if (_chapter != 255)	// WOLF
		return;

	_chapter = 0;
	_wolfLeaveWatch = 0;
	_wolfAttackWatch = 0;

	if (_hero)
		_env->aniSetMessageQueue(_hero, nullptr);

	AniObject *wolf = objectById(255);	// WOLF

	if (wolf) {
		_env->aniGotoMovementEnd(wolf);
		_env->aniSetMessageQueue(wolf, nullptr);
	}

	_opponentObject = nullptr;
	post(340, 1004);	// GOAT1, MSG_START_GAME
}

// MSG_MUSH_BAD, MSG_MUSH_GOOD (42C493): the first squirrel comments the mushroom
void Dispatcher::onMushBadGood(Message *msg) {
	MessageQueue *queue = copyQueue(534);	// SQ1_TALK
	Command *command = nullptr;

	if (msg->_cmd == 2101) {
		command = newCommand(0, kCmdMessage, 637);	// MSG_SQUIRREL_1_TALK_4
	} else if (msg->_cmd == 2102) {
		// MSG_SQUIRREL_1_TALK_3 or MSG_SQUIRREL_1_TALK_9
		command = newCommand(0, kCmdMessage, _env->crtRand() % 2 ? 636 : 871);
	}

	if (command)
		addCommand(queue, 2, command);

	_env->queueNext(queue);
}

// MSG_RELIE (42C6FB): the bear finishes its movement, then wakes up
void Dispatcher::onRelie(Message *msg) {
	if (static_cast<uint16>(msg->_parentId) != 163)	// BEAR
		return;

	_bearSleepState = 184;

	MessageQueue *queue = copyQueue(180);	// BEAR_RELIE
	AniObject *bear = objectById(163);

	if (!bear)
		return;

	_env->aniSetMessageQueue(bear, nullptr);

	while (bear->_flags & 1)
		_env->aniUpdate(bear);

	setQueueTail(bear, queue);
}

// MSG_UNUSED (42C65E): a mushroom leaves the slots of the basket
void Dispatcher::onMushUnused(Message *msg) {
	const int index = mushroomIndexOfId(static_cast<uint16>(msg->_parentId));

	if (index < 0)
		return;

	if (_mushroomUsed[index]) {
		_mushroomUsed[index] = 0;
		_mushroomsDropped--;
	}
}

// MSG_UNUSED_SIDE (42C688): the side the mushroom was placed on is free again
void Dispatcher::onMushUnusedSide(Message *msg) {
	const int parent = static_cast<int16>(msg->_parentId);

	if (mushroomIndexOfId(parent) < 0)
		return;

	AniObject *mushroom = objectById(static_cast<uint16>(msg->_parentId));

	if (!mushroom)
		return;

	const int index = mushroomIndexOfId(static_cast<uint16>(mushroom->_id));

	if (index < 0)
		return;

	const int side = _mushroomSide[index];

	if (side == 0)
		_mushroomRightOfHero = 0;
	else if (side == 1)
		_mushroomLeftOfHero = 0;
}

// MSG_GETOUT_COTTAGE (42C8C6)
void Dispatcher::onGetoutCottage(Message *msg) {
	post(340, 1008);	// GOAT1, MSG_END_GAME
}

// MSG_SQ_CALL (42C937)
void Dispatcher::onSqCall(Message *msg) {
	AniObject *squirrel = objectById(216);	// SQUIRREL_1
	MessageQueue *queue = copyQueue(534);	// SQ1_TALK

	addCmdMsg(queue, 2, 0, 873);	// MSG_SQUIRREL_1_TALK_11

	if (squirrel)
		_env->aniSetMessageQueue(squirrel, queue);
}

// MSG_SHOW_FINAL (42CA03): the game ends
void Dispatcher::onShowFinal(Message *msg) {
	_env->playFinale();
	_env->fadeOut(0);
	_env->postClose();
	_env->cdStop();
	_appActive = 0;
}

// MSG_HIDE_GOATS (42CA4F): the goats that move are hidden
void Dispatcher::onHideGoats(Message *msg) {
	for (int i = 0; i < 7; i++) {
		AniObject *goat = objectById(kGoatIds[i]);

		if (goat && (goat->_flags & 1)) {
			_env->aniGotoMovementEnd(goat);
			_env->aniSetMessageQueue(goat, nullptr);
			_env->aniHide(goat);
		}
	}
}

// MSG_SHOW_INGAME_END (42CA9C)
void Dispatcher::onShowIngameEnd(Message *msg) {
	if (_overlayObject)
		_overlayObject->autoCheck();
}

// MSG_RESTART_RELIE (42C79D)
void Dispatcher::onRestartRelie(Message *msg) {
	_env->timerRearm(_timers.bearRelie);
}

// MSG_CHANGE_STATE (42C7B4): the key down puts the stick away or changes the stick
void Dispatcher::onChangeState(Message *msg) {
	if (!_stickLatch)
		return;

	if (_heroStateId == 71 && _chapter != 115 && _chapter != 255 && _chapter != 54 && _hero) {	// Stick
		if (staticsIdOf(_hero) & 0x4000)
			heroToStatic(_heroStateId | 0x4000, 16395);	// the mirrored NStop
		else
			heroToStatic(_heroStateId, 11);	// NStop

		_stickLatch = 0;
		_heroStateId = 11;
		_heroGoId = 7;
		_heroStopId = 3;
		return;
	}

	post(2, 2003);	// MSG_CHANGE_STICK
}

// MSG_RESTART_GAME_TOTAL (42BBCE): the wolf caught the boy
void Dispatcher::onRestartGameTotal(Message *msg) {
	if (scene()->_sceneId == 288)	// COTTAGE
		post(340, 1008);	// GOAT1, MSG_END_GAME

	_env->playLoss();
	_env->resetState(1);
	_env->setPalette(0);
	post(0, 3000);	// MSG_GAME_START
}

// MSG_MOUSE_MOVE (42A89C)
void Dispatcher::onMouseMove(Message *msg) {
	if (!_overlayObject) {
		// the cursor over the door of the cottage
		_hoverObject = scene()->_sceneId == 288 && _rectCottageDoor.contains(_click) ? _doorObject : nullptr;
		return;
	}

	if (!_overlayObject->mouseMove(_click))
		post(0, 1079);	// MSG_INGAME_STOP
}

// MSG_MOUSE_UP (41D4FE)
void Dispatcher::onMouseUp(Message *msg) {
	if (!_overlayObject || _overlayObject->mouseUp(_click))
		return;

	post(0, 1079);	// MSG_INGAME_STOP
}

// MSG_CLICK_OBJECT (42AA00): the chain of ranges of the original decides which rows can be reached
void Dispatcher::onClickObject(Message *msg) {
	const int parent = static_cast<uint16>(msg->_parentId);

	if (parent <= 54) {
		if (parent != 54) {
			if (parent != 2)	// BOY
				return;

			post(2, 1007);	// MSG_HIT
		}

		// a click on the boy while the stump is the enemy hits twice
		if (_chapter == 54)	// STUMP
			post(2, 1007);

		return;
	}

	if (parent <= 163) {
		if (parent == 163)	// BEAR
			clickBear();
		else if (parent == 115 && _chapter == 115)	// VORON
			post(2, 1007);

		return;
	}

	if (parent <= 246) {
		if (parent == 246) {	// MUSHROOM
			clickMushroom(parent);
		} else if (parent == 188) {	// BASKET
			post(188, 1007);
		}

		return;
	}

	if (parent <= 305) {
		if (parent == 305)	// POT
			clickPot();
		else if (parent == 255 && _chapter == 255)	// WOLF
			post(2, 1007);

		return;
	}

	if (parent <= 353) {
		if (parent == 353 || parent == 340)	// GOAT3, GOAT1
			clickGoat(parent);

		return;
	}

	if (parent <= 464) {
		if (parent == 464)	// MUSH1
			clickMushroom(parent);
		else if (parent >= 356 && parent <= 360)	// GOAT2, GOAT4 to GOAT7
			clickGoat(parent);

		return;
	}

	switch (static_cast<int16>(parent)) {
	case 470:	// MUSH2
	case 474:	// MUSH3
	case 476:	// MUSH4
		clickMushroom(parent);
		break;

	case 629:	// G_HOLE
		clickHole();
		break;

	case 649:	// MUSHMAN
		clickMushman();
		break;

	case 666:	// HONEY
		clickHoney();
		break;

	default:
		break;
	}
}

// MSG_CLICK_OBJECT: a mushroom hits while the basket is the enemy
void Dispatcher::clickMushroom(int parent) {
	if (_chapter == 188)	// BASKET
		post(parent, 1007);	// MSG_HIT
}

// MSG_CLICK_OBJECT: the bear
void Dispatcher::clickBear() {
	if (_chapter == 163) {	// BEAR
		post(163, 1007);	// MSG_HIT
	} else if (_hero && _hero->_id == 163) {
		post(2, 1007);
	} else if (_bearClimbArmed) {
		if (_walkRightAllowed) {
			// the boy walks to the right edge
			post(2, 1003, 640, 430);	// MSG_MOUSE
			_bearClimbWalkStarted = 1;
			return;
		}

		post(163, 1007);
	} else {
		if (_stageWolfStarted && _inputEnabled) {
			if (_heroStateId == 276) {	// S_PotGoPlace
				_bearGivePotWatch = 1;
				post(0, 1003, 650, 300, 1);	// MSG_MOUSE
				_inputEnabled = 0;
			}

			return;
		}

		if (!_bearApproachWatch)
			return;

		// the boy walks to the left edge
		post(2, 1003, 0, 380);
	}
}

// MSG_CLICK_OBJECT: the pot
void Dispatcher::clickPot() {
	if (!_inputEnabled)
		return;

	if (_chapter == 188) {	// BASKET
		postKept(2, 1007, 0, 0, 305);	// MSG_HIT, the original leaves this message alone
	} else if (_heroStateId == 11) {	// NStop
		AniObject *pot = objectById(305);	// POT

		if (!pot)
			return;

		const Common::Rect view = viewport();

		post(2, 1003, pot->pivotX() - view.left, pot->pivotY() + 17 - view.top);	// MSG_MOUSE
		_potPickWatch = 1;
	}
}

// MSG_CLICK_OBJECT: a goat hides and speaks
void Dispatcher::clickGoat(int parent) {
	if (!_goatsClickable)
		return;

	AniObject *goat = objectById(parent);
	MessageQueue *hide = copyQueue(349);	// GOAT_HIDE

	setParentIdAll(hide, parent);

	if (goat) {
		_env->aniGotoMovementEnd(goat);
		_env->aniSetMessageQueue(goat, hide);
	}

	MessageQueue *speech = _env->makeGoatSpeechQueue(parent);

	if (speech) {
		speech->addCommandToEnd(newCommand(parent, kCmdSetAniQueue, 2, 0, 0, 0, 1));
		cmdMsg(speech, 0, 2999);	// MSG_HIDE_GOATS
		cmdMsg(speech, 340, 1009);	// GOAT1, MSG_BEAT
		_env->queueNext(speech);
	}

	_goatsClickable = 0;
}

// MSG_CLICK_OBJECT: the hole of the squirrels
void Dispatcher::clickHole() {
	AniObject *squirrel2 = objectById(228);	// SQUIRREL_2

	if (!squirrel2)
		return;

	// the squirrel is out of sight, or rests (S_Empty2)
	if ((squirrel2->_flags & 4) && !(staticsIdOf(squirrel2) == 230 && !(squirrel2->_flags & 1)))
		return;

	AniObject *squirrel1 = objectById(216);	// SQUIRREL_1

	if (!squirrel1)
		return;

	// S_Empty1
	if ((squirrel1->_flags & 4) && !(staticsIdOf(squirrel1) == 219 && !(squirrel1->_flags & 1)))
		return;

	MessageQueue *queue = nullptr;

	if (_env->crtRand() % 2)
		queue = copyQueue(763);	// SQ2_LOOK
	else
		queue = copyQueue(536);	// SQ1_LOOK

	AniObject *basket = objectById(188);	// BASKET

	// the look is in front of the basket (z 30) while it hangs on the tree (S_Basket)
	queue->getCommandByIndex(0)->_z = staticsIdOf(basket) == 213 ? 30 : 0;
	_env->queueNext(queue);
}

// MSG_CLICK_OBJECT: the mushman
void Dispatcher::clickMushman() {
	AniObject *mushman = objectById(649);	// MUSHMAN

	if (!mushman)
		return;

	const int flags = mushman->_flags;
	const int statics = staticsIdOf(mushman);

	// he rests when he stands (S_Mush, mirrored)
	if ((flags & 1) || (statics != 190 && statics != 16574)) {
		// while he plays the hand nothing happens (PlayHand)
		if (!(flags & 1) || movementIdOf(mushman) != 651) {
			_env->aniGotoMovementEnd(mushman);

			MessageQueue *queue = copyQueue(697);	// MUSHMAN_HONOUR

			queue->getCommandByIndex(0)->_x = mushman->pivotX();
			_env->aniSetMessageQueue(mushman, queue);
		}

		return;
	}

	MessageQueue *queue = copyQueue((flags & 8) ? 679 : 678);

	cmdMsg(queue, 649, 695);	// MSG_MUSHMAN_SHOW
	_env->queueNext(queue);
}

// MSG_CLICK_OBJECT: the honey pot advances one phase and sends the message of the phase
void Dispatcher::clickHoney() {
	AniObject *honey = objectById(666);	// HONEY

	if (!honey)
		return;

	int kind;

	if (_env->aniHasMovement(honey)) {
		if (_env->aniGotoNextFrame(honey)) {
			kind = _env->aniMovementPhaseKind(honey);
		} else {
			_env->queueNext(copyQueue(676));	// HONEY_SHOW
			kind = _env->aniStaticsKind(honey);
		}
	} else {
		_env->aniStartMovement(honey, 667, 0, -1, -1);	// Jump
		_env->aniStopMovement(honey);
		kind = _env->aniMovementPhaseKind(honey);
	}

	if (kind)
		post(666, kind);
}

// MSG_CHANGE_STICK (42B97E): NStop, OStop and Stick follow each other
void Dispatcher::onChangeStick(Message *msg) {
	if (!_inputEnabled || !_hero || _hero->_id != 2 || !_stickLatch)	// BOY
		return;

	if (_chapter == 163) {	// BEAR
		switch (_bearSleepState) {
		case 179:	// BEAR_SLEEP2
			_bearSleepState = 182;
			_env->timerRearm(_timers.bearRelie);
			break;

		case 181:	// BEAR_SLEEP1
			_bearSleepState = 179;
			break;

		case 182:	// BEAR_SLEEP3
			_bearSleepState = 181;
			break;

		default:
			break;
		}

		post(0, 700);	// MSGWAV_BOY_TAKE_STIC
		return;
	}

	if (_heroStateId > 31) {
		if (_heroStateId != 71) {	// Stick
			if (_heroStateId == 276) {	// S_PotGoPlace
				const int flags = _hero->_flags;

				if (flags & 1) {
					const int movement = movementIdOf(_hero);

					// the boy puts the pot or jumps into the basket: no change
					if (movement != 291 && movement != 292 && movement != 314) {
						if (flags & 8)
							heroToStatic(_heroStateId | 0x4000, 16671);
						else
							heroToStatic(_heroStateId, 287);	// S_PotStop
					}
				}
			}

			_stickLatch = 0;
			return;
		}
	} else {
		if (_heroStateId == 31) {	// OStop: take the stick
			if (_hero->_flags & 8)
				heroToStatic(16415, 16455);
			else
				heroToStatic(31, 71);	// Stick

			_heroStateId = 71;
			_heroStopId = 127;
			_heroGoId = 130;
			_stickLatch = 0;
			return;
		}

		if (_heroStateId != 11) {	// NStop
			_stickLatch = 0;
			return;
		}
	}

	// from NStop or Stick to the careful pose OStop
	if (staticsIdOf(_hero) & 0x4000)
		heroToStatic(_heroStateId | 0x4000, 16415);
	else
		heroToStatic(_heroStateId, 31);	// OStop

	_heroStateId = 31;
	_heroGoId = 27;
	_heroStopId = 24;
	_stickLatch = 0;
}

// The menu is open: the message goes to the menu
void Dispatcher::epilogueMenu(Message *msg) {
	switch (_menuDialog->handleMessage(msg)) {
	case 1:
		_env->fadeOut(0);
		_env->saveStage(0);
		closeMenu();

		if (_overlayObject) {
			_albumResetsPalette = 0;
			delete _overlayObject;
			_overlayObject = nullptr;
		}

		_env->postClose();
		_env->cdStop();
		_appActive = 0;
		break;

	case 2:
		closeMenu();
		break;

	case 3:
		if (_env->restoreStage(_menuDialog->_stage))
			closeMenu();
		break;

	default:
		break;
	}
}

} // End of namespace Mdream

} // End of namespace NGI
