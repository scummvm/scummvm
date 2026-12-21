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

#ifndef ULTIMA5_GFX_TILE_ANIMATION_H
#define ULTIMA5_GFX_TILE_ANIMATION_H

#include "common/scummsys.h"

namespace Ultima {
namespace Ultima5 {
namespace Gfx {

/**
 * The way that some of the tiles come alive: the water runs, light sparkles on it, lava flows and flags and
 * fires flicker. It is done to the tiles as they are in the file, a step at a time, as the game does
 */
class TileAnimation {
private:
	uint16 _seed;
	byte _ladderBackup[2][8] = {};

public:
	TileAnimation();

	/**
	 * Starts again with the tiles as they are in the file
	 */
	void reset();

	/**
	 * Takes the tiles a step on
	 * @param tiles		The tiles, as in the file, a pixel to a nibble for the EGA and two bits for the CGA
	 * @param size		How many bytes the tiles are
	 * @param cga		True if the tiles are those of the CGA
	 */
	void step(byte *tiles, uint size, bool cga);

	/**
	 * Sets the hands of the clock in the pictures of its tiles to show the time
	 */
	void setClock(byte *tiles, uint size, bool cga, int hour, int minute);

	/**
	 * Draws the ladders in a way that suits a room that has them both, or puts them back
	 */
	void setLadderLines(byte *tiles, uint size, bool cga, bool apply);

	/**
	 * Changes the colours of the tiles of the room of the ending
	 */
	void setEndingColors(byte *tiles, uint size, bool cga);
};

} // namespace Gfx
} // namespace Ultima5
} // namespace Ultima

#endif
