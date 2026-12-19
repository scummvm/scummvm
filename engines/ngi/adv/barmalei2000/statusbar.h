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

#ifndef NGI_BARMALEI2000_STATUSBAR_H
#define NGI_BARMALEI2000_STATUSBAR_H

#include "common/ptr.h"

#include "ngi/adv/barmalei/statusbar.h"
#include "ngi/adv/barmalei2000/game.h"
#include "ngi/adv/barmalei2000/inventory.h"

namespace NGI {

namespace Barmalei2000 {

/** The status bar (StatusBar_ctor 43E580, 0x5C bytes): the family bar and the strip at +84 */
class StatusBar : public Barmalei::StatusBar {
public:
	explicit StatusBar(Game &game);
	~StatusBar() override;

	/** Inventory_isArrowOrMarkerId: the pictures of the strip stay where they are at set up */
	bool keepsPicture(const PictureObject *picture) const override;

	Common::ScopedPtr<Inventory> _inventory;
};

} // End of namespace Barmalei2000

} // End of namespace NGI

#endif
