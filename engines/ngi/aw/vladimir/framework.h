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

#ifndef NGI_VLADIMIR_FRAMEWORK_H
#define NGI_VLADIMIR_FRAMEWORK_H

// Code of vladimir.exe; names are those of its IDB

namespace NGI {

namespace Lostpilots {
class CGameObject;
}

namespace Vladimir {

// game_init (41C840): boot is the boot parameter (0 = the menu, 1 to 10 = the level)
bool load(int boot);

// the repository wrappers (CDxTexture, CMovement, CStatics, Repository_*): repository.h

// the dialog, hint, controller and command classes, the menu helpers: ui.h

// The hit of a character: Command 17 / 103 to the target through handleMessage; source is the
// id of the shooter, kind 1 = bullet, 5 = press; returns the target's result (480310)
int postHit(Lostpilots::CGameObject *target, int hp, int kind, int sourceId, int x, int y, int speedX, int speedY);

} // End of namespace Vladimir

} // End of namespace NGI

#endif
