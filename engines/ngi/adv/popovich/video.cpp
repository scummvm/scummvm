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

#include "common/system.h"

#include "ngi/ngi.h"
#include "ngi/adv/popovich/framework.h"

namespace NGI {

namespace Popovich {

// vrtRectangle and vrtFlush of ModalVideoPlayer_play (428080), intro_playIntro1 (423440)
void video_clearScreen() {
	g_ngi->_backgroundSurface.fillRect(Common::Rect(0, 0, 800, 600), g_ngi->_backgroundSurface.format.RGBToColor(0, 0, 0));

	g_system->copyRectToScreen(g_ngi->_backgroundSurface.getBasePtr(0, 0), g_ngi->_backgroundSurface.pitch, 0, 0, 800, 600);
	g_system->updateScreen();
}

} // End of namespace Popovich

} // End of namespace NGI
