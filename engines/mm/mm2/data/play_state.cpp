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
#include "common/textconsole.h"
#include "mm/mm2/data/characters.h"
#include "mm/mm2/data/party.h"
#include "mm/mm2/data/play_state.h"
#include "mm/mm2/data/resident.h"
#include "mm/mm2/data/roster.h"
#include "mm/mm2/maps/map_data.h"
#include "mm/mm2/maps/navigation.h"

namespace MM {
namespace MM2 {

static const byte kNeighborMapIndices[] = {0, 2, 1, 3};
static const uint kNeighborWallFields[] = {
	Data::kNorthMapWalls, Data::kSouthMapWalls, Data::kEastMapWalls, Data::kWestMapWalls
};
static const byte kTownEntryX[] = {7, 9, 7, 7, 3};
static const byte kTownEntryY[] = {3, 13, 11, 0, 10};
static const byte kTownEntryFacing[] = {'N', 'N', 'E', 'N', 'W'};

bool PlayState::loadMapLayers(Maps::MapData &mapData) {
	if (resident.size() < Data::kWestMapWalls + 256)
		return false;
	const byte currentMap = resident[Data::kCurrentMapId];
	if (currentMap == resident[Data::kLoadedMapId])
		return true;
	resident[Data::kLoadedMapId] = currentMap;
	if (!mapData.loadMapLayer(currentMap, 0x100, collisionLayer))
		return false;
	Common::copy(collisionLayer, collisionLayer + 0x100, resident.begin() + Data::kMapTileFlags);
	if (!mapData.loadMapLayer(currentMap, 0, visualLayer))
		return false;
	Common::copy(visualLayer, visualLayer + 0x100, resident.begin() + Data::kMapWalls);
	for (uint i = 0; i < ARRAYSIZE(kNeighborMapIndices); ++i) {
		if (!mapData.loadMapLayer(resident[Data::kAdjacentMapIds + kNeighborMapIndices[i]], 0, adjacentLayers[i]))
			return false;
		Common::copy(adjacentLayers[i], adjacentLayers[i] + 0x100, resident.begin() + kNeighborWallFields[i]);
	}
	return true;
}

bool PlayState::prepareInnReturn(byte previousMode) {
	byte *state = resident.data();
	state[Data::kReturnMapId] = mapId;
	state[Data::kPlayX] = x;
	state[Data::kPlayY] = y;
	state[Data::kPlayFacing] = facing;
	switch (facing) {
	case 'N':
		state[Data::kFacingWallMask] = 0xc0;
		state[Data::kFacingWallShift] = 6;
		break;
	case 'E':
		state[Data::kFacingWallMask] = 0x30;
		state[Data::kFacingWallShift] = 4;
		break;
	case 'S':
		state[Data::kFacingWallMask] = 0x0c;
		state[Data::kFacingWallShift] = 2;
		break;
	case 'W':
		state[Data::kFacingWallMask] = 0x03;
		state[Data::kFacingWallShift] = 0;
		break;
	default:
		return false;
	}
	state[Data::kCurrentMapId] = 0xff;
	state[Data::kPanelMode] = previousMode;
	state[Data::kLoadedMapId] = 0xff;
	state[Data::kMapType] = 7;
	return true;
}

void PlayState::refreshViewState() {
	x = resident[Data::kPlayX];
	y = resident[Data::kPlayY];
	facing = resident[Data::kPlayFacing];
	Maps::MapBoundaryResult boundary;
	if (Maps::refreshResidentBoundary(resident.data(),
			resident.size(), boundary) != Maps::kMapRefreshed)
		error("MM2: Map transition or invalid map position is not implemented");
	for (uint path = 0; path < 3; ++path)
		Common::copy(resident.begin() + Data::kLookaheadTiles + path * 4,
			resident.begin() + Data::kLookaheadTiles + (path + 1) * 4, lookahead[path]);
	eventTile = resident[Data::kCurrentCellFlags];
	if (!Maps::storeResidentLookahead(resident.data(), resident.size(),
			facing, lookahead, eventTile))
		error("MM2: Could not update resident lookahead state");
	int16 cartographers;
	if (!Data::countPartySecondarySkill(resident.data(),
			resident.size(), Data::kSkillCartographer, cartographers))
		error("MM2: Could not check the party's cartography skill");
	if (cartographers) {
		if (x > 16)
			error("MM2: Automap column %u is not implemented", x);
		const uint16 offset = (uint16)(Data::kVisitedMapTiles + resident[Data::kCurrentMapId] * 0x20 + y * 2);
		const uint16 visited = READ_LE_UINT16(&resident[offset]);
		const uint16 mask = READ_LE_UINT16(&resident[Data::kVisitedColumnMasks + x * 2]);
		WRITE_LE_UINT16(&resident[offset], visited | mask);
	}
	const bool dark = !resident[Data::kLightRemaining] &&
		(resident[Data::kMapSpellRestrictions] >= 0x80 || (eventTile & 0x20));
	resident[Data::kPlayViewDark] = dark ? 1 : 0;
	if (dark)
		WRITE_LE_UINT16(&resident[Data::kLastViewportSprite], 0xffff);
	else if (!resident[Data::kOutdoors] && !Maps::calculateVisibleSprites(facing, lookahead, visibleSprites))
		error("MM2: Invalid facing for visible sprites");
}

bool PlayState::restoreInnParty(Roster &roster) {
	Data::recountPartySlots(resident.data());
	if (!roster.readParty(resident))
		return false;
	resident[Data::kCheckTileEvent] = 1;
	resident[Data::kViewRefreshMode] = 0;
	resident[Data::kDirtyRegions] = 0;
	return true;
}

void PlayState::setTownEntry(uint town) {
	mapId = town;
	x = kTownEntryX[town];
	y = kTownEntryY[town];
	facing = kTownEntryFacing[town];
}

} // namespace MM2
} // namespace MM
