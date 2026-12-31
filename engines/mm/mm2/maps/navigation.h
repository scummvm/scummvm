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

#ifndef MM_MM2_MAPS_NAVIGATION_H
#define MM_MM2_MAPS_NAVIGATION_H

#include "common/scummsys.h"
#include "mm/mm2/data/resident.h"

namespace MM {
namespace MM2 {
namespace Maps {

/**
 * Destination of a move that may cross a map edge.
 */
struct MapBoundaryResult {
	bool transition; ///< The move crosses onto a different map layer.
	byte mapId;      ///< Destination map number.
	byte x;          ///< Destination column on the 16 by 16 map.
	byte y;          ///< Destination row on that map.
};

/**
 * Result of checking the party position after movement.
 */
enum MapRefreshResult {
	kMapRefreshed,          ///< The current map can be used.
	kMapTransitionRequired, ///< Load the destination before drawing.
	kMapRefreshUnsupported  ///< The resident state cannot supply a valid view.
};

/**
 * Terrain chosen for the outdoor view after checking the loaded terrain and map overrides.
 */
struct OutdoorTerrainSelection {
	bool reuse;       ///< The requested terrain matches the loaded terrain ID.
	byte kind;        ///< Terrain identifier used to select the graphics.
	bool hasResource; ///< A terrain resource is available for this selection.
};

/**
 * Effects requested by the movement rules when the party turns, moves or hits an obstacle.
 */
class MovementServices {
public:
	/**
	 * Allow the play session to release movement services through the interface.
	 */
	virtual ~MovementServices() {}

	/**
	 * Play the movement sound, refresh the map boundary and mark the first-person view for redraw.
	 */
	virtual void finishPartyTurn(byte *resident);

	/**
	 * Return the obstacle message index for the facing direction, or -1 for a clear path.
	 */
	virtual int16 getBlockReason() = 0;

	/**
	 * Request the walking effect using the party's movement sound setting.
	 */
	virtual void playMovementSound() = 0;

	/**
	 * Refresh the panel showing the party's active protections.
	 */
	virtual void redrawEffectPanel() = 0;

	/**
	 * Update the sight lines or initiate a transition if the party crossed a map edge.
	 */
	virtual void refreshMapBoundary() = 0;

	/**
	 * Present the obstruction identified by the movement check and play the blocked movement effect.
	 */
	virtual void showBlockedMessage(int16 reason) = 0;
};

/**
 * Operations requested by the travel rules in display and loading order.
 */
enum MapTransitionAction {
	kTransitionPageZero,           ///< Select page zero.
	kTransitionLoadingMessage,     ///< Show the loading message.
	kTransitionFreeResources,      ///< Release the old scene graphics.
	kTransitionLoadResources,      ///< Load graphics for the new scene type.
	kTransitionLoadAttributes,     ///< Read the map attributes.
	kTransitionLoadOutdoorTerrain, ///< Select the outdoor terrain set.
	kTransitionLoadEvents,         ///< Activate the destination event block.
	kTransitionLoadMapData,        ///< Read wall and tile layers.
	kTransitionPageOne,            ///< Select page one.
	kTransitionClearScreen,        ///< Clear the destination page.
	kTransitionDrawFrame,          ///< Draw the play border.
	kTransitionDrawStatus,         ///< Redraw status information.
	kTransitionDrawParty,          ///< Refresh the party list.
	kTransitionUpdateLookahead,    ///< Recompute the cells ahead.
	kTransitionDrawView,           ///< Render the first-person scene.
	kTransitionProtection,         ///< Show active protections.
	kTransitionOptions,            ///< Show play options.
	kTransitionCopyPage,           ///< Copy the completed page.
	kTransitionSavePage,           ///< Remember the page before travel.
	kTransitionRestorePage         ///< Restore the previous page after travel.
};

/**
 * Coordinates changes of map with the resource loader and the play view.
 */
class MapTransitionServices {
public:
	/**
	 * Permit a session-specific transition provider to be destroyed through this interface.
	 */
	virtual ~MapTransitionServices() {}

	/**
	 * Compare the previous map and cell with the resident destination. Reload a changed map or
	 * refresh a local move and clear the encounter victory flag after travel. Return false if a
	 * transition step fails.
	 */
	bool finishPartyTravel(byte *resident, uint size, byte oldMap, byte oldX, byte oldY, MovementServices &movement);

	/**
	 * Execute one travel operation with its action-specific argument. Return false on failure and
	 * use result for outputs such as the outdoor terrain handle.
	 */
	virtual bool performMapTransition(MapTransitionAction action, uint16 argument, uint32 &result) = 0;

	/**
	 * Load changed map resources and rebuild the scene at the requested cell. X equal to 0xff
	 * selects both default entry coordinates. On success request a tile event check.
	 */
	bool transitionPlayMap(byte mapId, byte x, byte y, byte *resident, uint residentSize);
};

/**
 * Look up a terrain image using the map type and one-based code. Codes with the high bit set
 * select image 0x4b. Reject unavailable table entries.
 */
bool getResidentTerrainImage(const byte *resident, uint residentSize, byte code, byte &image);

/**
 * Resolve a one-cell crossing against neighbors in north, east, south, west order. Wrap
 * coordinates only when a destination exists.
 */
MapBoundaryResult resolveMapBoundary(byte x, byte y, const byte neighbors[4]);

/**
 * Return -1 for passage or a blocked message index. Outdoors test Mountaineer and Pathfinder
 * counts or water walking; indoors inspect the facing wall.
 */
int16 getMovementBlockReason(byte currentFlags, byte facingMask, byte facingShift,
		bool outdoor, const byte lookaheadTiles[2], const byte terrainClassTable[32], int16 skill11Count, int16 skill13Count,
		byte mapAttribute, byte waterWalk);

/**
 * Derive movement inputs from the resident map and party. Return false on invalid data;
 * otherwise reason is -1 or an obstacle index.
 */
bool getResidentBlockReason(const byte *resident, uint residentSize, int16 &reason);

/**
 * Choose a terrain set from the map attributes, reusing an existing set when possible.
 */
bool selectOutdoorTerrain(const byte *resident, uint residentSize, OutdoorTerrainSelection &selection);

/**
 * Classify a map ID by its configured range, returning type 7 outside those ranges.
 */
byte getPlayMapType(byte mapId);

/**
 * Apply a turn key and notify the movement services of the change.
 */
bool turnParty(uint16 key, byte *resident, uint residentSize, MovementServices &services);

/**
 * Attempt a forward or backward step. Blocked movement is reported through the supplied services.
 */
bool moveParty(bool backward, byte *resident, uint residentSize, MovementServices &services);

/**
 * Read the cells ahead of the party, crossing into neighboring wall layers at the map edges.
 */
bool updateLookahead(byte x, byte y, byte facing, const byte *current,
		const byte adjacent[4][256], const byte *events, byte lookahead[3][4], byte &eventTile);

/**
 * Translate the three sight lines into twenty indoor drawing selectors for the current facing.
 */
bool calculateVisibleSprites(byte facing, const byte lookahead[3][4], byte selectors[20]);

/**
 * Store the facing mask and shift, current cell flags and three four-tile sight lines. Reject
 * an unknown direction or insufficient space.
 */
bool storeResidentLookahead(byte *resident, uint residentSize, byte facing,
		const byte lookahead[3][4], byte eventTile);

/**
 * Install the map ID, attributes, wall and event layers and four neighboring wall layers in
 * resident memory. Reject missing inputs or a short buffer.
 */
bool storeResidentMap(byte *resident, uint residentSize, byte mapId, const byte *attributes,
		const byte *visual, const byte *events, const byte adjacent[4][256]);

/**
 * Determine whether the new coordinates require loading a neighbor or refreshing the current scene.
 */
MapRefreshResult prepareBoundaryMove(byte *resident, uint residentSize, MapBoundaryResult &boundary);

/**
 * Report a required crossing in boundary without moving the party. Otherwise update the sight
 * lines and tile flags or report unsupported data.
 */
MapRefreshResult refreshResidentBoundary(byte *resident, uint residentSize,
		MapBoundaryResult &boundary);

} // namespace Maps
} // namespace MM2
} // namespace MM

#endif
