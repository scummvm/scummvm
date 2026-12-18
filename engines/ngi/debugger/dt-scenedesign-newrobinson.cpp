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

#include "graphics/managed_surface.h"

#include "ngi/ngi.h"
#include "ngi/adv/newrobinson/module.h"
#include "ngi/adv/newrobinson/newrobinson.h"
#include "ngi/debugger/dt-graphics-data.h"
#include "ngi/debugger/dt-scenedesign-data.h"

namespace NGI {
namespace DT {

// New Robinson: a scene is a picture with a grid of cells; objects and characters stand on cells
// (a cell lies at the grid origin plus its number times the cell size, minus the scroll).

namespace {

Newrobinson::Game *runningGame() {
	Newrobinson::Game *game = Newrobinson::activeGame();

	if (!game || game->_sceneIndex < 0 || game->_sceneIndex >= static_cast<int>(game->_scenes.size()))
		return nullptr;

	return game;
}

int cellX(const Newrobinson::Scene &place, int x) {
	return place._leftTopGridX + place._gridSizeX * x;
}

int cellY(const Newrobinson::Scene &place, int y) {
	return place._leftTopGridY + place._gridSizeY * y;
}

} // End of anonymous namespace

uint64 sceneFamilyScriptKey() {
	Newrobinson::Game *game = runningGame();

	if (!game)
		return 0;

	const Newrobinson::Scene &place = game->scene();

	return (static_cast<uint64>(game->_sceneIndex + 1) << 40) ^ (static_cast<uint64>(place._objects.size()) << 8) ^ (place._started ? 1 : 0);
}

bool sceneFamilyScriptCamera(Common::Rect &screen, Common::Point &toScreen) {
	Newrobinson::Game *game = runningGame();

	if (!game)
		return false;

	const Newrobinson::Scene &place = game->scene();

	toScreen = Common::Point();
	screen = Common::Rect(place._scrollX, place._scrollY, place._scrollX + 640, place._scrollY + MIN(place._screenHeight, 420));

	return true;
}

bool sceneFamilyScriptCollect(SceneDesign &design) {
	Newrobinson::Game *game = runningGame();

	if (!game)
		return false;

	const Newrobinson::Scene &place = game->scene();

	design._key = sceneFamilyScriptKey();
	design._gid = g_ngi->getGameGID();
	design._sceneId = game->_sceneIndex;
	design._sceneName = place._name;
	design._family = "Script";
	design._width = place._screenWidth;
	design._height = place._screenHeight;
	sceneFamilyScriptCamera(design._screen, design._toScreen);

	// the grid: a closed cell is red, a cell with a closed direction orange
	SceneGrid grid;

	grid._name = "Walk grid";
	grid.makeRegular(place._leftTopGridX, place._leftTopGridY, place._gridSizeX, place._gridSizeY, place._gridColumns, place._gridRows);
	grid._colors.resize(grid._cols * grid._rows);
	grid._values.resize(grid._cols * grid._rows);

	for (int i = 0; i < grid._cols * grid._rows && i < static_cast<int>(place._grid.size()); i++) {
		const Newrobinson::Cell &cell = place._grid[i];
		bool direction = false;

		for (int d = 1; d < 10; d++)
			direction = direction || cell._dir[d] == 1;

		grid._values[i] = cell._closed;
		grid._colors[i] = cell._closed == 1 ? sdColor(220, 40, 40, 110) : direction ? sdColor(240, 150, 30, 90) : 0;
	}

	design._grids.push_back(grid);

	SceneElement &gridElement = design.add(kSdWalkGrid, "Grid");

	gridElement._name = "Walk grid";
	gridElement._grid = 0;
	gridElement._shape = SceneShape::rect(cellX(place, 0), cellY(place, 0), cellX(place, place._gridColumns), cellY(place, place._gridRows));
	gridElement.detail("%d x %d cells of %d x %d, shift %d, %d, z per cell %d", place._gridColumns, place._gridRows, place._gridSizeX, place._gridSizeY,
		place._gridShiftX, place._gridShiftY, place._zPerGrid);

	for (uint i = 0; i < place._objects.size(); i++) {
		const Newrobinson::Object &object = place._objects[i];
		SceneElement &element = design.add(kSdAnimation, "Object");

		element._id = i;
		element._name = object._name;
		element._shape = SceneShape::point(cellX(place, object._x) + place._gridShiftX, cellY(place, object._y) + place._gridShiftY);
		element._z = object._z;
		element._hasZ = true;
		element.detail("cell %d, %d", object._x, object._y);
		element.detail("active %d, script %s", object._active, object._hasScript ? object._script._name.c_str() : "none");
		element.detail("closed cells %u, closed directions %u", object._closedVert.size(), object._closedDir.size());

		// the zones of the click: the corner from the cell, then the width and the height
		for (uint k = 0; k < object._zones.size(); k++) {
			SceneElement &zone = design.add(kSdHit, "Zone");
			const int left = cellX(place, object._x) + object._zones[k]._a;
			const int top = cellY(place, object._y) + object._zones[k]._b;

			zone._id = i;
			zone._name = object._name;
			zone._shape = SceneShape::rect(left, top, left + object._zones[k]._c, top + object._zones[k]._d);
			zone.detail("zone %u of the object %s", k, object._name.c_str());
		}
	}

	for (uint i = 0; i < game->_characters.size(); i++) {
		const Newrobinson::Character &person = game->_characters[i];

		if (person._visible != 1 || person._hidden == 1)
			continue;

		SceneElement &element = design.add(kSdHero, "Character");

		element._id = i;
		element._name = person._name;
		element._shape = SceneShape::point(cellX(place, person._x), cellY(place, person._y));
		element._z = person._z;
		element._hasZ = true;
		element.detail("cell %d, %d, items %u", person._x, person._y, person._items.size());

		if (static_cast<int>(i) == game->_currentChar) {
			design._hasHero = true;
			design._hero = SdPoint(cellX(place, person._x), cellY(place, person._y));
		}
	}

	design.countLayers();

	return true;
}

bool sceneFamilyScriptBackground(const SceneDesign &design, const SceneBackgroundOptions &options, Graphics::ManagedSurface &surface) {
	Newrobinson::Game *game = runningGame();

	if (!game || sceneFamilyScriptKey() != design._key)
		return false;

	const Newrobinson::Scene &place = game->scene();

	surface.create(design._width, design._height, Graphics::PixelFormat::createFormatRGBA32());
	surface.clear(0);

	if (!place._background || place._palette.size() < 1024)
		return true;

	GfxPalette palette;

	palette.count = 256;
	palette.name = "scene";

	for (uint i = 0; i < 256; i++)
		palette.words[i] = READ_LE_UINT32(&place._palette[4 * i]);

	GfxPaletteChoice choice;
	GfxPicture picture;
	Common::String error;

	choice.kind = GfxPaletteChoice::kScene;
	choice.scene = palette;

	if (gfxDecode(Common::String(), "SCENE.NGB", place._background->_data.data(), place._background->_data.size(), nullptr, choice, picture, error) &&
			picture.valid()) {
		Graphics::ManagedSurface decoded;

		gfxPictureToSurface(picture, false, decoded);
		sdBlitSurface(surface, decoded, place._background->_x0, place._background->_y0);
	}

	return true;
}

} // End of namespace DT
} // End of namespace NGI
