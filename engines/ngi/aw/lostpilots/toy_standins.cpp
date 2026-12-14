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

#include "common/hash-str.h"
#include "common/str.h"

#include "ngi/ngi.h"
#include "ngi/aw/lostpilots/framework.h"

// Adapters of the real members (platforms, heroes) and the one STUB where the function is not
// ported; the declarations are in framework.h.

namespace NGI {

namespace Lostpilots {

static void standin(const char *name) {
	static Common::StringMap warned;

	if (warned.contains(name))
		return;

	warned.setVal(name, "");

	warning("STUB/untested: %s (stand-in)", name);
}

// Scene_moveObject (44DC20): the checked variant is 44D720
int Scene_moveObject(CScene *scene, const WinRect &rect, Common::Array<CGameObject *> *objects, CGameObject *source, int hitpoints, int a6, int a7) {
	standin("Scene_moveObject (44DC20)");

	return 0;
}

// the current item of CFloatingPlatform: the fifth entry of +504 (kCurrentItem of platforms.cpp)
CGameObject *CFloatingPlatform_getCurrentItem(CFloatingPlatform *platform) {
	return platform->_items.size() > 4 ? platform->_items[4] : nullptr;
}

int CHero_getHeroFlags(CGameObject *hero) {
	return static_cast<CHero *>(hero)->_heroFlags;
}

} // End of namespace Lostpilots

} // End of namespace NGI
