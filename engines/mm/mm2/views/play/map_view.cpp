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

#include "mm/mm2/data/resident.h"
#include "common/algorithm.h"
#include "common/endian.h"
#include "mm/mm2/views/play/script_services.h"
#include "common/config-manager.h"
#include "common/events.h"
#include "common/rendermode.h"
#include "common/str.h"
#include "common/system.h"
#include "engines/util.h"
#include "graphics/fonts/dosfont.h"
#include "graphics/managed_surface.h"
#include "graphics/framelimiter.h"
#include "mm/mm2/console.h"
#include "mm/mm2/data/party.h"
#include "mm/mm2/gfx/images.h"
#include "mm/mm2/maps/navigation.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/sound.h"
#include "mm/mm2/views/dialogs.h"
#include "mm/mm2/views/play/map_view.h"
#include <functional>

namespace MM {
namespace MM2 {
namespace Views {

static const byte kIndoorMapImages[] = {
	0, 5, 6, 5, 3, 11, 13, 11, 4, 12, 14, 12, 3, 11, 13, 11,
	1, 15, 17, 15, 7, 19, 22, 19, 9, 21, 25, 21, 7, 19, 22, 19,
	2, 16, 18, 16, 8, 20, 24, 20, 10, 23, 26, 23, 8, 20, 24, 20,
	1, 15, 17, 15, 7, 19, 22, 19, 9, 21, 25, 21, 7, 19, 22, 19
};

static const int kCenterX[] = {32, 64, 88, 104}, kCenterY[] = {22, 40, 54, 62};
static const int kLeftX[] = {8, 32, 64, 88}, kLeftY[] = {8, 22, 40, 54};
static const int kRightX[] = {192, 160, 136, 120};
static const int kLeftHighX[] = {8, 8, 40, 88}, kHighY[] = {22, 40, 54, 62};
static const byte kLeftHighImages[] = {12, 14, 2, 3}, kRightHighImages[] = {13, 15, 2, 3};
static const int kQueueCenterX[] = {112, 112, 112}, kQueueCenterY[] = {44, 54, 60};
static const int kQueueLeftX[] = {8, 40, 64}, kQueueLeftY[] = {42, 56, 59};
static const int kQueueHighX[] = {8, 16, 64};
static const byte kLeftInnerSelectors[] = {17, 18, 19, 0}, kLeftOuterSelectors[] = {13, 14, 15, 16};
static const byte kRightInnerSelectors[] = {1, 2, 3, 4}, kRightOuterSelectors[] = {9, 10, 11, 12};
static const byte kDirectionX[] = {3, 9, 13, 13, 2, 4, 9, 12, 2, 4, 9, 13, 3, 5, 7, 10};
static const byte kDirectionY[] = {30, 53, 11, 12, 23, 54, 56, 20, 55, 22, 50, 10, 37, 18, 25, 45};

bool MapView::loadStartingScene(byte type) {
	return g_engine->resources().loadImage("sky", _sky) && loadIndoorResources(type);
}

void MapView::clearSceneResources() {
	_automap.clear();
	_floor.clear();
	_walls.clear();
	_animation.clear();
	for (auto &images : _outdoorImages)
		images.clear();
	_floorFrame = nullptr;
	_spriteQueue.clear();
	g_engine->playResidentState()[Data::kMapResourcesReleased] = 0;
}

void MapView::drawAutomapTile(int image, int x, int y) {
	drawFrame(_automap, image, x, y);
}

bool MapView::loadIndoorResources(byte type) {
	Resources &resources = g_engine->resources();
	Gfx::ImageResource &floor = _floor;
	Gfx::ImageResource &walls = _walls;
	Gfx::ImageResource &animation = _animation;
	Gfx::ImageResource &automap = _automap;
	Gfx::ImageResource &terrain = _terrain;
	Gfx::ImageResource (&outdoorImages)[3] = _outdoorImages;
	const Gfx::ImageFrame *&floorFrame = _floorFrame;
	byte &mapType = g_engine->_playState.mapType;
	const char *floorName = nullptr, *wallName = nullptr, *animationName = nullptr, *automapName = nullptr;
	if (type == 3 || type == 4 || type == 6) {
		if (!resources.loadImage("outb", automap) || !resources.loadImage("outf", floor) ||
				!resources.loadImage("outdoor1", outdoorImages[0]) ||
				!resources.loadImage("outdoor2", outdoorImages[1]) ||
				!resources.loadImage("outdoor3", outdoorImages[2])) return false;
		floorFrame = floor.find(0); mapType = type; return floorFrame != nullptr;
	}
	terrain.clear(); g_engine->_playState.resident[Data::kLoadedTerrainId] = 0xff; WRITE_LE_UINT32(&g_engine->_playState.resident[Data::kOutdoorTerrainHandle], 0);
	if (type == 0)
		floorName = "townf", wallName = "town", animationName = "townt", automapName = "townb";
	else if (type == 1)
		floorName = "cavef", wallName = "cave", animationName = "cavet", automapName = "caveb";
	else if (type == 2 || type == 5)
		floorName = "castlef", wallName = "castle", animationName = "castlet", automapName = "castleb";
	if (!floorName || !resources.loadImage(automapName, automap) ||
			!resources.loadImage(floorName, floor) ||
			!resources.loadImage(animationName, animation) ||
			!resources.loadImage(wallName, walls))
		return false;
	floorFrame = floor.find(0);
	mapType = type;
	return floorFrame != nullptr;
}
bool MapView::loadOutdoorTerrain() {
	Gfx::ImageResource &terrain = _terrain;
	byte kind = g_engine->_playState.resident[Data::kMapTerrainKind] & 15;
	if (kind == g_engine->_playState.resident[Data::kLoadedTerrainId]) return true;
	terrain.clear();
	const byte map = g_engine->_playState.resident[Data::kCurrentMapId];
	if (map >= 0x29 && map <= 0x2c) kind = g_engine->_playState.resident[Data::kOutdoorTerrainKinds + map - 0x29];
	const char *name = kind == 9 ? "desert" : kind == 10 ? "ocean" : kind == 11 ? "swamp" : kind == 12 ? "tundra" : nullptr;
	g_engine->_playState.resident[Data::kLoadedTerrainId] = kind;
	if (name && !g_engine->resources().loadImage(name, terrain)) return false;
	WRITE_LE_UINT32(&g_engine->_playState.resident[Data::kOutdoorTerrainHandle], name ? 1 : 0);
	return true;
}
void MapView::drawFrame(const Gfx::ImageResource &resource, int image, int x, int y) {
	const Gfx::ImageFrame *frame = resource.find(image);
	if (!frame)
		error("MM2: Missing first-person sprite %d", image);
	g_engine->drawImageFrame(*frame, x, y);
}
void MapView::advanceSprites() {
	byte &frame = g_engine->_playState.animationFrame;
	for (const QueuedSprite &entry : _spriteQueue)
		drawFrame(_animation, entry.image + frame, entry.x, entry.y);
	if (++frame == 4)
		frame = 1;
	g_engine->updateScreen();
}

void MapView::drawAutomapPanel() {
	Gfx::ImageResource &automap = _automap;
	const bool outdoor = g_engine->_playState.resident[Data::kOutdoors] == 1;
	const byte mapX = g_engine->_playState.resident[Data::kPlayX], mapY = g_engine->_playState.resident[Data::kPlayY];
	const bool available = g_engine->_playState.resident[outdoor ? Data::kEagleEye : Data::kWizardEye] != 0;
	g_engine->clearMenu2Cells(0x1c, 2, 0x26, 5);
	for (uint row = 0; row < 5; ++row) {
		for (uint column = 0; column < 5; ++column) {
			byte image = 0x1e;
			if (available) {
				const byte x = byte(column + mapX - 2), y = byte(row + mapY - 2);
				byte tile = 0;
				if (outdoor || (x < 16 && y < 16)) {
					uint offset = Data::kMapWalls;
					if (x >= 0x10 && x <= 0x12) offset = 0x5dd8;
					else if (x > 0xfc) offset = 0x5ed8;
					if (y >= 0x10 && y <= 0x12) offset = 0x5bd6;
					else if (y > 0xfc) offset = 0x5cd6;
					tile = g_engine->_playState.resident[offset + (y & 15) * 16 + (x & 15)];
				}
				image = outdoor ? tile & 0x1f : kIndoorMapImages[tile >> 2];
			}
			drawFrame(automap, image, column * 16 + 0xe0, 0x3d - row * 11);
		}
	}
	if (available) {
		if (mapX < 3 && !outdoor) {
			int top = 0x11, bottom = 0x47;
			if (mapY > 13) top = mapY * 11 - 0x7e;
			if (mapY < 3) bottom = (int(mapY) - 2) * 11 + 0x47;
			const int x = (2 - int(mapX)) * 16 + 0xe0;
			Gfx::Windows &service = g_engine->windows();
			service.setActiveWindowDrawColor(g_engine->_playState.resident[Data::kNormalTextColor]);
			for (int line = 0; line < 3; ++line)
				service.drawVerticalLine(x + line, top, bottom);
			service.setActiveWindowDrawColor(0);
		}
		int direction;
		switch (g_engine->_playState.resident[Data::kPlayFacing]) {
		case 'N': direction = 0x20; break;
		case 'S': direction = 0x21; break;
		case 'E': direction = 0x22; break;
		case 'W': direction = 0x23; break;
		default: error("MM2: Invalid automap facing");
		}
		drawFrame(automap, direction, 0x100, 0x27);
	}
	g_engine->drawText(0x1c, 1, !available ? "Protection" : outdoor ? " Eagle Eye" : "Wizard Eye",
		g_engine->_playState.resident[Data::kNormalTextColor], false);
}
void MapView::drawOutdoorPanel() {
	Gfx::Windows &w = g_engine->windows();
	w.clearTextCells(0x1c, 1, 0x26, 0x0f, g_engine->_mainGraphicsWindow);
	w.setTextColor(g_engine->_playState.resident[Data::kFrameColor]);
	w.drawHorizontalBorder(0x1b, 0x27, 9);
	w.setTextColor(g_engine->_playState.resident[Data::kNormalTextColor]);
	w.setTextCursor(0x1c, 10);
	w.writeWrappedString("Light     )");
	w.setTextCursor(0x1c, 11);
	w.writeWrappedString("Magic     %");
	w.setTextCursor(0x1c, 12);
	w.writeWrappedString("Forces    %");
	const byte light = g_engine->_playState.resident[Data::kLightRemaining], magic = g_engine->_playState.resident[Data::kProtectionFromMagic], forces = g_engine->_playState.resident[Data::kProtectionFromElements];
	w.setTextCursor(byte(0x24 - (light > 9) - (light > 99)), 10);
	w.writeCharacter('(');
	w.writePaddedNumber(light, 1, ' ');
	w.setTextCursor(byte(0x25 - (magic > 9) - (magic > 99)), 11);
	w.writePaddedNumber(magic, 1, ' ');
	w.setTextCursor(byte(0x25 - (forces > 9) - (forces > 99)), 12);
	w.writePaddedNumber(forces, 1, ' ');
	if (g_engine->_playState.resident[Data::kLevitation]) {
		w.setTextCursor(0x1c, 13);
		w.writeWrappedString("Levitate");
	}
	if (g_engine->_playState.resident[Data::kWalkOnWater]) {
		w.setTextCursor(0x1c, 14);
		w.writeWrappedString("Walk/Water");
	}
	if (g_engine->_playState.resident[Data::kGuardDog]) {
		w.setTextCursor(0x1c, 15);
		w.writeWrappedString("Guard Dog");
	}
	drawAutomapPanel();
	if (g_engine->_playState.resident[Data::kPanelMode] != Data::kProtectionPanel) {
		g_engine->panels().drawPlayStatusBar();
		g_engine->_playState.resident[Data::kPanelMode] = Data::kProtectionPanel;
		w.setTextCursor(1, 0x11);
		w.writeWrappedString("'O' Options");
	}
}
bool MapView::drawOutdoorScene() {
	Gfx::ImageResource &sky = _sky;
	Gfx::ImageResource &terrain = _terrain;
	Gfx::ImageResource (&outdoorImages)[3] = _outdoorImages;
	const Gfx::ImageFrame *&floorFrame = _floorFrame;
	byte *state = g_engine->_playState.resident.data();
	const byte facingMask = state[Data::kFacingWallMask];
	const byte leftMask = facingMask == 0xc0 ? 3 : byte(facingMask << 2);
	const byte rightMask = facingMask == 3 ? 0xc0 : byte(facingMask >> 2);
	for (uint i = 0; i < 4; ++i) {
		state[Data::kForwardTerrainSprites + i] = state[Data::kTerrainSpriteClasses + (state[Data::kLookaheadTiles + i] & 0x1f)];
		state[Data::kLeftTerrainSprites + i] = state[Data::kTerrainSpriteClasses + (state[Data::kLeftLookaheadTiles + i] & 0x1f)];
		state[Data::kRightTerrainSprites + i] = state[Data::kTerrainSpriteClasses + (state[Data::kRightLookaheadTiles + i] & 0x1f)];
	}
	const byte nearest = state[Data::kForwardTerrainSprites];
	if (nearest && nearest < 4) {
		if (leftMask & state[Data::kCurrentCellFlags] & 0x55) state[Data::kLeftTerrainSprites] = nearest;
		if (rightMask & state[Data::kCurrentCellFlags] & 0x55) state[Data::kRightTerrainSprites] = nearest;
		if (!(facingMask & state[Data::kCurrentCellFlags] & 0x55)) state[Data::kForwardTerrainSprites] = 0;
	}
	if (!floorFrame) return false;
	g_engine->drawSurface(floorFrame->_surface, 8, 0x44, &floorFrame->_mask, false);
	if (int16(READ_LE_UINT16(state + Data::kSubdayTicks)) < 0x80) {
		const Gfx::ImageFrame *skyFrame = sky.find(0);
		if (!skyFrame) return false;
		g_engine->drawSurface(skyFrame->_surface, 8, 8, &skyFrame->_mask, false);
	} else {
		drawDirection();
	}
	for (uint i = 0; i < 4; ++i) {
		const uint16 y = 0x80 - READ_LE_UINT16(state + Data::kTerrainBaselineOffsets + i * 2);
		const bool base = state[Data::kForwardTerrainSprites + i] > 3, middle = state[Data::kLeftTerrainSprites + i] > 3, far = state[Data::kRightTerrainSprites + i] > 3;
		if (base) {
			state[Data::kForwardTerrainSprites + i] = 0; drawFrame(terrain, i, 8, y);
			if (middle) drawFrame(terrain, i + 12, 8, y);
			if (far) drawFrame(terrain, i + 16, READ_LE_UINT16(state + Data::kRightTerrainX + i * 2), y);
		} else {
			if (middle) drawFrame(terrain, i + 4, 8, y);
			if (far) drawFrame(terrain, i + 8, 0x70, y);
		}
		if (base) state[Data::kForwardTerrainSprites + i] = 0;
		if (middle) state[Data::kLeftTerrainSprites + i] = 0;
		if (far) state[Data::kRightTerrainSprites + i] = 0;
	}
	for (uint i = 0; i < 4; ++i) {
		state[Data::kForwardObjectResources + i] = state[Data::kForwardTerrainSprites + i] - 1;
		state[Data::kLeftObjectResources + i] = state[Data::kLeftTerrainSprites + i] - 1;
		state[Data::kRightObjectResources + i] = state[Data::kRightTerrainSprites + i] - 1;
	}
	int first = 0; while (first < 4 && state[Data::kForwardObjectResources + first] == 0xff) ++first;
	const int start = first == 4 ? 3 : first;
	auto drawObject = [&](byte resource, uint16 image, uint16 x, uint16 y) {
		if (resource >= 3) return false;
		drawFrame(outdoorImages[resource], image, x, y); return true;
	};
	if (first != 4 && !drawObject(state[Data::kForwardObjectResources + first], state[Data::kForwardObjectFrames + first],
			READ_LE_UINT16(state + Data::kForwardObjectX + first * 2), READ_LE_UINT16(state + Data::kForwardObjectY + first * 2))) return false;
	for (int i = start; i >= 0; --i) {
		const bool overlap = i && i == start && state[Data::kForwardObjectResources + i] != 0xff;
		if (overlap && state[Data::kLeftObjectResources + i - 1] != 0xff) state[Data::kLeftObjectResources + i] = 0xff;
		const byte resource = state[Data::kLeftObjectResources + i]; if (resource == 0xff) continue;
		uint16 image = READ_LE_UINT16(state + Data::kLeftObjectFrames + i * 2), x = READ_LE_UINT16(state + Data::kLeftObjectX + i * 2), y = READ_LE_UINT16(state + Data::kLeftObjectY + i * 2);
		if (overlap && state[Data::kLeftObjectResources + start] != 0xff) {
			image = READ_LE_UINT16(state + Data::kLeftObjectFrames + (start - 1) * 2); x = READ_LE_UINT16(state + Data::kLeftObjectX + (start - 1) * 2); y = READ_LE_UINT16(state + Data::kForwardObjectY + start * 2);
		}
		if (i == 1 || (i == 2 && start == 2)) x = 8;
		if (!drawObject(resource, image, x, y)) return false;
	}
	for (int i = start; i >= 0; --i) {
		const bool overlap = i && i == start && state[Data::kForwardObjectResources + i] != 0xff;
		if (overlap && state[Data::kRightObjectResources + i - 1] != 0xff) state[Data::kRightObjectResources + i] = 0xff;
		const byte resource = state[Data::kRightObjectResources + i]; if (resource == 0xff) continue;
		uint16 image = state[Data::kRightObjectFrames + i], x = READ_LE_UINT16(state + Data::kRightObjectX + i * 2), y = READ_LE_UINT16(state + Data::kRightObjectY + i * 2);
		if (overlap && state[Data::kRightObjectResources + start] != 0xff) {
			image = state[Data::kRightObjectFrames + (start - 1)]; x = READ_LE_UINT16(state + Data::kRightObjectX + (start - 1) * 2); y = READ_LE_UINT16(state + Data::kForwardObjectY + start * 2);
		}
		if (i == 1 && state[Data::kRightObjectResources] == 0xff) x = start == 1 ? 0xb0 : 0x98;
		if (!drawObject(resource, image, x, y)) return false;
	}
	return true;
}
void MapView::redrawView() {
	Gfx::ImageResource &sky = _sky;
	Gfx::ImageResource &walls = _walls;
	Gfx::ImageResource &animation = _animation;
	const Gfx::ImageFrame *&floorFrame = _floorFrame;
	byte &mapType = g_engine->_playState.mapType;
	const byte *&mapAttributes = g_engine->_playState.mapAttributes;
	Common::Array<QueuedSprite> &queue = _spriteQueue;
	g_engine->getScreen()->selectPage(1);
	queue.clear();
	g_engine->_playState.x = g_engine->_playState.resident[Data::kPlayX];
	g_engine->_playState.y = g_engine->_playState.resident[Data::kPlayY];
	g_engine->_playState.facing = g_engine->_playState.resident[Data::kPlayFacing];
	Maps::MapBoundaryResult boundary;
	if (Maps::refreshResidentBoundary(g_engine->_playState.resident.data(),
			g_engine->_playState.resident.size(), boundary) != Maps::kMapRefreshed)
		error("MM2: Map transition or invalid map position is not implemented");
	for (uint path = 0; path < 3; ++path)
		Common::copy(g_engine->_playState.resident.begin() + Data::kLookaheadTiles + path * 4,
			g_engine->_playState.resident.begin() + Data::kLookaheadTiles + (path + 1) * 4, g_engine->_playState.lookahead[path]);
	g_engine->_playState.eventTile = g_engine->_playState.resident[Data::kCurrentCellFlags];
	if (!Maps::storeResidentLookahead(g_engine->_playState.resident.data(), g_engine->_playState.resident.size(),
			g_engine->_playState.facing, g_engine->_playState.lookahead, g_engine->_playState.eventTile))
		error("MM2: Could not update resident lookahead state");
	int16 cartographers;
	if (!Data::countPartySecondarySkill(g_engine->_playState.resident.data(),
			g_engine->_playState.resident.size(), 3, cartographers))
		error("MM2: Could not check the party's cartography skill");
	if (cartographers) {
		if (g_engine->_playState.x > 16)
			error("MM2: Automap column %u is not implemented", g_engine->_playState.x);
		const uint16 offset = uint16(Data::kVisitedMapTiles + g_engine->_playState.resident[Data::kCurrentMapId] * 0x20 + g_engine->_playState.y * 2);
		const uint16 visited = g_engine->_playState.resident[offset] |
			(uint16(g_engine->_playState.resident[uint16(offset + 1)]) << 8);
		const uint16 updated = visited | READ_LE_UINT16(&g_engine->_playState.resident[Data::kVisitedColumnMasks + g_engine->_playState.x * 2]);
		g_engine->_playState.resident[offset] = byte(updated);
		g_engine->_playState.resident[uint16(offset + 1)] = byte(updated >> 8);
	}
	const bool dark = !g_engine->_playState.resident[Data::kLightRemaining] &&
		(g_engine->_playState.resident[Data::kMapSpellRestrictions] >= 0x80 || (g_engine->_playState.eventTile & 0x20));
	g_engine->_playState.resident[Data::kPlayViewDark] = dark ? 1 : 0;
	if (dark) {
		g_engine->clearMenu2Cells(1, 1, 26, 15);
		g_engine->windows().setTextCursor(10, 8);
		g_engine->windows().writeWrappedString("Darkness");
		WRITE_LE_UINT16(&g_engine->_playState.resident[Data::kLastViewportSprite], 0xffff);
		return;
	}
	if (g_engine->_playState.resident[Data::kOutdoors]) {
		if (!drawOutdoorScene()) error("MM2: Could not draw outdoor scene");
		return;
	}
	if (!Maps::calculateVisibleSprites(g_engine->_playState.facing, g_engine->_playState.lookahead, g_engine->_playState.visibleSprites))
		error("MM2: Invalid facing for visible sprites");
	const byte roofBits = mapAttributes[0x20 + g_engine->_playState.y * 2 + (g_engine->_playState.x > 7)];
	const uint ceilingIndex = (roofBits & (1 << (g_engine->_playState.x & 7))) != 0;
	const Gfx::ImageFrame *skyFrame = sky.find(ceilingIndex);
	if (!floorFrame || !skyFrame)
		error("MM2: Missing play view background frame");
	g_engine->drawSurface(floorFrame->_surface, 8, 0x44, &floorFrame->_mask, false);
	g_engine->drawSurface(skyFrame->_surface, 8, 8, &skyFrame->_mask, false);
	if (int16(READ_LE_UINT16(&g_engine->_playState.resident[Data::kSubdayTicks])) > 0x7f && ceilingIndex == 0)
		drawDirection();
	auto drawWall = [&](byte mode, byte code, int side) {
		if (!mode)
			return;
		const byte raw = code - 1;
		const uint index = raw & 0x7f;
		const bool high = raw >= 0x80;
		if (index >= 4 || (side == 0 && high))
			error("MM2: Invalid first-person sprite code %u", code);
		if (mode == 3 && index != 3) {
			mode = 1;
			QueuedSprite entry;
			bool append = true;
			if (side == 0) {
				entry = {int(index * 4 + 24), kQueueCenterX[index] - 8, kQueueCenterY[index]};
				if ((mapType == 2 || mapType == 5) && index == 0)
					entry.x -= 8;
			} else if (!high) {
				entry = {int(index * 4 + (side > 0 ? 12 : 0)),
					side > 0 ? 200 - kQueueLeftX[index] : kQueueLeftX[index], kQueueLeftY[index]};
				if (side < 0 && (mapType == 2 || mapType == 5) && index == 2)
					entry.x += 8;
				if (side > 0 && mapType == 0 && index == 2)
					entry.y -= 2;
			} else if (index) {
				entry = {int(index * 4 + 24), side < 0 ? kQueueHighX[index] - 8 : 208 - kQueueHighX[index], kQueueCenterY[index]};
				if (side < 0 && mapType == 0 && index == 2)
					entry.y -= 2;
				if (side > 0 && (index == 1 || index == 2))
					entry.x += 8;
			} else {
				append = false;
			}
			if (append)
				queue.push_back(entry);
		}
		const int offset = mode == 2 ? 16 : 0;
		if (side == 0)
			drawFrame(walls, index + offset, kCenterX[index], kCenterY[index]);
		else if (!high)
			drawFrame(walls, index + offset + (side < 0 ? 4 : 8), side < 0 ? kLeftX[index] : kRightX[index], kLeftY[index]);
		else
			drawFrame(walls, (side < 0 ? kLeftHighImages[index] : kRightHighImages[index]) + offset,
				side < 0 ? kLeftHighX[index] : kRightX[index], kHighY[index]);
	};
	for (int depth = 3; depth >= 0; --depth) {
		const byte code = depth + 1;
		drawWall(g_engine->_playState.visibleSprites[kLeftInnerSelectors[depth]], code, -1);
		drawWall(g_engine->_playState.visibleSprites[kLeftOuterSelectors[depth]], code | 0x80, -1);
		drawWall(g_engine->_playState.visibleSprites[kRightInnerSelectors[depth]], code, 1);
		drawWall(g_engine->_playState.visibleSprites[kRightOuterSelectors[depth]], code | 0x80, 1);
		drawWall(g_engine->_playState.visibleSprites[5 + depth], code, 0);
	}
	for (const QueuedSprite &entry : queue)
		drawFrame(animation, entry.image, entry.x, entry.y);
}
void MapView::drawDirection() {
	const byte *state = g_engine->_playState.resident.data();
	g_engine->fillPixelRectInclusive(8, 8, 0xd7, 0x43, 0);
	int base = state[Data::kPlayFacing] == 'N' ? 0 : state[Data::kPlayFacing] == 'W' ? 4 : state[Data::kPlayFacing] == 'S' ? 8 : 12;
	byte color = state[Data::kAlternateTextColor];
	for (int i = 0; i < 7; ++i) {
		const int index = base + i;
		const int x = (kDirectionX[index] + (i > 3 ? 12 : 0)) * 8 + 8;
		g_engine->fillPixelRectInclusive(x, kDirectionY[index], x, kDirectionY[index], color);
		if (base + i + 1 >= 16) base = 0;
		color = color == state[Data::kAlternateTextColor] ? state[Data::kNormalTextColor] : state[Data::kAlternateTextColor];
	}
}
bool MapView::drawTerrainImage(byte image, byte frame) {
	MonsterAnimationServices &animation = g_engine->play().monsterAnimation();
	ScriptServices &scriptServices = *g_engine->play()._scriptServices;
	scriptServices.resetViewport();
	return animation.prepare(image, scriptServices) && animation.drawAnimationFrame(frame, 64, 32);
}
bool MapView::reloadResources() {
	if (!loadIndoorResources(g_engine->_playState.resident[Data::kMapType]))
		return false;
	return g_engine->_playState.resident[Data::kOutdoors] != 1 || loadOutdoorTerrain();
}
} // namespace Views
} // namespace MM2
} // namespace MM
