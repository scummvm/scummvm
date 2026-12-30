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

#include "agds/light.h"
#include "agds/region.h"
#include "graphics/managed_surface.h"

namespace AGDS {

void Light::apply(Graphics::ManagedSurface &frame, Common::Point feet, int characterZ, const Region *region) const {
	const int dz = (_z - characterZ) * _depthScale / _depthDivisor;
	const int left = feet.x - frame.w / 2;

	for (int x = 0; x < frame.w; ++x) {
		if (region && region->walkPointInside(Common::Point(left + x, feet.y)) <= 0)
			continue;

		const int dx = left + x - _pos.x;
		for (int y = 0; y < frame.h; ++y) {
			uint32 *pixel = static_cast<uint32 *>(frame.getBasePtr(x, y));
			uint8 a, r, g, b;
			frame.format.colorToARGB(*pixel, a, r, g, b);
			// skip transparent and shadow pixels
			if (a == 0 || (r == 0 && g == 0 && b == 0 && a != 255))
				continue;

			// the original doubles the height above the feet and compares it
			// with the screen coordinate of the light
			const int dy = 2 * (frame.h - 1 - y) - _pos.y;
			const int intensity = static_cast<int>(100 * exp(-sqrt(static_cast<double>(dx * dx + dy * dy + dz * dz)) / _reach));

			int keep, add;
			if (_color < 0) {
				keep = 100 - _color * intensity;
				add = 0;
			} else {
				keep = 100 - intensity;
				add = intensity;
			}

			r = MIN((r * keep + ((_color >> 16) & 0xff) * add) / 100, 255);
			g = MIN((g * keep + ((_color >> 8) & 0xff) * add) / 100, 255);
			b = MIN((b * keep + (_color & 0xff) * add) / 100, 255);
			*pixel = frame.format.ARGBToColor(a, r, g, b);
		}
	}
}

} // End of namespace AGDS
