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

#ifndef NGI_BARMALEI2000_BOY_H
#define NGI_BARMALEI2000_BOY_H

#include "ngi/ngi.h"

namespace NGI {

namespace Barmalei2000 {

class Game;

/** Scene_setWalkLimits (42F960): margins of the walks from the right and left edge, 0 is none */
void setWalkLimits(int right, int left);
int walkLimitRight();
int walkLimitLeft();

/** Scene_buildWalkQueueLimited (42F670): the walk to x, y, none when there; fit adds 316 or 318 */
MessageQueue *buildWalkQueueLimited(Game &game, bool fit, int commandY, int x, int y, int commandZ, int startX = -1, int startY = -1, int startStatics = 0);

/** Boy_turnToAni (42F980): the hero turns to the animation; copyId is the object of the queue */
void turnToAni(Game &game, int aniId, int copyId);
/** Boy_gestureAtAni (42FAE0): with an item in hand the hero gestures and says one of 3 lines */
void gestureAtAni(Game &game, int aniId, int copyId);
/** Boy_walkAndTurn (42FC90): the hero walks to within 50 of x and turns, then the command 2004 */
void walkAndTurn(Game &game, int commandY, int commandZ, int x, int y);
/** Boy_gestureSound (42FE20): the hero gestures towards x and says the sound */
void gestureSound(Game &game, int x, int soundId, int copyId);

} // End of namespace Barmalei2000

} // End of namespace NGI

#endif
