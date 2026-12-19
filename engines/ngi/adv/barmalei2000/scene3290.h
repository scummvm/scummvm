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


#ifndef NGI_BARMALEI2000_SCENE3290_H
#define NGI_BARMALEI2000_SCENE3290_H

#include "ngi/adv/barmalei2000/game.h"

namespace NGI {

namespace Barmalei2000 {

/** The variables of the stage 29 (scene 3290, the end) */
struct EndState {
	/** selectedInvItem (4EF9CC): the picture of the item that the hero holds at the click */
	uint16 _heldItem = 0;
	/** dword_4EF9DC: the scene takes clicks; the message 2100 sets it */
	int _inputEnabled = 0;
	/** parrotChatter (4E1B70): how many lines the animation 3308 chooses from, 0 for none */
	int _chatter = 4;
	/** endingStep (4E1B74): the scene of the end that comes next, -1 for none */
	int _step = -1;
	/** clickCount3295 (4EF9E4): the clicks on the animation 3295 */
	int _clickCount = 0;
	/** counterA (4EF9EC), counterB (4EF9E8): the lines of the entry that were told, they stay */
	int _countA = 0;
	int _countB = 0;
	/** stage29FirstVisit (4F0E6C): the boy has been here, it stays */
	bool _visited = false;
};

EndState &endState();

} // End of namespace Barmalei2000

} // End of namespace NGI

#endif
