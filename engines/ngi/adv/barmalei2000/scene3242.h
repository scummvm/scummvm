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


#ifndef NGI_BARMALEI2000_SCENE3242_H
#define NGI_BARMALEI2000_SCENE3242_H

#include "ngi/adv/barmalei2000/game.h"

namespace NGI {

namespace Barmalei2000 {

/** The variables of the stage 28 (scene 3242, the ship) */
struct ShipState {
	/** pictureXShip, pictureYShip: where the ship picture stands; they stay between two entries */
	int _shipX = 840;
	int _shipY = 170;
	/** dword_4EF970: the picture of the item that the hero holds at the click, 0 without one */
	uint16 _heldItem = 0;
	/** dword_4EF980: the animation 3283 that follows the mouse while the item 3285 is held */
	AniObject *_carried = nullptr;
	/** dword_4EF9AC: the scene takes clicks; the message 2100 sets it */
	int _inputEnabled = 0;
	/** byte_4EF9B0: the queue 3339 starts when the animation 570 arrives */
	bool _followUpPending = false;
	/** byte_4EF9B4: the queue 3339 has run, or the item 16 is owned */
	bool _followUpDone = false;
	/** dword_4EF960: the ticks the item 3285 has been held over the rectangle of the ship */
	int _holdCount = 0;
	/** shipFlag (4E19A8): the animation 570 talks; the message 2004 of 570 sets it */
	bool _talkerOn = true;
	/** shipScrollOffset (4E19AC): the left bound of the places the hero walks to */
	int _walkLeft = 200;
	/** shipFlag2 (4E19B0): 0 when the walk ends left of 900, 1 on the right part of the ship */
	int _zone = 1;
};

ShipState &shipState();

/** Scene0183_buildWalkQueue (435280): the walk to x, y on the ship; fit ends it at the place */
MessageQueue *buildShipWalk(Game &game, bool fit, int commandY, int x, int y, int commandZ, int startX, int startY, int startStatics);
/** Scene3242_walkBoyNear (437140): the walk to the place next to x, y, then the message 2004 */
void walkBoyNear(Game &game, int x, int y);

} // End of namespace Barmalei2000

} // End of namespace NGI

#endif
