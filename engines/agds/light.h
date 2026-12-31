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

#ifndef AGDS_LIGHT_H
#define AGDS_LIGHT_H

#include "common/rect.h"

namespace Graphics {
class ManagedSurface;
}

namespace AGDS {

struct Region;

// neither fog nor lights affect the transparent and shadow pixels of a sprite
inline bool isTintable(uint8 a, uint8 r, uint8 g, uint8 b) {
	return a != 0 && (a == 255 || r != 0 || g != 0 || b != 0);
}

// A light source in a room which tints the character standing behind it
class Light {
	int32 _color; // 0xRRGGBB to blend with, or negated brightening factor
	int _reach;
	Common::Point _pos;
	int _z;
	int _depthScale, _depthDivisor;

public:
	Light() : _color(0), _reach(0), _z(0), _depthScale(1), _depthDivisor(1) {}
	Light(int32 color, int reach, Common::Point pos, int z, int depthScale, int depthDivisor) : _color(color), _reach(reach), _pos(pos), _z(z), _depthScale(depthScale), _depthDivisor(depthDivisor) {}

	bool affects(int characterZ) const {
		return _reach > 0 && _z < characterZ;
	}

	// frame is the character sprite, feet are at the middle of its bottom edge
	void apply(Graphics::ManagedSurface &frame, Common::Point feet, int characterZ, const Region *region) const;
};

} // End of namespace AGDS

#endif /* AGDS_LIGHT_H */
