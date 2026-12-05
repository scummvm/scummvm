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

// The debug drawing of the Android physics: line, quad and circle on the background surface

#include "common/debug.h"

#include "ngi/ngi.h"
#include "ngi/physics.h"

namespace NGI {

static uint32 colorOf(float red, float green, float blue) {
	const Graphics::PixelFormat &format = g_ngi->_backgroundSurface.format;
	return format.RGBToColor(static_cast<uint8>(red * 255.0f), static_cast<uint8>(green * 255.0f), static_cast<uint8>(blue * 255.0f));
}

// the alpha is not blended: the software renderer draws the outlines opaque
void physDrawLine(float red, float green, float blue, float alpha, float x0, float y0, float x1, float y1) {
	g_ngi->_backgroundSurface.drawLine(static_cast<int>(x0), static_cast<int>(y0), static_cast<int>(x1), static_cast<int>(y1), colorOf(red, green, blue));
}

void physDrawEmptyQuad(float red, float green, float blue, float alpha, float x, float y, float width, float height) {
	const Common::Rect rect(static_cast<int>(x), static_cast<int>(y), static_cast<int>(x + width), static_cast<int>(y + height));
	g_ngi->_backgroundSurface.frameRect(rect, colorOf(red, green, blue));
}

void physDrawCircle(float red, float green, float blue, float alpha, float x, float y, float radius) {
	g_ngi->_backgroundSurface.drawEllipse(static_cast<int>(x - radius), static_cast<int>(y - radius), static_cast<int>(x + radius),
		static_cast<int>(y + radius), colorOf(red, green, blue), false);
}

} // End of namespace NGI
