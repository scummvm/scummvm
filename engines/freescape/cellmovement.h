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
	bool global;

	// Rectangles, lines and polygons
	bool isFlat() const;
};

// a * b / c, rounded like the original (signed 16x16 multiplication, 32/16 division)
int16 cellMulDiv(int16 a, int16 b, int16 c);

// Player movement of the ZX Spectrum releases, in the original units: objects lie on a grid of
// cells, 64 units wide
class CellMovement {
public:
	CellMovement();
	virtual ~CellMovement() {}

	// Clears what the last action recorded
	void startAction();
	// Moves from position towards target, both in the original units, and returns true
	// when position changed. Without flying, y is the height of the player's feet.
	virtual bool move(int16 position[3], const int16 target[3]) = 0;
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
	bool _drop;       // the player entered an area or an object vanished: Total Eclipse drops them
	Common::Array<uint32> _appeared; // area and object IDs
};

// Dark Side ($A1E0 and the routines it calls): the player crosses the grid one cell boundary
// at a time. Only the object faces on a boundary block, the player climbs and falls whole
// cells, and keeps a gap from the faces around them.
class DarkCellMovement : public CellMovement {
public:
	DarkCellMovement();

	bool move(int16 position[3], const int16 target[3]) override;
	// Finds an object face on the boundaries of the player's cell selected by bits
	bool findFace(uint8 bits, uint16 *id);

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

// Total Eclipse ($A1B2, the same routine as Castle Master's): the box the player sweeps from
// the position to the target is cut short at the faces of the objects it meets, keeping the
// player's radius from them. Moving on the feet, the player then drops onto the object below,
// or climbs onto a low one that stopped them.
class EclipseCellMovement : public CellMovement {
public:
	EclipseCellMovement(bool facesInVolume);

	bool move(int16 position[3], const int16 target[3]) override;

	int _radius;
	bool _facesInVolume; // Total Eclipse 2 only stops at the faces inside the volume the move sweeps

private:
	bool inBounds(int16 x, int16 z) const;
	bool outsideVolume(int axis, int16 face) const;
	int16 manhattan(const int16 point[3]) const;
	int16 proportional(int16 value, int axis, int along) const;
	bool correctOnX(const CellObject &obj);
	bool correctOnY(const CellObject &obj);
	void correctOnZ(const CellObject &obj);
	int16 heightOver(const CellObject &obj);
	void useIfCloser(const CellObject &obj);
	void findObjectBelow();
	bool climb();

	// The original's working coordinates, kept from one move to the next as in its memory
	int16 _position[3];
	int16 _desired[3];
	int16 _delta[3];
	int16 _volumeMax[3];
	int16 _volumeMin[3];
	int16 _corrected[3];      // where a collision stops the sweep
	int16 _correctedClimb[3]; // on top of the object of that collision
	int16 _correctedBack[3];  // away from its face
	int16 _end[3];            // the closest of the corrected positions so far
	int16 _climbTarget[3];
	int16 _endBack[3];
	int16 _fallFrom[3];
	uint8 _bits;     // directions, as in the Dark Side movement
	int16 _height;   // of the player, in units, when moving on the feet
	uint8 _shape;    // 1 for a solid object, 2 for a flat one, of the last correction
	bool _falling;
	int16 _belowDistance;
	int _below;      // index of the object below, if any
	uint16 _belowID;
	bool _visibleGlobal; // decides the collision flag after a climb
};

} // End of namespace Freescape

#endif // FREESCAPE_CELLMOVEMENT_H
