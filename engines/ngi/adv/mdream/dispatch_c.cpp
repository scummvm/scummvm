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

// MSG_BOY_FALL_STUMP (42859D) 6929-6973
void Dispatcher::onBoyFallStump(Message *msg) {
	warning("STUB/untested: Dispatcher::onBoyFallStump (kind %d) not ported", msg->_cmd);
}

// MSG_ADD_SHADOW (4286EF) 6976-6982
void Dispatcher::onAddShadow(Message *msg) {
	warning("STUB/untested: Dispatcher::onAddShadow (kind %d) not ported", msg->_cmd);
}

// MSG_TEST_HIT (428715) 6984-7497
void Dispatcher::onTestHit(Message *msg) {
	warning("STUB/untested: Dispatcher::onTestHit (kind %d) not ported", msg->_cmd);
}

// MSG_REACT (42A7F4) 7501-7504
void Dispatcher::onReact(Message *msg) {
	warning("STUB/untested: Dispatcher::onReact (kind %d) not ported", msg->_cmd);
}

// MSG_VORON_ATTACK (42973C) 7508-7546
void Dispatcher::onVoronAttack(Message *msg) {
	warning("STUB/untested: Dispatcher::onVoronAttack (kind %d) not ported", msg->_cmd);
}

// MSG_VORON_FALL (429865) 7547-7575
void Dispatcher::onVoronFall(Message *msg) {
	warning("STUB/untested: Dispatcher::onVoronFall (kind %d) not ported", msg->_cmd);
}

// MSG_BOY_FALL (42995C) 7576-7608
void Dispatcher::onBoyFall(Message *msg) {
	warning("STUB/untested: Dispatcher::onBoyFall (kind %d) not ported", msg->_cmd);
}

// MSG_BOY_LOOSE (429A57) 7609-7779
void Dispatcher::onBoyLoose(Message *msg) {
	warning("STUB/untested: Dispatcher::onBoyLoose (kind %d) not ported", msg->_cmd);
}

// MSG_BASKET_START_FALL (429FFB) 7780-7796
void Dispatcher::onBasketStartFall(Message *msg) {
	warning("STUB/untested: Dispatcher::onBasketStartFall (kind %d) not ported", msg->_cmd);
}

// MSG_BOY_Z (42A093) 7797-7799
void Dispatcher::onBoyZ(Message *msg) {
	warning("STUB/untested: Dispatcher::onBoyZ (kind %d) not ported", msg->_cmd);
}

// MSG_WOLF_FALL (42A09E) 7800-7848
void Dispatcher::onWolfFall(Message *msg) {
	warning("STUB/untested: Dispatcher::onWolfFall (kind %d) not ported", msg->_cmd);
}

// MSG_END_POT (42A227) 7849-7860
void Dispatcher::onEndPot(Message *msg) {
	warning("STUB/untested: Dispatcher::onEndPot (kind %d) not ported", msg->_cmd);
}

// MSG_END_CLIMB (42A27C) 7861-7876
void Dispatcher::onEndClimb(Message *msg) {
	warning("STUB/untested: Dispatcher::onEndClimb (kind %d) not ported", msg->_cmd);
}

// MSG_INGAME_START_CONSTRUCT (42A30F) 7877-7976
void Dispatcher::onIngameStartConstruct(Message *msg) {
	warning("STUB/untested: Dispatcher::onIngameStartConstruct (kind %d) not ported", msg->_cmd);
}

// MSG_INGAME_START_15 (42A624) 7977-7993
void Dispatcher::onIngameStart15(Message *msg) {
	warning("STUB/untested: Dispatcher::onIngameStart15 (kind %d) not ported", msg->_cmd);
}

// MSG_INGAME_START_PAINT (42A694) 7994-8010
void Dispatcher::onIngameStartPaint(Message *msg) {
	warning("STUB/untested: Dispatcher::onIngameStartPaint (kind %d) not ported", msg->_cmd);
}

// MSG_INGAME_START_PUZZLE (42A70C) 8011-8027
void Dispatcher::onIngameStartPuzzle(Message *msg) {
	warning("STUB/untested: Dispatcher::onIngameStartPuzzle (kind %d) not ported", msg->_cmd);
}

// MSG_INGAME_STOP (42A77A) 8028-8043
void Dispatcher::onIngameStop(Message *msg) {
	warning("STUB/untested: Dispatcher::onIngameStop (kind %d) not ported", msg->_cmd);
}

// MSG_INGAME_FINISH (42A7DC) 8044-8047
void Dispatcher::onIngameFinish(Message *msg) {
	warning("STUB/untested: Dispatcher::onIngameFinish (kind %d) not ported", msg->_cmd);
}

// - (42A884) 8054-8058
void Dispatcher::onCdTrack3(Message *msg) {
	warning("STUB/untested: Dispatcher::onCdTrack3 (kind %d) not ported", msg->_cmd);
}

// MSG_BEAR_CHOOSE_HRR (42A808) 8059-8072
void Dispatcher::onBearChooseHrr(Message *msg) {
	warning("STUB/untested: Dispatcher::onBearChooseHrr (kind %d) not ported", msg->_cmd);
}

// MSG_GOTO_POT (42BCCC) 8082-8127
void Dispatcher::onGotoPot(Message *msg) {
	warning("STUB/untested: Dispatcher::onGotoPot (kind %d) not ported", msg->_cmd);
}

// MSG_GOTO_WOLF (42BE4D) 8128-8142
void Dispatcher::onGotoWolf(Message *msg) {
	warning("STUB/untested: Dispatcher::onGotoWolf (kind %d) not ported", msg->_cmd);
}

// MSG_GOTO_BEAR (42BECC) 8143-8155
void Dispatcher::onGotoBear(Message *msg) {
	warning("STUB/untested: Dispatcher::onGotoBear (kind %d) not ported", msg->_cmd);
}

// MSG_GOTO_BASKET (42BF43) 8156-8169
void Dispatcher::onGotoBasket(Message *msg) {
	warning("STUB/untested: Dispatcher::onGotoBasket (kind %d) not ported", msg->_cmd);
}

// MSG_GOTO_GIVE_POT (42BFBE) 8170-8194
void Dispatcher::onGotoGivePot(Message *msg) {
	warning("STUB/untested: Dispatcher::onGotoGivePot (kind %d) not ported", msg->_cmd);
}

// MSG_GOTO_BEAR_WOLF (42C08B) 8195-8221
void Dispatcher::onGotoBearWolf(Message *msg) {
	warning("STUB/untested: Dispatcher::onGotoBearWolf (kind %d) not ported", msg->_cmd);
}

// MSG_GOTO_BEAR_STUMP (42C174) 8222-8249
void Dispatcher::onGotoBearStump(Message *msg) {
	warning("STUB/untested: Dispatcher::onGotoBearStump (kind %d) not ported", msg->_cmd);
}

// MSG_GOTO_MUSHMAN (42C263) 8250-8282
void Dispatcher::onGotoMushman(Message *msg) {
	warning("STUB/untested: Dispatcher::onGotoMushman (kind %d) not ported", msg->_cmd);
}

// MSG_GOTO_END_BASKET (42C383) 8283-8291
void Dispatcher::onGotoEndBasket(Message *msg) {
	warning("STUB/untested: Dispatcher::onGotoEndBasket (kind %d) not ported", msg->_cmd);
}

// MSG_GOTO_END_WOLF (42C3D3) 8292-8312
void Dispatcher::onGotoEndWolf(Message *msg) {
	warning("STUB/untested: Dispatcher::onGotoEndWolf (kind %d) not ported", msg->_cmd);
}

// MSG_MUSH_BAD, MSG_MUSH_GOOD (42C493) 8317-8370
void Dispatcher::onMushBadGood(Message *msg) {
	warning("STUB/untested: Dispatcher::onMushBadGood (kind %d) not ported", msg->_cmd);
}

// MSG_RELIE (42C6FB) 8376-8393
void Dispatcher::onRelie(Message *msg) {
	warning("STUB/untested: Dispatcher::onRelie (kind %d) not ported", msg->_cmd);
}

// MSG_UNUSED (42C65E) 8394-8411
void Dispatcher::onMushUnused(Message *msg) {
	warning("STUB/untested: Dispatcher::onMushUnused (kind %d) not ported", msg->_cmd);
}

// MSG_UNUSED_SIDE (42C688) 8412-8435
void Dispatcher::onMushUnusedSide(Message *msg) {
	warning("STUB/untested: Dispatcher::onMushUnusedSide (kind %d) not ported", msg->_cmd);
}

// MSG_GETOUT_COTTAGE (42C8C6) 8445-8456
void Dispatcher::onGetoutCottage(Message *msg) {
	warning("STUB/untested: Dispatcher::onGetoutCottage (kind %d) not ported", msg->_cmd);
}

// MSG_SQ_CALL (42C937) 8457-8480
void Dispatcher::onSqCall(Message *msg) {
	warning("STUB/untested: Dispatcher::onSqCall (kind %d) not ported", msg->_cmd);
}

// MSG_SHOW_FINAL (42CA03) 8481-8488
void Dispatcher::onShowFinal(Message *msg) {
	warning("STUB/untested: Dispatcher::onShowFinal (kind %d) not ported", msg->_cmd);
}

// MSG_HIDE_GOATS (42CA4F) 8489-8504
void Dispatcher::onHideGoats(Message *msg) {
	warning("STUB/untested: Dispatcher::onHideGoats (kind %d) not ported", msg->_cmd);
}

// MSG_SHOW_INGAME_END (42CA9C) 8505-8508
void Dispatcher::onShowIngameEnd(Message *msg) {
	warning("STUB/untested: Dispatcher::onShowIngameEnd (kind %d) not ported", msg->_cmd);
}

// MSG_RESTART_RELIE (42C79D) 8515-8519
void Dispatcher::onRestartRelie(Message *msg) {
	warning("STUB/untested: Dispatcher::onRestartRelie (kind %d) not ported", msg->_cmd);
}

// MSG_CHANGE_STATE (42C7B4) 8522-8557
void Dispatcher::onChangeState(Message *msg) {
	warning("STUB/untested: Dispatcher::onChangeState (kind %d) not ported", msg->_cmd);
}

// MSG_RESTART_GAME_TOTAL (42BBCE) 8559-8592
void Dispatcher::onRestartGameTotal(Message *msg) {
	warning("STUB/untested: Dispatcher::onRestartGameTotal (kind %d) not ported", msg->_cmd);
}

// MSG_MOUSE_MOVE (42A89C) 8595-8615
void Dispatcher::onMouseMove(Message *msg) {
	warning("STUB/untested: Dispatcher::onMouseMove (kind %d) not ported", msg->_cmd);
}

// MSG_MOUSE_UP (41D4FE) 8616-8631
void Dispatcher::onMouseUp(Message *msg) {
	warning("STUB/untested: Dispatcher::onMouseUp (kind %d) not ported", msg->_cmd);
}

// MSG_CLICK_OBJECT (42AA00) 8632-9137
void Dispatcher::onClickObject(Message *msg) {
	warning("STUB/untested: Dispatcher::onClickObject (kind %d) not ported", msg->_cmd);
}

// MSG_CHANGE_STICK (42B97E) 9138-9238
void Dispatcher::onChangeStick(Message *msg) {
	warning("STUB/untested: Dispatcher::onChangeStick (kind %d) not ported", msg->_cmd);
}

// The menu is open: the message goes to the menu (9243-9288)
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
