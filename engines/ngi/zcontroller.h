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


#ifndef NGI_ZCONTROLLER_H
#define NGI_ZCONTROLLER_H

#include "common/array.h"

namespace NGI {

class GameObject;

/**
 * CZController (XML ZCONTROLLER of a scene): keeps the objects in front of or behind each other by the bottom edge of
 * their pictures (the one lower on the screen is drawn in front). Not used by the 2015 data, so it is untested.
 */
class ZController {
public:
	struct Item {
		GameObject *object;
		int startY;     // the bottom edge, recomputed every update when changeY
		bool changeZ;   // the object gets its z from the order
		bool changeY;   // the bottom edge follows the object
		bool pending;   // startY is taken from the object at the first update (its texture is not known when the XML is read)
	};

	/** CZController::CZController, one ITEM */
	void addItem(GameObject *object, int startY, bool changeZ, bool changeY);
	/** CZController::Update */
	void update();
	/** CZController::RenderDbg: the bottom edges as 5 pixel bars */
	void renderDebug() const;

private:
	Common::Array<Item> _items;
};

} // End of namespace NGI

#endif // NGI_ZCONTROLLER_H
