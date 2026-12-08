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
#include "common/hashmap.h"
#include "common/rect.h"
#include "twine/parser/body.h"
#include "twine/shared.h"

namespace TwinE {

class TwinEEngine;

class Exterior {
	static const int kCells = 64;
	static const int kVertices = kCells + 1;

	Common::Array<uint32> _ground;
	Common::Array<int16> _heights;
	Common::Array<byte> _intensity;
	struct Decor {
		BoundingBox bounds;
		IVec3 pos;
		uint16 model;
		uint16 beta;
		int flag;
	};

	Common::Array<Decor> _decors;
	Common::HashMap<int, BodyData> _decorModels;
	Common::Array<byte> _groundTexture;
	Common::Array<byte> _objectTexture;
	Common::Array<byte> _textureCoords;
	Common::Array<byte> _skySeaTexture; // RESS SkySea 256x256 (sea = left 128x128)
	Common::Array<int32> _depthBuffer;
	int32 _fogStart = 12000;
	int32 _farClip = 48000;
	int32 _skyY = 12500;
	uint16 _cubeBitField = 0xFFFF; // which of the 4x4 sea tiles to draw (DrawOneSea)
	int _skySeaIslandKey = -1;     // last loaded island/weather key for SkySeaTexture

	const uint32 *groundCell(int32 x, int32 z) const;
	static bool isSecondTriangle(uint32 first, int32 x, int32 z);
	static bool isDecorVisible(const TwinEEngine *engine, const Decor &decor);
	bool isSteep(int32 x, int32 z) const;
	bool loadSkySeaTexture(TwinEEngine *engine, int island, bool stormCleared);
	void drawOneSea(TwinEEngine *engine, int32 near);

public:
	bool load(TwinEEngine *engine, int cube);
	void drawTerrain(TwinEEngine *engine);
	void drawDecors(TwinEEngine *engine);
	bool drawDepthActor(TwinEEngine *engine, const IVec3 &pos, int32 beta, const BodyData &body, Common::Rect &bounds);
	void recover(TwinEEngine *engine, const Common::Rect &clip, const IVec3 &pos, int32 height, int32 margin) const;
	int32 depthAt(int x, int y, int width) const { return _depthBuffer[y * width + x]; }
	static int32 nearClip(int height) { return 3000 * 480 / MAX(480, height); }
	int32 farClip() const { return _farClip; }
	int32 fogStart() const { return _fogStart; }

	// A game code of -1 uses the code of the triangle under the point.
	int32 altitude(int32 x, int32 z, int gameCode) const;
	byte terrainCode(int32 x, int32 y, int32 z) const;
	ShapeType groundCollision(const TwinEEngine *engine, const IVec3 &position, int gameCode, int32 &height) const;
	bool collidesWithDecor(const TwinEEngine *engine, const IVec3 &mins, const IVec3 &maxs) const;
};

} // namespace TwinE

#endif
