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

#ifndef ULTIMA5_GFX_TILESET_H
#define ULTIMA5_GFX_TILESET_H

#include "common/array.h"
#include "graphics/managed_surface.h"
#include "ultima/ultima5/gfx/tile_animation.h"
#include "ultima/ultima5/data/data.h"

namespace Ultima {
namespace Ultima5 {
namespace Gfx {

constexpr int TILE_SIZE = 16;
constexpr int TILE_COUNT = 512;

/**
 * The 16x16 tiles of tiles.16 or tiles.4, kept a byte per pixel
 */
class Tileset {
private:
	byte _pixels[TILE_COUNT * TILE_SIZE * TILE_SIZE] = {};

	// The tiles as they are in the file, which are what is animated
	Common::Array<byte> _packed;
	TileAnimation _animation;
	bool _cga = false;
	int _ladderUsers = 0;

	// Which picture each tile of the map shows, which is how the waterfalls, fountains and fields move
	byte _shown[256] = {};
	byte _remapStep = 0;

	void unpack();

public:
	/**
	 * Loads the tiles
	 * @returns		False if they couldn't be loaded
	 */
	bool load(Data::RenderMode mode);

	/**
	 * Takes the tiles a step on, so the water flows and the fires flicker
	 */
	void animate();

	/**
	 * Has the clocks show a time, which is seen from the next step of the animation
	 */
	void setClock(int hour, int minute);

	/**
	 * Has the ladders drawn as they are in the room that has the way both up and down, or as they are otherwise
	 */
	void setLadderLines(bool apply);

	/**
	 * Has the tiles of the room of the ending change colour, or go back to what they were
	 */
	void setEndingColors(bool apply);

	/**
	 * Draws some of the pixels of a tile, in a shuffled order that is the same for each, over what is there
	 * @param pixels		How many of the 256 to draw
	 */
	void drawTilePartial(Graphics::ManagedSurface &dst, int x, int y, int tile, int pixels) const;

	/**
	 * Draws a moongate that is part way up from the ground, its top showing at the bottom of the grass
	 * @param height		How many of its 16 rows of pixels there are
	 */
	void drawMoongate(Graphics::ManagedSurface &dst, int x, int y, int height) const;

	/**
	 * Draws a tile, clipped to the surface
	 */
	void drawTile(Graphics::ManagedSurface &dst, int x, int y, int tile) const;
};

} // namespace Gfx
} // namespace Ultima5
} // namespace Ultima

#endif
