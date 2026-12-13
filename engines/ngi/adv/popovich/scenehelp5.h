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

#ifndef NGI_POPOVICH_SCENEHELP5_H
#define NGI_POPOVICH_SCENEHELP5_H

#include "ngi/ngi.h"
#include "ngi/messages.h"

namespace NGI {

namespace Popovich {

// Small helpers of the scenes 48 to 62 (lane S5)
namespace S5 {

// X and Y (47E828, 47E82C): the mouse position in scene coordinates, set by updateScreen (408FC0)
inline int mouseX() {
	return g_ngi->_sceneRect.left + g_ngi->_mouseScreenPos.x;
}

inline int mouseY() {
	return g_ngi->_sceneRect.top + g_ngi->_mouseScreenPos.y;
}

// GlobalMessageQueueList_compact (430E40): the id for a queue that runs at once
inline int newQueueId() {
	return g_ngi->_globalMessageQueueList->compact();
}

} // End of namespace S5

} // End of namespace Popovich

} // End of namespace NGI

#endif
