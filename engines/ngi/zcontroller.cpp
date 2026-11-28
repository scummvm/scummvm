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


#include "common/debug.h"

#include "ngi/ngi.h"
#include "ngi/objects.h"
#include "ngi/gfx.h"
#include "ngi/zcontroller.h"

namespace NGI {

void ZController::addItem(GameObject *object, int startY, bool changeZ, bool changeY) {
	Item item;
	item.object = object;
	item.startY = startY;
	item.changeZ = changeZ;
	item.changeY = changeY;
	// the original takes the bottom edge when the object has neither a start value nor follows its position
	item.pending = !changeY && startY == 0;
	_items.push_back(item);
}

void ZController::update() {
	for (Item &item : _items) {
		if (item.changeY || item.pending) {
			item.startY = item.object->_y + item.object->getSize().y;
			item.pending = false;
		}
	}

	// bubble sort: the lower the bottom edge, the earlier the item
	bool swapped;
	do {
		swapped = false;
		for (uint i = 1; i < _items.size(); ++i) {
			if (_items[i - 1].startY < _items[i].startY) {
				SWAP(_items[i - 1], _items[i]);
				swapped = true;
			}
		}
	} while (swapped);

	if (_items.size() < 2)
		return;

	for (uint i = 0; i + 1 < _items.size(); ++i) {
		if (_items[i].changeZ)
			_items[i].object->_z = _items[i + 1].object->_z - 5;
	}
	const uint last = _items.size() - 1;
	if (_items[last].changeZ)
		_items[last].object->_z = _items[last - 1].object->_z + 5;
}

void ZController::renderDebug() const {
	Graphics::ManagedSurface &target = g_ngi->_backgroundSurface;
	const uint32 white = target.format.RGBToColor(255, 255, 255);
	for (const Item &item : _items) {
		const int x = item.object->_x;
		target.fillRect(Common::Rect(x, item.startY, x + item.object->getSize().x, item.startY + 5), white);
	}
}

} // End of namespace NGI
