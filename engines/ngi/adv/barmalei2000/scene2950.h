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

#ifndef NGI_BARMALEI2000_SCENE2950_H
#define NGI_BARMALEI2000_SCENE2950_H

#include "ngi/adv/barmalei2000/game.h"

namespace NGI {

namespace Barmalei2000 {

/** The variables of the stage 14 (scene 2950, the tied elephant) */
struct ElephantState {
	/** inputEnabled14 (4F0AF4): the clicks are taken, the message 2100 sets it */
	int _inputEnabled = 0;
	/** selectedItem (4F0AE0): the picture of the held item at the click, 0 without one */
	uint16 _heldItem = 0;
	/** stage14Progress (4F0E48): the message 2100 with 7 has come, it stays */
	bool _progress = false;
	/** stage14Done (4F0AF8): the elephant has been freed (the flag 1 of the progress) */
	bool _done = false;
	/** elefTick (4F0AE4): the timer of the elephant, the message 2100 of it starts it */
	TimedCommand *_timer = nullptr;
};

/** The state of the stage */
ElephantState &elephantState();

} // End of namespace Barmalei2000

} // End of namespace NGI

#endif
