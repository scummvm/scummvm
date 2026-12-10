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

#ifndef MM_MM2_MAPS_NAVIGATION_H
#define MM_MM2_MAPS_NAVIGATION_H

#include "mm/mm2/data/resident.h"
#include "common/scummsys.h"

namespace MM {
namespace MM2 {
namespace Maps {

struct MapBoundaryResult {
	bool transition;
	byte mapId;
	byte x;
	byte y;
};

enum MapRefreshResult {
	kMapRefreshed,
	kMapTransitionRequired,
	kMapRefreshUnsupported
};

struct OutdoorTerrainSelection {
	bool reuse;
	byte kind;
	bool hasResource;
};

class MovementServices {
public:
	virtual ~MovementServices() {}
	virtual void refreshMapBoundary() = 0;
	virtual int16 getBlockReason() = 0;
	virtual void redrawEffectPanel() = 0;
	virtual void showBlockedMessage(int16 reason) = 0;
	virtual void playMovementSound() = 0;
	virtual void finishPartyTurn(byte *resident) {
		playMovementSound();
		refreshMapBoundary();
		resident[Data::kViewRefreshMode] = 1;
	}
};

enum MapTransitionAction {
	kTransitionPageZero, kTransitionLoadingMessage, kTransitionFreeResources,
	kTransitionLoadResources, kTransitionLoadAttributes, kTransitionLoadOutdoorTerrain,
	kTransitionLoadEvents, kTransitionLoadMapData, kTransitionPageOne,
	kTransitionClearScreen, kTransitionDrawFrame, kTransitionDrawStatus,
	kTransitionDrawParty, kTransitionUpdateLookahead, kTransitionDrawView,
	kTransitionDrawOutdoorPanel, kTransitionDrawIndoorPanel, kTransitionCopyPage,
	kTransitionSavePage, kTransitionRestorePage
};

class MapTransitionServices {
public:
	virtual ~MapTransitionServices() {}
	bool transitionPlayMap(byte mapId, byte x, byte y, byte *resident, uint residentSize);
	bool finishPartyTravel(byte *resident, uint size, byte oldMap, byte oldX, byte oldY, MovementServices &movement);
	virtual bool performMapTransition(MapTransitionAction action, uint16 argument, uint32 &result) = 0;
};

bool getResidentTerrainImage(const byte *resident, uint residentSize, byte code, byte &image);

MapBoundaryResult resolveMapBoundary(byte x, byte y, const byte neighbors[4]);

int16 getMovementBlockReason(byte currentFlags, byte facingMask, byte facingShift,
		bool outdoor, const byte lookaheadTiles[2], const byte terrainClassTable[32], int16 skill11Count, int16 skill13Count,
		byte mapAttribute, byte waterWalk);

bool getResidentBlockReason(const byte *resident, uint residentSize, int16 &reason);

bool selectOutdoorTerrain(const byte *resident, uint residentSize, OutdoorTerrainSelection &selection);

byte getPlayMapType(byte mapId);

bool turnParty(uint16 key, byte *resident, uint residentSize, MovementServices &services);

bool moveParty(bool backward, byte *resident, uint residentSize, MovementServices &services);

bool updateLookahead(byte x, byte y, byte facing, const byte *current,
		const byte adjacent[4][256], const byte *events, byte lookahead[3][4], byte &eventTile);

bool calculateVisibleSprites(byte facing, const byte lookahead[3][4], byte selectors[20]);

bool storeResidentLookahead(byte *resident, uint residentSize, byte facing,
		const byte lookahead[3][4], byte eventTile);

bool storeResidentMap(byte *resident, uint residentSize, byte mapId, const byte *attributes,
		const byte *visual, const byte *events, const byte adjacent[4][256]);

MapRefreshResult prepareBoundaryMove(byte *resident, uint residentSize, MapBoundaryResult &boundary);
MapRefreshResult refreshResidentBoundary(byte *resident, uint residentSize,
		MapBoundaryResult &boundary);

} // namespace Maps
} // namespace MM2
} // namespace MM

#endif
