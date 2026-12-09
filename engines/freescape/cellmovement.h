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

#ifndef FREESCAPE_CELLMOVEMENT_H
#define FREESCAPE_CELLMOVEMENT_H

#include "common/array.h"

namespace Freescape {

// An object as the movement code sees it: its box, in cells
struct CellObject {
	uint16 id;
	uint8 type;
	uint8 origin[3];
	uint8 size[3];
};

// Player movement of the ZX Spectrum releases (Dark Side: $A1E0 and the routines it calls).
// Objects lie on a grid of cells, 64 units wide in the original coordinates, and the player
// crosses it one cell boundary at a time: only the object faces on a boundary block, the
// player climbs and falls whole cells, and keeps a gap from the faces around them.
class CellMovement {
public:
	CellMovement();

	// Clears what the last action recorded
	void startAction();
	// Moves from position towards target, both in the original units, and returns true
	// when position changed. Without flying, y is the height of the player's feet.
	bool move(int16 position[3], const int16 target[3]);
	// Finds an object face on the boundaries of the player's cell selected by bits
	bool findFace(uint8 bits, uint16 *id);
	// An object became visible: checked against the player later, once it is in the current area
	void appeared(uint16 areaID, uint16 objectID);

	uint8 cellOf(int16 value) const { return (uint16)value >> 6; }

	Common::Array<CellObject> _objects; // area objects, then global ones, in the original order
	bool _flying;
	int _body;     // cells the player is tall
	int _maxClimb; // cells
	int _maxFall;  // cells

	uint16 _collided;  // object whose collision code runs after the action
	bool _blocked;     // a face stopped the player
	bool _climbed;
	bool _fell;
	bool _fellTooFar;
	int16 _target[3]; // where the last move ended; the original rises from it
	bool _settle;     // objects appeared: the player moves away from their faces
	Common::Array<uint32> _appeared; // area and object IDs
	uint8 _cell[3];

private:
	void crossingPoint(int axis, uint8 bits, const int16 position[3], const int16 delta[3], int16 point[3]);
	int crossesFirst(int axis, uint8 bits, const uint8 goal[3], const int16 point[3]);
	bool leavesArea(uint8 crossing);
	int crossBoundary(uint8 crossing, int16 target[3]);
	void pushOut(int16 target[3]);
	bool faceOnAxis(const CellObject &obj, int axis, uint8 bits);
	bool overlaps(const CellObject &obj, int axis, uint8 bits);

	uint16 _scratch; // where the scans that record nothing write
};

} // End of namespace Freescape

#endif // FREESCAPE_CELLMOVEMENT_H
