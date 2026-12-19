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

#include "ngi/ngi.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {

namespace Barmalei2000 {

// StatusBar_ctor (43E580): the bar holds the inventory
StatusBar::StatusBar(Game &game) : Barmalei::StatusBar(game), _inventory(new Inventory(game)) {
}

StatusBar::~StatusBar() {
}

// StatusBar_init (43E7A0): the pictures of the inventory stay where they are, the others wait
// above the bar
bool StatusBar::keepsPicture(const PictureObject *picture) const {
	return _inventory->isArrowOrMarker(picture->_id);
}

} // End of namespace Barmalei2000

} // End of namespace NGI
