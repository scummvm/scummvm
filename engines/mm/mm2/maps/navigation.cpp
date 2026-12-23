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
#include "common/util.h"
#include "mm/mm2/data/characters.h"
#include "mm/mm2/data/resident.h"
#include "mm/mm2/game/time.h"
#include "mm/mm2/game/treasure.h"
#include "mm/mm2/maps/navigation.h"

namespace MM {
namespace MM2 {
namespace Maps {

static const uint16 kTerrainImageTables[] = {Data::kTerrainImageIds, 0x167c, 0x16ac, 0x1662, 0x1694, 0x16ac, 0x1694};
static const byte kMapTypes[] = {0, 3, 1, 6, 4, 5, 2};
static const byte kFirstMaps[] = {0, 5, 17, 33, 41, 45, 55};
static const byte kLastMaps[] = {4, 16, 32, 40, 44, 54, 59};

static const int8 kLookaheadOffsets[4][6] = {
	{0, 1, -1, 0, 1, 0}, {0, -1, 1, 0, -1, 0},
	{1, 0, 0, 1, 0, -1}, {-1, 0, 0, -1, 0, 1}
};

static const byte kLeftInnerSelectors[] = {17, 18, 19, 0};
static const byte kLeftOuterSelectors[] = {13, 14, 15, 16};
static const byte kRightInnerSelectors[] = {1, 2, 3, 4};
static const byte kRightOuterSelectors[] = {9, 10, 11, 12};
static const byte kCenterSelectors[] = {5, 6, 7, 8};
static const uint kNeighborWallFields[] = {
	Data::kNorthMapWalls, Data::kSouthMapWalls, Data::kEastMapWalls, Data::kWestMapWalls
};

void MovementServices::finishPartyTurn(byte *resident) {
	playMovementSound();
	refreshMapBoundary();
	resident[Data::kViewRefreshMode] = 1;
}

bool getResidentTerrainImage(const byte *resident, uint residentSize, byte code, byte &image) {
	if (!resident || residentSize <= Data::kMapType)
		return false;
	if (code >= 0x80) {
		image = 0x4b;
		return true;
	}
	const byte type = resident[Data::kMapType];
	if (type >= ARRAYSIZE(kTerrainImageTables))
		return false;
	const uint address = kTerrainImageTables[type] + (byte)(code - 1);
	if (address >= residentSize)
		return false;
	image = resident[address];
	return true;
}

MapBoundaryResult resolveMapBoundary(byte x, byte y, const byte neighbors[4]) {
	byte target = 0xff;
	if (x == 0x10)
		target = neighbors[1];
	else if (x == 0xff)
		target = neighbors[3];
	else if (y == 0x10)
		target = neighbors[0];
	else if (y == 0xff)
		target = neighbors[2];
	if (target == 0xff)
		return {false, target, x, y};
	return {true, target, (byte)(x & 0x0f), (byte)(y & 0x0f)};
}

int16 getMovementBlockReason(byte currentFlags, byte facingMask, byte facingShift,
		bool outdoor, const byte lookaheadTiles[2], const byte terrainClassTable[32], int16 skill11Count, int16 skill13Count,
		byte mapAttribute, byte waterWalk) {
	if (!(currentFlags & facingMask & 0x55))
		return -1;
	if (!outdoor) {
		const uint reason = (lookaheadTiles[0] >> (facingShift & 0x1f)) & 3;
		return reason == 3 ? 1 : reason;
	}
	for (int i = 1; i >= 0; --i) {
		const byte terrain = terrainClassTable[lookaheadTiles[i] & 0x1f];
		if (terrain == 1 || terrain == 3)
			return (terrain == 1 ? skill11Count : skill13Count) < 2 ? 5 : -1;
		if (terrain == 4 && mapAttribute == 10)
			return waterWalk ? -1 : 6;
	}
	return -1;
}

bool getResidentBlockReason(const byte *resident, uint residentSize, int16 &reason) {
	if (!resident || residentSize <= 0x59cb)
		return false;
	const byte flags = resident[Data::kCurrentCellFlags];
	const byte mask = resident[Data::kFacingWallMask];
	const bool outdoor = resident[Data::kOutdoors] != 0;
	int16 skill11 = 0, skill13 = 0;
	if ((flags & mask & 0x55) && outdoor) {
		byte skill = 0;
		for (int i = 1; i >= 0; --i) {
			const byte terrain = resident[Data::kTerrainSpriteClasses + (resident[Data::kLookaheadTiles + i] & 0x1f)];
			if (terrain == 1 || terrain == 3) {
				skill = terrain == 1 ? 0x0b : 0x0d;
				break;
			}
			if (terrain == 4 && resident[Data::kLoadedTerrainId] == 10)
				break;
		}
		if (skill) {
			const int16 partyCount = READ_LE_INT16(resident + Data::kPartyCount);
			if (partyCount > 8)
				return false;
			int16 count = 0;
			for (int i = 0; i < partyCount; ++i) {
				const uint slot = READ_LE_UINT16(resident + Data::kPartyRosterIndices + i * 2);
				const uint record = Data::kRoster + slot * Data::kCharacterRecordSize;
				if (slot >= 48 || record + Data::kCharacterRecordSize > residentSize)
					return false;
				if (resident[record + Data::kCondition] <= Data::kTerminalCondition) {
					const byte packed = resident[record + Data::kSecondarySkillsPacked];
					count += (packed & 15) == skill;
					count += (packed >> 4) == skill;
				}
			}
			if (skill == 0x0b)
				skill11 = count;
			else
				skill13 = count;
		}
	}
	reason = getMovementBlockReason(flags, mask, resident[Data::kFacingWallShift], outdoor, resident + Data::kLookaheadTiles,
		resident + Data::kTerrainSpriteClasses, skill11, skill13, resident[Data::kLoadedTerrainId], resident[Data::kWalkOnWater]);
	return true;
}

bool selectOutdoorTerrain(const byte *resident, uint residentSize, OutdoorTerrainSelection &selection) {
	if (!resident || residentSize <= Data::kMapTerrainKind)
		return false;
	byte kind = resident[Data::kMapTerrainKind] & 15;
	if (kind == resident[Data::kLoadedTerrainId]) {
		selection = {true, kind, READ_LE_UINT16(resident + Data::kOutdoorTerrainHandle) != 0 || READ_LE_UINT16(resident + 0x37c) != 0};
		return true;
	}
	const byte mapId = resident[Data::kCurrentMapId];
	if (mapId >= 0x29 && mapId <= 0x2c)
		kind = resident[Data::kOutdoorTerrainKinds + mapId - 0x29];
	uint resourceOffset = 0;
	switch (kind) {
	case 9:
		resourceOffset = 0x4f8;
		break;
	case 10:
		resourceOffset = 0x4fa;
		break;
	case 11:
		resourceOffset = 0x4fe;
		break;
	case 12:
		resourceOffset = 0x4fc;
		break;
	default:
		break;
	}
	selection = {false, kind, resourceOffset && READ_LE_UINT16(resident + resourceOffset) != 0};
	return true;
}

static bool movementFacing(byte facing, byte &mask, byte &shift, int8 &dx, int8 &dy) {
	switch (facing) {
	case 'N':
		mask = 0xc0;
		shift = 6;
		dx = 0;
		dy = 1;
		return true;
	case 'E':
		mask = 0x30;
		shift = 4;
		dx = 1;
		dy = 0;
		return true;
	case 'S':
		mask = 0x0c;
		shift = 2;
		dx = 0;
		dy = -1;
		return true;
	case 'W':
		mask = 0x03;
		shift = 0;
		dx = -1;
		dy = 0;
		return true;
	default:
		return false;
	}
}

byte getPlayMapType(byte mapId) {
	for (uint i = 0; i < ARRAYSIZE(kMapTypes); ++i) {
		if (mapId >= kFirstMaps[i] && mapId <= kLastMaps[i])
			return kMapTypes[i];
	}
	return 7;
}

bool MapTransitionServices::transitionPlayMap(byte mapId, byte x, byte y, byte *resident, uint residentSize) {
	if (!resident || residentSize <= Data::kMapEntryPosition)
		return false;
	const byte type = getPlayMapType(mapId);
	const bool outdoor = type == 3 || type == 4 || type == 6;
	const bool reloadResources = outdoor ? resident[Data::kOutdoors] != 1 : type != resident[Data::kMapType];
	uint32 result = 0;
	if (!performMapTransition(kTransitionPageZero, 0, result))
		return false;
	if (mapId != resident[Data::kCurrentMapId]) {
		resident[Data::kOutdoors] = outdoor ? 1 : 0;
		resident[Data::kCurrentMapId] = mapId;
		if (reloadResources) {
			if (!performMapTransition(kTransitionLoadingMessage, 0, result))
				return false;
			if (!performMapTransition(kTransitionFreeResources, 0, result))
				return false;
			if (!performMapTransition(kTransitionLoadResources, type, result))
				return false;
		}
		if (!performMapTransition(kTransitionLoadAttributes, 0, result))
			return false;
		if (outdoor) {
			if (!performMapTransition(kTransitionLoadOutdoorTerrain, 0, result))
				return false;
			WRITE_LE_UINT32(resident + Data::kOutdoorTerrainHandle, result);
			WRITE_LE_UINT16(resident + Data::kLastViewportSprite, 0xffff);
		}
		resident[Data::kMapType] = type;
		if (!performMapTransition(kTransitionLoadEvents, 0, result))
			return false;
		WRITE_LE_UINT16(resident + Data::kEventBlockEnd, 0xffff);
		if (!performMapTransition(kTransitionLoadMapData, 0, result))
			return false;
	}
	if (x == 0xff) {
		resident[Data::kPlayX] = resident[Data::kMapEntryPosition] & 0x0f;
		resident[Data::kPlayY] = resident[Data::kMapEntryPosition] >> 4;
	} else {
		resident[Data::kPlayX] = x;
		resident[Data::kPlayY] = y;
	}
	if (!performMapTransition(kTransitionPageOne, 0, result))
		return false;
	if (!performMapTransition(kTransitionClearScreen, 4, result))
		return false;
	if (!performMapTransition(kTransitionDrawFrame, 0, result))
		return false;
	if (!performMapTransition(kTransitionDrawStatus, 0, result))
		return false;
	if (!performMapTransition(kTransitionDrawParty, 0, result))
		return false;
	if (!performMapTransition(kTransitionUpdateLookahead, 0, result))
		return false;
	if (!performMapTransition(kTransitionDrawView, 0, result))
		return false;
	const MapTransitionAction panel = resident[Data::kPanelMode] == Data::kProtectionPanel ? kTransitionProtection : kTransitionOptions;
	if (!performMapTransition(panel, 0, result))
		return false;
	if (!performMapTransition(kTransitionCopyPage, 0, result))
		return false;
	resident[Data::kDirtyRegions] = 0;
	resident[Data::kCheckTileEvent] = 1;
	return performMapTransition(kTransitionPageOne, 0, result);
}

bool turnParty(uint16 key, byte *resident, uint residentSize, MovementServices &services) {
	if (!resident || residentSize <= Data::kFacingWallShift)
		return false;
	byte &facing = resident[Data::kPlayFacing];
	if (key == 0xf1) {
		switch (facing) {
		case 'N':
			facing = 'E';
			break;
		case 'E':
			facing = 'S';
			break;
		case 'S':
			facing = 'W';
			break;
		default:
			facing = 'N';
			break;
		}
	}
	if (key == 0xf0) {
		switch (facing) {
		case 'N':
			facing = 'W';
			break;
		case 'E':
			facing = 'N';
			break;
		case 'S':
			facing = 'E';
			break;
		default:
			facing = 'S';
			break;
		}
	}
	byte mask, shift;
	int8 dx, dy;
	if (movementFacing(facing, mask, shift, dx, dy)) {
		resident[Data::kFacingWallMask] = mask;
		resident[Data::kFacingWallShift] = shift;
	}
	services.finishPartyTurn(resident);
	return true;
}

bool moveParty(bool backward, byte *resident, uint residentSize, MovementServices &services) {
	if (!resident || residentSize <= 0x695f)
		return false;
	const byte originalFacing = resident[Data::kPlayFacing];
	byte mask, shift;
	int8 dx, dy;
	if (!movementFacing(originalFacing, mask, shift, dx, dy))
		return false;
	bool redrawEffects;
	if (backward) {
		Game::tickMovementEffects(resident, residentSize, redrawEffects);
		if (redrawEffects)
			services.redrawEffectPanel();
		switch (originalFacing) {
		case 'N':
			resident[Data::kPlayFacing] = 'S';
			break;
		case 'S':
			resident[Data::kPlayFacing] = 'N';
			break;
		case 'E':
			resident[Data::kPlayFacing] = 'W';
			break;
		case 'W':
			resident[Data::kPlayFacing] = 'E';
			break;
		}
		movementFacing(resident[Data::kPlayFacing], mask, shift, dx, dy);
		resident[Data::kFacingWallMask] = mask;
		resident[Data::kFacingWallShift] = shift;
		services.refreshMapBoundary();
	}
	const int16 blockReason = services.getBlockReason();
	if (backward) {
		resident[Data::kPlayFacing] = originalFacing;
		byte restoredMask, restoredShift;
		int8 unusedX, unusedY;
		movementFacing(originalFacing, restoredMask, restoredShift, unusedX, unusedY);
		resident[Data::kFacingWallMask] = restoredMask;
		resident[Data::kFacingWallShift] = restoredShift;
	}
	if (blockReason != -1) {
		if (!backward)
			services.showBlockedMessage(blockReason);
		return true;
	}
	if (!backward) {
		Game::tickMovementEffects(resident, residentSize, redrawEffects);
		if (redrawEffects)
			services.redrawEffectPanel();
	}
	resident[Data::kPlayX] += dx;
	resident[Data::kPlayY] += dy;
	if (backward)
		resident[Data::kViewRefreshMode] = 2;
	services.refreshMapBoundary();
	if (backward)
		--resident[Data::kViewRefreshMode];
	else
		resident[Data::kViewRefreshMode] = 1;
	WRITE_LE_UINT16(resident + 0x6050, 1);
	resident[Data::kEncounterSucceeded] = 0;
	Game::clearPendingTreasure(resident, residentSize);
	services.playMovementSound();
	return true;
}

static bool samplePlayLookahead(byte x, byte y, byte facing, const byte *current,
		const byte adjacent[4][256], byte lookahead[3][4]) {
	uint direction;
	switch (facing) {
	case 'N':
		direction = 0;
		break;
	case 'S':
		direction = 1;
		break;
	case 'E':
		direction = 2;
		break;
	case 'W':
		direction = 3;
		break;
	default:
		return false;
	}
	if (!current || !adjacent || !lookahead)
		return false;
	const int8 *step = kLookaheadOffsets[direction];
	for (uint path = 0; path < 3; ++path) {
		byte sampleX = x + (path ? step[path * 2] : 0);
		byte sampleY = y + (path ? step[path * 2 + 1] : 0);
		for (uint i = 0; i < 4; ++i) {
			const byte *map = current;
			if (sampleX >= 0x10 && sampleX <= 0x12)
				map = adjacent[2];
			else if (sampleX > 0xfc)
				map = adjacent[3];
			if (sampleY >= 0x10 && sampleY <= 0x12)
				map = adjacent[0];
			else if (sampleY > 0xfc)
				map = adjacent[1];
			lookahead[path][i] = map[(sampleY & 15) * 16 + (sampleX & 15)];
			sampleX += step[0];
			sampleY += step[1];
		}
	}
	return true;
}

bool updateLookahead(byte x, byte y, byte facing, const byte *current,
		const byte adjacent[4][256], const byte *events, byte lookahead[3][4], byte &eventTile) {
	if (!events || x >= 16 || y >= 16 || !samplePlayLookahead(x, y, facing, current, adjacent, lookahead))
		return false;
	eventTile = events[y * 16 + x];
	return true;
}

bool calculateVisibleSprites(byte facing, const byte lookahead[3][4], byte selectors[20]) {
	byte mask, shift;
	switch (facing) {
	case 'N':
		mask = 0xc0;
		shift = 6;
		break;
	case 'E':
		mask = 0x30;
		shift = 4;
		break;
	case 'S':
		mask = 0x0c;
		shift = 2;
		break;
	case 'W':
		mask = 0x03;
		shift = 0;
		break;
	default:
		return false;
	}
	if (!lookahead || !selectors)
		return false;
	Common::fill(selectors, selectors + 20, 0);
	const byte leftMask = mask == 0xc0 ? 3 : (byte)(mask << 2);
	const byte rightMask = mask == 3 ? 0xc0 : (byte)(mask >> 2);
	const byte leftShift = (shift + 2) & 7;
	const byte rightShift = shift ? shift - 2 : 6;
	for (uint depth = 0; depth < 4; ++depth) {
		const byte centerTile = lookahead[0][depth];
		const byte left = centerTile & leftMask;
		const byte right = centerTile & rightMask;
		if (left)
			selectors[kLeftInnerSelectors[depth]] = left >> leftShift;
		else
			selectors[kLeftOuterSelectors[depth]] = (lookahead[1][depth] & mask) >> shift;
		if (right)
			selectors[kRightInnerSelectors[depth]] = right >> rightShift;
		else
			selectors[kRightOuterSelectors[depth]] = (lookahead[2][depth] & mask) >> shift;
		if (centerTile & mask) {
			selectors[kCenterSelectors[depth]] = (centerTile & mask) >> shift;
			if (depth < 2) {
				if (!selectors[kLeftInnerSelectors[depth]] && !selectors[kLeftOuterSelectors[depth]])
					selectors[kLeftOuterSelectors[depth + 1]] = (lookahead[1][depth + 1] & mask) >> shift;
				if (!selectors[kRightInnerSelectors[depth]] && !selectors[kRightOuterSelectors[depth]])
					selectors[kRightOuterSelectors[depth + 1]] = (lookahead[2][depth + 1] & mask) >> shift;
			}
			break;
		}
	}
	for (uint depth = 0; depth < 2; ++depth) {
		if (selectors[kLeftInnerSelectors[depth]] && selectors[kLeftOuterSelectors[depth + 1]] == 3)
			selectors[kLeftOuterSelectors[depth + 1]] = 1;
		if (selectors[kRightInnerSelectors[depth]] && selectors[kRightOuterSelectors[depth + 1]] == 3)
			selectors[kRightOuterSelectors[depth + 1]] = 1;
	}
	return true;
}

bool storeResidentLookahead(byte *resident, uint residentSize, byte facing,
		const byte lookahead[3][4], byte eventTile) {
	if (!resident || !lookahead || residentSize < Data::kMapWalls)
		return false;
	byte mask, shift;
	int8 dx, dy;
	if (!movementFacing(facing, mask, shift, dx, dy))
		return false;
	resident[Data::kPlayFacing] = facing;
	resident[Data::kFacingWallMask] = mask;
	resident[Data::kFacingWallShift] = shift;
	resident[Data::kCurrentCellFlags] = eventTile;
	for (uint path = 0; path < 3; ++path)
		Common::copy(lookahead[path], lookahead[path] + 4, resident + Data::kLookaheadTiles + path * 4);
	return true;
}

bool storeResidentMap(byte *resident, uint residentSize, byte mapId, const byte *attributes,
		const byte *visual, const byte *events, const byte adjacent[4][256]) {
	if (!resident || !attributes || !visual || !events || !adjacent || residentSize < Data::kWestMapWalls + 256)
		return false;
	resident[Data::kLoadedMapId] = mapId;
	Common::copy(attributes, attributes + 0x40, resident + Data::kCurrentMapAttributes);
	Common::copy(visual, visual + 0x100, resident + Data::kMapWalls);
	Common::copy(events, events + 0x100, resident + Data::kMapTileFlags);
	for (uint i = 0; i < 4; ++i)
		Common::copy(adjacent[i], adjacent[i] + 0x100, resident + kNeighborWallFields[i]);
	return true;
}

MapRefreshResult prepareBoundaryMove(byte *resident, uint residentSize, MapBoundaryResult &boundary) {
	const MapRefreshResult result = refreshResidentBoundary(resident, residentSize, boundary);
	if (result == kMapTransitionRequired) {
		resident[Data::kPlayX] = boundary.x;
		resident[Data::kPlayY] = boundary.y;
	}
	return result;
}

MapRefreshResult refreshResidentBoundary(byte *resident, uint residentSize,
		MapBoundaryResult &boundary) {
	if (!resident || residentSize < Data::kWestMapWalls + 256)
		return kMapRefreshUnsupported;
	boundary = resolveMapBoundary(resident[Data::kPlayX], resident[Data::kPlayY], resident + Data::kAdjacentMapIds);
	if (boundary.transition)
		return kMapTransitionRequired;
	byte adjacent[4][256];
	for (uint i = 0; i < 4; ++i)
		Common::copy(resident + kNeighborWallFields[i], resident + kNeighborWallFields[i] + 256, adjacent[i]);
	byte lookahead[3][4];
	if (!samplePlayLookahead(resident[Data::kPlayX], resident[Data::kPlayY], resident[Data::kPlayFacing], resident + Data::kMapWalls,
			adjacent, lookahead))
		return kMapRefreshUnsupported;
	const uint16 eventAddress = (uint16)(Data::kMapTileFlags + (uint)resident[Data::kPlayY] * 16 + resident[Data::kPlayX]);
	if (eventAddress >= residentSize)
		return kMapRefreshUnsupported;
	resident[Data::kCurrentCellFlags] = resident[eventAddress];
	for (uint i = 0; i < 3; ++i)
		Common::copy(lookahead[i], lookahead[i] + 4, resident + Data::kLookaheadTiles + i * 4);
	return kMapRefreshed;
}

bool MapTransitionServices::finishPartyTravel(byte *resident, uint size, byte oldMap, byte oldX, byte oldY, MovementServices &movement) {
	const byte map = resident[Data::kCurrentMapId];
	const byte x = resident[Data::kPlayX], y = resident[Data::kPlayY];
	if (oldMap != map) {
		uint32 result = 0;
		if (!performMapTransition(kTransitionSavePage, 0, result))
			return false;
		resident[Data::kCurrentMapId] = 0xff;
		if (!transitionPlayMap(map, x, y, resident, size) || !performMapTransition(kTransitionRestorePage, 0, result))
			return false;
	} else if (oldX != x || oldY != y) {
		if (x == 0xff) {
			resident[Data::kPlayX] = resident[Data::kMapEntryPosition] & 15;
			resident[Data::kPlayY] = resident[Data::kMapEntryPosition] >> 4;
		}
		movement.refreshMapBoundary();
		resident[Data::kViewRefreshMode] = 1;
	} else {
		return true;
	}
	WRITE_LE_UINT16(resident + 0x6050, 1);
	resident[Data::kEncounterSucceeded] = 0;
	return true;
}

} // namespace Maps
} // namespace MM2
} // namespace MM
