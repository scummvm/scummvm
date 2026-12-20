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

#ifndef NGI_HALGE_STATUSBAR_H
#define NGI_HALGE_STATUSBAR_H

#include "common/ptr.h"

#include "ngi/adv/halge/game.h"
#include "ngi/adv/barmalei/statusbar.h"
#include "ngi/adv/halge/inventory.h"

namespace NGI {

namespace Halge {

/** The status bar (StatusBar_ctor 40B8B0, 0x5C bytes): the family bar and the strip at +84 */
class StatusBar : public Barmalei::StatusBar {
public:
	explicit StatusBar(Game &game);

	/** StatusBar_setup (40BA80): as the family one, with the strip of the status scene 117 */
	void setup(int icon0, int count0, int ticks, int goal, int left, int marker, int extra, int icon1, int count1);

	Common::ScopedPtr<Inventory> _inventory;
};

} // End of namespace Halge

} // End of namespace NGI

#endif
