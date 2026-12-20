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

#ifndef NGI_HALGE_TOOLS_H
#define NGI_HALGE_TOOLS_H

#include "ngi/adv/halge/game.h"

namespace NGI {

namespace Halge {

/** The id of the animation in the scene, none for a missing one */
AniObject *aniOf(Game &game, int id, int copy = 0);
/** The picture that the strip holds in the hand, 0 for none */
int heldItemId(Game &game);
/** After a click on the scene: the item in the hand goes back into the strip */
void dropHeldAfterClick(Game &game);
/** Scene_chooseEdgeCursor (4504B0): the arrows at the edges of the view that can scroll further */
int edgeCursor(Game &game, int x, int y);

} // End of namespace Halge

} // End of namespace NGI

#endif
