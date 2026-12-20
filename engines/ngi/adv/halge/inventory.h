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

#ifndef NGI_HALGE_INVENTORY_H
#define NGI_HALGE_INVENTORY_H

#include "common/str.h"

namespace NGI {

namespace Halge {

/** The inventory (Inventory_ctor 4072E0): 109 items, state 0 absent, 1 in the strip, 2 held */
class Inventory {
public:
	enum {
		kItems = 109,
		kPages = 4,
		/** The status scene that holds the strip */
		kBarScene = 117
	};

	Inventory();

	/** Inventory_load (4087E0): the 109 states of a file of little endian dwords */
	void load(const Common::String &file);
	/** Inventory_save (4088E0) */
	void save(const Common::String &file) const;
	/** Inventory_dropHeld (407E90) */
	void dropHeld(bool use);

	int itemState(int item) const { return _state[item]; }

private:
	/** this[218 + i] */
	int _state[kItems];
};

} // End of namespace Halge

} // End of namespace NGI

#endif
