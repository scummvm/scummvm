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

#ifndef NGI_BARMALEI2000_SCENE3229_H
#define NGI_BARMALEI2000_SCENE3229_H

#include "ngi/adv/barmalei2000/game.h"

namespace NGI {

namespace Barmalei2000 {

/** The variables of the stage 9 (scene 3229, the bridge to the lake) */
struct BridgeState {
	/** dword_4E95C0: the clicks are taken */
	int _inputEnabled = 0;
	/** dword_4E95B4: the picture of the held item at the click, 0 without one */
	uint16 _heldItem = 0;
	/** dword_4E95AC: the hero has left to the left, the stage ends when the parrot is out */
	int _leaving = 0;
	/** dword_4E95B0: the hero walks to the left edge, the parrot is called */
	int _walkLeft = 0;
	/** dword_4F0E3C: the first walk of the parrot to the right has happened (stays) */
	int _introDone = 0;
	/** dword_4E95B8, dword_4E95A8: the timers of the parrot and of the bird */
	TimedCommand *_timerParrot = nullptr;
	TimedCommand *_timerBird = nullptr;
};

/** The state of the stage */
BridgeState &bridgeState();

} // End of namespace Barmalei2000

} // End of namespace NGI

#endif
