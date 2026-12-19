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

#ifndef NGI_BARMALEI2000_MENU_H
#define NGI_BARMALEI2000_MENU_H

#include "ngi/adv/barmalei2000/game.h"

namespace NGI {

namespace Barmalei2000 {

/**
 * The menu of the interface (scene 2316, InterfaceMenu_ctor 40E8C0): the seam the game uses.
 * The menu, the exit dialog, the help and the load and save screens are not ported yet.
 */
class InterfaceMenu {
public:
	/** The states of the first dword of the object (Game_tick 440630) */
	enum State {
		kClosed = 0,
		kOpen = 1,
		kQuit = 2,
		kHelp = 3,
		kMenu = 4
	};

	virtual ~InterfaceMenu() {}

	/** InterfaceMenu_drawText (40C130), InterfaceMenu_updateFrame (40C0F0) */
	virtual void drawText() = 0;
	virtual void updateFrame() = 0;
	/** InterfaceMenu_closeAnimation (40F010): the menu starts to close */
	virtual void closeAnimation() = 0;

	int _state = kClosed;
};

} // End of namespace Barmalei2000

} // End of namespace NGI

#endif
