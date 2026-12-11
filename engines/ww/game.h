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

#ifndef WW_GAME_H
#define WW_GAME_H

#include "common/error.h"
#include "common/str.h"

namespace WW {

class WWEngine;

class Game {
protected:
	WWEngine *_vm;
	Game(WWEngine *vm) : _vm(vm) {}

public:
	static Game *init(WWEngine *vm);
	virtual ~Game() {}

	/**
	 * Runs the intro (unless a savegame is loaded at startup) and the game itself
	 */
	virtual void run() = 0;

	/**
	 * Savegames handled by the game itself (Dark Half). Wayne's World still uses GameLogic.
	 */
	virtual bool canSaveLoadGameStateCurrently() { return false; }
	virtual Common::Error saveGameState(int slot, const Common::String &desc) { return Common::kUnknownError; }
	virtual Common::Error loadGameState(int slot) { return Common::kUnknownError; }
};

} // End of namespace WW

#endif // WW_GAME_H
