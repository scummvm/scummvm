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

#ifndef MAGICTURN_INPUT_H
#define MAGICTURN_INPUT_H

namespace MagicTurn {

/** The values are the DirectInput scan codes of the default keys, because the scripts check them */
enum MagicTurnAction {
	kActionMenu = 1,
	kActionMoveForward = 16,
	kActionUse = 22,
	kActionInventory = 23,
	kActionConfirm = 28,
	kActionMoveBackward = 30,
	kActionStrafeLeft = 44,
	kActionStrafeRight = 45,
	kActionSkip = 66,
	kActionLookDown = 200,
	kActionTurnLeft = 203,
	kActionTurnRight = 205,
	kActionLookUp = 208
};

} // End of namespace MagicTurn

#endif // MAGICTURN_INPUT_H
