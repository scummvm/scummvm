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
/** The count of the phases of a movement that the timers use; 1 for a missing movement */
int phaseCount(AniObject *ani, int movementId);
int phaseCount(Movement *movement);
/** A help page that waits for an answer (HelpManager_openPage, HelpManager_open: no messages) */
void showHelpPage(Game &game, int page, int type);
/** A message that goes to the handlers of the game (globalMessageHandler) */
void sendGlobal(Game &game, int kind);
/** The size of the first picture of the scene (PictureObject_getFullSize of the background) */
Common::Point backgroundSize(Scene *scene);
/** The picture that the strip holds in the hand, 0 for none */
int heldItemId(Game &game);
/** After a click on the scene: the item in the hand goes back into the strip */
void dropHeldAfterClick(Game &game);
/** The walk of the hero in a way tower (as Scene0046_walkTo, 42AA00): none when he stands there */
MessageQueue *wayWalk(Game &game, bool exact, int startStatics, int x, int y, int startX, int startY);
/** Scene_chooseEdgeCursor (4504B0): the arrows at the edges of the view that can scroll further */
int edgeCursor(Game &game, int x, int y);

} // End of namespace Halge

} // End of namespace NGI

#endif
