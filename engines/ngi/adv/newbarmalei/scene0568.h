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
#ifndef NGI_NEWBARMALEI_SCENE0568_H
#define NGI_NEWBARMALEI_SCENE0568_H

namespace NGI {

namespace Newbarmalei {

/** The state of the stages 14 and 20 of the scene 568 as the self tests read it */
namespace Scene568 {

struct Snapshot {
	int _tushMode = 0;
	int _heroMode = 0;
	int _critterState = 0;
	int _leaveStep = 0;
	int _inputEnabled = 0;
	int _robberActive = 0;
	int _slots[12] = {};
};

Snapshot snapshot();

/** nearestTableValue (41F860): the place of the table of the village that is next to x */
int placeNextTo(int x, int upward);

} // End of namespace Scene568

} // End of namespace Newbarmalei

} // End of namespace NGI

#endif
