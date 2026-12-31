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

#ifndef MM_MM2_DATA_PLAY_STATE_H
#define MM_MM2_DATA_PLAY_STATE_H

#include "common/array.h"

namespace MM {
namespace MM2 {

namespace Maps {

class MapData;

} // namespace Maps

class Roster;

/**
 * State of one play session. The resident bytes hold the game records;
 * the map layers and view caches are rebuilt as the party moves.
 */
struct PlayState {
	Common::Array<byte> resident;          ///< 64 KiB game state addressed by the resident field offsets.
	Common::Array<byte> encounterMonsters; ///< Encounter records, 26 bytes per monster.
	byte mapId = 0;                        ///< Map containing the party.
	byte x = 0;                            ///< Party column, 0 to 15.
	byte y = 0;                            ///< Party row, 0 to 15.
	byte facing = 'N';                     ///< Compass letter N, E, S or W.
	byte mapType = 0;                      ///< Scene type used to load map graphics.
	const byte *mapAttributes = nullptr;   ///< Attributes borrowed from MapData for the current map.
	byte visualLayer[256] = {};            ///< Wall data for the 256 cells of the current map.
	byte collisionLayer[256] = {};         ///< Tile flags from the second half of the map record.
	byte adjacentLayers[4][256] = {};      ///< Neighboring wall layers in north, south, east, west order.
	byte lookahead[3][4] = {};             ///< Four cells along each of the three sight lines.
	byte visibleSprites[20] = {};          ///< Indoor sprite selections derived from the sight lines.
	byte eventTile = 0;                    ///< Flags of the occupied cell, not its coordinates.
	byte animationFrame = 1;               ///< Scene animation frame, 1 to 3.

	/**
	 * Load the current walls, tile flags and neighboring walls unless the map is already cached.
	 */
	bool loadMapLayers(Maps::MapData &mapData);

	/**
	 * Save the return position, restore the previous panel mode and invalidate the loaded map.
	 * Return false for a facing other than N, E, S or W.
	 */
	bool prepareInnReturn(byte previousMode);

	/**
	 * Refresh local coordinates and sight lines from the resident state before rendering.
	 */
	void refreshViewState();

	/**
	 * Read the selected party from the roster and request a tile check. Return false if the roster read fails.
	 */
	bool restoreInnParty(Roster &roster);

	/**
	 * Set the starting position and facing for a town index from 0 to 4.
	 */
	void setTownEntry(uint town);
};

} // namespace MM2
} // namespace MM

#endif
