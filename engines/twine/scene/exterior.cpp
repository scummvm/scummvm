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

#include "common/algorithm.h"
#include "common/endian.h"
#include "common/ptr.h"
#include "common/textconsole.h"
#include "twine/renderer/renderer.h"
#include "twine/renderer/renderer_software.h"
#include "twine/renderer/screens.h"
#include "twine/resources/hqr.h"
#include "twine/resources/resources.h"
#include "twine/scene/actor.h"
#include "twine/scene/exterior.h"
#include "twine/scene/gamestate.h"
#include "twine/scene/grid.h"
#include "twine/scene/movements.h"
#include "twine/scene/scene.h"
#include "twine/twine.h"

namespace TwinE {

constexpr int kExteriorCellSize = 512;
constexpr int kSeaPolyCote = 4;   // classic NB_POLYS_COTE
constexpr int32 kSeaY = -50;      // classic Y_SEA

bool Exterior::hasLand(int x, int z) const {
	return x >= 0 && x < 16 && z >= 0 && z < 16 && (_islandMap[z * 16 + x] & 127) != 0;
}

bool Exterior::load(TwinEEngine *engine, int cube) {
	static const char *const islandArchives[] = {
		"citadel.ile", "sendell.ile", "desert.ile", "emeraude.ile", "otringal.ile", "celebrat.ile",
		"platform.ile", "mosquibe.ile", "knartas.ile", "ilotcx.ile", "ascence.ile", "souscelb.ile"
	};
	constexpr int vertexCount = kVertices * kVertices;
	constexpr int triangleCount = kCells * kCells * 2;
	constexpr int water = 1;
	Scene &scene = *engine->_scene;
	for (auto &row : _terrain) {
		for (Terrain &terrain : row) {
			terrain = Terrain();
		}
	}
	_decorModels.clear();
	_groundTexture.clear();
	_objectTexture.clear();
	_animatedTerrain.clear();
	_seaVisible = false;
	_nextTerrainFrame = 0;
	Terrain &current = _terrain[1][1];
	const bool phantom = cube == kPhantomCube;
	if (phantom) {
		current.ground.resize(triangleCount, water << 12);
		current.heights.resize(vertexCount, 0);
		current.intensity.resize(vertexCount, 0);
	}
	if (scene._island >= ARRAYSIZE(islandArchives) || (!phantom && (scene._currentCubeX < 0 || scene._currentCubeX >= 16 ||
	    scene._currentCubeY < 0 || scene._currentCubeY >= 16))) {
		warning("Invalid exterior island %u, cube coordinates (%d, %d)", scene._island, scene._currentCubeX, scene._currentCubeY);
		return false;
	}
	const char *archive = islandArchives[scene._island];
	const bool earlyDemo = engine->isLBA2Demo1996();
	const bool stormCleared = earlyDemo ? engine->_gameState->hasGameFlag(kLba2DemoStormClearedFlag) != 0 :
		engine->_gameState->getChapter() >= 2 && !engine->_flagRain;
	if (scene._island == 0 && stormCleared) {
		archive = "citabau.ile";
	} else if (scene._island == 5 && engine->_gameState->hasGameFlag(79)) {
		archive = "celebra2.ile";
	}
	loadSkySeaTexture(engine, scene._island, stormCleared);

	Common::ScopedPtr<Common::SeekableReadStream> map(HQR::makeReadStream(archive, 0));
	if (!map || map->size() != sizeof(_islandMap) || map->read(_islandMap, sizeof(_islandMap)) != sizeof(_islandMap)) {
		memset(_islandMap, 0, sizeof(_islandMap));
		warning("Invalid island map in %s", archive);
		return phantom;
	}
	if (!phantom) {
		const int index = _islandMap[scene._currentCubeY * 16 + scene._currentCubeX] & 127;
		if (!index || !loadTerrain(archive, 3 + 6 * (index - 1), earlyDemo, current)) {
			warning("Failed to load terrain for cube %d from %s", cube, archive);
			return false;
		}
		scene._alphaLight = current.alphaLight;
		scene._betaLight = current.betaLight;
	}

	for (int z = 0; z < 3; ++z) {
		const int y = scene._currentCubeY + z - 1;
		for (int x = 0; x < 3; ++x) {
			const int column = scene._currentCubeX + x - 1;
			if ((x == 1 && z == 1) || column < 0 || column >= 16 || y < 0 || y >= 16) {
				continue;
			}
			const int otherIndex = _islandMap[y * 16 + column] & 127;
			if (otherIndex && !loadTerrain(archive, 3 + 6 * (otherIndex - 1), earlyDemo, _terrain[z][x])) {
				_terrain[z][x] = Terrain();
				warning("Failed to load neighboring terrain (%d, %d) from %s", column, y, archive);
			}
		}
	}

	Common::ScopedPtr<Common::SeekableReadStream> texture(HQR::makeReadStream(archive, 1));
	if (texture && texture->size() == 256 * 256) {
		_groundTexture.resize(texture->size());
		if (texture->read(_groundTexture.data(), _groundTexture.size()) != _groundTexture.size()) {
			_groundTexture.clear();
		}
	}
	if (!_decorModels.empty()) {
		Common::ScopedPtr<Common::SeekableReadStream> objects(HQR::makeReadStream(archive, 2));
		if (objects && objects->size() == 256 * 256) {
			_objectTexture.resize(objects->size());
			if (objects->read(_objectTexture.data(), _objectTexture.size()) != _objectTexture.size()) {
				_objectTexture.clear();
			}
		}
	}
	debug(1, "Loaded exterior terrain for cube %d from %s map(%d,%d) decors %d (sea bits %04x)",
	      cube, archive, scene._currentCubeX, scene._currentCubeY, current.decors.size(), current.seaTiles);
	return true;
}

bool Exterior::loadTerrain(const char *archive, int entry, bool earlyDemo, Terrain &terrain) {
	constexpr int vertexCount = kVertices * kVertices;
	constexpr int triangleCount = kCells * kCells * 2;
	Common::ScopedPtr<Common::SeekableReadStream> info(HQR::makeReadStream(archive, entry));
	Common::ScopedPtr<Common::SeekableReadStream> ground(HQR::makeReadStream(archive, entry + 2));
	Common::ScopedPtr<Common::SeekableReadStream> heights(HQR::makeReadStream(archive, entry + 4));
	Common::ScopedPtr<Common::SeekableReadStream> intensity(HQR::makeReadStream(archive, entry + 5));
	if (!info || info->size() != 10 * 4 || !ground || ground->size() != triangleCount * 4 ||
	    !heights || heights->size() != vertexCount * 2 || !intensity || intensity->size() != vertexCount) {
		return false;
	}
	const uint32 alpha = info->readUint32LE();
	terrain.alphaLight = alpha & 0xFFFF;
	terrain.betaLight = info->readSint32LE();
	const int32 numDecors = info->readSint32LE();
	terrain.skyY = info->readSint32LE();
	const int32 fogStart = info->readSint32LE();
	const int32 farClip = info->readSint32LE();
	for (uint i = 0; i < ARRAYSIZE(terrain.animatedOffsets); ++i) {
		const int32 offset = info->readSint32LE();
		terrain.animatedOffsets[i] = i >= 2 && offset == 0 ? -1 : offset;
	}
	terrain.seaTiles = (uint16)(alpha >> 16);
	if (fogStart > 0) {
		terrain.fogStart = fogStart;
	}
	if (farClip > 0) {
		terrain.farClip = farClip;
	}
	if (numDecors < 0 || numDecors > 200) {
		return false;
	}
	if (numDecors != 0) {
		const Common::String objectArchive = Common::String(archive, archive + strlen(archive) - 4) + ".obl";
		Common::ScopedPtr<Common::SeekableReadStream> decors(HQR::makeReadStream(archive, entry + 1));
		if (!decors || decors->size() != numDecors * 48) {
			return false;
		}
		for (int i = 0; i < numDecors; ++i) {
			Decor decor;
			decor.model = decors->readUint16LE();
			decors->skip(2); // Body flags
			decor.pos.x = decors->readSint32LE();
			decor.pos.y = decors->readSint32LE();
			decor.pos.z = decors->readSint32LE();
			decor.gameCode = decors->readUint32LE() & 0xFF;
			decor.beta = decors->readUint16LE();
			decor.flag = decors->readSint16LE();
			BoundingBox &bounds = decor.bounds;
			bounds.mins.x = decors->readSint32LE();
			bounds.mins.y = decors->readSint32LE();
			bounds.mins.z = decors->readSint32LE();
			bounds.maxs.x = decors->readSint32LE();
			bounds.maxs.y = decors->readSint32LE();
			bounds.maxs.z = decors->readSint32LE();
			terrain.decors.push_back(decor);
			if (!_decorModels.contains(decor.model)) {
				BodyData &body = _decorModels[decor.model];
				body.loadFromHQR(objectArchive.c_str(), decor.model, false);
			}
		}
		if (decors->err()) {
			return false;
		}
	}
	terrain.ground.resize(triangleCount);
	terrain.heights.resize(vertexCount);
	terrain.intensity.resize(vertexCount);
	for (uint32 &triangle : terrain.ground) {
		triangle = ground->readUint32LE();
	}
	for (int16 &y : terrain.heights) {
		y = heights->readSint16LE();
	}
	if (intensity->read(terrain.intensity.data(), vertexCount) != vertexCount || info->err() || ground->err() || heights->err()) {
		return false;
	}
	Common::ScopedPtr<Common::SeekableReadStream> coords(HQR::makeReadStream(archive, entry + 3));
	const int coordSize = earlyDemo ? 8 : 12;
	if (coords && coords->size() <= 8192 * coordSize && coords->size() % coordSize == 0) {
		terrain.textureCoords.resize(coords->size() / coordSize * 12);
		bool coordsLoaded;
		if (earlyDemo) {
			for (uint i = 0; i < terrain.textureCoords.size(); i += 12) {
				for (uint j = 0; j < 6; ++j) {
					WRITE_LE_UINT16(&terrain.textureCoords[i + j * 2], coords->readByte() << 8);
				}
				coords->skip(2);
			}
			coordsLoaded = !coords->err() && coords->pos() == coords->size();
		} else {
			coordsLoaded = coords->read(terrain.textureCoords.data(), terrain.textureCoords.size()) == terrain.textureCoords.size();
		}
		if (!coordsLoaded) {
			terrain.textureCoords.clear();
		}
	}
	return true;
}

bool Exterior::animateTerrain(int32 time) {
	if ((!_seaVisible && _animatedTerrain.empty()) || _skySeaTexture.empty() || time < _nextTerrainFrame) {
		return false;
	}
	_nextTerrainFrame = time + 250;
	_terrainFrame = (_terrainFrame + 1) % 24; // Common period of the six- and eight-frame textures.
	bool updated = _seaVisible;
	for (const Terrain *terrain : _animatedTerrain) {
		updated |= animateTerrainTile(*terrain);
	}
	return updated;
}

bool Exterior::animateTerrainTile(const Terrain &terrain) {
	bool updated = false;
	for (uint i = 0; i < ARRAYSIZE(terrain.animatedOffsets); ++i) {
		const int32 offset = terrain.animatedOffsets[i];
		if (offset < 0 || offset % 256 > 224 || offset / 256 > 224) {
			continue;
		}
		const int32 column = i < 2 ? (_terrainFrame % 8) * 32 : 64 + (_terrainFrame % 6) * 32;
		const byte *frame = _skySeaTexture.data() + (128 + i * 32) * 256 + column;
		byte *tile = _groundTexture.data() + offset;
		for (int y = 0; y < 32; ++y) {
			memcpy(tile + y * 256, frame + y * 256, 32);
		}
		updated = true;
	}
	return updated;
}

bool Exterior::loadSkySeaTexture(TwinEEngine *engine, int island, bool stormCleared) {
	int entry = RESSHQR_SKYSEA0 + island;
	if (island == 0 && stormCleared) {
		entry = RESSHQR_SKYSEA00;
	}
	// Key includes weather so citadel storm/fair reloads the matching sky/sea atlas.
	const int key = entry;
	if (key == _skySeaIslandKey && !_skySeaTexture.empty()) {
		return true;
	}
	_skySeaTexture.clear();
	_skySeaIslandKey = -1;
	Common::ScopedPtr<Common::SeekableReadStream> stream(HQR::makeReadStream(Resources::HQR_RESS_FILE, entry));
	if (!stream || stream->size() != 256 * 256) {
		warning("Missing SkySea texture RESS entry %d for island %d", entry, island);
		return false;
	}
	_skySeaTexture.resize(256 * 256);
	if (stream->read(_skySeaTexture.data(), _skySeaTexture.size()) != _skySeaTexture.size()) {
		_skySeaTexture.clear();
		warning("Truncated SkySea texture RESS entry %d", entry);
		return false;
	}
	_skySeaIslandKey = key;
	return true;
}

static int64 terrainEdge(const IVec3 &a, const IVec3 &b, int32 x, int32 y) {
	return int64(x - a.x) * (b.y - a.y) - int64(y - a.y) * (b.x - a.x);
}

struct PlaneVertex {
	IVec3 pos;
	int32 u;
	int32 v;
};

static int clipPlaneDepth(const PlaneVertex *vertices, int count, PlaneVertex *clipped, int32 z, bool keepGreater) {
	int size = 0;
	for (int i = 0; i < count; ++i) {
		const PlaneVertex &from = vertices[(i + count - 1) % count];
		const PlaneVertex &to = vertices[i];
		const bool fromInside = keepGreater ? from.pos.z >= z : from.pos.z <= z;
		const bool toInside = keepGreater ? to.pos.z >= z : to.pos.z <= z;
		if (fromInside != toInside) {
			const int32 delta = z - from.pos.z;
			const int32 span = to.pos.z - from.pos.z;
			auto interpolate = [delta, span](int32 a, int32 b) {
				return a + int32(int64(b - a) * delta / span);
			};
			clipped[size++] = {IVec3(interpolate(from.pos.x, to.pos.x), interpolate(from.pos.y, to.pos.y), z),
			                   interpolate(from.u, to.u), interpolate(from.v, to.v)};
		}
		if (toInside) {
			clipped[size++] = to;
		}
	}
	return size;
}

void Exterior::drawSkySea(TwinEEngine *engine, Graphics::ManagedSurface &target, const Terrain &terrain, const IVec3 &origin, int32 near, bool sky) {
	if (_skySeaTexture.empty() || (!sky && terrain.seaTiles == 0) || farClip() <= near) {
		return;
	}
	Renderer &renderer = *engine->_renderer;
	const int32 cameraZ = renderer.getCameraRotation().z;
	const int32 tile = kWorldSize / kSeaPolyCote;
	const int32 uvMax = 128 * 256 - 1;
	const bool waves = !sky && engine->_cfgfile.PolygonDetails == kMaxLba2DetailLevel && !engine->isLBA2Demo1996();
	const int phase = _terrainFrame * LBAAngles::ANGLE_360 / 24;
	const int first = sky ? -kSeaPolyCote : 0;
	const int last = sky ? 2 * kSeaPolyCote : kSeaPolyCote;
	const int32 height = sky ? terrain.skyY : kSeaY;
	const byte *texture = _skySeaTexture.data() + (sky ? 128 : 0);
	// The perspective fog filler uses light level 12 on every fog page.
	const byte *clut = engine->_screens->_exteriorFogClut + 12 * 256;
	// Empty sea tiles have no lighting data. Use one fog range across the entire plane.
	const int32 fogRange = MAX<int32>(1, farClip() - fogStart());
	for (int i = first; i < last; ++i) {
		const int32 zz = origin.z + i * tile;
		for (int j = first; j < last; ++j) {
			if (!sky && !(terrain.seaTiles & (1 << (i * kSeaPolyCote + j)))) {
				continue;
			}
			const int32 xx = origin.x + j * tile;
			PlaneVertex quad[] = {
				{renderer.longWorldRot(xx, height, zz), 0, 0},
				{renderer.longWorldRot(xx, height, zz + tile), 0, uvMax},
				{renderer.longWorldRot(xx + tile, height, zz + tile), uvMax, uvMax},
				{renderer.longWorldRot(xx + tile, height, zz), uvMax, 0}
			};
			if (sky) {
				SWAP(quad[1].pos, quad[3].pos);
			}
			// A quad can grow by one vertex at each depth plane.
			PlaneVertex clipped[6], nearClipped[5];
			const int nearCount = clipPlaneDepth(quad, 4, nearClipped, cameraZ - near - 1, false);
			const int count = clipPlaneDepth(nearClipped, nearCount, clipped, cameraZ - farClip(), true);
			assert(count <= ARRAYSIZE(clipped));
			for (int n = 0; n < count; ++n) {
				clipped[n].pos = renderer.projectPoint(clipped[n].pos);
			}

			for (int n = 1; n + 1 < count; ++n) {
				const PlaneVertex &a = clipped[0], &b = clipped[n], &c = clipped[n + 1];
				const int64 area = terrainEdge(a.pos, b.pos, c.pos.x, c.pos.y);
				if (area <= 0) {
					continue;
				}
				const int x0 = MAX(0, MIN(a.pos.x, MIN(b.pos.x, c.pos.x)));
				const int y0 = MAX(0, MIN(a.pos.y, MIN(b.pos.y, c.pos.y)));
				const int x1 = MIN(target.w - 1, MAX(a.pos.x, MAX(b.pos.x, c.pos.x)));
				const int y1 = MIN(target.h - 1, MAX(a.pos.y, MAX(b.pos.y, c.pos.y)));
				const double invZA = 1.0 / a.pos.z;
				const double invZB = 1.0 / b.pos.z;
				const double invZC = 1.0 / c.pos.z;
				for (int py = y0; py <= y1; ++py) {
					byte *row = (byte *)target.getBasePtr(0, py);
					int32 *depthRow = &_depthBuffer[py * target.w];
					for (int px = x0; px <= x1; ++px) {
						const int64 wa = terrainEdge(b.pos, c.pos, px, py);
						const int64 wb = terrainEdge(c.pos, a.pos, px, py);
						const int64 wc = area - wa - wb;
						if (wa < 0 || wb < 0 || wc < 0) {
							continue;
						}
						const double uva = wa * invZA;
						const double uvb = wb * invZB;
						const double uvc = wc * invZC;
						const double scale = 1.0 / (uva + uvb + uvc);
						const int32 depth = int32(area * scale);
						if (depth > depthRow[px]) {
							continue;
						}
						int u = int((uva * a.u + uvb * b.u + uvc * c.u) * scale);
						int v = int((uva * a.v + uvb * b.v + uvc * c.v) * scale);
						if (waves) {
							// Phase wraps at the 128-texel tile edges so adjacent water stays continuous.
							const int wave = ClampAngle((u + 3 * v) / 8 + phase);
							const int ripple = ClampAngle((2 * u + v) / 8 - 2 * phase);
							u += LBAAngles::sinTab[wave] >> 5;
							v += LBAAngles::sinTab[ripple] >> 6;
							_seaVisible = true;
						}
						const byte texel = texture[((v >> 8) & 127) * 256 + ((u >> 8) & 127)];
						const int32 fog = CLIP<int32>((int64(depth - fogStart()) * 16) / fogRange, 0, 15);
						row[px] = clut[fog * 16 * 256 + texel];
						depthRow[px] = depth;
					}
				}
			}
		}
	}
}

void Exterior::drawTerrain(TwinEEngine *engine) {
	_animatedTerrain.clear();
	_seaVisible = false;
	// Keep the integer depth plate for collision, rain and actor visibility.
	// A full terrain redraw replaces the scene and never needs its old pixels.
	RendererInterface *renderer = engine->_renderer->rasterizer();
	renderer->beginScene(engine->_workVideoBuffer, true);
	renderer->endGrid();
	Graphics::ManagedSurface plate;
	if (renderer->inScene())
		plate.create(engine->width(), engine->height(), Graphics::PixelFormat::createFormatCLUT8());
	Graphics::ManagedSurface &target = renderer->inScene() ? plate : engine->_frontVideoBuffer;
	target.fillRect(target.getBounds(), engine->_screens->_exteriorFogColor);
	_depthBuffer.resize(target.w * target.h);
	Common::fill(_depthBuffer.begin(), _depthBuffer.end(), INT32_MAX);
	const int32 near = nearClip(target.h);
	const Terrain &current = currentTerrain();
	const Scene &scene = *engine->_scene;
	if (engine->_cfgfile.PolygonDetails > 0 && !current.ground.empty()) {
		// DrawHorizon2ZBuf traverses the neighbors in camera-quadrant order.
		const int quadrant = ClampAngle(engine->_grid->_exteriorAngles.y) / LBAAngles::ANGLE_90;
		for (int row = 0; row < 3; ++row) {
			const int z = (quadrant == 0 || quadrant == 3) ? 1 - row : row - 1;
			for (int column = 0; column < 3; ++column) {
				const int x = quadrant >= 2 ? 1 - column : column - 1;
				if ((x == 0 && z == 0) || scene._currentCubeX + x < 0 || scene._currentCubeX + x >= 16 ||
				    scene._currentCubeY + z < 0 || scene._currentCubeY + z >= 16) {
					continue;
				}
				const Terrain &neighbor = _terrain[z + 1][x + 1];
				const IVec3 origin(x * kWorldSize, 0, z * kWorldSize);
				drawTerrainTile(engine, target, neighbor, origin, near);
				drawSkySea(engine, target, neighbor, origin, near, false);
				drawDecors(engine, target, neighbor, origin);
			}
		}
	}
	drawTerrainTile(engine, target, current, IVec3(), near);
	drawSkySea(engine, target, current, IVec3(), near, false);
	drawSkySea(engine, target, current, IVec3(), near, true);
	drawDecors(engine, target, current, IVec3());
	if (renderer->inScene())
		engine->blitToFront(plate.rawSurface(), plate.getBounds(), plate.getBounds());
	else
		target.addDirtyRect(target.getBounds());
}

// Keep the remainder so stepping across a span gives the same integer
// result as dividing the barycentric numerator at every pixel.
struct TerrainInterpolator {
	uint32 value;
	uint32 remainder;

	TerrainInterpolator(int64 numerator, int32 area) {
		value = numerator / area;
		int32 r = numerator % area;
		// A negative gradient needs floor division and a positive remainder.
		if (r < 0) {
			--value;
			r += area;
		}
		remainder = r;
	}

	void advance(const TerrainInterpolator &step, uint32 area) {
		remainder += step.remainder;
		const bool carry = remainder >= area;
		remainder -= carry ? area : 0;
		value += step.value + carry;
	}
};

void Exterior::drawTerrainTile(TwinEEngine *engine, Graphics::ManagedSurface &target, const Terrain &terrain, const IVec3 &origin, int32 near) {
	if (terrain.ground.empty()) {
		return;
	}
	Common::Array<IVec3> projected;
	projected.resize(kVertices * kVertices);
	for (int z = 0; z < kVertices; ++z) {
		for (int x = 0; x < kVertices; ++x) {
			const int index = z * kVertices + x;
			projected[index] = engine->_renderer->projectScenePoint(origin + IVec3(x * kExteriorCellSize, terrain.heights[index], z * kExteriorCellSize));
		}
	}

	bool animated = false;
	const int basePalette = engine->_screens->_exteriorPaletteLevel;
	for (int z = 0; z < kCells; ++z) {
		for (int x = 0; x < kCells; ++x) {
			const uint32 *ground = &terrain.ground[(z * kCells + x) * 2];
			const int corner = z * kVertices + x;
			const int diagonal = (ground[0] >> 16) & 1;
			static const int corners[2][2][3] = {
				{{0, kVertices, kVertices + 1}, {kVertices + 1, 1, 0}},
				{{1, 0, kVertices}, {kVertices, kVertices + 1, 1}}
			};
			const int32 fog = boundRuleThree(0, 15, MAX<int32>(1, terrain.farClip - terrain.fogStart), projected[corner].z - terrain.fogStart);
			const byte *clut = engine->_screens->_exteriorFogClut + fog * 16 * 256;
			for (int half = 0; half < 2; ++half) {
				const uint32 flags = ground[half];
				const int polyType = (flags >> 6) & 3;
				const int texType = (flags >> 4) & 3;
				const uint32 texIndex = flags >> 19;
				const byte *uv = texType && !_groundTexture.empty() && texIndex < terrain.textureCoords.size() / 12
					? &terrain.textureCoords[texIndex * 12] : nullptr;
				if (polyType == 0 && !uv) {
					continue;
				}

				IVec3 p[3];
				int32 light[3], u[3], v[3];
				// classic DrawFeuillePolyZBuf only runs when MaskVisible == 16
				// (every corner past NearClip); partial near hits project to infinity
				bool visible = true;
				for (int n = 0; n < 3; ++n) {
					int vertex = corner + corners[diagonal][half][n];
					p[n] = projected[vertex];
					if (p[n].z <= near || p[n].z >= terrain.farClip) {
						visible = false;
					}
					light[n] = MAX(0, (terrain.intensity[vertex] & 15) * 256 - 255);
					u[n] = uv ? READ_LE_UINT16(uv + n * 4) : 0;
					v[n] = uv ? READ_LE_UINT16(uv + n * 4 + 2) : 0;
				}
				if (!visible) {
					continue;
				}
				const int32 area = terrainEdge(p[0], p[1], p[2].x, p[2].y);
				if (area <= 0) {
					continue;
				}
				const int x0 = MAX(0, MIN(p[0].x, MIN(p[1].x, p[2].x)));
				const int y0 = MAX(0, MIN(p[0].y, MIN(p[1].y, p[2].y)));
				const int x1 = MIN(target.w - 1, MAX(p[0].x, MAX(p[1].x, p[2].x)));
				const int y1 = MIN(target.h - 1, MAX(p[0].y, MAX(p[1].y, p[2].y)));
				if (x0 > x1 || y0 > y1)
					continue;
				if (!animated && uv && (flags & 0xC000) == 0xC000) {
					_animatedTerrain.push_back(&terrain);
					animated = true;
				}
				const int flat = ((light[0] + light[1] + light[2]) * 21845) >> 24;
				const int bank = ((flags & 15) << 4) + 11;
				const int dy0 = p[2].y - p[1].y;
				const int dy1 = p[0].y - p[2].y;
				const auto gradient = [=](int32 a, int32 b, int32 c) {
					return TerrainInterpolator(int64(dy0) * (a - c) + int64(dy1) * (b - c), area);
				};
				const TerrainInterpolator dz = gradient(p[0].z, p[1].z, p[2].z);
				const TerrainInterpolator dl = gradient(light[0], light[1], light[2]);
				const TerrainInterpolator du = gradient(u[0], u[1], u[2]);
				const TerrainInterpolator dv = gradient(v[0], v[1], v[2]);
				for (int py = y0; py <= y1; ++py) {
					byte *row = (byte *)target.getBasePtr(0, py);
					int32 *depthRow = &_depthBuffer[py * target.w];
					// Each edge weight is affine in x. Clip the scanline to the
					// three inclusive half-planes before interpolating attributes.
					int left = x0, right = x1;
					for (int edge = 0; edge < 3 && left <= right; ++edge) {
						const IVec3 &a = p[edge];
						const IVec3 &b = p[(edge + 1) % 3];
						const int dy = b.y - a.y;
						const int64 weight = terrainEdge(a, b, dy < 0 ? right : left, py);
						if (weight >= 0)
							continue;
						if (dy == 0) {
							right = left - 1;
						} else {
							const int64 skip = (-weight + ABS(dy) - 1) / ABS(dy);
							if (skip > right - left)
								right = left - 1;
							else if (dy < 0)
								right -= skip;
							else
								left += skip;
						}
					}
					if (left > right)
						continue;
					const int64 w0 = terrainEdge(p[1], p[2], left, py);
					const int64 w1 = terrainEdge(p[2], p[0], left, py);
					const int64 w2 = area - w0 - w1;
					const auto interpolate = [=](int32 a, int32 b, int32 c) {
						return TerrainInterpolator(w0 * a + w1 * b + w2 * c, area);
					};
					TerrainInterpolator zPos = interpolate(p[0].z, p[1].z, p[2].z);
					TerrainInterpolator shade = interpolate(light[0], light[1], light[2]);
					TerrainInterpolator tu = interpolate(u[0], u[1], u[2]);
					TerrainInterpolator tv = interpolate(v[0], v[1], v[2]);
					for (int px = left; px <= right; ++px, zPos.advance(dz, area), shade.advance(dl, area),
					     tu.advance(du, area), tv.advance(dv, area)) {
						const int32 depth = zPos.value;
						if (depth > depthRow[px]) {
							continue;
						}
						const int gouraud = shade.value >> 8;
						if (polyType != 0) {
							const int color = polyType == 1 ? bank + flat : bank;
							row[px] = clut[(polyType == 1 ? basePalette : gouraud) * 256 + (color & 255)];
						}
						if (uv) {
							const int tx = tu.value >> 8;
							const int ty = tv.value >> 8;
							const byte texel = _groundTexture[ty * 256 + tx];
							if (texel != 0 || polyType == 0) {
								const int level = texType == 1 ? basePalette : (texType == 2 ? flat : gouraud);
								row[px] = clut[level * 256 + texel];
							}
						}
						depthRow[px] = depth;
					}
				}
			}
		}
	}
}

void Exterior::recover(TwinEEngine *engine, const Common::Rect &clip, const IVec3 &pos, int32 height, int32 margin) const {
	if (_depthBuffer.empty()) {
		return;
	}
	Renderer &renderer = *engine->_renderer;
	const int32 cameraZ = renderer.getCameraRotation().z;
	const int32 foot = cameraZ - renderer.longWorldRot(pos.x, pos.y, pos.z).z - margin;
	const int32 head = cameraZ - renderer.longWorldRot(pos.x, pos.y + height, pos.z).z - margin;
	const int64 factor = (1ULL << 32) / farClip();
	const int64 delta = (foot - head) * factor / (clip.bottom - clip.top + 1);
	int64 z = head * factor;
	RendererInterface *rasterizer = renderer.rasterizer();
	const bool gpu = rasterizer->inScene();
	const int width = engine->width();
	for (int y = clip.top; y <= clip.bottom; ++y, z += delta) {
		int start = -1;
		for (int x = clip.left; x <= clip.right + 1; ++x) {
			if (x <= clip.right && (depthAt(x, y, width) * factor >> 16) < (z >> 16)) {
				if (start < 0)
					start = x;
			} else if (start >= 0) {
				if (gpu)
					rasterizer->queueBackgroundSpan(start, x, y);
				else
					memcpy(engine->_frontVideoBuffer.getBasePtr(start, y), engine->_workVideoBuffer.getBasePtr(start, y), x - start);
				start = -1;
			}
		}
	}
	if (gpu)
		rasterizer->endBrickMasks();
}

const uint32 *Exterior::groundCell(int32 x, int32 z) const {
	if (currentTerrain().ground.empty() || x < 0 || z < 0 || x >= kCells * kExteriorCellSize || z >= kCells * kExteriorCellSize) {
		return nullptr;
	}
	return &currentTerrain().ground[(z / kExteriorCellSize * kCells + x / kExteriorCellSize) * 2];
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

byte Exterior::decorCode(uint32 index) const {
	return index < currentTerrain().decors.size() ? currentTerrain().decors[index].gameCode : 0;
}

bool Exterior::isDecorVisible(const TwinEEngine *engine, const Decor &decor) {
	if (decor.flag == 0 || ABS(decor.flag) > 255) {
		return true;
	}
	return (engine->_gameState->hasGameFlag(ABS(decor.flag)) != 0) != (decor.flag > 0);
}

bool Exterior::isSteep(int32 x, int32 z) const {
	const uint32 *triangles = groundCell(x, z);
	return triangles && (triangles[isSecondTriangle(triangles[0], x % kExteriorCellSize, z % kExteriorCellSize)] & (1 << 17));
}

int32 Exterior::getSkateBeta(TwinEEngine *engine, const IVec3 &pos, const IVec3 &next) const {
	// EXTFUNC.CPP uses the requested cell's heights but tests the triangle at Nxw, Nzw.
	const uint32 *cell = groundCell(next.x, next.z);
	if (!cell || !groundCell(pos.x, pos.z)) {
		return 0;
	}
	const int i = pos.z / kExteriorCellSize * kVertices + pos.x / kExteriorCellSize;
	const auto &heights = currentTerrain().heights;
	const int32 y0 = heights[i];
	const int32 y1 = heights[i + kVertices];
	const int32 y2 = heights[i + kVertices + 1];
	const int32 y3 = heights[i + 1];
	const bool second = isSecondTriangle(cell[0], next.x % kExteriorCellSize, next.z % kExteriorCellSize);
	if (cell[0] & (1 << 16)) {
		return second ? engine->_movements->getAngle(y2, y2, y1, y3) : engine->_movements->getAngle(y3, y1, y0, y0);
	}
	return second ? engine->_movements->getAngle(y3, y2, y0, y3) : engine->_movements->getAngle(y2, y1, y1, y0);
}

bool Exterior::testZVDecors(const Decor &decor, int32 x, int32 y, int32 z) {
	const BoundingBox &bounds = decor.bounds;
	return x >= bounds.mins.x && x <= bounds.maxs.x &&
	       y >= bounds.mins.y && y <= bounds.maxs.y &&
	       z >= bounds.mins.z && z <= bounds.maxs.z;
}

bool Exterior::testZVDecorsZV(const Decor &decor, int32 xmin, int32 ymin, int32 zmin, int32 xmax, int32 ymax, int32 zmax) {
	const BoundingBox &bounds = decor.bounds;
	return bounds.mins.x <= xmax && bounds.maxs.x >= xmin &&
	       bounds.mins.z <= zmax && bounds.maxs.z >= zmin &&
	       bounds.mins.y <= ymax && bounds.maxs.y >= ymin - 1;
}

bool Exterior::worldColBrickDecors(const TwinEEngine *engine, int32 xmin, int32 ymin, int32 zmin, int32 xmax, int32 ymax, int32 zmax, int32 &decorIndex) const {
	for (int32 i = 0; i < (int32)currentTerrain().decors.size(); ++i) {
		if (i == _numDecorsCol) {
			continue;
		}
		const Decor &decor = currentTerrain().decors[i];
		if (!isDecorVisible(engine, decor)) {
			continue;
		}
		if (testZVDecorsZV(decor, xmin, ymin, zmin, xmax, ymax, zmax)) {
			decorIndex = i;
			return true;
		}
	}
	decorIndex = -1;
	return false;
}

ShapeType Exterior::groundCollision(const TwinEEngine *engine, const IVec3 &pos, int gameCode, int32 &height, int32 *decorIndex) const {
	if (decorIndex) {
		*decorIndex = -1;
	}
	height = altitude(pos.x, pos.z, gameCode);
	for (int32 i = 0; i < (int32)currentTerrain().decors.size(); ++i) {
		const Decor &decor = currentTerrain().decors[i];
		if (!isDecorVisible(engine, decor) || !testZVDecors(decor, pos.x, pos.y, pos.z)) {
			continue;
		}
		// classic: only collide when terrain altitude is not above the decor
		if (height <= decor.bounds.maxs.y) {
			if (decorIndex) {
				*decorIndex = i;
			}
			// ReajustPosExt on decor: stand on YMax+1
			height = decor.bounds.maxs.y + 1;
			return ShapeType::kSolid;
		}
	}
	if (height > pos.y) {
		return isSteep(pos.x, pos.z) ? ShapeType::kSolid : ShapeType::kStairsTopRight;
	}
	return ShapeType::kNone;
}

bool Exterior::doCornerReajustDecors(TwinEEngine *engine, ActorStruct &actor, IVec3 &processActor, const IVec3 &oldPos) {
	constexpr int32 worldMax = 64 * SIZE_BRICK_XZ - 1;
	if (processActor.x < 0 || processActor.z < 0 || processActor.x > worldMax || processActor.z > worldMax) {
		return false;
	}

	const BoundingBox &zv = actor._boundingBox;
	const int32 xpmin = processActor.x + zv.mins.x;
	const int32 ypmin = processActor.y + zv.mins.y;
	const int32 zpmin = processActor.z + zv.mins.z;
	const int32 xpmax = processActor.x + zv.maxs.x;
	const int32 ypmax = processActor.y + zv.maxs.y;
	const int32 zpmax = processActor.z + zv.maxs.z;

	int32 decorIndex = -1;
	if (!worldColBrickDecors(engine, xpmin, ypmin, zpmin, xpmax, ypmax, zpmax, decorIndex)) {
		return false;
	}
	_numDecorsCol = decorIndex;
	const Decor &hit = currentTerrain().decors[decorIndex];
	const BoundingBox &bounds = hit.bounds;

	if (oldPos.y >= bounds.maxs.y - SIZE_BRICK_Y / 2) {
		const int gameCode = actor._brickSound >> 4;
		processActor.y = altitude(processActor.x, processActor.z, gameCode);
		if (processActor.y <= bounds.maxs.y) {
			processActor.y = bounds.maxs.y + 1;
			actor._carryBy = decorIndex | CARRY_BY_DECORS;
		}
	} else if (!testZVDecorsZV(hit,
	                           xpmin, oldPos.y + zv.mins.y, zpmin,
	                           xpmax, oldPos.y + zv.maxs.y, zpmax)) {
		// entering from below
		processActor.y = bounds.mins.y - zv.maxs.y - 1;
		if (processActor.y < oldPos.y - DEMI_BRICK_Y) {
			processActor.y = oldPos.y - DEMI_BRICK_Y;
		}
	} else {
		// push out on X/Z (classic RecaleXExt / RecaleZExt)
		const bool hitAtOldZ = testZVDecorsZV(hit,
		                                      xpmin, ypmin + 1, oldPos.z + zv.mins.z,
		                                      xpmax, ypmax, oldPos.z + zv.maxs.z);
		if (hitAtOldZ) {
			if (!testZVDecorsZV(hit,
			                    oldPos.x + zv.mins.x, ypmin, zpmin,
			                    oldPos.x + zv.maxs.x, ypmax, zpmax)) {
				if (oldPos.x > processActor.x) {
					processActor.x = bounds.maxs.x - zv.mins.x + 1;
				} else {
					processActor.x = bounds.mins.x - zv.maxs.x - 1;
				}
			} else if (!testZVDecorsZV(hit,
			                           oldPos.x + zv.mins.x, ypmin, oldPos.z + zv.mins.z,
			                           oldPos.x + zv.maxs.x, ypmax, oldPos.z + zv.maxs.z)) {
				if (oldPos.x > processActor.x) {
					processActor.x = bounds.maxs.x - zv.mins.x + 1;
				} else {
					processActor.x = bounds.mins.x - zv.maxs.x - 1;
				}
				if (oldPos.z > processActor.z) {
					processActor.z = bounds.maxs.z - zv.mins.z + 1;
				} else {
					processActor.z = bounds.mins.z - zv.maxs.z - 1;
				}
			}
		} else if (testZVDecorsZV(hit,
		                          oldPos.x + zv.mins.x, ypmin, zpmin,
		                          oldPos.x + zv.maxs.x, ypmax, zpmax)) {
			if (oldPos.z > processActor.z) {
				processActor.z = bounds.maxs.z - zv.mins.z + 1;
			} else {
				processActor.z = bounds.mins.z - zv.maxs.z - 1;
			}
		}
	}
	return true;
}

void Exterior::checkCarryByDecor(const TwinEEngine *engine, ActorStruct &actor, const IVec3 &processActor) const {
	if (actor._carryBy == -1 || !(actor._carryBy & CARRY_BY_DECORS)) {
		return;
	}
	const int32 index = actor._carryBy & ~CARRY_BY_DECORS;
	if (index < 0 || index >= (int32)currentTerrain().decors.size() || !isDecorVisible(engine, currentTerrain().decors[index])) {
		actor._carryBy = -1;
		return;
	}
	const BoundingBox &zv = actor._boundingBox;
	if (!testZVDecorsZV(currentTerrain().decors[index],
	                    processActor.x + zv.mins.x, processActor.y + zv.mins.y - 1, processActor.z + zv.mins.z,
	                    processActor.x + zv.maxs.x, processActor.y + zv.maxs.y - 1, processActor.z + zv.maxs.z)) {
		actor._carryBy = -1;
	}
}

void Exterior::drawDecors(TwinEEngine *engine, Graphics::ManagedSurface &target, const Terrain &terrain, const IVec3 &origin) {
	struct VisibleDecor {
		const Decor *decor;
		int32 depth;
	};
	Common::Array<VisibleDecor> visible;
	Renderer &renderer = *engine->_renderer;
	for (const Decor &decor : terrain.decors) {
		if (!isDecorVisible(engine, decor)) {
			continue;
		}
		const IVec3 projected = renderer.projectScenePoint(decor.pos + origin);
		if (projected.z > 0 && projected.z <= terrain.farClip) {
			visible.push_back(VisibleDecor{&decor, projected.z});
		}
	}
	Common::sort(visible.begin(), visible.end(), [](const VisibleDecor &a, const VisibleDecor &b) { return a.depth > b.depth; });
	SoftwareRenderer rasterizer(target, _depthBuffer.data());
	for (const VisibleDecor &item : visible) {
		const Decor &decor = *item.decor;
		const BodyData &body = _decorModels[decor.model];
		if (body.getNumVertices() == 0) {
			continue;
		}
		const int fog = boundRuleThree(0, 15, MAX<int32>(1, terrain.farClip - terrain.fogStart), item.depth - terrain.fogStart);
		const byte *clut = engine->_screens->_exteriorFogClut + fog * 16 * 256;
		rasterizer.setFogColorTable(clut + engine->_screens->_exteriorPaletteLevel * 256);
		Common::Rect bounds;
		renderer.affObjetIso(decor.pos.x + origin.x, decor.pos.y, decor.pos.z + origin.z, 0, decor.beta, 0, body, bounds,
			_objectTexture.empty() ? nullptr : _objectTexture.data(), clut, &rasterizer);
	}
}

bool Exterior::drawDepthActor(TwinEEngine *engine, const IVec3 &pos, int32 beta, const BodyData &body, Common::Rect &bounds) {
	SoftwareRenderer rasterizer(engine->frontBuffer(), _depthBuffer.data(), false);
	return engine->_renderer->affObjetIso(pos.x, pos.y, pos.z, 0, beta, 0, body, bounds, nullptr, nullptr, &rasterizer);
}

bool Exterior::collidesWithDecor(const TwinEEngine *engine, const IVec3 &mins, const IVec3 &maxs) const {
	for (const Decor &decor : currentTerrain().decors) {
		const BoundingBox &bounds = decor.bounds;
		if (isDecorVisible(engine, decor) && bounds.mins.x <= maxs.x && bounds.maxs.x >= mins.x &&
		    bounds.mins.y <= maxs.y && bounds.maxs.y >= mins.y - 1 &&
		    bounds.mins.z <= maxs.z && bounds.maxs.z >= mins.z) {
			return true;
		}
	}
	return false;
}

int32 Exterior::shadowHeight(const TwinEEngine *engine, int32 x, int32 z, int32 ground, int32 ceiling) const {
	for (const Decor &decor : currentTerrain().decors) {
		if (testZVDecorsZV(decor, x, ground, z, x, ceiling, z) && isDecorVisible(engine, decor)) {
			ground = MAX(ground, decor.bounds.maxs.y);
		}
	}
	return ground;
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
		y[j] = currentTerrain().heights[corners[j]];
		if (gameCode == kLba2Water || gameCode == kLba2ShallowWater || gameCode == kLba2AnimatedWater) {
			y[j] -= (currentTerrain().intensity[corners[j]] >> 4) * 200;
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
