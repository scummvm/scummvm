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


#ifndef NGI_BARMALEI2000_SCENE2886_H
#define NGI_BARMALEI2000_SCENE2886_H

#include "ngi/adv/barmalei2000/game.h"

namespace NGI {

namespace Barmalei2000 {

/** The variables of the stage 26 (scene 2886, the cave with the treasure) */
struct TreasureState {
	/** dword_4E9730: the picture of the item that the hero holds at the click, 0 without one */
	uint16 _heldItem = 0;
	/** dword_4E9744: the scene takes clicks; the message 2100 sets it */
	int _inputEnabled = 0;
	/** dword_4E9754: the animation 184 of the scene 3944 is moved by this in y at every tick */
	int _offsetY = 0;
	/** dword_4E974C: the queue 4469 starts when the hero has crossed 400 looking right */
	bool _crossingPending = false;
	/** dword_4E9728: the queue 2893 has started (the hero crossed 350) */
	bool _crossed = false;
	/** dword_4E9750: the scene 3944 takes over at the next tick */
	bool _switchPending = false;
	/** dword_4E9748: the movement the parrot is asked for when the hero stops */
	int _parrotMovement = 0;
	/** byte_4E9758: the parrot is with the hero */
	bool _parrotFollows = false;
	/** byte_4E975C: the item 3098 was taken out of the strip, the queue 4517 starts at the tick */
	bool _itemTaken = false;
	/** dword_4E9724, dword_4E9720, dword_4E972C: the timers of 4463, 4462 and 2888 */
	TimedCommand *_timer4463 = nullptr;
	TimedCommand *_timer4462 = nullptr;
	TimedCommand *_timer2888 = nullptr;
};

TreasureState &treasureState();

} // End of namespace Barmalei2000

} // End of namespace NGI

#endif
