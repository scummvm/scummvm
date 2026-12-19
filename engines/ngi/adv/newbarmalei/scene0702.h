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
#ifndef NGI_NEWBARMALEI_SCENE0702_H
#define NGI_NEWBARMALEI_SCENE0702_H

namespace NGI {

namespace Newbarmalei {

class Game;

/** Scene0702_updateMapPictures (419F80): level 0 hides the map and the compass */
void updateMapPictures(Game &game, int level);

/** g_stage4Queue (4E7744): the queue of the later visit that the sea runs, 0 for none */
int &stage4Queue();

} // End of namespace Newbarmalei

} // End of namespace NGI

#endif
