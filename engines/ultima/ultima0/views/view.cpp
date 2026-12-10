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

#include "ultima/ultima0/views/view.h"
#include "ultima/ultima0/ultima0.h"

namespace Ultima {
namespace Ultima0 {
namespace Views {

Gfx::GfxSurface View::getSurface(bool innerBounds) const {
	Gfx::GfxSurface s(*g_events->getScreen(), innerBounds ? _innerBounds : _bounds);
	s.setColor(C_TEXT_DEFAULT);
	return s;
}

byte View::getColor(byte r, byte g, byte b) {
	return g_engine->_palette.findBestColor(r, g, b);
}

} // namespace Views
} // namespace Ultima0
} // namespace Ultima
