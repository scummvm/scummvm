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

// An object as the movement code sees it: a box, in cells
struct CellObject {
	uint16 id;
	uint8 type;
	uint8 origin[3];
	uint8 size[3];
	bool global;

	bool isFlat() const;
	uint8 endCell(int axis) const { return origin[axis] + size[axis]; }
	// Its extent in the original's coordinates, 64 per cell
	int16 start(int axis) const { return origin[axis] << 6; }
	int16 end(int axis) const { return endCell(axis) << 6; }
	int16 length(int axis) const { return size[axis] << 6; }
	// Whether coord is within its extent on axis, both ends included
	bool spans(int axis, int16 coord) const;
};

// The player movement of the ZX Spectrum and DOS releases, in the original's coordinates
class CellMovement {
public:
	CellMovement(bool dos);
	virtual ~CellMovement() {}

	// Clears what the last action recorded
	void startAction();
	// Moves position towards target (the feet, unless flying); true when position changed
	virtual bool move(int16 position[3], const int16 target[3]) = 0;
	// Whether an object that appeared covers the player, whose eyes are at position
	virtual bool crushes(const CellObject &obj, const int16 position[3]) const = 0;
	// An object became visible, to check against the player once it is in the current area
	void appeared(uint16 areaID, uint16 objectID);

	uint8 cellOf(int16 coord) const { return coord >> 6; }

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
	uint8 _fallCells;  // how far the last fall went
	int16 _target[3];  // where the last move ended
	bool _settle;      // objects appeared: they may crush the player, or push them away from their faces
	bool _drop;        // the player entered an area or an object vanished
	Common::Array<uint32> _appeared; // area and object IDs

protected:
	bool _dos; // the DOS release, whose code differs in a few details
};

// Dark Side ($A1E0, DOS 0x7162): the player crosses the grid one cell boundary at a time
class DarkCellMovement : public CellMovement {
public:
	DarkCellMovement(bool dos);

	bool move(int16 position[3], const int16 target[3]) override;
	bool crushes(const CellObject &obj, const int16 position[3]) const override;
	// Finds an object face on the boundaries of the player's cell selected by bits
	bool findFace(uint8 bits, uint16 *id);

	uint8 _cell[3];

private:
	uint8 nextCrossing(uint8 bits, const uint8 goal[3], const int16 position[3], const int16 delta[3],
					   int16 point[3]);
	void crossingPoint(int axis, uint8 bits, const int16 position[3], const int16 delta[3], int16 point[3]);
	int crossesFirst(int axis, uint8 bits, const uint8 goal[3], const int16 point[3]);
	bool leavesArea(uint8 crossing);
	int crossBoundary(uint8 crossing, int16 target[3]);
	int climbBoundary(uint8 crossing, bool blocked, int16 target[3]);
	bool fall(int16 target[3]);
	void pushOut(int16 target[3]);
	bool faceOnAxis(const CellObject &obj, int axis, uint8 bits);
	bool overlaps(const CellObject &obj, int axis, uint8 bits);
	bool atBoundary(const CellObject &obj, int axis, uint8 bits);

	uint16 _scratch; // where the scans that record nothing write
};

// Total Eclipse and Castle Master ($A1B2, DOS 0x8EAE): the box the move sweeps stops at the faces it meets
class EclipseCellMovement : public CellMovement {
public:
	EclipseCellMovement(bool facesInVolume, bool dos);

	bool move(int16 position[3], const int16 target[3]) override;
	bool crushes(const CellObject &obj, const int16 position[3]) const override;

	int _radius;
	bool _facesInVolume; // Total Eclipse 2 and the DOS release only stop at faces inside the swept volume
	bool _landsTooFar;   // Castle Master DOS: a fall too far still collides with what is below

private:
	bool decreases(int axis) const;
	bool increases(int axis) const;
	bool movesOn(int axis) const { return decreases(axis) || increases(axis); }
	bool startSweep();
	void followFloor();
	void stopAtFaces();
	void endSweep();
	bool inBounds(int16 x, int16 z) const;
	bool inVolume(const CellObject &obj, int axis) const;
	bool outsideVolume(int axis, int16 face) const;
	bool beforeStart(const CellObject &obj, int axis, int16 value) const;
	bool pastEnd(const CellObject &obj, int axis, int16 value) const;
	bool overTop(const CellObject &obj, int axis) const;
	int16 manhattan(const int16 point[3]) const;
	int16 proportional(int16 value, int axis, int along) const;
	bool correctAcross(const CellObject &obj, int axis);
	bool correctOnY(const CellObject &obj);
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
	uint8 _bits;     // directions, a negative and a positive bit per axis
	int16 _height;   // of the player when moving on the feet
	uint8 _shape;    // of the last correction: 1 for a solid object, 2 for a flat one
	bool _falling;
	int16 _belowDistance;
	int _below;      // index of the object below, if any
	uint16 _belowID;
	bool _visibleGlobal; // decides the collision flag after a climb
};

} // End of namespace Freescape

#endif // FREESCAPE_CELLMOVEMENT_H
