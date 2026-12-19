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

#ifndef NGI_BARMALEI2000_SCENE4747_H
#define NGI_BARMALEI2000_SCENE4747_H

#include "ngi/adv/barmalei2000/game.h"

namespace NGI {

namespace Barmalei2000 {

/** The variables of the stage 10 (scene 4747, the intro) */
struct Scene4747State {
	/** dword_4EA6A4: the scene takes clicks; the message 2100 sets it */
	int _inputEnabled = 0;
	/** word_4EA69C: the picture of the held item at the click, 0 without one */
	uint16 _heldItem = 0;
	/** byte_4E0910: the intro queue has not played yet */
	bool _introPending = true;
};

/** The state of the stage */
Scene4747State &introState();

/** Scene4747_playIntroQueue (416740): the title goes to the middle and the intro queue runs */
void playIntroQueue(Game &game);

} // End of namespace Barmalei2000

} // End of namespace NGI

#endif
