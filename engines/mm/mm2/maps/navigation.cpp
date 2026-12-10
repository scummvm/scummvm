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
#include "common/endian.h"
#include "common/util.h"
#include "mm/mm2/game/time.h"
#include "mm/mm2/game/treasure.h"
#include "mm/mm2/maps/navigation.h"

namespace MM {
namespace MM2 {
namespace Maps {

bool getResidentTerrainImage(const byte *resident, uint residentSize, byte code, byte &image) {
	if (!resident || residentSize <= 0x39c)
		return false;
	if (code >= 0x80) {
		image = 0x4b;
		return true;
	}
	static const uint16 offsets[] = {0x164c, 0x167c, 0x16ac, 0x1662, 0x1694, 0x16ac, 0x1694};
	const byte type = resident[0x39c];
	if (type >= ARRAYSIZE(offsets))
		return false;
	const uint address = offsets[type] + byte(code - 1);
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
	return {true, target, byte(x & 0x0f), byte(y & 0x0f)};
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
	const byte flags = resident[0x59c8];
	const byte mask = resident[0x59c6];
	const bool outdoor = resident[0x39d] != 0;
	int16 skill11 = 0, skill13 = 0;
	if ((flags & mask & 0x55) && outdoor) {
		byte skill = 0;
		for (int i = 1; i >= 0; --i) {
			const byte terrain = resident[0x52b2 + (resident[0x59ca + i] & 0x1f)];
			if (terrain == 1 || terrain == 3) {
				skill = terrain == 1 ? 0x0b : 0x0d;
				break;
			}
			if (terrain == 4 && resident[0x16da] == 10)
				break;
		}
		if (skill) {
			const int16 partyCount = int16(READ_LE_UINT16(resident + 0x426));
			if (partyCount > 8)
				return false;
			int16 count = 0;
			for (int i = 0; i < partyCount; ++i) {
				const uint slot = READ_LE_UINT16(resident + 0x416 + i * 2);
				const uint record = 0x7e20 + slot * 0x82;
				if (slot >= 48 || record + 0x82 > residentSize)
					return false;
				if (resident[record + 0x26] <= 0x80) {
					const byte packed = resident[record + 0x50];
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
	reason = getMovementBlockReason(flags, mask, resident[0x59c7], outdoor, resident + 0x59ca,
		resident + 0x52b2, skill11, skill13, resident[0x16da], resident[0x3d9]);
	return true;
}

bool selectOutdoorTerrain(const byte *resident, uint residentSize, OutdoorTerrainSelection &selection) {
	if (!resident || residentSize <= 0x598a)
		return false;
	byte kind = resident[0x598a] & 15;
	if (kind == resident[0x16da]) {
		selection = {true, kind, READ_LE_UINT16(resident + 0x37a) != 0 || READ_LE_UINT16(resident + 0x37c) != 0};
		return true;
	}
	const byte mapId = resident[0x392];
	if (mapId >= 0x29 && mapId <= 0x2c)
		kind = resident[0x16dc + mapId - 0x29];
	uint resourceOffset = 0;
	switch (kind) {
	case 9: resourceOffset = 0x4f8; break;
	case 10: resourceOffset = 0x4fa; break;
	case 11: resourceOffset = 0x4fe; break;
	case 12: resourceOffset = 0x4fc; break;
	default: break;
	}
	selection = {false, kind, resourceOffset && READ_LE_UINT16(resident + resourceOffset) != 0};
	return true;
}

static bool movementFacing(byte facing, byte &mask, byte &shift, int8 &dx, int8 &dy) {
	switch (facing) {
	case 'N': mask = 0xc0; shift = 6; dx = 0; dy = 1; return true;
	case 'E': mask = 0x30; shift = 4; dx = 1; dy = 0; return true;
	case 'S': mask = 0x0c; shift = 2; dx = 0; dy = -1; return true;
	case 'W': mask = 0x03; shift = 0; dx = -1; dy = 0; return true;
	default: return false;
	}
}

byte getPlayMapType(byte mapId) {
	static const byte types[] = {0, 3, 1, 6, 4, 5, 2};
	static const byte first[] = {0, 5, 17, 33, 41, 45, 55};
	static const byte last[] = {4, 16, 32, 40, 44, 54, 59};
	for (uint i = 0; i < ARRAYSIZE(types); ++i) {
		if (mapId >= first[i] && mapId <= last[i])
			return types[i];
	}
	return 7;
}

bool MapTransitionServices::transitionPlayMap(byte mapId, byte x, byte y, byte *resident, uint residentSize) {
	if (!resident || residentSize <= 0x5994)
		return false;
	const byte type = getPlayMapType(mapId);
	const bool outdoor = type == 3 || type == 4 || type == 6;
	const bool reloadResources = outdoor ? resident[0x39d] != 1 : type != resident[0x39c];
	uint32 result = 0;
	if (!performMapTransition(kTransitionPageZero, 0, result))
		return false;
	if (mapId != resident[0x392]) {
		resident[0x39d] = outdoor ? 1 : 0;
		resident[0x392] = mapId;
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
			WRITE_LE_UINT32(resident + 0x37a, result);
			WRITE_LE_UINT16(resident + 0x3a0, 0xffff);
		}
		resident[0x39c] = type;
		if (!performMapTransition(kTransitionLoadEvents, 0, result))
			return false;
		WRITE_LE_UINT16(resident + 0x42c, 0xffff);
		if (!performMapTransition(kTransitionLoadMapData, 0, result))
			return false;
	}
	if (x == 0xff) {
		resident[0x393] = resident[0x5994] & 0x0f;
		resident[0x394] = resident[0x5994] >> 4;
	} else {
		resident[0x393] = x;
		resident[0x394] = y;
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
	const MapTransitionAction panel = resident[0x3ce] == 1 ? kTransitionDrawOutdoorPanel : kTransitionDrawIndoorPanel;
	if (!performMapTransition(panel, 0, result))
		return false;
	if (!performMapTransition(kTransitionCopyPage, 0, result))
		return false;
	resident[0x430] = 0;
	resident[0x42e] = 1;
	return performMapTransition(kTransitionPageOne, 0, result);
}

bool turnParty(uint16 key, byte *resident, uint residentSize, MovementServices &services) {
	if (!resident || residentSize <= 0x59c7)
		return false;
	byte &facing = resident[0x3cf];
	if (key == 0xf1) {
		switch (facing) {
		case 'N': facing = 'E'; break;
		case 'E': facing = 'S'; break;
		case 'S': facing = 'W'; break;
		default: facing = 'N'; break;
		}
	}
	if (key == 0xf0) {
		switch (facing) {
		case 'N': facing = 'W'; break;
		case 'E': facing = 'N'; break;
		case 'S': facing = 'E'; break;
		default: facing = 'S'; break;
		}
	}
	byte mask, shift;
	int8 dx, dy;
	if (movementFacing(facing, mask, shift, dx, dy)) {
		resident[0x59c6] = mask;
		resident[0x59c7] = shift;
	}
	services.finishPartyTurn(resident);
	return true;
}

bool moveParty(bool backward, byte *resident, uint residentSize, MovementServices &services) {
	if (!resident || residentSize <= 0x695f)
		return false;
	const byte originalFacing = resident[0x3cf];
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
		case 'N': resident[0x3cf] = 'S'; break;
		case 'S': resident[0x3cf] = 'N'; break;
		case 'E': resident[0x3cf] = 'W'; break;
		case 'W': resident[0x3cf] = 'E'; break;
		}
		movementFacing(resident[0x3cf], mask, shift, dx, dy);
		resident[0x59c6] = mask;
		resident[0x59c7] = shift;
		services.refreshMapBoundary();
	}
	const int16 blockReason = services.getBlockReason();
	if (backward) {
		resident[0x3cf] = originalFacing;
		byte restoredMask, restoredShift;
		int8 unusedX, unusedY;
		movementFacing(originalFacing, restoredMask, restoredShift, unusedX, unusedY);
		resident[0x59c6] = restoredMask;
		resident[0x59c7] = restoredShift;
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
	resident[0x393] += dx;
	resident[0x394] += dy;
	if (backward)
		resident[0x39b] = 2;
	services.refreshMapBoundary();
	if (backward)
		--resident[0x39b];
	else
		resident[0x39b] = 1;
	WRITE_LE_UINT16(resident + 0x6050, 1);
	resident[0x509] = 0;
	Game::clearPendingTreasure(resident, residentSize);
	services.playMovementSound();
	return true;
}

static bool samplePlayLookahead(byte x, byte y, byte facing, const byte *current,
		const byte adjacent[4][256], byte lookahead[3][4]) {
	static const int8 offsets[4][6] = {
		{0, 1, -1, 0, 1, 0}, {0, -1, 1, 0, -1, 0},
		{1, 0, 0, 1, 0, -1}, {-1, 0, 0, -1, 0, 1}
	};
	uint direction;
	switch (facing) {
	case 'N': direction = 0; break;
	case 'S': direction = 1; break;
	case 'E': direction = 2; break;
	case 'W': direction = 3; break;
	default: return false;
	}
	if (!current || !adjacent || !lookahead)
		return false;
	const int8 *step = offsets[direction];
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
	case 'N': mask = 0xc0; shift = 6; break;
	case 'E': mask = 0x30; shift = 4; break;
	case 'S': mask = 0x0c; shift = 2; break;
	case 'W': mask = 0x03; shift = 0; break;
	default: return false;
	}
	if (!lookahead || !selectors)
		return false;
	Common::fill(selectors, selectors + 20, 0);
	const byte leftMask = mask == 0xc0 ? 3 : byte(mask << 2);
	const byte rightMask = mask == 3 ? 0xc0 : byte(mask >> 2);
	const byte leftShift = (shift + 2) & 7;
	const byte rightShift = shift ? shift - 2 : 6;
	static const byte leftInner[] = {17, 18, 19, 0};
	static const byte leftOuter[] = {13, 14, 15, 16};
	static const byte rightInner[] = {1, 2, 3, 4};
	static const byte rightOuter[] = {9, 10, 11, 12};
	static const byte center[] = {5, 6, 7, 8};
	for (uint depth = 0; depth < 4; ++depth) {
		const byte centerTile = lookahead[0][depth];
		const byte left = centerTile & leftMask;
		const byte right = centerTile & rightMask;
		if (left)
			selectors[leftInner[depth]] = left >> leftShift;
		else
			selectors[leftOuter[depth]] = (lookahead[1][depth] & mask) >> shift;
		if (right)
			selectors[rightInner[depth]] = right >> rightShift;
		else
			selectors[rightOuter[depth]] = (lookahead[2][depth] & mask) >> shift;
		if (centerTile & mask) {
			selectors[center[depth]] = (centerTile & mask) >> shift;
			if (depth < 2) {
				if (!selectors[leftInner[depth]] && !selectors[leftOuter[depth]])
					selectors[leftOuter[depth + 1]] = (lookahead[1][depth + 1] & mask) >> shift;
				if (!selectors[rightInner[depth]] && !selectors[rightOuter[depth]])
					selectors[rightOuter[depth + 1]] = (lookahead[2][depth + 1] & mask) >> shift;
			}
			break;
		}
	}
	for (uint depth = 0; depth < 2; ++depth) {
		if (selectors[leftInner[depth]] && selectors[leftOuter[depth + 1]] == 3)
			selectors[leftOuter[depth + 1]] = 1;
		if (selectors[rightInner[depth]] && selectors[rightOuter[depth + 1]] == 3)
			selectors[rightOuter[depth + 1]] = 1;
	}
	return true;
}

bool storeResidentLookahead(byte *resident, uint residentSize, byte facing,
		const byte lookahead[3][4], byte eventTile) {
	if (!resident || !lookahead || residentSize < 0x59d6)
		return false;
	byte mask, shift;
	int8 dx, dy;
	if (!movementFacing(facing, mask, shift, dx, dy))
		return false;
	resident[0x3cf] = facing;
	resident[0x59c6] = mask;
	resident[0x59c7] = shift;
	resident[0x59c8] = eventTile;
	for (uint path = 0; path < 3; ++path)
		Common::copy(lookahead[path], lookahead[path] + 4, resident + 0x59ca + path * 4);
	return true;
}

bool storeResidentMap(byte *resident, uint residentSize, byte mapId, const byte *attributes,
		const byte *visual, const byte *events, const byte adjacent[4][256]) {
	static const uint offsets[] = {0x5bd6, 0x5cd6, 0x5dd8, 0x5ed8};
	if (!resident || !attributes || !visual || !events || !adjacent || residentSize < 0x5fd8)
		return false;
	resident[0x399] = mapId;
	Common::copy(attributes, attributes + 0x40, resident + 0x5986);
	Common::copy(visual, visual + 0x100, resident + 0x59d6);
	Common::copy(events, events + 0x100, resident + 0x5ad6);
	for (uint i = 0; i < 4; ++i)
		Common::copy(adjacent[i], adjacent[i] + 0x100, resident + offsets[i]);
	return true;
}

MapRefreshResult refreshResidentBoundary(byte *resident, uint residentSize,
		MapBoundaryResult &boundary) {
	if (!resident || residentSize < 0x5fd8)
		return kMapRefreshUnsupported;
	boundary = resolveMapBoundary(resident[0x393], resident[0x394], resident + 0x598b);
	if (boundary.transition)
		return kMapTransitionRequired;
	byte adjacent[4][256];
	static const uint offsets[] = {0x5bd6, 0x5cd6, 0x5dd8, 0x5ed8};
	for (uint i = 0; i < 4; ++i)
		Common::copy(resident + offsets[i], resident + offsets[i] + 256, adjacent[i]);
	byte lookahead[3][4];
	if (!samplePlayLookahead(resident[0x393], resident[0x394], resident[0x3cf], resident + 0x59d6,
			adjacent, lookahead))
		return kMapRefreshUnsupported;
	const uint16 eventAddress = uint16(0x5ad6 + uint(resident[0x394]) * 16 + resident[0x393]);
	if (eventAddress >= residentSize)
		return kMapRefreshUnsupported;
	resident[0x59c8] = resident[eventAddress];
	for (uint i = 0; i < 3; ++i)
		Common::copy(lookahead[i], lookahead[i] + 4, resident + 0x59ca + i * 4);
	return kMapRefreshed;
}

} // namespace Maps
} // namespace MM2
} // namespace MM
