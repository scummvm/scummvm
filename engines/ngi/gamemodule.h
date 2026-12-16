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

#ifndef NGI_GAMEMODULE_H
#define NGI_GAMEMODULE_H

namespace NGI {

class NGIEngine;
struct Entrance;

// What differs from game to game: the engine calls the module of the running game
// (createGameModule), never tests the game id. Hooks that few games use have a default.
class GameModule {
public:
	explicit GameModule(NGIEngine *vm) : _vm(vm) {}
	virtual ~GameModule() {}

	/** CGame::DoSetScene: the scene of the entrance becomes the current one */
	virtual bool doSetScene(const Entrance &entrance) = 0;
	/** The game state may be saved now */
	virtual bool canSaveGameState() = 0;

protected:
	NGIEngine *_vm;
};

/** The module of the game that the engine runs */
GameModule *createGameModule(NGIEngine *vm);

} // End of namespace NGI

#endif
