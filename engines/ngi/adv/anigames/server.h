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


#ifndef NGI_ANIGAMES_SERVER_H
#define NGI_ANIGAMES_SERVER_H

#include "common/array.h"
#include "common/ptr.h"

#include "ngi/adv/anigames/input.h"
#include "ngi/adv/anigames/interface.h"
#include "ngi/adv/anigames/sound.h"
#include "ngi/adv/anigames/timer.h"

namespace NGI {

namespace AniGames {

class App;
class LeoGame;
class Resources;

// The server of the client (GameServer 0x10 bytes, ctor 412C60): services, input and tick forwarder
class Server : public IGameServer, public InputListener, public Ticker {
public:
	Server(App *app, LeoGame *game);
	~Server() override;

	// GameServer_startClient (412D20): the client takes the input and the frame
	void startClient(int kind);
	// the client is there between the start and its finish
	bool running() const { return _running; }
	// the client, made at the first game
	IGameClient *client() const { return _client.get(); }
	// the player leaves the game of the client (F10)
	void leave();

	SoundManager *soundManager() override;
	Common::String rootFolder() override;
	Common::String text(const Common::String &key) override;
	const byte *font(const Common::String &name) override;
	ISound *loadWave(const Common::String &name, bool flag) override;
	IAdviser *adviser(int index) override;
	// GameServer_finish (412E70): the kind of the game 1 to 11 and the result of its last scene
	void finish(int kind, int result) override;

	// the listener of the server (46D78C): the messages go to the client
	bool onMouseMove(const MouseEvent &event) override;
	bool onLeftDown(const MouseEvent &event) override;
	bool onLeftUp(const MouseEvent &event) override;
	bool onRightDown(const MouseEvent &event) override;
	bool onRightUp(const MouseEvent &event) override;
	bool onChar(const KeyEvent &event) override;
	bool onKeyDown(const KeyEvent &event) override;
	bool onKeyUp(const KeyEvent &event) override;

	// the tick element of the frame list (46D7BC)
	void tick() override;

private:
	class AdviserLink;

	bool forward(int message, int wParam, int lParam);
	bool forwardMouse(int message, const MouseEvent &event);
	// the second half of GameServer_finish: what the strategy part does with the result
	void applyResult(int kind, int result);

	App *_app;
	LeoGame *_game;
	SoundManager _sounds;
	Common::ScopedPtr<IGameClient> _client;
	Common::Array<Common::SharedPtr<IAdviser> > _advisers;
	bool _running = false;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
