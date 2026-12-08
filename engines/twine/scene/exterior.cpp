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

#include "common/ptr.h"
#include "common/textconsole.h"
#include "twine/resources/hqr.h"
#include "twine/scene/exterior.h"
#include "twine/scene/gamestate.h"
#include "twine/scene/scene.h"
#include "twine/twine.h"

namespace TwinE {

constexpr int kExteriorCellSize = 512;

bool Exterior::load(TwinEEngine *engine, int cube) {
	static const char *const islandArchives[] = {
		"citadel.ile", "sendell.ile", "desert.ile", "emeraude.ile", "otringal.ile", "celebrat.ile",
		"platform.ile", "mosquibe.ile", "knartas.ile", "ilotcx.ile", "ascence.ile", "souscelb.ile"
	};
	constexpr int vertexCount = kVertices * kVertices;
	constexpr int triangleCount = kCells * kCells * 2;
	constexpr int water = 1;
	constexpr int phantomCube = 94;
	Scene &scene = *engine->_scene;
	_ground.clear();
	_heights.clear();
	_intensity.clear();
	_decorBounds.clear();
	if (cube == phantomCube) {
		_ground.resize(triangleCount, water << 12);
		_heights.resize(vertexCount, 0);
		_intensity.resize(vertexCount, 0);
		return true;
	}
	if (scene._island >= ARRAYSIZE(islandArchives) || scene._currentCubeX >= 16 || scene._currentCubeY >= 16) {
		warning("Invalid exterior island %u, cube coordinates (%u, %u)", scene._island, scene._currentCubeX, scene._currentCubeY);
		return false;
	}
	const char *archive = islandArchives[scene._island];
	if (scene._island == 0 && engine->_gameState->getChapter() >= 2 && !engine->_flagRain) {
		archive = "citabau.ile";
	} else if (scene._island == 5 && engine->_gameState->hasGameFlag(79)) {
		archive = "celebra2.ile";
	}

	Common::ScopedPtr<Common::SeekableReadStream> map(HQR::makeReadStream(archive, 0));
	if (!map || map->size() != 16 * 16 || !map->seek(scene._currentCubeY * 16 + scene._currentCubeX)) {
		warning("Invalid island map in %s", archive);
		return false;
	}
	const int index = map->readByte() & 127;
	if (map->err() || index == 0) {
		warning("Exterior cube %d is missing from %s", cube, archive);
		return false;
	}

	const int entry = 3 + 6 * (index - 1);
	Common::ScopedPtr<Common::SeekableReadStream> info(HQR::makeReadStream(archive, entry));
	Common::ScopedPtr<Common::SeekableReadStream> ground(HQR::makeReadStream(archive, entry + 2));
	Common::ScopedPtr<Common::SeekableReadStream> heights(HQR::makeReadStream(archive, entry + 4));
	Common::ScopedPtr<Common::SeekableReadStream> intensity(HQR::makeReadStream(archive, entry + 5));
	if (!info || info->size() != 10 * 4 || !ground || ground->size() != triangleCount * 4 ||
	    !heights || heights->size() != vertexCount * 2 || !intensity || intensity->size() != vertexCount) {
		warning("Invalid terrain entries for cube %d in %s", cube, archive);
		return false;
	}
	const uint32 alpha = info->readUint32LE();
	const int32 beta = info->readSint32LE();
	const int32 numDecors = info->readSint32LE();
	if (numDecors < 0 || numDecors > 200) {
		warning("Invalid decor count %d for exterior cube %d in %s", numDecors, cube, archive);
		return false;
	}
	if (numDecors != 0) {
		Common::ScopedPtr<Common::SeekableReadStream> decors(HQR::makeReadStream(archive, entry + 1));
		if (!decors || decors->size() != numDecors * 48) {
			warning("Invalid decor entry for exterior cube %d in %s", cube, archive);
			return false;
		}
		for (int i = 0; i < numDecors; ++i) {
			decors->skip(20);
			const int flag = decors->readSint32LE() >> 16;
			BoundingBox bounds;
			bounds.mins.x = decors->readSint32LE();
			bounds.mins.y = decors->readSint32LE();
			bounds.mins.z = decors->readSint32LE();
			bounds.maxs.x = decors->readSint32LE();
			bounds.maxs.y = decors->readSint32LE();
			bounds.maxs.z = decors->readSint32LE();
			if (flag != 0 && ABS(flag) <= 255) {
				const bool set = engine->_gameState->hasGameFlag(ABS(flag)) != 0;
				if ((flag > 0) == set) {
					continue;
				}
			}
			_decorBounds.push_back(bounds);
		}
		if (decors->err()) {
			_decorBounds.clear();
			return false;
		}
	}
	_ground.resize(triangleCount);
	_heights.resize(vertexCount);
	_intensity.resize(vertexCount);
	for (uint32 &triangle : _ground) {
		triangle = ground->readUint32LE();
	}
	for (int16 &y : _heights) {
		y = heights->readSint16LE();
	}
	if (intensity->read(_intensity.data(), vertexCount) != vertexCount || info->err() || ground->err() || heights->err()) {
		_ground.clear();
		warning("Truncated terrain entries for cube %d in %s", cube, archive);
		return false;
	}
	scene._alphaLight = alpha & 0xFFFF;
	scene._betaLight = beta;
	debug(2, "Loaded exterior terrain for cube %d from %s entry %d", cube, archive, entry);
	return true;
}

const uint32 *Exterior::groundCell(int32 x, int32 z) const {
	if (_ground.empty() || x < 0 || z < 0 || x >= kCells * kExteriorCellSize || z >= kCells * kExteriorCellSize) {
		return nullptr;
	}
	return &_ground[(z / kExteriorCellSize * kCells + x / kExteriorCellSize) * 2];
}

bool Exterior::isSecondTriangle(uint32 first, int32 x, int32 z) {
	return (first & (1 << 16)) ? kExteriorCellSize - 1 - x <= z : x >= z;
}

byte Exterior::terrainCode(int32 x, int32 y, int32 z) const {
	const uint32 *triangles = groundCell(x, z);
	if (!triangles || altitude(x, z, 0) < y - 1) {
		return 0;
	}
	return (triangles[isSecondTriangle(triangles[0], x % kExteriorCellSize, z % kExteriorCellSize)] >> 8) & 0xFF;
}

bool Exterior::collidesWithDecor(const IVec3 &mins, const IVec3 &maxs) const {
	for (const BoundingBox &bounds : _decorBounds) {
		if (bounds.mins.x <= maxs.x && bounds.maxs.x >= mins.x &&
		    bounds.mins.y <= maxs.y && bounds.maxs.y >= mins.y - 1 &&
		    bounds.mins.z <= maxs.z && bounds.maxs.z >= mins.z) {
			return true;
		}
	}
	return false;
}

// The original CalculAltitudeObjet selects one of the two triangles of each square.
int32 Exterior::altitude(int32 x, int32 z, int gameCode) const {
	const int cellSize = kExteriorCellSize;
	const uint32 *triangles = groundCell(x, z);
	if (!triangles) {
		return -1;
	}
	const int32 tileX = x / cellSize;
	const int32 tileZ = z / cellSize;
	x %= cellSize;
	z %= cellSize;
	const bool alternateDiagonal = triangles[0] & (1 << 16);
	const bool second = isSecondTriangle(triangles[0], x, z);
	if (gameCode == -1) {
		gameCode = (triangles[second] >> 12) & 15;
	}
	const int32 i = tileZ * kVertices + tileX;
	const int32 corners[] = {i, i + kVertices, i + kVertices + 1, i + 1};
	int32 y[4];
	for (int j = 0; j < 4; ++j) {
		y[j] = _heights[corners[j]];
		if (gameCode == 1 || gameCode == 12) { // Water and shallow water
			y[j] -= (_intensity[corners[j]] >> 4) * 200;
		}
	}
	if (!alternateDiagonal) {
		if (!second) {
			return y[0] + ((y[1] - y[0]) * z + (y[2] - y[1]) * x) / cellSize;
		}
		return y[0] + ((y[3] - y[0]) * x + (y[2] - y[3]) * z) / cellSize;
	}
	if (!second) {
		return y[0] + ((y[3] - y[0]) * x + (y[1] - y[0]) * z) / cellSize;
	}
	return y[1] + ((y[2] - y[1]) * x + (y[3] - y[2]) * (cellSize - 1 - z)) / cellSize;
}

} // namespace TwinE
