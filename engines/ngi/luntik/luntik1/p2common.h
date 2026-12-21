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

#ifndef NGI_LUNTIK_LUNTIK1_P2COMMON_H
#define NGI_LUNTIK_LUNTIK1_P2COMMON_H

#include "ngi/luntik/framework.h"

// The small helpers that the scenes of the playrooms 1 and 2 (and 5) repeat: the message commands,
// the loop over the scene objects, the rand of the CRT and the end of a level

namespace NGI {

class Command;
class Scene;

namespace Luntik {

namespace Luntik1 {

// Command_ctorDefault with kind 17, the number and flag 2, then Command_postMessage; the word at
// +8 and the parameter at +40 are the values that the receiver reads
void postGameMessage(int message, int word = 0, int param = 0);
// the scene handler of a game: every object gets the message of kind 17 (slot 3)
void forwardToObjects(Command *cmd);
// rand (the CRT) of the original: 0 to 32767
int gameRand();
// CDialogController_isTalking(scene dialogs, 0)
bool sceneIsTalking();
// the won state of every level: the bit of the level is set and the album opens when it was not
// set yet (the modal object of the original is dword_488118)
void levelOpenAlbum(LevelObject *level);

} // End of namespace Luntik1

} // End of namespace Luntik

} // End of namespace NGI

#endif
