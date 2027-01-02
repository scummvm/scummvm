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

#include "twine/holomap_v2.h"
#include "common/algorithm.h"
#include "common/ptr.h"
#include "common/stream.h"
#include "twine/audio/sound.h"
#include "twine/menu/interface.h"
#include "twine/renderer/redraw.h"
#include "twine/renderer/renderer.h"
#include "twine/renderer/screens.h"
#include "twine/resources/hqr.h"
#include "twine/resources/resources.h"
#include "twine/scene/buggy.h"
#include "twine/scene/gamestate.h"
#include "twine/scene/scene.h"
#include "twine/text.h"
#include "twine/twine.h"

namespace TwinE {

constexpr int kHoloMapping = 0;
constexpr int kHoloFirstPlanet = 1;
constexpr int kHoloArrow = 10;
constexpr int kHoloSmallArrow = 11;
constexpr int kHoloBuggy = 13;
constexpr int kHoloDyno = 14;
constexpr int kHoloFirstMap = 18;
constexpr int kHoloNumIslands = 12;
constexpr int kHoloNumPlanets = 4;
constexpr int kGlobeRadius = 1000;
constexpr int kGlobeCenterY = 220;
constexpr int kGlobeInitialZoom = 3000;
constexpr int kGlobeZoomMillis = 500;
constexpr int kHoloFlagActive = 1;
constexpr int kHoloFlagAsked = 2;

struct HolomapMarker {
	const BodyData *body;
	IVec3 pos;
	int alpha;
	int beta;
	int depth;
};

static int32 distanceSquared(const IVec2 &a, const IVec2 &b) {
	const int32 dx = a.x - b.x;
	const int32 dy = a.y - b.y;
	return dx * dx + dy * dy;
}

static void drawMarkers(Renderer &renderer, Common::Array<HolomapMarker> &markers) {
	Common::sort(markers.begin(), markers.end(),
		[](const HolomapMarker &a, const HolomapMarker &b) { return a.depth < b.depth; });
	for (const HolomapMarker &marker : markers) {
		if (marker.body->getNumVertices() && marker.body->getNumBones()) {
			Common::Rect bounds;
			renderer.affObjetIso(marker.pos.x, marker.pos.y, marker.pos.z,
				marker.alpha, marker.beta, 0, *marker.body, bounds);
		}
	}
}

bool HolomapV2::setHoloPos(int32 locationIdx) {
	if (!_locationsLoaded || locationIdx < 0 || locationIdx >= HOLO_MAX_CUBE) {
		return false;
	}
	Location &loc = _locations[HOLO_MAX_OBJECTIF + locationIdx];
	if (loc.FlagHolo & kHoloFlagAsked) {
		return false; // already asked
	}
	loc.FlagHolo |= kHoloFlagActive;
	if (loc.Island != _engine->_scene->_island) {
		_islandMap = false;
	}
	return true;
}

void HolomapV2::clrHoloPos(int32 locationIdx) {
	if (!_locationsLoaded || locationIdx < 0 || locationIdx >= HOLO_MAX_CUBE) {
		return;
	}
	Location &loc = _locations[HOLO_MAX_OBJECTIF + locationIdx];
	loc.FlagHolo &= ~kHoloFlagActive;
	loc.FlagHolo |= kHoloFlagAsked;
}

bool HolomapV2::loadLocations() {
	_locationsLoaded = false;
	_islandMap = false;
	if (_engine->isLBA2Demo1996()) {
		return false;
	}
	Common::ScopedPtr<Common::SeekableReadStream> stream(HQR::makeReadStream(Resources::HQR_HOLOMAP_FILE, RESSHQR_ARROWBIN));
	if (!stream || stream->size() != HOLO_MAX_ARROW * 32) {
		return false;
	}

	for (Location &location : _locations) {
		location.X = stream->readSint32LE();
		location.Y = stream->readSint32LE();
		location.Z = stream->readSint32LE();
		location.Alpha = stream->readSint32LE();
		location.Beta = stream->readSint32LE();
		location.Alt = stream->readSint32LE();
		location.Mess = stream->readSint32LE();
		location.ObjFix = stream->readSByte();
		location.FlagHolo = stream->readByte();
		location.Planet = stream->readByte();
		location.Island = stream->readByte();
	}
	_locationsLoaded = !stream->err();
	return _locationsLoaded;
}

int32 HolomapV2::getIslandPlanet(uint8 island) const {
	return _locationsLoaded && island < kHoloNumIslands ? _locations[island].Planet : -1;
}

bool HolomapV2::isExteriorCube(int32 cube) const {
	return cube >= 0 && cube < HOLO_MAX_CUBE && (_locations[HOLO_MAX_OBJECTIF + cube].FlagHolo & 4);
}

void HolomapV2::loadSaveFlags(const byte *flags) {
	loadLocations();
	for (int i = 0; i < HOLO_MAX_ARROW; ++i) {
		_locations[i].FlagHolo |= flags[i] & (kHoloFlagActive | kHoloFlagAsked);
	}
}

void HolomapV2::writeSaveFlags(byte *flags) const {
	for (int i = 0; i < HOLO_MAX_ARROW; ++i) {
		flags[i] = _locations[i].FlagHolo;
	}
}

const char *HolomapV2::getLocationName(int index) const {
	if (!_locationsLoaded || index < 0 || index >= HOLO_MAX_CUBE) {
		return "";
	}
	const TextEntry *entry = _engine->_resources->getText(TextBankId::Inventory_Intro_and_Holomap,
		(TextId)_locations[index + HOLO_MAX_OBJECTIF].Mess);
	return entry ? entry->string.c_str() : "";
}

bool HolomapV2::loadGlobe(int planet) {
	const int index = kHoloFirstPlanet + planet * 2;
	const char *archive = Resources::HQR_HOLOMAP_FILE;
	Common::ScopedPtr<Common::SeekableReadStream> mapping(HQR::makeReadStream(archive, kHoloMapping));
	Common::ScopedPtr<Common::SeekableReadStream> hills(HQR::makeReadStream(archive, index));
	Common::ScopedPtr<Common::SeekableReadStream> texture(HQR::makeReadStream(archive, index + 1));
	if (!mapping || mapping->size() != kGlobeRows * kGlobeColumns * 4 ||
		!hills || hills->size() != kGlobeRows * (kGlobeColumns - 1) ||
		!texture || texture->size() != 256 * 256) {
		return false;
	}
	_globeTexture.resize(256 * 256);
	if (texture->read(_globeTexture.data(), _globeTexture.size()) != _globeTexture.size()) {
		return false;
	}

	Renderer &renderer = *_engine->_renderer;
	for (int row = 0; row < kGlobeRows; ++row) {
		int firstHeight = 0;
		const int alpha = -1024 + row * 128;
		for (int col = 0; col < kGlobeColumns; ++col) {
			const bool wrap = col == kGlobeColumns - 1;
			const int height = wrap ? firstHeight : hills->readByte();
			if (col == 0) {
				firstHeight = height;
			}
			const int radius = kGlobeRadius + (height == 255 && !wrap ? 500 : 2 * height);
			const IVec2 meridian = renderer.rotate(radius, 0, alpha);
			const IVec2 parallel = renderer.rotate(meridian.x, 0, wrap ? 0 : col * 128);
			GlobeVertex &vertex = _globe[row][col];
			vertex.position = IVec3(parallel.x, meridian.y, parallel.y);
			vertex.u = mapping->readUint16LE();
			vertex.v = mapping->readUint16LE();
		}
	}
	return !mapping->err() && !hills->err();
}

void HolomapV2::drawGlobe() {
	Renderer &renderer = *_engine->_renderer;
	for (auto &row : _globe) {
		for (GlobeVertex &vertex : row) {
			vertex.projected = renderer.projectPoint(renderer.worldRotatePoint(vertex.position));
		}
	}
	struct Quad {
		int32 depth;
		int row;
		int col;
	};
	Quad quads[(kGlobeRows - 1) * (kGlobeColumns - 1)];
	Quad *quad = quads;
	for (int row = 0; row < kGlobeRows - 1; ++row) {
		for (int col = 0; col < kGlobeColumns - 1; ++col) {
			*quad++ = {_globe[row][col].projected.z, row, col};
		}
	}
	Common::sort(quads, quad, [](const Quad &a, const Quad &b) { return a.depth > b.depth; });

	renderer.beginHolomap(_globeTexture.data(), _globeTexture.size());
	for (const Quad &cell : quads) {
		const GlobeVertex &topLeft = _globe[cell.row][cell.col];
		const GlobeVertex &topRight = _globe[cell.row][cell.col + 1];
		const GlobeVertex &bottomLeft = _globe[cell.row + 1][cell.col];
		const GlobeVertex &bottomRight = _globe[cell.row + 1][cell.col + 1];
		const GlobeVertex *corners[] = {&topLeft, &bottomLeft, &topRight, &bottomLeft, &bottomRight, &topRight};
		for (int n = 0; n < 6; n += 3) {
			ComputedVertex positions[3]{};
			ComputedVertex uv[3]{};
			for (int i = 0; i < 3; ++i) {
				const GlobeVertex &v = *corners[n + i];
				positions[i].x = v.projected.x;
				positions[i].y = v.projected.y;
				uv[i].x = v.u;
				uv[i].y = v.v;
			}
			if (isPolygonVisible(positions)) {
				renderer.drawHolomapTriangle(positions, uv);
			}
		}
	}
	renderer.endHolomap();
}

void HolomapV2::findIslandAngle(int island, int zoom, int &alpha, int &beta) {
	Renderer &renderer = *_engine->_renderer;
	const Location &loc = _locations[island];
	renderer.setAngleCamera(loc.Alpha, loc.Beta, 0);
	const IVec3 position = renderer.worldRotatePoint(IVec3(0, 0, loc.Alt));
	const IVec2 center(_engine->width() / 2, _engine->height() / 2 + kGlobeCenterY - 240);
	int nearest = 32000;
	for (int a = 0; a < 4096; a += 64) {
		for (int b = 0; b < 4096; b += 64) {
			renderer.setFollowCamera(0, 0, 0, a, b, 0, zoom);
			const IVec3 point = renderer.worldRotatePoint(position);
			if (point.z >= 0) {
				const IVec3 screen = renderer.projectPoint(point);
				const int dist = distanceSquared(IVec2(screen.x, screen.y), center);
				if (dist < nearest) {
					nearest = dist;
					alpha = a;
					beta = b;
				}
			}
		}
	}
}

int HolomapV2::drawGlobeMarkers(int planet, int island, int alpha, int beta, int zoom,
		const BodyData &arrow, const BodyData &smallArrow, const BodyData &hero) {
	bool active[HOLO_MAX_OBJECTIF]{};
	for (int i = HOLO_MAX_OBJECTIF; i < HOLO_MAX_ARROW; ++i) {
		const Location &loc = _locations[i];
		if ((loc.FlagHolo & kHoloFlagActive) && loc.Island < HOLO_MAX_OBJECTIF) {
			active[loc.Island] = true;
		}
	}

	Renderer &renderer = *_engine->_renderer;
	Common::Array<HolomapMarker> behind, inFront;
	const IVec2 center(_engine->width() / 2, _engine->height() / 2 + kGlobeCenterY - 240);
	int selected = -1;
	int nearest = 100 * 100;
	for (int i = 0; i < HOLO_MAX_OBJECTIF; ++i) {
		const Location &loc = _locations[i];
		if (loc.Planet != planet || (!active[i] && i != island)) {
			continue;
		}
		int altitude = loc.Alt;
		if (active[i]) {
			altitude += 64 + (LBAAngles::sinTab[3072] >> 8);
		}
		renderer.setAngleCamera(loc.Alpha, loc.Beta, 0);
		const IVec3 position = renderer.worldRotatePoint(IVec3(0, 0, altitude));
		const IVec3 anchor = renderer.worldRotatePoint(IVec3(0, 0, loc.Alt));
		const IVec3 heroPosition = active[i] ? renderer.worldRotatePoint(
			IVec3(0, 0, altitude + smallArrow.bbox.maxs.y * 8 / 256 + 10)) : position;
		renderer.setFollowCamera(0, 0, 0, alpha, beta, 0, zoom);
		const int depth = renderer.worldRotatePoint(position).z;
		Common::Array<HolomapMarker> &markers = depth > 0 ? inFront : behind;
		if (active[i]) {
			markers.push_back({i == island ? &smallArrow : &arrow, position, loc.Alpha, loc.Beta, depth});
		}
		if (i == island) {
			markers.push_back({&hero, heroPosition, loc.Alpha, loc.Beta, renderer.worldRotatePoint(heroPosition).z});
		}
		if (depth > 0) {
			const IVec3 screen = renderer.projectPoint(renderer.worldRotatePoint(anchor));
			const int dist = distanceSquared(IVec2(screen.x, screen.y), center);
			if (dist < nearest) {
				nearest = dist;
				selected = i;
			}
		}
	}

	renderer.setFollowCamera(0, 0, 0, alpha, beta, 0, zoom);
	renderer.setLightVector(alpha, beta, 0);
	drawMarkers(renderer, behind);
	drawGlobe();
	drawMarkers(renderer, inFront);
	return selected;
}

void HolomapV2::drawLocationName(int index) const {
	const TextEntry *entry = _engine->_resources->getText(TextBankId::Inventory_Intro_and_Holomap, (TextId)_locations[index].Mess);
	if (entry) {
		Text &text = *_engine->_text;
		text.setFontColor(COLOR_WHITE);
		const char *label = entry->string.c_str();
		text.drawText((_engine->width() - text.sizeFont(label)) / 2, _engine->height() / 2 + 195, label, true);
	}
}

void HolomapV2::drawReticule(const IVec2 &point, int size) const {
	const int length = 6;
	for (int dx = -1; dx <= 1; dx += 2) {
		for (int dy = -1; dy <= 1; dy += 2) {
			const int x = point.x + dx * size;
			const int y = point.y + dy * size;
			_engine->_interface->drawLine(x, y, x - dx * length, y, 143);
			_engine->_interface->drawLine(x, y, x, y - dy * length, 143);
		}
	}
}

bool HolomapV2::showIslandMap(int island, const BodyData &arrow, const BodyData &smallArrow, const BodyData &hero) {
	const char *archive = Resources::HQR_HOLOMAP_FILE;
	int map = island;
	if (island == 0 && _engine->_gameState->getChapter() >= 2 && !_engine->_flagRain) {
		map = 12;
	} else if (island == 5 && _engine->_gameState->hasGameFlag(79)) {
		map = 13;
	}
	const int index = kHoloFirstMap + 2 * map;
	Common::ScopedPtr<Common::SeekableReadStream> projection(HQR::makeReadStream(archive, index + 1));
	constexpr int width = 640;
	constexpr int height = 480;
	Graphics::ManagedSurface background(width, height);
	if (!projection || projection->size() != 36 || HQR::entrySize(archive, index) != width * height ||
		HQR::getEntry((byte *)background.getPixels(), archive, index) != width * height) {
		return false;
	}

	constexpr int cellSize = 32768;
	const int cellX = projection->readSint32LE();
	const int cellZ = projection->readSint32LE();
	const int offsetX = projection->readSint32LE();
	const int offsetZ = projection->readSint32LE();
	const int alpha = projection->readSint32LE();
	const int beta = projection->readSint32LE();
	const int zoom = projection->readSint32LE();
	const int lightAlpha = projection->readSint32LE();
	const int lightBeta = projection->readSint32LE();
	const Graphics::ManagedSurface &screen = _engine->_frontVideoBuffer;
	const Common::Point origin((screen.w - width) / 2, (screen.h - height) / 2);
	const Common::Rect image(origin.x, origin.y, origin.x + width, origin.y + height);
	Renderer &renderer = *_engine->_renderer;
	renderer.setProjection(screen.w / 2, screen.h / 2, 1024, 700, 700);
	renderer.setFollowCamera(cellX * cellSize + offsetX, 0, cellZ * cellSize + offsetZ, alpha, beta, 0, zoom);
	renderer.setLightVector(lightAlpha, lightBeta, 0);

	const int cube = _engine->_scene->_numCube;
	const int cubeIndex = HOLO_MAX_OBJECTIF + cube;
	const Location &room = _locations[cubeIndex];
	const ActorStruct &actor = *_engine->_scene->_sceneHero;
	IVec3 heroPosition(room.X, room.Y, room.Z);
	int selected = -1; // Twinsen
	if (room.FlagHolo & 4) {
		heroPosition = actor.posObj() + IVec3(_engine->_scene->_currentCubeX * cellSize, 0,
			_engine->_scene->_currentCubeY * cellSize);
		int64 nearest = 512 * 10 * (512 * 10);
		for (int i = HOLO_MAX_OBJECTIF; i < HOLO_MAX_ARROW; ++i) {
			const Location &loc = _locations[i];
			if ((loc.FlagHolo & kHoloFlagActive) && (loc.FlagHolo & 4) && loc.Island == island) {
				const int64 dx = (int64)heroPosition.x - loc.X;
				const int64 dy = (int64)heroPosition.y - loc.Y;
				const int64 dz = (int64)heroPosition.z - loc.Z;
				const int64 distance = dx * dx + dy * dy + dz * dz;
				if (distance < nearest) {
					nearest = distance;
					selected = i;
				}
			}
		}
	} else if (room.FlagHolo & kHoloFlagActive) {
		selected = cubeIndex;
	}
	const int linked = selected;
	if (linked >= 0) {
		const Location &loc = _locations[linked];
		heroPosition = IVec3(loc.X, loc.Y, loc.Z);
	}
	const IVec3 heroScreen = renderer.projectPoint(renderer.worldRotatePoint(heroPosition));
	IVec2 selectedPoint(heroScreen.x, heroScreen.y);

	BodyData buggy, dyno;
	buggy.loadFromHQR(archive, kHoloBuggy, false);
	dyno.loadFromHQR(archive, kHoloDyno, false);
	buggy.scaleForHolomap(1024, false);
	dyno.scaleForHolomap(1280, false);
	struct DynoMarker { int island, x, y, z, beta; };
	const DynoMarker dynoMarkers[] = {
		{0, 10784 + 8 * cellSize, 2000, 14640 + 10 * cellSize, 1024},
		{0, 16114 + 6 * cellSize, 7250, 26473 + 8 * cellSize, 3072},
		{2, 9234 + 7 * cellSize, 850, 7235 + 8 * cellSize, 3072},
		{2, 22203 + 10 * cellSize, 4791, 13591 + 11 * cellSize, 431}
	};
	_islandMap = true;
	bool firstFrame = true;
	for (;;) {
		FrameMarker frame(_engine, 60);
		_engine->_input->readKeys();
		if (_engine->shouldQuit() || _engine->_input->toggleAbortAction()) {
			return true;
		}
		if (_engine->_input->toggleActionIfActive(TwinEActionType::HolomapZoom)) {
			_islandMap = false;
			return false;
		}
		Input &input = *_engine->_input;
		const int dx = (int)input.toggleActionIfActive(TwinEActionType::HolomapRight) -
			(int)input.toggleActionIfActive(TwinEActionType::HolomapLeft);
		const int dy = (int)input.toggleActionIfActive(TwinEActionType::HolomapDown) -
			(int)input.toggleActionIfActive(TwinEActionType::HolomapUp);

		_engine->_screens->clearScreen();
		_engine->blitToFront(background.rawSurface(), background.getBounds(), image);
		const int32 animation = LBAAngles::sinTab[ClampAngle(_engine->timerRef * 2)];
		Common::Array<HolomapMarker> markers;
		int next = selected;
		IVec2 nextPoint = selectedPoint;
		int nearest = 9999 * 9999;
		for (int i = -1; i < HOLO_MAX_ARROW; i = i < 0 ? HOLO_MAX_OBJECTIF : i + 1) {
			if (i < 0 && linked >= 0) {
				continue;
			}
			const Location &loc = _locations[i < 0 ? cubeIndex : i];
			if (i >= 0 && (!(loc.FlagHolo & kHoloFlagActive) || loc.Island != island)) {
				continue;
			}
			const IVec3 anchor = i < 0 ? heroPosition : IVec3(loc.X, loc.Y, loc.Z);
			const IVec3 projected = renderer.projectPoint(renderer.worldRotatePoint(anchor));
			const IVec2 point(projected.x, projected.y);
			if ((dx || dy) && i != selected && (point.x - selectedPoint.x) * dx >= 0 &&
				(point.y - selectedPoint.y) * dy >= 0) {
				const int dist = distanceSquared(point, selectedPoint);
				if (dist < nearest) {
					nearest = dist;
					nextPoint = point;
					next = i;
				}
			}
			IVec3 position = anchor;
			if (i >= 0) {
				position.y += 2048 + ((i == selected ? animation : LBAAngles::sinTab[3072]) >> 3);
				markers.push_back({i == linked ? &smallArrow : &arrow, position, 0, 0, renderer.worldRotatePoint(position).z});
			}
			if (i < 0 || i == linked) {
				if (i == linked) {
					position.y += 2000;
				}
				markers.push_back({&hero, position, 0, actor._beta, renderer.worldRotatePoint(position).z});
			}
		}

		const Buggy &vehicle = *_engine->_buggy;
		const Buggy::S_BUGGY &vehiclePos = vehicle.ListBuggy[0];
		if (island == 2 && vehicle.NumBuggy && actor._move != ControlMode::kBuggyManual &&
			vehiclePos.Cube >= 55 && vehiclePos.Cube <= 73) {
			const int cell = vehiclePos.Cube - 54;
			const IVec3 pos(vehiclePos.X + (7 + cell / 5) * cellSize, vehiclePos.Y,
				vehiclePos.Z + (7 + cell % 5) * cellSize);
			markers.push_back({&buggy, pos, 0, vehiclePos.Beta, renderer.worldRotatePoint(pos).z});
		}
		const int dino = _engine->_gameState->hasGameFlag(94) - 1;
		if (dino >= 0 && dino < (int)ARRAYSIZE(dynoMarkers) && dynoMarkers[dino].island == island) {
			const DynoMarker &marker = dynoMarkers[dino];
			const IVec3 pos(marker.x, marker.y, marker.z);
			markers.push_back({&dyno, pos, 0, marker.beta, renderer.worldRotatePoint(pos).z});
		}

		_engine->_interface->setClip(image);
		drawMarkers(renderer, markers);
		_engine->_interface->unsetClip();
		selected = next;
		selectedPoint = nextPoint;
		drawReticule(selectedPoint, 16);
		drawLocationName(selected < 0 ? island : selected);
		_engine->copyBlockPhys(screen.getBounds());
		if (firstFrame) {
			firstFrame = false;
			_engine->_screens->fadeToPal(_engine->_screens->_ptrPal);
		}
		_engine->timerRef += _engine->timerTick();
	}
}

void HolomapV2::holoTraj(int32 trajectoryIndex) {
	warning("HolomapV2::holoTraj(%d) not yet implemented", trajectoryIndex);
}

void HolomapV2::holoMap() {
	const int planet = _engine->_scene->_planet;
	const int island = _engine->_scene->_island;
	const int cube = _engine->_scene->_numCube;
	if (!_locationsLoaded || planet < 0 || planet >= kHoloNumPlanets ||
		island < 0 || island >= kHoloNumIslands || cube < 0 || cube >= HOLO_MAX_CUBE || !loadGlobe(planet)) {
		return;
	}

	const char *archive = Resources::HQR_HOLOMAP_FILE;
	BodyData arrow;
	BodyData smallArrow;
	if (!arrow.loadFromHQR(archive, kHoloArrow, false) || !smallArrow.loadFromHQR(archive, kHoloSmallArrow, false)) {
		return;
	}
	const ActorStruct &actor = *_engine->_scene->_sceneHero;
	BodyData hero;
	if (actor._entityDataPtr && actor._body >= 0) {
		hero = actor._entityDataPtr->getBody(actor._body);
	}
	BodyData globeHero = hero, globeArrow = arrow, globeSmallArrow = smallArrow;
	globeHero.scaleForHolomap(64, true);
	globeArrow.scaleForHolomap(8, true);
	globeSmallArrow.scaleForHolomap(8, true);
	const int heroScale[] = {2048, 2048, 2048, 1024, 2048, 768, 1024, 1024, 1024, 768, 768, 1024};
	const int arrowScale[] = {256, 256, 256, 128, 256, 96, 128, 128, 128, 96, 96, 128};
	hero.scaleForHolomap(heroScale[island], false);
	arrow.scaleForHolomap(arrowScale[island], false);
	smallArrow.scaleForHolomap(arrowScale[island], false);

	_engine->saveTimer(false);
	_engine->_screens->fadeToBlack(_engine->_screens->_ptrPal);
	_engine->_sound->stopSamples();
	_engine->_interface->unsetClip();
	_engine->_input->enableKeyMap(holomapKeyMapId);
	bool exit = _islandMap && showIslandMap(island, arrow, smallArrow, hero);
	const Common::Rect screen = _engine->_frontVideoBuffer.getBounds();
	const int zoomDest = planet == 3 ? 12000 : 8000;
	int alpha = 0;
	int beta = 0;
	while (!exit) {
		Renderer &renderer = *_engine->_renderer;
		renderer.setProjection(screen.width() / 2, screen.height() / 2 + kGlobeCenterY - 240, 128, 1024, 1024);
		findIslandAngle(island, kGlobeInitialZoom, alpha, beta);
		const int start = _engine->timerRef;
		int selected = -1;
		int moveStart = -1;
		int destAlpha = 0;
		int destBeta = 0;
		int startAlpha = 0;
		int startBeta = 0;
		bool firstFrame = true;
		IVec2 reticule;
		int previous = -1;
		int reticuleStart = start;
		for (;;) {
			FrameMarker frame(_engine, 60);
			Input &input = *_engine->_input;
			input.readKeys();
			if (_engine->shouldQuit() || input.toggleAbortAction()) {
				exit = true;
				break;
			}
			const int now = _engine->timerRef;
			const int zoom = boundRuleThree(kGlobeInitialZoom, zoomDest, kGlobeZoomMillis, now - start);
			if (moveStart >= 0) {
				alpha = boundRuleThree(startAlpha, destAlpha, kGlobeZoomMillis, now - moveStart);
				beta = boundRuleThree(startBeta, destBeta, kGlobeZoomMillis, now - moveStart);
				if (now - moveStart >= kGlobeZoomMillis) {
					exit = showIslandMap(island, arrow, smallArrow, hero);
					break;
				}
			} else {
				const int rotation = 32 * _engine->timerTick() / 16;
				alpha = ClampAngle(alpha + rotation * (
					(int)input.isActionActive(TwinEActionType::HolomapDown) - (int)input.isActionActive(TwinEActionType::HolomapUp)));
				beta = ClampAngle(beta + rotation * (
					(int)input.isActionActive(TwinEActionType::HolomapLeft) - (int)input.isActionActive(TwinEActionType::HolomapRight)));
				if (input.toggleActionIfActive(TwinEActionType::HolomapZoom)) {
					if (selected == -1 || selected == island) {
						moveStart = now;
						startAlpha = alpha;
						startBeta = beta;
						findIslandAngle(island, zoom, destAlpha, destBeta);
					} else {
						_engine->_sound->mixSample(Samples::ItemPopup, 0x1000, 1, 64, 127);
					}
				}
			}

			_engine->_screens->clearScreen();
			selected = drawGlobeMarkers(planet, island, alpha, beta, zoom, globeArrow, globeSmallArrow, globeHero);
			if (selected != previous) {
				previous = selected;
				reticuleStart = now;
			}
			if (selected >= 0 && zoom == zoomDest) {
				const Location &loc = _locations[selected];
				renderer.setAngleCamera(loc.Alpha, loc.Beta, 0);
				const IVec3 anchor = renderer.worldRotatePoint(IVec3(0, 0, loc.Alt));
				renderer.setFollowCamera(0, 0, 0, alpha, beta, 0, zoom);
				const IVec3 point = renderer.projectPoint(renderer.worldRotatePoint(anchor));
				reticule = IVec2(point.x, point.y);
				if (now - reticuleStart < 400 || moveStart >= 0 || (now & 255) >= 100) {
					drawReticule(reticule, boundRuleThree(80, 16, 400, now - reticuleStart));
				}
			}
			drawLocationName(selected < 0 ? island : selected);
			_engine->copyBlockPhys(screen);
			if (firstFrame) {
				firstFrame = false;
				_engine->_screens->fadeToPal(_engine->_screens->_ptrPal);
			}
			_engine->timerRef += _engine->timerTick();
		}
	}

	_engine->_screens->fadeToBlack(_engine->_screens->_ptrPal);
	_engine->_gameState->init3DGame();
	_engine->_redraw->_firstTime = true;
	_engine->_screens->_flagFade = true;
	_engine->_input->enableKeyMap(mainKeyMapId);
	_engine->restoreTimer();
	_globeTexture.clear();
}

} // namespace TwinE
