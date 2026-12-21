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


#ifndef NGI_ANIGAMES_CLIENT_CLIENT_H
#define NGI_ANIGAMES_CLIENT_CLIENT_H

#include "common/ptr.h"

#include "ngi/adv/anigames/interface.h"
#include "ngi/adv/anigames/client/gamesystem.h"
#include "ngi/adv/anigames/client/processor.h"
#include "ngi/adv/anigames/client/pulser.h"

namespace NGI {

namespace AniGames {

/** The messages of the window that the server hands to the client */
enum ClientMessage {
	kWmKeyDown = 256,
	kWmKeyUp = 257,
	kWmChar = 258,
	kWmMouseMove = 512,
	kWmLeftDown = 513,
	kWmLeftUp = 514,
	kWmRightDown = 516,
	kWmRightUp = 517
};

/** The keys the client reacts to */
enum VirtualKey {
	kVkEscape = 27,
	kVkSpace = 32,
	kVkLeft = 37,
	kVkUp = 38,
	kVkRight = 39,
	kVkDown = 40,
	kVkF10 = 121
};

/** The factory of the scenes of the mini games and cut scenes, for a client that gets none */
SceneFactory *createSceneFactory();

/** GameClient (0x1C bytes, ctor 10002780, vtable off_1007F000) */
class Client : public IGameClient {
public:
	Client(IGameServer *server, Core *core, SceneFactory *factory);
	~Client() override;

	void start(int kind) override;
	void release() override;
	bool processMessage(int message, uint32 wParam, uint32 lParam) override;
	void tick() override;

	GameSystem &gameSystem() { return _system; }
	Processor &processor() { return _processor; }
	Pulser &pulser() { return _pulser; }
	/** The pulses so far (+24) */
	uint frames() const { return _frames; }

private:
	IGameServer *_server;
	Common::ScopedPtr<SceneFactory> _ownFactory;
	GameSystem _system;
	Processor _processor;
	Pulser _pulser;
	uint _frames = 0;
};

/** createGameClient: the client for the server; the core is the one of the module */
IGameClient *createGameClient(IGameServer *server);

} // End of namespace AniGames

} // End of namespace NGI

#endif
