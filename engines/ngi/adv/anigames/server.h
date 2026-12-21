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

namespace NGI {

namespace AniGames {

class App;
class LeoGame;

// What Leo.exe does when a game of the client is over (GameServer_finish 412E70)
class Server {
public:
	Server(App *app, LeoGame *game) : _app(app), _game(game) {}

	// the kind of the game 1 to 11 and the result of its last scene
	void finish(int kind, int result);

private:
	App *_app;
	LeoGame *_game;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
