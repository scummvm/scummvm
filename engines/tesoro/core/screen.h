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

#ifndef TESORO_CORE_SCREEN_H
#define TESORO_CORE_SCREEN_H

#include "graphics/pixelformat.h"

namespace Tesoro {

/** The game's screen: 640x480, with the origin of the game's coordinates at the middle. */
enum ScreenSize {
	kScreenWidth = 640,
	kScreenHeight = 480,
	kScreenHalfWidth = kScreenWidth / 2,
	kScreenHalfHeight = kScreenHeight / 2
};

/** The 16-bit pixel format of the screen and of the composed frame. */
inline Graphics::PixelFormat screenFormat() {
	return Graphics::PixelFormat(2, 5, 6, 5, 0, 11, 5, 0, 0);
}

} // End of namespace Tesoro

#endif
