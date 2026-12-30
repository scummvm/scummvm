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

#ifndef AGDS_RAIN_H
#define AGDS_RAIN_H

#include "common/array.h"
#include "common/rect.h"
#include "common/scummsys.h"

namespace Graphics {
struct Surface;
} // namespace Graphics

namespace AGDS {

class AGDSEngine;

class Rain {
	struct Drop {
		int x, y;
		int speed;
		int length;
	};

	Common::Array<Drop> _drops;
	int _density;
	int _change;

public:
	Rain() : _density(0), _change(0) {
	}

	void setDensity(int density, int change);

	// drop positions are relative to the visible part of the rain area
	void tick(AGDSEngine &engine, const Common::Rect &area);
	void paint(Graphics::Surface &backbuffer, const Common::Rect &area) const;
};

} // End of namespace AGDS

#endif /* AGDS_RAIN_H */
