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

#ifndef NGI_BARMALEI2000_SCENE3418_H
#define NGI_BARMALEI2000_SCENE3418_H

#include "ngi/adv/barmalei2000/game.h"

namespace NGI {

namespace Barmalei2000 {

/** The variables of the stage 15 (scene 3418, the way with the flower) */
struct WayState {
	/** way_inputEnabled (4F1024): the clicks are taken, the message 2100 sets it */
	int _inputEnabled = 0;
	/** way_heldItem (4F1010): the picture of the held item at the click, 0 without one */
	uint16 _heldItem = 0;
	/** way_porcupineTimer (4F1014): the timer of the porcupine */
	TimedCommand *_timer = nullptr;
};

/** The state of the stage */
WayState &wayState();

} // End of namespace Barmalei2000

} // End of namespace NGI

#endif
