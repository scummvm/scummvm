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
 */

#include "common/algorithm.h"
#include "mm/mm2/data/play_state.h"
#include "mm/mm2/maps/map_data.h"

namespace MM {
namespace MM2 {

bool PlayState::loadMapLayers(Maps::MapData &mapData) {
	if (resident.size() < 0x5fd8)
		return false;
	const byte currentMap = resident[0x392];
	if (currentMap == resident[0x399])
		return true;
	resident[0x399] = currentMap;
	if (!mapData.loadMapLayer(currentMap, 0x100, collisionLayer))
		return false;
	Common::copy(collisionLayer, collisionLayer + 0x100, resident.begin() + 0x5ad6);
	if (!mapData.loadMapLayer(currentMap, 0, visualLayer))
		return false;
	Common::copy(visualLayer, visualLayer + 0x100, resident.begin() + 0x59d6);
	static const byte neighborOffsets[] = {0, 2, 1, 3};
	static const uint destinationOffsets[] = {0x5bd6, 0x5cd6, 0x5dd8, 0x5ed8};
	for (uint i = 0; i < ARRAYSIZE(neighborOffsets); ++i) {
		if (!mapData.loadMapLayer(resident[0x598b + neighborOffsets[i]], 0, adjacentLayers[i]))
			return false;
		Common::copy(adjacentLayers[i], adjacentLayers[i] + 0x100, resident.begin() + destinationOffsets[i]);
	}
	return true;
}

void PlayState::setTownEntry(uint town) {
	static const byte entryX[] = {7, 9, 7, 7, 3};
	static const byte entryY[] = {3, 13, 11, 0, 10};
	static const byte entryFacing[] = {'N', 'N', 'E', 'N', 'W'};
	mapId = town;
	x = entryX[town];
	y = entryY[town];
	facing = entryFacing[town];
}

} // namespace MM2
} // namespace MM
