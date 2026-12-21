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


#include "ngi/adv/anigames/core.h"
#include "ngi/adv/anigames/client/client.h"

namespace NGI {

namespace AniGames {

// GameClient_ctor (10002780)
Client::Client(IGameServer *server, Core *core, SceneFactory *factory)
	: _server(server), _ownFactory(factory ? nullptr : createSceneFactory()), _system(server, core),
	  _processor(&_system, factory ? factory : _ownFactory.get()), _pulser(83) {
}

// GameClient_dtor (10002A00)
Client::~Client() {
}

// GameClient_start (10002B20)
void Client::start(int kind) {
	_processor.startGame(kind);
}

// GameClient_release (10003540)
void Client::release() {
	delete this;
}

// GameClient_processMessage (10002BB0)
bool Client::processMessage(int message, uint32 wParam, uint32 lParam) {
	const int x = lParam & 0xFFFF;
	const int y = lParam >> 16;
	int id = 0;
	bool known = true;

	switch (message) {
	case kWmMouseMove:
		id = kMsgMouseMove;
		// the original answers an unknown message for the move, after it has sent it
		known = false;
		break;

	case kWmLeftDown:
		id = kMsgLeftDown;
		break;

	case kWmLeftUp:
		id = kMsgLeftUp;
		break;

	case kWmKeyDown:
		if (wParam == kVkLeft)
			id = kMsgLeftKeyDown;
		else if (wParam == kVkRight)
			id = kMsgRightKeyDown;

		break;

	case kWmKeyUp:
		switch (wParam) {
		case kVkEscape:
			id = kMsgEscape;
			break;

		case kVkSpace:
			id = kMsgSpace;
			break;

		case kVkLeft:
			id = kMsgLeftKeyUp;
			break;

		case kVkUp:
			id = kMsgKeyUp;
			break;

		case kVkRight:
			id = kMsgRightKeyUp;
			break;

		case kVkDown:
			id = kMsgKeyDown;
			break;

		case kVkF10:
			_processor.endGame();
			_server->finish(0, 0);

			return true;

		default:
			return false;
		}

		break;

	default:
		return false;
	}

	if (!id)
		return known;

	const Message msg(0, id, id == kMsgMouseMove || id == kMsgLeftDown || id == kMsgLeftUp ? x : 0,
	                  id == kMsgMouseMove || id == kMsgLeftDown || id == kMsgLeftUp ? y : 0, 0, 1, 0, 0, 0);

	_processor.processMessage(&msg);

	return known;
}

// GameClient_tick (10003390)
void Client::tick() {
	if (_pulser.pulse()) {
		const Message loop(0, kMsgLoop, 0, 0, 0, 1, 0, 0, 0);

		_frames++;
		_processor.processMessage(&loop);
	}

	if (_processor.hasActiveScene()) {
		const Message scroll(0, kMsgScroll, 0, 0, 0, 1, 0, 0, 0);

		_processor.processMessage(&scroll);
	}

	// the flush of the window loop of the host after the tick
	_system.core()->presentDrawn();
}

IGameClient *createGameClient(IGameServer *server) {
	return new Client(server, core(), nullptr);
}

} // End of namespace AniGames

} // End of namespace NGI
