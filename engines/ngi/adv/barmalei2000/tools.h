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

#ifndef NGI_BARMALEI2000_TOOLS_H
#define NGI_BARMALEI2000_TOOLS_H

#include "ngi/ngi.h"

namespace NGI {

namespace Barmalei {

class Core;

}

namespace Barmalei2000 {

/** Scene_removeAniById (43C320): the animation of the current scene goes out of it and is reset */
void removeAniById(Barmalei::Core &game, int id);

/** Stage_updateCursorVisibility (43ACB0): the mouse pointer is hidden in the stages 22 and 24 */
void updateCursorVisibility(Barmalei::Core &game, int stage);

/** Parrot_randomIdleMessage (42F580): the message of the list for this tick, -1 for none;
 *  one tick in divisor sends one */
int pickAmbientMessage(const uint16 *messages, int count, int divisor, int (*roll)() = nullptr);

/** The message of pickAmbientMessage goes to the global handler */
void playRandomAmbientMessage(Barmalei::Core &game, const uint16 *messages, int count, int divisor);

} // End of namespace Barmalei2000

} // End of namespace NGI

#endif
