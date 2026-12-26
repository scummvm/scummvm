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

namespace Graphics {
class ManagedSurface;
}

namespace TwinE {

class TwinEEngine;
struct ActorStruct;

class Exterior {
	static const int kCells = 64;
	static const int kVertices = kCells + 1;

	struct Decor {
		BoundingBox bounds;
		IVec3 pos;
		uint16 model;
		uint16 beta;
		int flag;
		byte gameCode;
	};

	struct Terrain {
		Common::Array<uint32> ground;
		Common::Array<int16> heights;
		Common::Array<byte> intensity;
		Common::Array<byte> textureCoords;
		Common::Array<Decor> decors;
		int32 alphaLight = 0;
		int32 betaLight = 0;
		int32 fogStart = 12000;
		int32 farClip = 48000;
		int32 skyY = 12500;
		int32 animatedOffsets[4]{-1, -1, -1, -1};
		uint16 seaTiles = 0xFFFF;
	};

	Terrain _terrain[3][3];
	byte _islandMap[16 * 16]{};
	Common::HashMap<int, BodyData> _decorModels;
	Common::Array<byte> _groundTexture;
	Common::Array<byte> _objectTexture;
	Common::Array<byte> _skySeaTexture; // RESS SkySea 256x256 (sea = left 128x128)
	int32 _nextTerrainFrame = 0;
	int _terrainFrame = 0;
	bool _seaVisible = false;
	Common::Array<const Terrain *> _animatedTerrain;
	Common::Array<int32> _depthBuffer;
	int _skySeaIslandKey = -1;     // last loaded island/weather key for SkySeaTexture
	/** Classic NumDecorsCol - index of last decor hit by WorldColBrickDecors. */
	int32 _numDecorsCol = -1;

	const uint32 *groundCell(int32 x, int32 z) const;
	static bool isSecondTriangle(uint32 first, int32 x, int32 z);
	static bool isDecorVisible(const TwinEEngine *engine, const Decor &decor);
	static bool testZVDecors(const Decor &decor, int32 x, int32 y, int32 z);
	static bool testZVDecorsZV(const Decor &decor, int32 xmin, int32 ymin, int32 zmin, int32 xmax, int32 ymax, int32 zmax);
	bool worldColBrickDecors(const TwinEEngine *engine, int32 xmin, int32 ymin, int32 zmin, int32 xmax, int32 ymax, int32 zmax, int32 &decorIndex) const;
	const Terrain &currentTerrain() const { return _terrain[1][1]; }
	bool animateTerrainTile(const Terrain &terrain);
	bool loadTerrain(const char *archive, int entry, bool earlyDemo, Terrain &terrain);
	bool loadSkySeaTexture(TwinEEngine *engine, int island, bool stormCleared);
	void drawSkySea(TwinEEngine *engine, Graphics::ManagedSurface &target, const Terrain &terrain, const IVec3 &origin, int32 near, bool sky);
	void drawTerrainTile(TwinEEngine *engine, Graphics::ManagedSurface &target, const Terrain &terrain, const IVec3 &origin, int32 near);
	void drawDecors(TwinEEngine *engine, Graphics::ManagedSurface &target, const Terrain &terrain, const IVec3 &origin);

public:
	static constexpr int kWorldSize = 32768;
	static constexpr int kPhantomCube = 94;
	bool hasLand(int x, int z) const;
	/** Classic GiveTerrainCol - steep / forbidden terrain poly under (x,z). */
	bool isSteep(int32 x, int32 z) const;
	int32 getSkateBeta(TwinEEngine *engine, const IVec3 &pos, const IVec3 &next) const;
	bool load(TwinEEngine *engine, int cube);
	bool animateTerrain(int32 time);
	void drawTerrain(TwinEEngine *engine);
	bool drawDepthActor(TwinEEngine *engine, const IVec3 &pos, int32 beta, const BodyData &body, Common::Rect &bounds);
	void recover(TwinEEngine *engine, const Common::Rect &clip, const IVec3 &pos, int32 height, int32 margin) const;
	int32 depthAt(int x, int y, int width) const {
		if (width <= 0 || x < 0 || y < 0 || _depthBuffer.empty()) {
			return farClip();
		}
		const uint idx = (uint)y * (uint)width + (uint)x;
		if (idx >= _depthBuffer.size()) {
			return farClip();
		}
		return _depthBuffer[idx];
	}
	static int32 nearClip(int height) { return 3000 * 480 / MAX(480, height); }
	int32 farClip() const { return currentTerrain().farClip; }
	int32 fogStart() const { return currentTerrain().fogStart; }

	int32 shadowHeight(const TwinEEngine *engine, int32 x, int32 z, int32 ground, int32 ceiling) const;
	// A game code of -1 uses the code of the triangle under the point.
	int32 altitude(int32 x, int32 z, int gameCode) const;
	byte terrainCode(int32 x, int32 y, int32 z) const;
	byte decorCode(uint32 index) const;
	/**
	 * Classic WorldColBrickExt + ReajustPosExt height.
	 * Point-in-AABB (YMin..YMax). On decor hit with terrain altitude <= YMax, returns kSolid
	 * and sets height to YMax+1. decorIndex receives the hit decor or -1.
	 */
	ShapeType groundCollision(const TwinEEngine *engine, const IVec3 &position, int gameCode, int32 &height, int32 *decorIndex = nullptr) const;
	/** Reset classic NumDecorsCol before DoCornerReajustDecors. */
	void resetDecorsCol() { _numDecorsCol = -1; }
	/**
	 * Classic DoCornerReajustDecors: actor ZV vs decor. When OldY is on the top half-brick,
	 * stands on YMax+1 and sets CarryBy to decorIndex|CARRY_BY_DECORS.
	 */
	bool doCornerReajustDecors(TwinEEngine *engine, ActorStruct &actor, IVec3 &processActor, const IVec3 &oldPos);
	/** Classic CheckCarryBy decor branch: clear CarryBy when ZV no longer overlaps. */
	void checkCarryByDecor(const TwinEEngine *engine, ActorStruct &actor, const IVec3 &processActor) const;
	bool collidesWithDecor(const TwinEEngine *engine, const IVec3 &mins, const IVec3 &maxs) const;
	int32 decorCount() const { return (int32)currentTerrain().decors.size(); }
	const Decor &decor(int32 index) const { return currentTerrain().decors[index]; }
};

} // namespace TwinE

#endif
