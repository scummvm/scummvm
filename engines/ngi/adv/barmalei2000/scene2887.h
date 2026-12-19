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


#ifndef NGI_BARMALEI2000_SCENE2887_H
#define NGI_BARMALEI2000_SCENE2887_H

#include "ngi/adv/barmalei2000/game.h"

namespace NGI {

namespace Barmalei2000 {

/** The variables of the two caves (scenes 2887 and 2886) that the saved game keeps */
struct CaveState {
	enum {
		kItems = 3
	};

	/** keyIndex (4F0DF4): the item of the three that sits in the hole of the wall */
	int _keyIndex = 0;
	/** caveVisited (4F0DE0): the scene 2887 has been entered */
	bool _visited = false;
	/** dword_4F0D88: where the picture of every item stands, -1000 for an item that was taken */
	int _places[kItems][2] = { { -1000, -1000 }, { -1000, -1000 }, { -1000, -1000 } };
};

/** The state of the caves */
CaveState &caveState();

/** The variables of the stage 25 (scene 2887) */
struct CaveRoomState {
	/** dword_4E9668: the picture of the item that the hero holds at the click, 0 without one */
	uint16 _heldItem = 0;
	/** word_4E96D8: the picture of the item that the hero walks to */
	uint16 _clickedItem = 0;
	/** dword_4E96E0: the scene takes clicks; the message 2100 sets it */
	int _inputEnabled = 0;
	/** dword_4E96E4: the movement the parrot is asked for when the hero stops */
	int _parrotMovement = 0;
	/** byte_4E96E8: the parrot is with the hero */
	bool _parrotFollows = false;
	/** dword_4E9670, dword_4E966C: the timers of the animations 4509 and 4445 */
	TimedCommand *_timerA = nullptr;
	TimedCommand *_timerB = nullptr;
};

CaveRoomState &caveRoomState();

} // End of namespace Barmalei2000

} // End of namespace NGI

#endif
