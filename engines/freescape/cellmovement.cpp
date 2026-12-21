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

#include "common/util.h"

#include "freescape/cellmovement.h"
#include "freescape/objects/object.h"

namespace Freescape {

// Dark Side's directions: a bit for moving on each axis, and one for moving towards positive
const uint8 kCellMoveBits[3] = {0x02, 0x08, 0x20};
const uint8 kCellPositiveBits[3] = {0x01, 0x04, 0x10};
// The player keeps this far from the faces around them, further in the DOS release
const int kCellGap = 10;
const int kCellGapDOS = 15;

// Total Eclipse's directions: a bit for each sign of each axis
const uint8 kEclipseNegativeBits[3] = {0x01, 0x04, 0x10};
const uint8 kEclipsePositiveBits[3] = {0x02, 0x08, 0x20};
// The area the player keeps to, on x and z
const int16 kEclipseAreaLimit = 127 * 64;

// The original compares bytes and words by the sign of their difference, which wraps
int8 cellDifference(uint8 a, uint8 b) {
	return a - b;
}

int16 coordDifference(int16 a, int16 b) {
	return a - b;
}

// a * b / c as the original rounds it, halves up on the magnitudes
int16 cellMulDiv(int16 a, int16 b, int16 c) {
	int32 dividend = ABS(a * b);
	int32 divisor = ABS<int32>(c);
	if (!dividend || !divisor)
		return 0;
	int32 quotient = dividend / divisor;
	if (dividend % divisor >= divisor / 2)
		quotient++;
	return (a * b < 0) != (c < 0) ? -quotient : quotient;
}

bool CellObject::isFlat() const {
	return type == kRectangleType || type >= kLineType;
}

bool CellObject::spans(int axis, int16 coord) const {
	return coordDifference(coord, start(axis)) >= 0 && coordDifference(start(axis) + length(axis), coord) >= 0;
}

CellMovement::CellMovement(bool dos) : _dos(dos) {
	_flying = false;
	_body = 1;
	_maxClimb = 1;
	_maxFall = 2;
	_fallCells = 0;
	for (int axis = 0; axis < 3; axis++)
		_target[axis] = 0;
	_settle = false;
	_drop = false;
	startAction();
}

void CellMovement::appeared(uint16 areaID, uint16 objectID) {
	uint32 key = areaID << 16 | objectID;
	_settle = true;
	for (uint i = 0; i < _appeared.size(); i++)
		if (_appeared[i] == key)
			return;
	_appeared.push_back(key);
}

void CellMovement::startAction() {
	_collided = 0;
	_blocked = false;
	_climbed = false;
	_fell = false;
	_fellTooFar = false;
}

DarkCellMovement::DarkCellMovement(bool dos) : CellMovement(dos) {
	for (int axis = 0; axis < 3; axis++)
		_cell[axis] = 0;
	_scratch = 0;
}

// Whether the object begins right past the boundary of the player's cell that bits cross on axis
bool DarkCellMovement::atBoundary(const CellObject &obj, int axis, uint8 bits) {
	if (bits & kCellPositiveBits[axis])
		return cellDifference(obj.origin[axis], _cell[axis]) == 1;
	return obj.endCell(axis) == _cell[axis];
}

// Whether the player's cell is within the object on axis, or next to it at a boundary they cross
bool DarkCellMovement::overlaps(const CellObject &obj, int axis, uint8 bits) {
	if (cellDifference(_cell[axis], obj.origin[axis]) >= 0 && cellDifference(obj.endCell(axis), _cell[axis]) > 0)
		return true;
	return (bits & kCellMoveBits[axis]) && atBoundary(obj, axis, bits);
}

bool DarkCellMovement::faceOnAxis(const CellObject &obj, int axis, uint8 bits) {
	if (!(bits & kCellMoveBits[axis]) || !atBoundary(obj, axis, bits))
		return false;
	for (int other = 0; other < 3; other++)
		if (other != axis && !overlaps(obj, other, bits))
			return false;
	return true;
}

bool DarkCellMovement::findFace(uint8 bits, uint16 *id) {
	uint16 found = 0;
	for (uint i = 0; i < _objects.size(); i++) {
		const CellObject &obj = _objects[i];
		if (!faceOnAxis(obj, 0, bits) && !faceOnAxis(obj, 1, bits) && !faceOnAxis(obj, 2, bits))
			continue;
		// A flat object ends the search; of the solid ones, the last found is reported.
		// The DOS release counts lines as solid.
		if (obj.isFlat() && !(_dos && obj.type == kLineType)) {
			*id = obj.id;
			return true;
		}
		found = obj.id;
	}
	if (!found)
		return false;
	*id = found;
	return true;
}

// The point where the path crosses the next boundary on axis
void DarkCellMovement::crossingPoint(int axis, uint8 bits, const int16 position[3], const int16 delta[3],
									 int16 point[3]) {
	uint8 boundary = _cell[axis] + ((bits & kCellPositiveBits[axis]) ? 1 : 0);
	point[axis] = boundary << 6;
	int16 distance = point[axis] - position[axis];
	for (int other = 0; other < 3; other++) {
		if (other == axis)
			continue;
		// The DOS release truncates the division
		if (_dos)
			point[other] = position[other] + distance * delta[other] / delta[axis];
		else
			point[other] = position[other] + cellMulDiv(distance, delta[other], delta[axis]);
	}
}

// Whether the path crosses a boundary of axis before point (-1), at it (1) or after it (0)
int DarkCellMovement::crossesFirst(int axis, uint8 bits, const uint8 goal[3], const int16 point[3]) {
	if (!(bits & kCellMoveBits[axis]) || _cell[axis] == goal[axis])
		return 0;
	uint8 cell = cellOf(point[axis]);
	bool onBoundary = (point[axis] & 63) == 0;
	if (bits & kCellPositiveBits[axis]) {
		uint8 ahead = _cell[axis] - cell;
		if (ahead == 0)
			return 0;
		return (ahead == 0xFF && onBoundary) ? 1 : -1;
	}
	if (cell != _cell[axis])
		return -1;
	return onBoundary ? 1 : 0;
}

// The boundaries the path crosses next: on x, unless those on z or y come first, then on z, then on y
uint8 DarkCellMovement::nextCrossing(uint8 bits, const uint8 goal[3], const int16 position[3], const int16 delta[3],
									 int16 point[3]) {
	const uint8 xBits = bits & 0x03, yBits = bits & 0x0C, zBits = bits & 0x30;
	if (xBits && _cell[0] != goal[0]) {
		crossingPoint(0, bits, position, delta, point);
		int z = crossesFirst(2, bits, goal, point);
		int y = z < 0 ? -1 : crossesFirst(1, bits, goal, point);
		if (y >= 0)
			return xBits | (z > 0 ? zBits : 0) | (y > 0 ? yBits : 0);
	}
	if (zBits && _cell[2] != goal[2]) {
		crossingPoint(2, bits, position, delta, point);
		int y = crossesFirst(1, bits, goal, point);
		if (y >= 0)
			return zBits | (y > 0 ? yBits : 0);
	}
	crossingPoint(1, bits, position, delta, point);
	return yBits;
}

bool DarkCellMovement::leavesArea(uint8 crossing) {
	const uint8 lastCell[3] = {126, 62, 126};
	for (int axis = 0; axis < 3; axis++) {
		if (!(crossing & kCellMoveBits[axis]))
			continue;
		if (_cell[axis] == ((crossing & kCellPositiveBits[axis]) ? lastCell[axis] : 0))
			return true;
	}
	return false;
}

// Looks up from the feet for as many free cells as the player is tall: 1 when blocked, 2 after a climb
int DarkCellMovement::climbBoundary(uint8 crossing, bool blocked, int16 target[3]) {
	int free = blocked ? 0 : 1;
	int climb = blocked ? 1 : 0;
	int level = 1;
	uint8 feet = _cell[1];
	while (free != _body) {
		// The DOS release looks for the ceiling with the wrong bits, and never finds it
		if (climb > _maxClimb || _cell[1] == 62 || (!_dos && findFace(kCellMoveBits[1] | kCellPositiveBits[1], &_scratch))) {
			_cell[1] = feet;
			_blocked = true;
			return 1;
		}
		level++;
		_cell[1]++;
		if (findFace(crossing, &_collided)) {
			free = 0;
			climb = level;
		} else
			free++;
	}
	level -= _body;
	_cell[1] = feet + level;
	if (!level)
		return 0;
	target[1] += level << 6;
	_climbed = true;
	return 2;
}

// Lowers the feet onto the face below: true after a fall
bool DarkCellMovement::fall(int16 target[3]) {
	int cells = 0;
	while (!findFace(kCellMoveBits[1], &_collided)) {
		cells++;
		if (--_cell[1] == 0)
			break;
	}
	if (!cells)
		return false;
	target[1] -= cells << 6;
	_fell = true;
	if (cells > _maxFall)
		_fellTooFar = true;
	return true;
}

// Crosses the boundaries in crossing: 0 when crossed, 1 when blocked, 2 after a climb or a fall
int DarkCellMovement::crossBoundary(uint8 crossing, int16 target[3]) {
	bool blocked = findFace(crossing, &_collided);
	int result = 0;
	if (_flying) {
		if (blocked) {
			_blocked = true;
			return 1;
		}
	} else if (blocked || _body != 1) {
		result = climbBoundary(crossing, blocked, target);
		if (result == 1)
			return 1;
	}

	for (int axis = 0; axis < 3; axis++) {
		if (axis == 1 && !_flying)
			continue;
		if (crossing & kCellMoveBits[axis])
			_cell[axis] += (crossing & kCellPositiveBits[axis]) ? 1 : -1;
	}
	if (_flying || _cell[1] == 0)
		return result;
	return fall(target) ? 2 : result;
}

void DarkCellMovement::pushOut(int16 target[3]) {
	int gap = _dos ? kCellGapDOS : kCellGap;
	uint8 bits = 0;
	for (int axis = 0; axis < 3; axis++) {
		int offset = target[axis] & 63;
		if (offset < gap)
			bits |= kCellMoveBits[axis];
		else if (offset >= 64 - gap)
			bits |= kCellMoveBits[axis] | kCellPositiveBits[axis];
	}
	// The first object found in the action is the one that runs its code
	if (!bits || !findFace(bits, _collided ? &_scratch : &_collided))
		return;
	for (int axis = 0; axis < 3; axis++)
		if (bits & kCellMoveBits[axis])
			target[axis] = (target[axis] & ~63) + ((bits & kCellPositiveBits[axis]) ? 64 - gap : gap);
}

bool DarkCellMovement::move(int16 position[3], const int16 target[3]) {
	int16 end[3] = {target[0], target[1], target[2]};
	uint8 goal[3];
	uint8 bits = 0;
	for (int axis = 0; axis < 3; axis++) {
		_cell[axis] = cellOf(position[axis]);
		goal[axis] = cellOf(end[axis]);
		if (goal[axis] != _cell[axis]) {
			bits |= kCellMoveBits[axis];
			if (cellDifference(goal[axis], _cell[axis]) >= 0)
				bits |= kCellPositiveBits[axis];
		}
	}

	if (bits) {
		int16 delta[3];
		for (int axis = 0; axis < 3; axis++)
			delta[axis] = end[axis] - position[axis];

		while (_cell[0] != goal[0] || _cell[1] != goal[1] || _cell[2] != goal[2]) {
			int16 point[3];
			uint8 crossing = nextCrossing(bits, goal, position, delta, point);
			int result = leavesArea(crossing) ? 1 : crossBoundary(crossing, end);
			if (result) {
				// Stops inside the cell before the boundary, at the height of a climb or a fall
				for (int axis = 0; axis < 3; axis++) {
					if (axis == 1 && result == 2)
						continue;
					end[axis] = point[axis];
					if (cellOf(point[axis]) != _cell[axis])
						end[axis]--;
				}
				break;
			}
		}
	}

	pushOut(end);
	if (!_flying) {
		for (int level = 1; level < _body; level++) {
			_cell[1]++;
			pushOut(end);
		}
	}

	bool changed = false;
	for (int axis = 0; axis < 3; axis++) {
		changed = changed || position[axis] != end[axis];
		position[axis] = end[axis];
		_target[axis] = end[axis];
	}
	return changed;
}

// Whether obj covers the cells of the player, from the feet to the eyes ($C759, DOS 0x9D03)
bool DarkCellMovement::crushes(const CellObject &obj, const int16 position[3]) const {
	int eyes = cellOf(position[1]);
	int feet = _body ? eyes - (_body - 1) : eyes;
	if (obj.origin[1] > eyes || obj.origin[1] + obj.size[1] - 1 < feet)
		return false;
	for (int axis = 0; axis < 3; axis += 2) {
		int cell = cellOf(position[axis]);
		if (cell < obj.origin[axis] || cell >= obj.origin[axis] + obj.size[axis])
			return false;
	}
	return true;
}

EclipseCellMovement::EclipseCellMovement(bool facesInVolume, bool dos) : CellMovement(dos) {
	_radius = 10;
	_facesInVolume = facesInVolume;
	_landsTooFar = false;
	_visibleGlobal = false;
	for (int axis = 0; axis < 3; axis++) {
		_position[axis] = 0;
		_desired[axis] = 0;
		_delta[axis] = 0;
		_volumeMax[axis] = 0;
		_volumeMin[axis] = 0;
		_corrected[axis] = 0;
		_correctedClimb[axis] = 0;
		_correctedBack[axis] = 0;
		_end[axis] = 0;
		_climbTarget[axis] = 0;
		_endBack[axis] = 0;
		_fallFrom[axis] = 0;
	}
	_bits = 0;
	_height = 0;
	_shape = 0;
	_falling = false;
	_belowDistance = 0;
	_below = -1;
	_belowID = 0;
}

bool EclipseCellMovement::decreases(int axis) const {
	return _bits & kEclipseNegativeBits[axis];
}

bool EclipseCellMovement::increases(int axis) const {
	return _bits & kEclipsePositiveBits[axis];
}

bool EclipseCellMovement::inBounds(int16 x, int16 z) const {
	return x >= 0 && x < kEclipseAreaLimit && z >= 0 && z < kEclipseAreaLimit;
}

// The distance from the position, along the axes ($A5C2)
int16 EclipseCellMovement::manhattan(const int16 point[3]) const {
	uint16 sum = 0;
	for (int axis = 0; axis < 3; axis++) {
		int16 difference = point[axis] - _position[axis];
		sum += ABS(difference);
	}
	return sum;
}

// The coordinate on axis where the path reaches value on along ($AA18, $AA33 and $AA4E)
int16 EclipseCellMovement::proportional(int16 value, int axis, int along) const {
	return _position[axis] + cellMulDiv(value - _position[along], _delta[axis], _delta[along]);
}

// How far the player's top is over the object where a face across x or z cuts the path ($AA4E)
int16 EclipseCellMovement::heightOver(const CellObject &obj) {
	int16 y = proportional(_corrected[0], 1, 0);
	_corrected[1] = y;
	_correctedBack[1] = y;
	return y + _height - obj.start(1);
}

// A correction is kept when it stops the player sooner than the ones before ($A5E9)
void EclipseCellMovement::useIfCloser(const CellObject &obj) {
	int16 difference = coordDifference(manhattan(_end), manhattan(_corrected));
	if (difference < 0)
		return;
	uint8 shape = obj.isFlat() ? 2 : 1;
	if (difference == 0 && _shape) {
		// As close: a flat object over a solid one, and of the same shape, the higher climb
		if (_shape > shape)
			return;
		if (_shape == shape && coordDifference(_climbTarget[1], _correctedClimb[1]) >= 0)
			return;
	}
	_shape = shape;
	_collided = obj.id;
	_blocked = true;
	for (int axis = 0; axis < 3; axis++) {
		_climbTarget[axis] = _correctedClimb[axis];
		_endBack[axis] = _correctedBack[axis];
		_end[axis] = _corrected[axis];
	}
}

// Whether obj reaches into the swept volume on axis; the DOS release also takes one that ends on it
bool EclipseCellMovement::inVolume(const CellObject &obj, int axis) const {
	if (coordDifference(obj.start(axis), _volumeMax[axis]) >= 0)
		return false;
	if (_dos)
		return coordDifference(obj.end(axis), _volumeMin[axis]) >= 0;
	return coordDifference(_volumeMin[axis], obj.end(axis)) < 0;
}

// Total Eclipse 2 ($A8D3) and DOS: a face out of the swept volume stops nothing on its axis
bool EclipseCellMovement::outsideVolume(int axis, int16 face) const {
	if (!_facesInVolume)
		return false;
	// The DOS release keeps the faces on the bounds of the volume
	if (_dos)
		return face < _volumeMin[axis] || face > _volumeMax[axis];
	return coordDifference(_volumeMin[axis], face) >= 0 || coordDifference(_volumeMax[axis], face) < 0;
}

// Whether value is short of obj on axis, the radius around it included
bool EclipseCellMovement::beforeStart(const CellObject &obj, int axis, int16 value) const {
	return coordDifference(value, obj.start(axis) - _radius) < 0;
}

// Whether value is past obj on axis, the radius around it included; the DOS release keeps the far edge
bool EclipseCellMovement::pastEnd(const CellObject &obj, int axis, int16 value) const {
	int16 past = coordDifference(value, obj.start(axis) + obj.length(axis) + _radius);
	return _dos ? past > 0 : past >= 0;
}

// Whether the corrected position is over the top of obj; on faces across z, the DOS release keeps the top
bool EclipseCellMovement::overTop(const CellObject &obj, int axis) const {
	int16 over = coordDifference(_corrected[1], obj.start(1) + obj.length(1));
	return (_dos && axis == 2) ? over > 0 : over >= 0;
}

// A face across x or z: returns false when obj needs nothing more ($A7B7, $A967)
bool EclipseCellMovement::correctAcross(const CellObject &obj, int axis) {
	int other = 2 - axis;
	int16 face;
	if (decreases(axis))
		face = obj.end(axis) + _radius;
	else if (increases(axis))
		face = obj.start(axis) - _radius;
	else
		return true;
	_corrected[axis] = face;
	if (outsideVolume(axis, face))
		return true;
	int16 along = proportional(face, other, axis);
	_corrected[other] = along;
	_correctedClimb[other] = along;
	_correctedBack[other] = along;
	if (beforeStart(obj, other, along))
		return !decreases(other);
	if (pastEnd(obj, other, along))
		return !increases(other);
	if (heightOver(obj) < 0)
		return !decreases(1);
	if (overTop(obj, axis))
		return !increases(1);

	_correctedClimb[1] = obj.end(1);
	int16 onto = _corrected[axis] - (_radius + 1);
	int16 back = _corrected[axis] + _radius + 1;
	if (!decreases(axis))
		SWAP(onto, back);
	_correctedClimb[axis] = onto;
	_correctedBack[axis] = back;
	useIfCloser(obj);
	return false;
}

// A face across y: returns false when obj needs nothing more ($A882)
bool EclipseCellMovement::correctOnY(const CellObject &obj) {
	int16 face;
	if (decreases(1))
		face = obj.end(1) + _radius;
	else if (increases(1))
		face = obj.start(1) - _radius;
	else
		return true;
	_corrected[1] = face;
	if (outsideVolume(1, face))
		return true;
	int16 z = proportional(face, 2, 1);
	_corrected[2] = z;
	_correctedBack[2] = z;
	if (beforeStart(obj, 2, z))
		return !decreases(2);
	if (pastEnd(obj, 2, z))
		return !increases(2);
	int16 x = proportional(z, 0, 2);
	_corrected[0] = x;
	_correctedBack[0] = x;
	if (beforeStart(obj, 0, x))
		return !decreases(0);
	if (pastEnd(obj, 0, x))
		return !increases(0);
	_correctedBack[1] = decreases(1) ? face + _radius : face - _radius;
	useIfCloser(obj);
	return false;
}

// The closest object under the point the player would fall from, and how far below ($A678)
void EclipseCellMovement::findObjectBelow() {
	_belowDistance = _fallFrom[1];
	_belowID = 0;
	for (uint i = 0; i < _objects.size(); i++) {
		const CellObject &obj = _objects[i];
		int16 distance = _fallFrom[1] - obj.end(1);
		if (distance < 0)
			continue;
		if (coordDifference(obj.start(0), _fallFrom[0]) > 0 || coordDifference(obj.end(0), _fallFrom[0]) < 0)
			continue;
		if (coordDifference(obj.start(2), _fallFrom[2]) > 0 || coordDifference(obj.end(2), _fallFrom[2]) < 0)
			continue;
		int16 closer = _belowDistance - distance;
		if (closer < 0)
			continue;
		_belowDistance = distance;
		// Of the objects as far, a flat one is kept
		if (closer == 0 && !obj.isFlat())
			continue;
		_below = i;
		_belowID = obj.id;
	}
}

// Moves onto the object that stopped the player if their whole height fits there ($A502)
bool EclipseCellMovement::climb() {
	for (uint i = 0; i < _objects.size(); i++) {
		const CellObject &obj = _objects[i];
		if (coordDifference(obj.start(1) - _height, _climbTarget[1]) >= 0)
			continue;
		if (coordDifference(_climbTarget[1], obj.end(1)) >= 0)
			continue;
		if (obj.spans(0, _climbTarget[0]) && obj.spans(2, _climbTarget[2]))
			return false;
	}
	// What the scan of the global objects leaves; the DOS release clears it
	_blocked = !_dos && !_visibleGlobal;
	_climbed = true;
	for (int axis = 0; axis < 3; axis++)
		_desired[axis] = _climbTarget[axis];
	return true;
}

// The volume the move sweeps, on the feet the whole height of the player: false when it does not move
bool EclipseCellMovement::startSweep() {
	_shape = 0;
	_falling = false;
	_belowID = 0;
	_height = 0;
	_climbTarget[1] = -1;
	int16 margin = _radius ? _radius - 1 : 0;
	if (!_flying) {
		_falling = true;
		for (int axis = 0; axis < 3; axis++)
			_fallFrom[axis] = _position[axis];
		_height = _body << 6;
	}

	_bits = 0;
	for (int axis = 0; axis < 3; axis++) {
		_end[axis] = _desired[axis];
		_endBack[axis] = _desired[axis];
		_delta[axis] = _desired[axis] - _position[axis];
		int16 low = _position[axis];
		int16 high = _desired[axis];
		if (_delta[axis] < 0) {
			_bits |= kEclipseNegativeBits[axis];
			SWAP(low, high);
		} else if (_delta[axis])
			_bits |= kEclipsePositiveBits[axis];
		if (axis == 1 && !_flying) {
			_volumeMin[axis] = low + 1;
			_volumeMax[axis] = high + _height - 1;
		} else {
			_volumeMax[axis] = high + margin;
			_volumeMin[axis] = low - margin;
		}
	}
	return _bits;
}

// On the feet, the player follows the object under them up to a radius past its edge
void EclipseCellMovement::followFloor() {
	for (int guard = 0; _falling && guard < 256; guard++) {
		findObjectBelow();
		if (_belowDistance)
			break;
		if (!_belowID) {
			_falling = false;
			break;
		}
		const CellObject &obj = _objects[_below];
		if (coordDifference(obj.start(0), _desired[0]) < 0 && coordDifference(obj.end(0), _desired[0]) >= 0 &&
			coordDifference(obj.start(2), _desired[2]) < 0 && coordDifference(obj.end(2), _desired[2]) >= 0) {
			for (int axis = 0; axis < 3; axis++)
				_fallFrom[axis] = _desired[axis];
			findObjectBelow();
			_falling = false;
			break;
		}
		if (movesOn(0)) {
			int16 edge = decreases(0) ? obj.start(0) : obj.end(0);
			_fallFrom[0] = edge;
			_fallFrom[2] = proportional(edge, 2, 0);
			if (coordDifference(_fallFrom[2], obj.start(2)) >= 0 && coordDifference(_fallFrom[2], obj.end(2)) < 0) {
				_fallFrom[0] = decreases(0) ? edge - _radius : edge + _radius;
				continue;
			}
		}
		if (!movesOn(2))
			break;
		int16 edge = decreases(2) ? obj.start(2) : obj.end(2);
		_fallFrom[2] = edge;
		_fallFrom[0] = proportional(edge, 0, 2);
		_fallFrom[2] = decreases(2) ? edge - _radius : edge + _radius;
	}
}

// Cuts the sweep at the faces of the objects in its volume
void EclipseCellMovement::stopAtFaces() {
	for (uint i = 0; i < _objects.size(); i++) {
		const CellObject &obj = _objects[i];
		bool inside = true;
		for (int axis = 0; axis < 3 && inside; axis++)
			inside = inVolume(obj, axis);
		if (inside && correctAcross(obj, 0) && correctOnY(obj))
			correctAcross(obj, 2);
	}
}

// The player falls off the floor, unless a face stops them first and they may climb onto it
void EclipseCellMovement::endSweep() {
	if (_falling && coordDifference(manhattan(_fallFrom), manhattan(_end)) < 0) {
		_blocked = false;
		_fallFrom[1] -= _belowDistance;
		for (int axis = 0; axis < 3; axis++)
			_desired[axis] = _fallFrom[axis];
		_fallCells = cellOf(_belowDistance);
		if (_fallCells <= _maxFall || _landsTooFar)
			_collided = _belowID;
		if (_fallCells <= _maxFall)
			_fell = true;
		else
			_fellTooFar = true;
		return;
	}
	for (int axis = 0; axis < 3; axis++)
		_desired[axis] = _endBack[axis];
	if (!_collided)
		_collided = _belowID;
	if (!_flying && _climbTarget[1] >= 0 && cellOf(_climbTarget[1] - _desired[1]) <= _maxClimb)
		climb();
}

bool EclipseCellMovement::move(int16 position[3], const int16 target[3]) {
	for (int axis = 0; axis < 3; axis++) {
		_position[axis] = position[axis];
		_desired[axis] = target[axis];
	}

	// Coordinates that would wrap in the original are refused, and out of the area the player moves freely
	uint8 xHigh = _desired[0] >> 8;
	uint8 zHigh = _desired[2] >> 8;
	if (xHigh == 0x7F || xHigh == 0x9F || zHigh == 0x7F || zHigh == 0x9F)
		return false;
	_visibleGlobal = false;
	for (uint i = 0; i < _objects.size(); i++)
		_visibleGlobal = _visibleGlobal || _objects[i].global;
	if (inBounds(_position[0], _position[2])) {
		if (!startSweep())
			return false;
		followFloor();
		stopAtFaces();
		endSweep();
	}

	bool changed = false;
	for (int axis = 0; axis < 3; axis++) {
		changed = changed || position[axis] != _desired[axis];
		position[axis] = _desired[axis];
		_target[axis] = _desired[axis];
	}
	return changed;
}

// Whether obj, the radius around it included, covers the player from the feet to the eyes ($C62D, DOS 0xBA70)
bool EclipseCellMovement::crushes(const CellObject &obj, const int16 position[3]) const {
	for (int axis = 0; axis < 3; axis += 2)
		if (coordDifference(obj.start(axis) - _radius, position[axis]) >= 0 || coordDifference(obj.end(axis) + _radius, position[axis]) < 0)
			return false;
	uint8 top = _body - 1 + obj.endCell(1);
	return coordDifference(obj.start(1), position[1]) < 0 && coordDifference(top << 6, position[1]) >= 0;
}

} // End of namespace Freescape
