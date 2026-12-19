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

#ifndef NGI_BARMALEI2000_DEMO_H
#define NGI_BARMALEI2000_DEMO_H

namespace NGI {

namespace Barmalei2000 {

class Game;

/** The end screen of the Polish demo (442D20): the key and mouse messages that wait are dropped */
void dropInput(Game &game);
/** The loop of the end screen: a key message ('k') or the press of the left button ('d') ends it */
char waitForEnd(Game &game);

} // End of namespace Barmalei2000

} // End of namespace NGI

#endif
