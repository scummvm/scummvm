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

#ifndef TIGER_GAME_H
#define TIGER_GAME_H

#include "common/scummsys.h"

namespace Tiger {

class TigerEngine;

/**
 * The game layer of one title (seg000/seg001 of the EXE). The runtime part
 * (scenes, screens, cursors, timer, event loop) is shared in TigerEngine.
 */
class Game {
public:
	Game(TigerEngine *vm) : _vm(vm), _running(true) {}
	virtual ~Game() {}

	/** app_main: intro, title, then TigerEngine::mainLoop() */
	virtual void run() = 0;

	/** Event 0x10 on a gadget */
	virtual void onGadgetClick(uint16 id) = 0;
	/** Event 0x80: the gadget under the pointer changed (0 = none) */
	virtual void onGadgetEnter(uint16 id) = 0;
	/** Event 8 */
	virtual void onTimerExpired() = 0;

	/** g_gameRunning: the main loop runs while it is set */
	bool isRunning() const { return _running; }

protected:
	TigerEngine *_vm;
	bool _running;
};

} // End of namespace Tiger

#endif // TIGER_GAME_H
