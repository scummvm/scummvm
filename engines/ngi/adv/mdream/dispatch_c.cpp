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
#include "ngi/adv/mdream/inert_env.h"
#include "ngi/adv/mdream/rules.h"
#include "ngi/adv/mdream/runtime.h"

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
		return partCzech(msg);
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

			// the fall of the raven is counted again while the raven has not started to fall
			if (czechRules() && voronEndCounter() == 0)
				_env->timerRearm(_timers.voronFall);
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

		// the boy gets the input back when he stands again
		if (czechRules()) {
			_inputEnabled = 0;
			cmdMsg(queue, 2, 1090);	// MSG_REACT
		}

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
		// only the boy loses against the stump
		if (czechRules() && _hero->_id != 2)
			return;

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

		if (czechRules())
			_inputEnabled = 0;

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
		MessageQueue *wolfQueue = copyQueue(898);	// WOLF_WIN_LEFT

		_env->aniSetMessageQueue(wolf, wolfQueue);

		if (czechRules() && _hero->_id != 2) {
			// the bear is not shown: the wolf ends the game, as a restart with the loss
			wolfQueue->addCommandToEnd(newCommand(255, kCmdMessage, 1008, 0, 0, 1));	// MSG_END_GAME
			queue = nullptr;
		} else {
			// the build of 2004 does not stop the wolf here
			if (czechRules() && !rules2004())
				_wolfBeatAllowed = 0;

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

			// the solved album games that are needed give the pot, 70 pixels right of the boy
			if (_albumSolvedCount >= albumGamesNeeded())
				queue->addCommandToEnd(newCommand(305, kCmdShow, 306, show->_x + 70, 376, 50));	// POT, Expand
		}
	} else {
		queue = copyQueue(270);	// BOY_LOOSE_WOLF

		if (czechRules())
			queue->addCommandToEnd(newCommand(0, kCmdMessage, 2010, 0, 0, 1));	// MSG_RESTART_GAME_TOTAL
		else
			cmdMsg(queue, 0, 2010);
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

	// the exe of 1999 clears the squirrels when the basket is hit
	if (!czechRules()) {
		AniObject *squirrel1 = objectById(216);	// SQUIRREL_1
		AniObject *squirrel2 = objectById(228);	// SQUIRREL_2

		if (squirrel1)
			_env->aniSetMessageQueue(squirrel1, nullptr);

		if (squirrel2)
			_env->aniSetMessageQueue(squirrel2, nullptr);
	}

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

	if (czechRules()) {
		AniObject *mushman = objectById(649);	// MUSHMAN

		if (mushman)
			_env->aniUnloadMovements(mushman);
	}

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

	// the game that was solved is not drawn by the goats again
	if (czechRules() && _albumSolvedCount < albumGamesNeeded() && !_finishedOnce)
		markSolvedGame(_env->albumKind(_overlayObject));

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
	_albumSolvedCount = albumGamesNeeded();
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
	_albumSolvedCount = albumGamesNeeded();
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
	if (czechRules() && _albumSolvedCount < albumGamesNeeded() && !_finishedOnce) {
		startRandomGoat();
		return;
	}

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
	// the exe of 1999 hides every goat but the one that was clicked
	if (czechRules()) {
		hideOtherGoats();
		return;
	}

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

	if (czechRules()) {
		restartAfterLoss(msg);
		return;
	}

	_env->playLoss();
	_env->resetState(1);
	_env->setPalette(0);
	post(0, 3000);	// MSG_GAME_START
}

// MSG_MOUSE_MOVE (42A89C)
void Dispatcher::onMouseMove(Message *msg) {
	if (!_overlayObject) {
		// the build of 1999 lights up the door in MSG_TEST_DIST
		if (!czechRules())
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
				if (czechRules()) {
					clickBearWithPot();
					return;
				}

				_bearGivePotWatch = 1;
				post(0, 1003, 650, 300, 1);	// MSG_MOUSE
				_inputEnabled = 0;
			}

			return;
		}

		if (czechRules()) {
			// the boy walks to the left edge as a step with a key
			if (_bearApproachWatch || (_stumpPassed && !_bearPassed && !_chapter))
				post(2, 1003, 0, 380, 1);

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

		// the exe of 1999 marks the walk to the pot with the z 21
		post(2, 1003, pot->pivotX() - view.left, pot->pivotY() + 17 - view.top, czechRules() ? 21 : 0);	// MSG_MOUSE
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
		if (czechRules()) {
			// the other goats hide when the game of this one is left (MSG_HIDE_GOATS)
			_clickedGoat = parent;
			speech->addCommandToEnd(newCommand(parent, kCmdSetAniQueue, 1, 0, 0, 0, 1));
		} else {
			speech->addCommandToEnd(newCommand(parent, kCmdSetAniQueue, 2, 0, 0, 0, 1));
			cmdMsg(speech, 0, 2999);	// MSG_HIDE_GOATS
		}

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

	// the exe of 1999 lets him vanish only left of the limit
	if (czechRules() && mushman->pivotX() >= _mushmanLimitX)
		return;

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

		// the exe of 1999 starts the sound again and has no message without a sound list
		if (czechRules()) {
			if (!scene()->_soundList)
				return;

			_env->soundRewind(scene(), 700);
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
		// the build of 1999 queues the music of the end first and lets the fade stop the CD
		if (czechRules()) {
			_env->showCursor(false);
			_env->cdQueueTrack(quitTrack());
		}

		_env->fadeOut(0);
		_env->saveStage(0);
		closeMenu();

		if (_overlayObject) {
			_albumResetsPalette = 0;
			delete _overlayObject;
			_overlayObject = nullptr;
		}

		_env->postClose();

		if (!czechRules())
			_env->cdStop();

		_appActive = 0;
		break;

	case 2:
		closeMenu();
		break;

	case 3:
		if (_env->restoreStage(_menuDialog->_stage)) {
			closeMenu();

			if (czechRules())
				_env->clearSceneScroll();
		}

		break;

	default:
		break;
	}
}


// the self test of the kinds from 1027: the calls into the game are recorded in order

namespace {

class TestOverlay : public AlbumOverlay {
public:
	TestOverlay(int *alive, bool result) : _alive(alive), _result(result) {
		(*_alive)++;
	}
	~TestOverlay() override {
		(*_alive)--;
	}
	void render() override {
	}
	bool mouseUp(const Common::Point &pos) override {
		_calls += Common::String::format("up%d,%d ", pos.x, pos.y);
		return _result;
	}
	bool mouseDown(const Common::Point &pos) override {
		return _result;
	}
	bool mouseMove(const Common::Point &pos) override {
		_calls += Common::String::format("move%d,%d ", pos.x, pos.y);
		return _result;
	}
	void autoCheck() override {
		_calls += "auto ";
	}

	Common::String _calls;

private:
	int *_alive;
	bool _result;
};

class RecordEnv : public InertEnv {
public:
	Common::String _log;
	Common::Array<Common::String> _overlaps;	// "a:b" pairs that overlap
	int _cell = 0;
	bool _grid = false;
	int _timer = 0;
	int _rand = 0;
	int _frame = 0;
	int _overlayAlive = 0;
	bool _overlayAnswer = true;
	MessageQueue *_speech = nullptr;
	MessageQueue *_lastQueue = nullptr;
	int _updates = 0;
	int _kind = 0;

	void add(const Common::String &text) {
		if (!_log.empty())
			_log += " ";

		_log += text;
	}

	static int idOf(AniObject *ani) {
		return ani ? ani->_id : 0;
	}

	// the kinds of the other handlers are noted, not run
	void tickTimersAndSounds(Message *msg) override {
		add(Common::String::format("m%d/%d", msg->_cmd, msg->_parentId));

		if (msg->_cmd <= 1026)
			msg->_cmd = 9999;
	}
	int crtRand() override {
		return _rand;
	}
	int timerCounter(TimedCommand *timer) override {
		return _timer;
	}
	void timerRearm(TimedCommand *timer) override {
		add("rearm");
	}
	void timerFire(TimedCommand *timer) override {
		add("fire");
		_timer = _timer == 6 ? 0 : _timer + 1;
	}
	void releaseIdleSounds(Scene *scene) override {
		add("release");
	}
	void cdQueueTrack(int track) override {
		add(Common::String::format("cdq%d", track));
	}
	void cdQueueRandomTrack() override {
		add("cdrandom");
	}
	void cdPlayTrack(int track) override {
		add(Common::String::format("cdplay%d", track));
	}
	void cdStop() override {
		add("cdstop");
	}
	void postClose() override {
		add("close");
	}
	void saveStage(int stage) override {
		add(Common::String::format("save%d", stage));
	}
	void resetState(int stage) override {
		add(Common::String::format("reset%d", stage));
	}
	void playLoss() override {
		add("loss");
	}
	void playFinale() override {
		add("finale");
	}
	void fadeOut(int step) override {
		add("fadeout");
	}
	void setPalette(int fade) override {
		add(Common::String::format("palette%d", fade));
	}
	void startStoneFall(int dir) override {
		add(Common::String::format("stone%d", dir));
	}
	MessageQueue *makeGoatSpeechQueue(int goatId) override {
		add(Common::String::format("speech%d", goatId));
		return _speech;
	}
	AlbumOverlay *createAlbumOrder(int index, int picture) override {
		add(Common::String::format("order%d,%d", index, picture));
		return new TestOverlay(&_overlayAlive, _overlayAnswer);
	}
	AlbumOverlay *createAlbumPuzzle15(int piece, int size) override {
		add(Common::String::format("puzzle%d,%d", piece, size));
		return new TestOverlay(&_overlayAlive, _overlayAnswer);
	}
	AlbumOverlay *createAlbumPaint(int piece) override {
		add(Common::String::format("paint%d", piece));
		return new TestOverlay(&_overlayAlive, _overlayAnswer);
	}
	AlbumOverlay *createAlbumJigsaw(int piece) override {
		add(Common::String::format("jigsaw%d", piece));
		return new TestOverlay(&_overlayAlive, _overlayAnswer);
	}
	void albumSetKind(AlbumOverlay *overlay, int bits) override {
		add(Common::String::format("kind%d", bits));
	}
	void aniGotoMovementEnd(AniObject *ani) override {
		add(Common::String::format("end%d", idOf(ani)));
	}
	void aniMoveToStaticChain(AniObject *ani, int staticId) override {
		add(Common::String::format("chain%d,%d", idOf(ani), staticId));
	}
	void aniMoveToStatic(AniObject *ani, int staticId) override {
		add(Common::String::format("static%d,%d", idOf(ani), staticId));
	}
	void aniSetMessageQueue(AniObject *ani, MessageQueue *queue) override {
		_lastQueue = queue;
		add(Common::String::format("setq%d,%d", idOf(ani), queue ? queue->_id : 0));
	}
	void queueNext(MessageQueue *queue) override {
		_lastQueue = queue;
		add(Common::String::format("next%d", queue ? queue->_id : 0));
	}
	void aniStartMovement(AniObject *ani, int movementId, int queueId, int x, int y) override {
		add(Common::String::format("mov%d,%d", idOf(ani), movementId));
	}
	void aniStartAnimEx(AniObject *ani, int movementId, int queueId, int x, int y) override {
		add(Common::String::format("anim%d,%d", idOf(ani), movementId));
	}
	void aniShow2(AniObject *ani, int x, int y, int movementId) override {
		add(Common::String::format("show%d,%d,%d,%d", idOf(ani), x, y, movementId));
	}
	void aniHide(AniObject *ani) override {
		add(Common::String::format("hide%d", idOf(ani)));
	}
	void aniStopMovement(AniObject *ani) override {
		add(Common::String::format("stop%d", idOf(ani)));
	}
	void aniUpdate(AniObject *ani) override {
		add(Common::String::format("upd%d", idOf(ani)));

		// a moving object stops after two updates
		if (++_updates % 2 == 0)
			ani->_flags &= ~1;
	}
	void aniSetStepMotion(AniObject *ani, int x, int y, int stepX, int stepY, int flag) override {
		add(Common::String::format("step%d,%d,%d,%d,%d", idOf(ani), x, y, stepX, stepY));
	}
	void aniUnloadMovements(AniObject *ani) override {
		add(Common::String::format("unload%d", idOf(ani)));
	}
	Common::Point aniPivotXY(AniObject *ani) override {
		return Common::Point(10, 0);
	}
	bool aniPixelOverlap(AniObject *ani, AniObject *other) override {
		const Common::String pair = Common::String::format("%d:%d", idOf(ani), idOf(other));

		for (uint i = 0; i < _overlaps.size(); i++) {
			if (_overlaps[i] == pair)
				return true;
		}

		return false;
	}
	bool aniPixelOverlapGrid(AniObject *ani, AniObject *other, int &cell) override {
		cell = _cell;
		return _grid;
	}
	bool aniHasMovement(AniObject *ani) override {
		return _frame >= 0;
	}
	bool aniGotoNextFrame(AniObject *ani) override {
		return _frame > 1;
	}
	int aniMovementPhaseKind(AniObject *ani) override {
		return _kind;
	}
	int aniStaticsKind(AniObject *ani) override {
		return 9;
	}
	int aniMovementFrame(AniObject *ani) override {
		return _frame;
	}
};

struct Check {
	int failures = 0;
	int total = 0;
};

void expectLog(Check &check, RecordEnv &env, const char *name, const Common::String &expected) {
	check.total++;

	if (env._log != expected) {
		warning("DT dispatcher c: %s\n  got      %s\n  expected %s", name, env._log.c_str(), expected.c_str());
		check.failures++;
	}

	env._log.clear();
}

void expectTrue(Check &check, const char *name, bool value) {
	check.total++;

	if (!value) {
		warning("DT dispatcher c: %s", name);
		check.failures++;
	}
}

void send(Dispatcher &d, int parent, int kind, int x = 0, int y = 0, int z = 0) {
	d.handle(new Message(parent, kind, x, y, z, 1, 0, 0, 0), true);
}

} // End of anonymous namespace

bool selfTestDispatchC() {
	Check check;
	RecordEnv env;
	Dispatcher d(&env);
	Texture hoverPicture;
	Scene *scene = g_ngi->_currentScene;

	if (!scene || scene->_sceneId != 1) {
		warning("DT dispatcher c: the forest is not the scene");
		return false;
	}

	AniObject *boy = scene->findAniObjectByCopy(2);
	AniObject *raven = scene->findAniObjectByCopy(115);
	AniObject *bear = scene->findAniObjectByCopy(163);
	AniObject *basket = scene->findAniObjectByCopy(188);
	AniObject *wolf = scene->findAniObjectByCopy(255);
	AniObject *stump = scene->findAniObjectByCopy(54);
	AniObject *mush = scene->findAniObjectByCopy(464);

	if (!boy || !raven || !bear || !basket || !wolf || !stump || !mush) {
		warning("DT dispatcher c: objects of the forest are missing");
		return false;
	}

	// AniObjectList_sortByZ (40F2B0): the bubble sort of the exe on the same list, the larger z first
	for (int round = 0; round < 2; round++) {
		Common::Array<AniObject *> expected = scene->_renderableAnis;

		if (round)
			Common::reverse(scene->_renderableAnis.begin(), scene->_renderableAnis.end());

		expected = scene->_renderableAnis;

		for (int bound = static_cast<int>(expected.size()) - 1, swapped = 1; swapped; bound--) {
			swapped = 0;

			if (expected.empty())
				break;

			AniObject *carried = expected[0];

			for (int i = 0; i < bound; i++) {
				AniObject *next = expected[i + 1];

				if (next->_z <= carried->_z) {
					carried = next;
				} else {
					swapped = 1;
					expected[i] = next;
					expected[i + 1] = carried;
				}
			}
		}

		scene->draw();
		expectTrue(check, "sort by z", scene->_renderableAnis == expected);
		debug("DT sort by z: round %d, %u objects, first z %d last z %d", round, expected.size(), expected.empty() ? 0 : static_cast<int>(expected[0]->_z), expected.empty() ? 0 : static_cast<int>(expected.back()->_z));
	}

	d._hero = boy;
	boy->setPos(2100, 380);
	wolf->setPos(2100, 380);

	// 1034: the boy falls over the stump
	d._inputEnabled = 1;
	d._chapter = 255;
	d._heroStateId = 11;
	send(d, 2, 1034);
	expectLog(check, env, "1034", "m1034/2 setq2,77");
	expectTrue(check, "1034 state", d._heroStateId == 31 && d._heroStopId == 24 && d._heroGoId == 27 && !d._inputEnabled);
	{
		MessageQueue *queue = env._lastQueue;
		Command *first = queue->getCommandByIndex(0);

		expectTrue(check, "1034 patch", first->_x == 2100 && first->_y == 361 && first->_messageNum == 82 && queue->getCommandByIndex(1)->_messageNum == 82);
		expectTrue(check, "1034 react", queue->getCommandByIndex(2)->_messageNum == 1090 && queue->getCommandByIndex(2)->_cmd == kCmdMessage);
	}
	d._inputEnabled = 0;
	send(d, 2, 1034);
	expectLog(check, env, "1034 not reactive", "m1034/2");

	// 1035, 1063, 1090
	boy->_shadowsOn = 0;
	send(d, 2, 1035);
	send(d, 2, 1063, 0, 0, 77);
	send(d, 0, 1090);
	expectLog(check, env, "1035 1063 1090", "m1035/2 m1063/2 m1090/0");
	expectTrue(check, "1035 1063 1090 state", boy->_shadowsOn == 1 && boy->_z == 77 && d._inputEnabled == 1);

	// 1040 block A: the stone hits the stump from the right
	d._chapter = 0;
	env._overlaps.push_back("54:426");
	send(d, 426, 1040);
	expectLog(check, env, "1040 stone stump", Common::String::format("m1040/426 stone%d m841/0", 2100 <= stump->pivotX() ? -1 : 1));
	env._overlaps.clear();

	// 1040 block B: the raven
	d._chapter = 115;
	send(d, 2, 1040);
	expectLog(check, env, "1040 boy raven", "m1040/2 m79/115");
	d._attackDone = 0;
	env._overlaps.push_back("2:115");
	send(d, 115, 1040);
	expectLog(check, env, "1040 raven hits", "m1040/115 setq115,172 m1051/2 setq2,126");
	d._attackDone = 0;
	d._inputEnabled = 1;
	env._grid = true;
	send(d, 115, 1040);
	expectLog(check, env, "1040 raven in the protect cell", "m1040/115");
	env._grid = false;
	env._overlaps.clear();
	d._chapter = 0;

	// 1040 block C: the wolf from the right, then from the left
	d._chapter = 255;
	d._attackDone = 0;
	d._inputEnabled = 1;
	send(d, 255, 1040);
	expectLog(check, env, "1040 wolf right", "m1040/255 m1034/2 setq2,77 setq255,555");
	{
		MessageQueue *queue = env._lastQueue;
		Command *first = queue->getCommandByIndex(0);

		expectTrue(check, "1040 wolf queue", queue->getCount() == 2 && first->_cmd == kCmdSetAniQueue && first->_messageNum == 12 && first->_wait == 1
			&& queue->getCommandByIndex(1)->_messageNum == 1009 && queue->getCommandByIndex(1)->_parentId == 255);
	}
	boy->setPos(1000, 380);
	wolf->setPos(1000, 380);
	d._inputEnabled = 1;
	send(d, 255, 1040);
	expectLog(check, env, "1040 wolf left", "m1040/255 m1051/2 setq2,126 setq255,555");
	expectTrue(check, "1040 wolf left queue", env._lastQueue->getCommandByIndex(0)->_messageNum == 24);
	d._attackDone = 1;
	send(d, 255, 1040);
	expectLog(check, env, "1040 wolf after the attack", "m1040/255");
	d._attackDone = 0;
	send(d, 2, 1040);
	expectLog(check, env, "1040 boy near the wolf", "m1040/2 m79/255");
	d._wolfHitEnabled = 0;
	send(d, 163, 1040);
	expectLog(check, env, "1040 bear near the wolf", "m1040/163");
	d._wolfHitEnabled = 1;
	d._stoneMayHitWolf = 1;
	env._overlaps.push_back("255:426");
	send(d, 426, 1040);
	expectLog(check, env, "1040 stone hits the wolf", "m1040/426 stone1 m842/0 m1065/255 chain255,259 setq255,265");
	expectTrue(check, "1040 stone once", !d._stoneMayHitWolf);
	env._overlaps.clear();
	d._chapter = 0;

	// 1040 block D: the bear meets the stump
	d._chapter = 54;
	d._hero = bear;
	send(d, 2, 1040);
	expectLog(check, env, "1040 bear no stump", "m1040/2");
	env._overlaps.push_back("54:163");
	send(d, 2, 1040);
	expectLog(check, env, "1040 bear meets stump", "m1040/2 m1008/54");
	env._overlaps.clear();
	d._hero = boy;
	d._chapter = 0;

	// 1040 block E: mushrooms
	d._basketSwingReady = 1;
	env._grid = true;
	env._cell = 495;
	env._timer = 3;
	send(d, 464, 1040);
	expectLog(check, env, "1040 mushroom caught late", "m1040/464 setq464,0 hide464 stop464 anim188,462 m1061/188 m2104/464");
	expectTrue(check, "1040 swing", d._basketSwingReady == 0);
	env._timer = 0;
	env._frame = 2;
	send(d, 464, 1040);
	{
		const Common::Point base = Common::Point(1615 + 133, 42 + 244);
		Statics *swing = mush->getStatic(606);
		const Common::Point pos = swing ? base + swing->getSomeXY() : base;
		const Common::String expected = Common::String::format("m1040/464 setq464,0 hide464 stop464 m1061/188 show464,%d,%d,462 anim464,462 upd464 upd464", pos.x, pos.y);

		expectLog(check, env, "1040 mushroom caught first", expected);
	}
	env._frame = 0;
	send(d, 474, 1040);
	expectLog(check, env, "1040 bad mushroom", "m1040/474 setq474,0 hide474 stop474");
	expectTrue(check, "1040 bad mushroom id", d._badMushId == 474);
	d._basketSwingReady = 1;
	env._cell = 524;
	send(d, 470, 1040);
	expectLog(check, env, "1040 mushroom left edge", "m1040/470 mov188,194 end470 setq470,526 m1062/188");
	{
		MessageQueue *queue = env._lastQueue;
		const Command *last = queue->getCommandByIndex(queue->getCount() - 1);

		expectTrue(check, "1040 left edge queue", last->_messageNum == 2104 && last->_parentId == 470 && queue->getCommandByIndex(0)->_parentId == 470);
	}
	env._cell = 525;
	send(d, 476, 1040);
	expectLog(check, env, "1040 mushroom right edge", "m1040/476 anim188,462 end476 setq476,527 m1062/188");
	env._cell = 100;
	send(d, 464, 1040);
	expectLog(check, env, "1040 mushroom elsewhere", "m1040/464");
	env._grid = false;
	send(d, 464, 1040);
	expectLog(check, env, "1040 mushroom misses", "m1040/464");

	// 1049, 1050, 1051
	send(d, 115, 1049);
	expectLog(check, env, "1049", "m1049/115 step115,0,0,0,0 end115 setq115,137");
	expectTrue(check, "1049 command", env._lastQueue->getCommandByIndex(env._lastQueue->getCount() - 1)->_messageNum == 1009);
	send(d, 115, 1050);
	expectLog(check, env, "1050", "m1050/115 end115 step115,0,0,0,0 setq115,125");
	d._inputEnabled = 1;
	d._heroStateId = 31;
	d._chapter = 115;
	d._walkLeftAllowed = 0;
	send(d, 2, 1051);
	expectLog(check, env, "1051", "m1051/2 setq2,126");
	expectTrue(check, "1051 state", d._attackDone && d._walkLeftAllowed && env._lastQueue->getCommandByIndex(0)->_messageNum == 187);
	d._inputEnabled = 0;
	d._heroStateId = 11;
	send(d, 2, 1051);
	expectLog(check, env, "1051 not reactive", "m1051/2");

	// 1052: the stump, the raven, the wolf
	d._chapter = 54;
	send(d, 2, 1052);
	expectLog(check, env, "1052 stump", "m1052/2 m1008/54 end2 setq2,345");
	expectTrue(check, "1052 stump queue", env._lastQueue->getCommandByIndex(4)->_messageNum == 1010 && env._lastQueue->getCommandByIndex(4)->_parentId == 54);
	d._chapter = 115;
	d._inputEnabled = 1;
	send(d, 2, 1052);
	expectLog(check, env, "1052 raven", "m1052/2 setq2,136 m1008/115");
	expectTrue(check, "1052 raven state", !d._inputEnabled && d._heroStateId == 31);
	d._chapter = 255;
	send(d, 2, 1052);
	expectLog(check, env, "1052 wrong parent", "m1052/2");
	boy->setPos(1000, 380);
	d._attackDone = 0;
	send(d, 255, 1052);
	expectLog(check, env, "1052 wolf left", "m1052/255 end255 setq255,0 end2 setq2,270");
	expectTrue(check, "1052 wolf left queue", env._lastQueue->getCommandByIndex(env._lastQueue->getCount() - 1)->_messageNum == 2010 && d._attackDone);
	boy->setPos(2100, 380);
	d._albumSolvedCount = d.albumGamesNeeded();
	send(d, 255, 1052);
	expectLog(check, env, "1052 wolf right", "m1052/255 end255 setq255,0 setq255,898 end2 setq2,897");
	{
		MessageQueue *queue = env._lastQueue;
		const uint count = queue->getCount();

		expectTrue(check, "1052 wolf right pot", queue->getCommandByIndex(count - 1)->_cmd == kCmdShow && queue->getCommandByIndex(count - 1)->_parentId == 305
			&& queue->getCommandByIndex(count - 2)->_z == 1 && queue->getCommandByIndex(count - 3)->_messageNum == 1090);
	}
	d._albumSolvedCount = 0;
	d._chapter = 0;

	// 1060, 1065, 1068, 1069
	d._stageBasketDone = 0;
	d._basketSwingReady = 0;
	send(d, 188, 1060);
	expectLog(check, env, "1060", "m1060/188 mov188,189 setq216,0 setq228,0");
	expectTrue(check, "1060 state", !d._inputEnabled && !d._walkLeftAllowed && !d._walkRightAllowed && d._basketSwingReady == 1);
	d._stageBasketDone = 1;
	send(d, 188, 1060);
	expectLog(check, env, "1060 second run", "m1060/188 mov188,189");
	send(d, 255, 1065);
	expectLog(check, env, "1065 boy", "m1065/255 chain255,259 setq255,265");
	expectTrue(check, "1065 command", env._lastQueue->getCommandByIndex(env._lastQueue->getCount() - 1)->_messageNum == 1009 && d._wolfLeaveWatch);
	d._hero = bear;
	send(d, 255, 1065);
	expectLog(check, env, "1065 bear", "m1065/255 chain255,16643 setq255,589");
	bear->_id = 99;
	send(d, 255, 1065);
	expectLog(check, env, "1065 other hero", "m1065/255 setq255,0");
	bear->_id = 163;
	d._hero = boy;
	send(d, 0, 1068);
	expectLog(check, env, "1068", "m1068/0 save305");
	expectTrue(check, "1068 state", d._heroStateId == 11 && d._heroStopId == 3 && d._heroGoId == 7 && d._stanceGoDefault == 7 && d._inputEnabled);
	send(d, 0, 1069);
	expectLog(check, env, "1069", "m1069/0 unload188 unload2");
	expectTrue(check, "1069 state", d._hero == bear && d._heroStateId == 318 && d._heroGoId == 320 && d._stanceStateDefault == 318 && d._stumpRound == -1);
	d._hero = boy;

	// 1070 to 1073, 1079, 1080
	env._rand = 14;
	send(d, 0, 1070, 0, 0, 2);
	expectLog(check, env, "1070", "m1070/0 cdrandom order5,645 kind16 m901/0");
	expectTrue(check, "1070 overlay", d._overlayObject != nullptr);
	send(d, 0, 1070, 0, 0, 1);
	send(d, 0, 1071);
	send(d, 0, 1072);
	send(d, 0, 1073);
	expectLog(check, env, "1070 twice", "m1070/0 m1071/0 m1072/0 m1073/0");
	send(d, 0, 1079);
	expectLog(check, env, "1079", "m1079/0 cdq14 release");
	expectTrue(check, "1079 overlay", !d._overlayObject && env._overlayAlive == 0);
	d._hoverObject = &hoverPicture;
	send(d, 0, 1071);
	send(d, 0, 1079);
	send(d, 0, 1072);
	send(d, 0, 1079);
	send(d, 0, 1073);
	send(d, 0, 1079);
	send(d, 0, 1070, 0, 0, 4);
	send(d, 0, 1079);
	send(d, 0, 1070, 0, 0, 3);
	send(d, 0, 1070, 0, 0, 9);
	expectLog(check, env, "1071 to 1073", "m1071/0 cdrandom puzzle5,3 m1079/0 cdq14 release m1072/0 cdrandom paint5 m1079/0 cdq14 release m1073/0 cdrandom jigsaw5 m1079/0 cdq14 release "
		"m1070/0 cdrandom order5,0 kind64 m904/0 m1079/0 cdq14 release m1070/0 cdrandom order5,646 kind32 m903/0 m1070/0");
	expectTrue(check, "1070 hover", d._hoverObject == nullptr);
	send(d, 0, 1079);
	env._log.clear();
	send(d, 0, 1080);
	expectTrue(check, "1080", d._albumSolvedCount == d.albumGamesNeeded() && d._albumSolvedMask == 127);
	env._log.clear();

	// 1107, 1112
	env._timer = 0;
	send(d, 0, 1107);
	env._timer = 3;
	send(d, 0, 1107);
	send(d, 0, 1112);
	expectLog(check, env, "1107 1112", "m1107/0 m1107/0 m1105/0 m1112/0 cdplay3");

	// 2020 to 2029: the stage jumps
	d._stageWolfStarted = 0;
	send(d, 0, 2020);
	expectLog(check, env, "2020", "m2020/0 next268 m1004/340");
	expectTrue(check, "2020 state", d._heroStateId == 276 && d._heroGoId == 272 && d._albumSolvedMask == 127 && d._albumSolvedCount == d.albumGamesNeeded()
		&& d._stageWolfStarted && g_ngi->_sceneRect == Common::Rect(0, 0, 639, 479));
	send(d, 0, 2021);
	send(d, 0, 2022);
	send(d, 0, 2023);
	send(d, 0, 2024);
	send(d, 0, 2025);
	send(d, 0, 2026);
	expectLog(check, env, "2021 to 2026", "m2021/0 next449 m2022/0 next447 m2023/0 next448 m2024/0 next479 m2025/0 m1069/0 unload188 unload2 next591 m2026/0 m1069/0 unload188 unload163 next480");
	d._hero = boy;
	basket->_flags |= 1;
	send(d, 0, 2027);
	expectLog(check, env, "2027", "m2027/0 setq188,0 show188,1730,304,210 mov188,210 cdq12 upd188 upd188 setq2,0 next659");
	expectTrue(check, "2027 state", d._heroStateId == 11 && d._heroStopId == 3 && d._heroGoId == 7 && !d._stageWolfStarted);
	d._chapter = 188;
	env._timer = 0;
	send(d, 0, 2028);
	expectLog(check, env, "2028", "m2028/0 fire fire fire fire fire fire fire");
	d._chapter = 255;
	d._hero = boy;
	send(d, 0, 2029);
	expectLog(check, env, "2029", "m2029/0 setq2,0 end255 setq255,0 m1004/340");
	expectTrue(check, "2029 state", d._chapter == 0 && !d._wolfLeaveWatch && !d._wolfAttackWatch && !d._opponentObject);
	send(d, 0, 2029);
	expectLog(check, env, "2029 no wolf", "m2029/0");

	// 2101, 2102, 2104, 2105, 2110, 2111
	send(d, 0, 2101);
	expectTrue(check, "2101 command", env._lastQueue->getCommandByIndex(2)->_messageNum == 637);
	expectLog(check, env, "2101", "m2101/0 next534");
	env._rand = 1;
	send(d, 0, 2102);
	expectTrue(check, "2102 command", env._lastQueue->getCommandByIndex(2)->_messageNum == 636);
	env._rand = 2;
	send(d, 0, 2102);
	expectTrue(check, "2102 command 2", env._lastQueue->getCommandByIndex(2)->_messageNum == 871);
	env._log.clear();
	d._mushroomUsed[2] = 1;
	d._mushroomsDropped = 3;
	send(d, 474, 2104);
	send(d, 474, 2104);
	send(d, 5, 2104);
	expectTrue(check, "2104", d._mushroomsDropped == 2 && !d._mushroomUsed[2]);
	d._mushroomLeftOfHero = 1;
	d._mushroomRightOfHero = 1;
	d._mushroomSide[0] = 1;
	send(d, 464, 2105);
	expectTrue(check, "2105 right", !d._mushroomLeftOfHero && d._mushroomRightOfHero);
	d._mushroomSide[0] = 0;
	send(d, 464, 2105);
	expectTrue(check, "2105 left", !d._mushroomRightOfHero);
	env._log.clear();
	send(d, 5, 2110);
	expectLog(check, env, "2110 other", "m2110/5");
	bear->_flags |= 1;
	send(d, 163, 2110);
	expectLog(check, env, "2110", "m2110/163 setq163,0 upd163 upd163 setq163,180");
	expectTrue(check, "2110 state", d._bearSleepState == 184);
	send(d, 0, 2111);
	expectLog(check, env, "2111", "m2111/0 rearm");

	// 2880, 2003
	d._stickLatch = 0;
	send(d, 0, 2880);
	expectLog(check, env, "2880 latch", "m2880/0");
	d._stickLatch = 1;
	d._heroStateId = 71;
	d._chapter = 0;
	send(d, 0, 2880);
	{
		const int mirror = (boy->currStatics() ? boy->currStatics()->_id : 0) & 0x4000;

		expectLog(check, env, "2880 put away", Common::String::format("m2880/0 chain2,%d static2,%d", 71 | mirror, mirror ? 16395 : 11));
	}
	expectTrue(check, "2880 state", d._heroStateId == 11 && d._heroGoId == 7 && d._heroStopId == 3 && !d._stickLatch);
	d._stickLatch = 1;
	d._heroStateId = 71;
	d._chapter = 54;
	send(d, 0, 2880);
	{
		const int mirror = (boy->currStatics() ? boy->currStatics()->_id : 0) & 0x4000;

		expectLog(check, env, "2880 stump", Common::String::format("m2880/0 m2003/2 chain2,%d static2,%d", 71 | mirror, mirror ? 16415 : 31));
	}

	d._chapter = 0;
	d._inputEnabled = 1;
	d._stickLatch = 1;
	d._heroStateId = 31;
	send(d, 2, 2003);
	expectTrue(check, "2003 take the stick", d._heroStateId == 71 && d._heroStopId == 127 && d._heroGoId == 130 && !d._stickLatch);
	env._log.clear();
	d._stickLatch = 1;
	d._heroStateId = 31;
	d._chapter = 163;
	d._bearSleepState = 179;
	send(d, 2, 2003);
	expectLog(check, env, "2003 bear", "m2003/2 rearm m700/0");
	expectTrue(check, "2003 bear state", d._bearSleepState == 182 && d._heroStateId == 31 && d._stickLatch);
	d._chapter = 0;
	d._heroStateId = 100;
	send(d, 2, 2003);
	expectTrue(check, "2003 other state", !d._stickLatch);
	d._stickLatch = 1;
	d._inputEnabled = 0;
	d._heroStateId = 31;
	env._log.clear();
	send(d, 2, 2003);
	expectLog(check, env, "2003 not reactive", "m2003/2");

	// 2900, 2910, 2987, 2999, 3100, 2010
	send(d, 0, 2900);
	expectLog(check, env, "2900", "m2900/0 m1008/340");
	send(d, 0, 2910);
	expectLog(check, env, "2910", "m2910/0 setq216,534");
	expectTrue(check, "2910 command", env._lastQueue->getCommandByIndex(2)->_messageNum == 873);
	send(d, 0, 2987);
	expectLog(check, env, "2987", "m2987/0 finale fadeout close cdstop");
	expectTrue(check, "2987 active", !d._appActive);
	send(d, 0, 2999);
	expectLog(check, env, "2999 none moves", "m2999/0");
	send(d, 0, 3100);
	send(d, 0, 2010);
	expectLog(check, env, "3100 2010", "m3100/0 m2010/0 loss reset1 palette0 m3000/0");

	// 2000, 2001, 3100 with the overlay
	env._log.clear();
	d._hoverObject = &hoverPicture;
	send(d, 0, 2000, 5, 6);
	expectTrue(check, "2000 hover", d._hoverObject == nullptr);
	TestOverlay *overlay = new TestOverlay(&env._overlayAlive, true);

	env._log.clear();
	d._overlayObject = overlay;
	send(d, 0, 2000, 5, 6);
	send(d, 0, 2001, 7, 8);
	send(d, 0, 3100);
	check.total++;
	if (overlay->_calls != Common::String::format("move%d,%d up%d,%d auto ", 5 + g_ngi->_sceneRect.left, 6 + g_ngi->_sceneRect.top, 7 + g_ngi->_sceneRect.left, 8 + g_ngi->_sceneRect.top)) {
		warning("DT dispatcher c: overlay calls %s", overlay->_calls.c_str());
		check.failures++;
	}
	expectLog(check, env, "2000 2001 3100 overlay", "m2000/0 m2001/0 m3100/0");
	env._overlayAnswer = false;
	delete overlay;
	overlay = new TestOverlay(&env._overlayAlive, false);
	d._overlayObject = overlay;
	send(d, 0, 2000);
	expectLog(check, env, "2000 ends the game", "m2000/0 m1079/0 cdq14 release");
	expectTrue(check, "2000 overlay gone", !d._overlayObject && env._overlayAlive == 0);
	overlay = new TestOverlay(&env._overlayAlive, false);
	d._overlayObject = overlay;
	send(d, 0, 2001);
	expectLog(check, env, "2001 ends the game", "m2001/0 m1079/0 cdq14 release");

	// 2002: the click chain
	d._chapter = 54;
	send(d, 2, 2002);
	send(d, 54, 2002);
	d._chapter = 0;
	send(d, 2, 2002);
	send(d, 9, 2002);
	expectLog(check, env, "2002 boy, stump", "m2002/2 m1007/2 m1007/2 m2002/54 m1007/2 m2002/2 m1007/2 m2002/9");
	d._chapter = 163;
	send(d, 163, 2002);
	d._chapter = 0;
	d._hero = bear;
	send(d, 163, 2002);
	d._hero = boy;
	d._bearClimbArmed = 1;
	d._walkRightAllowed = 1;
	send(d, 163, 2002);
	d._walkRightAllowed = 0;
	send(d, 163, 2002);
	expectLog(check, env, "2002 bear", "m2002/163 m1007/163 m2002/163 m1007/2 m2002/163 m1003/2 m2002/163 m1007/163");
	expectTrue(check, "2002 bear walk", d._bearClimbWalkStarted == 1);
	d._bearClimbArmed = 0;
	d._stageWolfStarted = 1;
	d._inputEnabled = 1;
	d._heroStateId = 276;
	send(d, 163, 2002);
	expectLog(check, env, "2002 bear pot", "m2002/163 m1003/0");
	expectTrue(check, "2002 bear pot state", d._bearGivePotWatch == 1 && !d._inputEnabled);
	d._stageWolfStarted = 0;
	d._bearApproachWatch = 0;
	send(d, 163, 2002);
	d._bearApproachWatch = 1;
	send(d, 163, 2002);
	expectLog(check, env, "2002 bear walks left", "m2002/163 m2002/163 m1003/2");
	d._chapter = 115;
	send(d, 115, 2002);
	d._chapter = 0;
	send(d, 115, 2002);
	d._chapter = 255;
	send(d, 255, 2002);
	d._chapter = 188;
	send(d, 464, 2002);
	send(d, 246, 2002);
	send(d, 476, 2002);
	d._chapter = 0;
	send(d, 464, 2002);
	send(d, 188, 2002);
	expectLog(check, env, "2002 enemies", "m2002/115 m1007/2 m2002/115 m2002/255 m1007/2 m2002/464 m1007/464 m2002/246 m1007/246 m2002/476 m1007/476 m2002/464 m2002/188 m1007/188");
	d._inputEnabled = 1;
	d._chapter = 188;
	send(d, 305, 2002);
	d._chapter = 0;
	d._heroStateId = 11;
	send(d, 305, 2002);
	d._heroStateId = 31;
	send(d, 305, 2002);
	d._inputEnabled = 0;
	send(d, 305, 2002);
	expectLog(check, env, "2002 pot", Common::String::format("m2002/305 m1007/2 m2002/305 m1003/2 m2002/305 m2002/305"));
	send(d, 650, 2002);
	send(d, 354, 2002);
	expectLog(check, env, "2002 nothing", "m2002/650 m2002/354");

	// 2002: the squirrels look out of the hole, the mushman, the honey
	AniObject *squirrel1 = scene->findAniObjectByCopy(216);
	AniObject *squirrel2 = scene->findAniObjectByCopy(228);

	if (squirrel1 && squirrel2) {
		const int basketStatics = basket->currStatics() ? basket->currStatics()->_id : 0;

		squirrel1->_flags &= ~4;
		squirrel2->_flags &= ~4;
		env._rand = 0;
		send(d, 629, 2002);
		expectLog(check, env, "2002 hole", "m2002/629 next536");
		expectTrue(check, "2002 hole z", env._lastQueue->getCommandByIndex(0)->_z == (basketStatics == 213 ? 30 : 0));
		env._rand = 1;
		send(d, 629, 2002);
		expectLog(check, env, "2002 hole second squirrel", "m2002/629 next763");
		squirrel2->_flags |= 5;
		send(d, 629, 2002);
		expectLog(check, env, "2002 hole busy", "m2002/629");
	}

	AniObject *mushman = scene->findAniObjectByCopy(649);

	if (mushman) {
		mushman->_flags |= 1;
		send(d, 649, 2002);
		expectLog(check, env, "2002 mushman", "m2002/649 end649 setq649,697");
		expectTrue(check, "2002 mushman x", env._lastQueue->getCommandByIndex(0)->_x == mushman->pivotX());
	}

	AniObject *honey = scene->findAniObjectByCopy(666);

	if (honey) {
		env._frame = 2;
		env._kind = 7;
		send(d, 666, 2002);
		expectLog(check, env, "2002 honey next frame", "m2002/666 m7/666");
		env._frame = 1;
		send(d, 666, 2002);
		expectLog(check, env, "2002 honey show", "m2002/666 next676 m9/666");
		env._frame = -1;
		send(d, 666, 2002);
		expectLog(check, env, "2002 honey start", "m2002/666 mov666,667 stop666 m7/666");
		env._kind = 0;
		send(d, 666, 2002);
		expectLog(check, env, "2002 honey no kind", "m2002/666 mov666,667 stop666");
	}

	// the cottage: the door, the goats, the loss of the game
	Scene *cottage = g_ngi->findScene(288);
	AniObject *goat = cottage ? cottage->findAniObjectByCopy(340) : nullptr;

	// project_load: the objects of the cottage are known before the scene is visited
	expectTrue(check, "cottage lookup", goat && rt()->findAniObject(340) == goat);

	if (goat) {
		g_ngi->_currentScene = cottage;
		d._overlayObject = nullptr;
		env._log.clear();

		const Common::Rect view = g_ngi->_sceneRect;

		send(d, 0, 2000, 220 - view.left, 100 - view.top);
		expectTrue(check, "2000 door", d._doorObject && d._hoverObject == d._doorObject);
		send(d, 0, 2000, 300 - view.left, 100 - view.top);
		expectTrue(check, "2000 beside the door", d._hoverObject == nullptr);
		env._log.clear();

		d._goatsClickable = 0;
		send(d, 340, 2002);
		expectLog(check, env, "2002 goat not clickable", "m2002/340");
		d._goatsClickable = 1;
		send(d, 340, 2002);
		expectLog(check, env, "2002 goat without speech", "m2002/340 end340 setq340,349 speech340");
		expectTrue(check, "2002 goat state", !d._goatsClickable);
		d._goatsClickable = 1;
		env._speech = new MessageQueue(900);
		send(d, 358, 2002);
		expectLog(check, env, "2002 goat", cottage->findAniObjectByCopy(358) ? "m2002/358 end358 setq358,349 speech358 next900" : "m2002/358 speech358 next900");
		{
			MessageQueue *queue = env._speech;

			expectTrue(check, "2002 goat speech", queue->getCount() == 3 && queue->getCommandByIndex(0)->_cmd == kCmdSetAniQueue && queue->getCommandByIndex(0)->_parentId == 358
				&& queue->getCommandByIndex(1)->_messageNum == 2999 && queue->getCommandByIndex(2)->_messageNum == 1009 && queue->getCommandByIndex(2)->_parentId == 340 && !d._goatsClickable);
		}

		goat->_flags |= 1;
		send(d, 0, 2999);
		expectLog(check, env, "2999", "m2999/0 end340 setq340,0 hide340");
		send(d, 0, 2010);
		expectLog(check, env, "2010 in the cottage", "m2010/0 m1008/340 loss reset1 palette0 m3000/0");
		g_ngi->_currentScene = scene;
	} else {
		warning("DT dispatcher c: the cottage has no goat");
		check.failures++;
	}

	debug("DT dispatcher c: %d checks, %d failures", check.total, check.failures);

	d._overlayObject = nullptr;
	d._hero = nullptr;
	return check.failures == 0;
}

} // End of namespace Mdream

} // End of namespace NGI
