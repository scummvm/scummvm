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

// Directions are bit pairs per axis, as in the original: x in bits 0-1, y in 2-3, z in 4-5
const uint8 kCellMoveBits[3] = {0x02, 0x08, 0x20};
const uint8 kCellPositiveBits[3] = {0x01, 0x04, 0x10};
// The player keeps this far from the faces around them
const int kCellGap = 10;

// a * b / c, rounded like the original (signed 16x16 multiplication, 32/16 division)
int16 cellMulDiv(int16 a, int16 b, int16 c) {
	int32 product = (int32)a * b;
	if (product == 0 || c == 0)
		return 0;
	uint32 dividend = product < 0 ? -product : product;
	uint32 divisor = c < 0 ? -(int32)c : c;
	uint32 quotient = dividend / divisor;
	if (dividend % divisor >= divisor / 2)
		quotient++;
	return (int16)((product < 0) != (c < 0) ? -(int32)quotient : (int32)quotient);
}

bool CellObject::isFlat() const {
	return type == kRectangleType || type >= kLineType;
}

CellMovement::CellMovement() {
	_flying = false;
	_body = 1;
	_maxClimb = 1;
	_maxFall = 2;
	for (int axis = 0; axis < 3; axis++)
		_target[axis] = 0;
	_settle = false;
	_drop = false;
	startAction();
}

DarkCellMovement::DarkCellMovement() {
	for (int axis = 0; axis < 3; axis++)
		_cell[axis] = 0;
	_scratch = 0;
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

// Whether the player's cell is within the object on this axis, or next to it while the
// player is at that boundary too
bool DarkCellMovement::overlaps(const CellObject &obj, int axis, uint8 bits) {
	uint8 cell = _cell[axis];
	uint8 end = obj.origin[axis] + obj.size[axis];
	if ((int8)(cell - obj.origin[axis]) >= 0 && (int8)(end - cell) > 0)
		return true;
	if (!(bits & kCellMoveBits[axis]))
		return false;
	if (bits & kCellPositiveBits[axis])
		return (uint8)(cell + 1) == obj.origin[axis];
	return end == cell;
}

bool DarkCellMovement::faceOnAxis(const CellObject &obj, int axis, uint8 bits) {
	if (!(bits & kCellMoveBits[axis]))
		return false;
	if (bits & kCellPositiveBits[axis]) {
		if ((uint8)(_cell[axis] + 1) != obj.origin[axis])
			return false;
	} else if ((uint8)(obj.origin[axis] + obj.size[axis]) != _cell[axis])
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
		// A flat object ends the search; of the solid ones, the last found is reported
		if (obj.isFlat()) {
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
void DarkCellMovement::crossingPoint(int axis, uint8 bits, const int16 position[3], const int16 delta[3], int16 point[3]) {
	uint8 boundary = _cell[axis] + ((bits & kCellPositiveBits[axis]) ? 1 : 0);
	point[axis] = boundary << 6;
	int16 distance = point[axis] - position[axis];
	for (int other = 0; other < 3; other++)
		if (other != axis)
			point[other] = position[other] + cellMulDiv(distance, delta[other], delta[axis]);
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

// Crosses the boundaries in crossing: 0 when crossed, 1 when blocked, and 2 when crossed but the
// move ends there, after climbing or falling
int DarkCellMovement::crossBoundary(uint8 crossing, int16 target[3]) {
	bool blocked = findFace(crossing, &_collided);
	int result = 0;
	if (_flying) {
		if (blocked) {
			_blocked = true;
			return 1;
		}
	} else if (blocked || _body != 1) {
		// Look up from the feet for as many free cells as the player is tall
		int free = blocked ? 0 : 1;
		int climb = blocked ? 1 : 0;
		int level = 1;
		uint8 feet = _cell[1];
		while (free != _body) {
			if ((int8)(_maxClimb - climb) < 0 || _cell[1] == 62 || findFace(kCellMoveBits[1] | kCellPositiveBits[1], &_scratch)) {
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
		if (level) {
			target[1] += level << 6;
			_climbed = true;
			result = 2;
		}
	}

	for (int axis = 0; axis < 3; axis++) {
		if (axis == 1 && !_flying)
			continue;
		if (crossing & kCellMoveBits[axis])
			_cell[axis] += (crossing & kCellPositiveBits[axis]) ? 1 : -1;
	}
	if (_flying || _cell[1] == 0)
		return result;

	int fall = 0;
	while (!findFace(kCellMoveBits[1], &_collided)) {
		fall++;
		if (--_cell[1] == 0)
			break;
	}
	if (!fall)
		return result;
	target[1] -= fall << 6;
	_fell = true;
	if ((int8)(_maxFall - fall) < 0)
		_fellTooFar = true;
	return 2;
}

void DarkCellMovement::pushOut(int16 target[3]) {
	uint8 bits = 0;
	for (int axis = 0; axis < 3; axis++) {
		int offset = target[axis] & 63;
		if (offset < kCellGap)
			bits |= kCellMoveBits[axis];
		else if (offset >= 64 - kCellGap)
			bits |= kCellMoveBits[axis] | kCellPositiveBits[axis];
	}
	// The first object found in the action is the one that runs its code
	if (!bits || !findFace(bits, _collided ? &_scratch : &_collided))
		return;
	for (int axis = 0; axis < 3; axis++)
		if (bits & kCellMoveBits[axis])
			target[axis] = (target[axis] & ~63) + ((bits & kCellPositiveBits[axis]) ? 64 - kCellGap : kCellGap);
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
			if ((int8)(goal[axis] - _cell[axis]) >= 0)
				bits |= kCellPositiveBits[axis];
		}
	}

	if (bits) {
		int16 delta[3];
		for (int axis = 0; axis < 3; axis++)
			delta[axis] = end[axis] - position[axis];

		while (true) {
			// The next boundary on x, unless one on z or y comes first, then on z, then on y
			int16 point[3];
			uint8 crossing = 0;
			bool found = false;
			if ((bits & kCellMoveBits[0]) && _cell[0] != goal[0]) {
				crossingPoint(0, bits, position, delta, point);
				crossing = bits & 0x03;
				int z = crossesFirst(2, bits, goal, point);
				int y = z < 0 ? -1 : crossesFirst(1, bits, goal, point);
				if (y >= 0) {
					crossing |= (z > 0 ? bits & 0x30 : 0) | (y > 0 ? bits & 0x0C : 0);
					found = true;
				}
			}
			if (!found && (bits & kCellMoveBits[2]) && _cell[2] != goal[2]) {
				crossingPoint(2, bits, position, delta, point);
				crossing = bits & 0x30;
				int y = crossesFirst(1, bits, goal, point);
				if (y >= 0) {
					crossing |= y > 0 ? bits & 0x0C : 0;
					found = true;
				}
			}
			if (!found) {
				crossingPoint(1, bits, position, delta, point);
				crossing = bits & 0x0C;
			}

			int result = leavesArea(crossing) ? 1 : crossBoundary(crossing, end);
			if (result) {
				// Stop at the boundary, inside the cell; the height stays after climbing or falling
				for (int axis = 0; axis < 3; axis++) {
					if (axis == 1 && result == 2)
						continue;
					end[axis] = point[axis];
					if (cellOf(point[axis]) != _cell[axis])
						end[axis]--;
				}
				break;
			}
			if (_cell[0] == goal[0] && _cell[2] == goal[2] && _cell[1] == goal[1])
				break;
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

// The area the player keeps to, on x and z
const int16 kEclipseAreaLimit = 127 * 64;
// Directions, one bit for each sign of each axis: the positive ones follow these
const uint8 kEclipseNegativeBits[3] = {0x01, 0x04, 0x10};

EclipseCellMovement::EclipseCellMovement(bool facesInVolume) {
	_radius = 10;
	_facesInVolume = facesInVolume;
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

bool EclipseCellMovement::inBounds(int16 x, int16 z) const {
	return x >= 0 && x < kEclipseAreaLimit && z >= 0 && z < kEclipseAreaLimit;
}

// The distance from the position, along the axes ($A5C2)
int16 EclipseCellMovement::manhattan(const int16 point[3]) const {
	uint16 sum = 0;
	for (int axis = 0; axis < 3; axis++) {
		int16 difference = point[axis] - _position[axis];
		sum += difference < 0 ? -difference : difference;
	}
	return sum;
}

// The coordinate on axis where the path reaches value on along ($AA18, $AA33 and $AA4E)
int16 EclipseCellMovement::proportional(int16 value, int axis, int along) const {
	return _position[axis] + cellMulDiv(value - _position[along], _delta[axis], _delta[along]);
}

// The height of the path where a collision on x or z cuts it, and how far the player's top is
// then over the base of the object ($AA4E)
int16 EclipseCellMovement::heightOver(const CellObject &obj) {
	int16 y = proportional(_corrected[0], 1, 0);
	_corrected[1] = y;
	_correctedBack[1] = y;
	return y + _height - (obj.origin[1] << 6);
}

// A correction is kept when it stops the player sooner than the ones before ($A5E9)
void EclipseCellMovement::useIfCloser(const CellObject &obj) {
	int16 difference = manhattan(_end) - manhattan(_corrected);
	if (difference < 0)
		return;
	uint8 shape = obj.isFlat() ? 2 : 1;
	if (difference == 0 && _shape) {
		// As close: a flat object over a solid one, and of the same shape, the higher climb
		if (_shape > shape)
			return;
		if (_shape == shape && (int16)(_climbTarget[1] - _correctedClimb[1]) >= 0)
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

// Total Eclipse 2 ($A8D3): a face out of the volume the move sweeps stops nothing on its axis
bool EclipseCellMovement::outsideVolume(int axis, int16 face) const {
	return _facesInVolume && ((int16)(_volumeMin[axis] - face) >= 0 || (int16)(_volumeMax[axis] - face) < 0);
}

// A face across x: returns false when obj needs nothing more ($A7B7)
bool EclipseCellMovement::correctOnX(const CellObject &obj) {
	int16 face;
	if (_bits & 0x01)
		face = ((uint8)(obj.origin[0] + obj.size[0]) << 6) + _radius;
	else if (_bits & 0x02)
		face = (obj.origin[0] << 6) - _radius;
	else
		return true;
	_corrected[0] = face;
	if (outsideVolume(0, face))
		return true;
	int16 z = proportional(face, 2, 0);
	_corrected[2] = z;
	_correctedClimb[2] = z;
	_correctedBack[2] = z;
	int16 start = (obj.origin[2] << 6) - _radius;
	if ((int16)(z - start) < 0)
		return !(_bits & 0x10);
	if ((int16)(_corrected[2] - (int16)((obj.size[2] << 6) + start + 2 * _radius)) >= 0)
		return !(_bits & 0x20);
	if (heightOver(obj) < 0)
		return !(_bits & 0x04);
	int16 top = (obj.origin[1] << 6) + (obj.size[1] << 6);
	if ((int16)(_corrected[1] - top) >= 0)
		return !(_bits & 0x08);

	_correctedClimb[1] = (uint8)(obj.origin[1] + obj.size[1]) << 6;
	int16 onto = _corrected[0] - (_radius + 1);
	int16 back = _corrected[0] + _radius + 1;
	if (!(_bits & 0x01))
		SWAP(onto, back);
	_correctedClimb[0] = onto;
	_correctedBack[0] = back;
	useIfCloser(obj);
	return false;
}

// A face across y: returns false when obj needs nothing more ($A882)
bool EclipseCellMovement::correctOnY(const CellObject &obj) {
	int16 face;
	if (_bits & 0x04)
		face = ((uint8)(obj.origin[1] + obj.size[1]) << 6) + _radius;
	else if (_bits & 0x08)
		face = (obj.origin[1] << 6) - _radius;
	else
		return true;
	_corrected[1] = face;
	if (outsideVolume(1, face))
		return true;
	int16 z = proportional(face, 2, 1);
	_corrected[2] = z;
	_correctedBack[2] = z;
	int16 start = (obj.origin[2] << 6) - _radius;
	if ((int16)(z - start) < 0)
		return !(_bits & 0x10);
	if ((int16)(_corrected[2] - (int16)((obj.size[2] << 6) + start + 2 * _radius)) >= 0)
		return !(_bits & 0x20);
	int16 x = proportional(_corrected[2], 0, 2);
	_corrected[0] = x;
	_correctedBack[0] = x;
	start = (obj.origin[0] << 6) - _radius;
	if ((int16)(x - start) < 0)
		return !(_bits & 0x01);
	if ((int16)(_corrected[0] - (int16)((obj.size[0] << 6) + start + 2 * _radius)) >= 0)
		return !(_bits & 0x02);
	_correctedBack[1] = (_bits & 0x04) ? _corrected[1] + _radius : _corrected[1] - _radius;
	useIfCloser(obj);
	return false;
}

// A face across z ($A967)
void EclipseCellMovement::correctOnZ(const CellObject &obj) {
	int16 face;
	if (_bits & 0x10)
		face = ((uint8)(obj.origin[2] + obj.size[2]) << 6) + _radius;
	else if (_bits & 0x20)
		face = (obj.origin[2] << 6) - _radius;
	else
		return;
	_corrected[2] = face;
	if (outsideVolume(2, face))
		return;
	int16 x = proportional(face, 0, 2);
	_corrected[0] = x;
	_correctedClimb[0] = x;
	_correctedBack[0] = x;
	int16 start = (obj.origin[0] << 6) - _radius;
	if ((int16)(x - start) < 0)
		return;
	if ((int16)(_corrected[0] - (int16)((obj.size[0] << 6) + start + 2 * _radius)) >= 0)
		return;
	if (heightOver(obj) < 0)
		return;
	int16 top = (obj.origin[1] << 6) + (obj.size[1] << 6);
	if ((int16)(_corrected[1] - top) >= 0)
		return;

	_correctedClimb[1] = (uint8)(obj.origin[1] + obj.size[1]) << 6;
	int16 onto = _corrected[2] - (_radius + 1);
	int16 back = _corrected[2] + _radius + 1;
	if (!(_bits & 0x10))
		SWAP(onto, back);
	_correctedClimb[2] = onto;
	_correctedBack[2] = back;
	useIfCloser(obj);
}

// The closest object under the point the player would fall from, and how far below ($A678)
void EclipseCellMovement::findObjectBelow() {
	_belowDistance = _fallFrom[1];
	_belowID = 0;
	for (uint i = 0; i < _objects.size(); i++) {
		const CellObject &obj = _objects[i];
		int16 distance = _fallFrom[1] - ((uint8)(obj.origin[1] + obj.size[1]) << 6);
		if (distance < 0)
			continue;
		if ((int16)((obj.origin[0] << 6) - _fallFrom[0]) > 0 || (int16)(((uint8)(obj.origin[0] + obj.size[0]) << 6) - _fallFrom[0]) < 0)
			continue;
		if ((int16)((obj.origin[2] << 6) - _fallFrom[2]) > 0 || (int16)(((uint8)(obj.origin[2] + obj.size[2]) << 6) - _fallFrom[2]) < 0)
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
		if ((int16)((obj.origin[1] << 6) - _height - _climbTarget[1]) >= 0)
			continue;
		if ((int16)(_climbTarget[1] - ((uint8)(obj.origin[1] + obj.size[1]) << 6)) >= 0)
			continue;
		int16 x = obj.origin[0] << 6;
		if ((int16)(_climbTarget[0] - x) < 0 || (int16)((obj.size[0] << 6) + x - _climbTarget[0]) < 0)
			continue;
		int16 z = obj.origin[2] << 6;
		if ((int16)(_climbTarget[2] - z) < 0 || (int16)((obj.size[2] << 6) + z - _climbTarget[2]) < 0)
			continue;
		return false;
	}
	// What the scan of the global objects leaves
	_blocked = !_visibleGlobal;
	_climbed = true;
	for (int axis = 0; axis < 3; axis++)
		_desired[axis] = _climbTarget[axis];
	return true;
}

bool EclipseCellMovement::move(int16 position[3], const int16 target[3]) {
	for (int axis = 0; axis < 3; axis++) {
		_position[axis] = position[axis];
		_desired[axis] = target[axis];
	}

	// Positions where the original's coordinates would wrap are refused, and out of the area the
	// player moves freely
	uint8 xHigh = (uint16)_desired[0] >> 8;
	uint8 zHigh = (uint16)_desired[2] >> 8;
	if (xHigh == 0x7F || xHigh == 0x9F || zHigh == 0x7F || zHigh == 0x9F)
		return false;
	_visibleGlobal = false;
	for (uint i = 0; i < _objects.size(); i++)
		_visibleGlobal = _visibleGlobal || _objects[i].global;
	if (inBounds(_position[0], _position[2])) {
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

		// The volume the move sweeps: on the feet, the whole height of the player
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
				_bits |= kEclipseNegativeBits[axis] << 1;
			if (axis == 1 && !_flying) {
				_volumeMin[axis] = low + 1;
				_volumeMax[axis] = high + _height - 1;
			} else {
				_volumeMax[axis] = high + margin;
				_volumeMin[axis] = low - margin;
			}
		}
		if (!_bits)
			return false;

		// Falling: the player follows the object under them to where the path leaves it, and
		// would fall from a radius past its edge
		for (int guard = 0; _falling && guard < 256; guard++) {
			findObjectBelow();
			if (_belowDistance)
				break;
			if (!_belowID) {
				_falling = false;
				break;
			}
			const CellObject &obj = _objects[_below];
			int16 x = obj.origin[0] << 6;
			int16 z = obj.origin[2] << 6;
			if ((int16)(x - _desired[0]) < 0 && (int16)(((uint8)(obj.origin[0] + obj.size[0]) << 6) - _desired[0]) >= 0 &&
				(int16)(z - _desired[2]) < 0 && (int16)(((uint8)(obj.origin[2] + obj.size[2]) << 6) - _desired[2]) >= 0) {
				for (int axis = 0; axis < 3; axis++)
					_fallFrom[axis] = _desired[axis];
				findObjectBelow();
				_falling = false;
				break;
			}
			if (_bits & 0x03) {
				int16 edge = (_bits & 0x01) ? x : (uint8)(obj.origin[0] + obj.size[0]) << 6;
				_fallFrom[0] = edge;
				_fallFrom[2] = proportional(edge, 2, 0);
				if ((int16)(_fallFrom[2] - z) >= 0 && (int16)(_fallFrom[2] - ((uint8)(obj.origin[2] + obj.size[2]) << 6)) < 0) {
					_fallFrom[0] = (_bits & 0x01) ? edge - _radius : edge + _radius;
					continue;
				}
			}
			if (!(_bits & 0x30))
				break;
			int16 edge = (_bits & 0x10) ? z : (uint8)(obj.origin[2] + obj.size[2]) << 6;
			_fallFrom[2] = edge;
			_fallFrom[0] = proportional(edge, 0, 2);
			_fallFrom[2] = (_bits & 0x10) ? edge - _radius : edge + _radius;
		}

		for (uint i = 0; i < _objects.size(); i++) {
			const CellObject &obj = _objects[i];
			bool inside = true;
			for (int axis = 0; axis < 3 && inside; axis++) {
				inside = (int16)((obj.origin[axis] << 6) - _volumeMax[axis]) < 0 &&
						 (int16)(_volumeMin[axis] - ((uint8)(obj.origin[axis] + obj.size[axis]) << 6)) < 0;
			}
			if (inside && correctOnX(obj) && correctOnY(obj))
				correctOnZ(obj);
		}

		if (_falling && (int16)(manhattan(_fallFrom) - manhattan(_end)) < 0) {
			// The player falls before anything stops them
			_blocked = false;
			_fallFrom[1] -= _belowDistance;
			for (int axis = 0; axis < 3; axis++)
				_desired[axis] = _fallFrom[axis];
			uint8 fallen = (uint16)(_belowDistance * 4) >> 8;
			if ((int8)(_maxFall - fallen) >= 0) {
				_collided = _belowID;
				_fell = true;
			} else
				_fellTooFar = true;
		} else {
			for (int axis = 0; axis < 3; axis++)
				_desired[axis] = _endBack[axis];
			if (!_collided)
				_collided = _belowID;
			if (!_flying && _climbTarget[1] >= 0) {
				uint8 climb = (uint16)((_climbTarget[1] - _desired[1]) * 4) >> 8;
				if ((uint8)_maxClimb >= climb)
					this->climb();
			}
		}
	}

	bool changed = false;
	for (int axis = 0; axis < 3; axis++) {
		changed = changed || position[axis] != _desired[axis];
		position[axis] = _desired[axis];
		_target[axis] = _desired[axis];
	}
	return changed;
}

} // End of namespace Freescape
