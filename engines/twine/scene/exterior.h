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

#ifndef TWINE_SCENE_EXTERIOR_H
#define TWINE_SCENE_EXTERIOR_H

#include "common/array.h"
#include "twine/shared.h"

namespace TwinE {

class TwinEEngine;

class Exterior {
	static const int kCells = 64;
	static const int kVertices = kCells + 1;

	Common::Array<uint32> _ground;
	Common::Array<int16> _heights;
	Common::Array<byte> _intensity;
	Common::Array<BoundingBox> _decorBounds;

	const uint32 *groundCell(int32 x, int32 z) const;
	static bool isSecondTriangle(uint32 first, int32 x, int32 z);

public:
	bool load(TwinEEngine *engine, int cube);

	// A game code of -1 uses the code of the triangle under the point.
	int32 altitude(int32 x, int32 z, int gameCode) const;
	byte terrainCode(int32 x, int32 y, int32 z) const;
	bool collidesWithDecor(const IVec3 &mins, const IVec3 &maxs) const;
};

} // namespace TwinE

#endif
