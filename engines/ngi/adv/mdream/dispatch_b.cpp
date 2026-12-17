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
	warning("STUB/untested: Dispatcher::onChangePouse (kind %d) not ported", msg->_cmd);
}

// MSG_NOTHING (4220A6) 3389-3577
void Dispatcher::onNothing(Message *msg) {
	warning("STUB/untested: Dispatcher::onNothing (kind %d) not ported", msg->_cmd);
}

// MSG_CAREFULL (422503) 3578-3677
void Dispatcher::onCarefull(Message *msg) {
	warning("STUB/untested: Dispatcher::onCarefull (kind %d) not ported", msg->_cmd);
}

// MSG_MOUSE (4227DA) 3678-3815
void Dispatcher::onMouse(Message *msg) {
	warning("STUB/untested: Dispatcher::onMouse (kind %d) not ported", msg->_cmd);
}

// MSG_START_GAME (422BD2) 3816-4292
void Dispatcher::onStartGame(Message *msg) {
	warning("STUB/untested: Dispatcher::onStartGame (kind %d) not ported", msg->_cmd);
}

// MSG_END_START (423891) 4293-4384
void Dispatcher::onEndStart(Message *msg) {
	warning("STUB/untested: Dispatcher::onEndStart (kind %d) not ported", msg->_cmd);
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
