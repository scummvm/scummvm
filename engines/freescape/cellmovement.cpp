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

CellMovement::CellMovement() {
	_flying = false;
	_body = 1;
	_maxClimb = 1;
	_maxFall = 2;
	for (int axis = 0; axis < 3; axis++) {
		_target[axis] = 0;
		_cell[axis] = 0;
	}
	_scratch = 0;
	_settle = false;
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

// Whether the player's cell is within the object on this axis, or next to it while the
// player is at that boundary too
bool CellMovement::overlaps(const CellObject &obj, int axis, uint8 bits) {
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

bool CellMovement::faceOnAxis(const CellObject &obj, int axis, uint8 bits) {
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

bool CellMovement::findFace(uint8 bits, uint16 *id) {
	uint16 found = 0;
	for (uint i = 0; i < _objects.size(); i++) {
		const CellObject &obj = _objects[i];
		if (!faceOnAxis(obj, 0, bits) && !faceOnAxis(obj, 1, bits) && !faceOnAxis(obj, 2, bits))
			continue;
		// A flat object ends the search; of the solid ones, the last found is reported
		if (obj.type == kRectangleType || obj.type >= kLineType) {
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
void CellMovement::crossingPoint(int axis, uint8 bits, const int16 position[3], const int16 delta[3], int16 point[3]) {
	uint8 boundary = _cell[axis] + ((bits & kCellPositiveBits[axis]) ? 1 : 0);
	point[axis] = boundary << 6;
	int16 distance = point[axis] - position[axis];
	for (int other = 0; other < 3; other++)
		if (other != axis)
			point[other] = position[other] + cellMulDiv(distance, delta[other], delta[axis]);
}

// Whether the path crosses a boundary of axis before point (-1), at it (1) or after it (0)
int CellMovement::crossesFirst(int axis, uint8 bits, const uint8 goal[3], const int16 point[3]) {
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

bool CellMovement::leavesArea(uint8 crossing) {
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
int CellMovement::crossBoundary(uint8 crossing, int16 target[3]) {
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

void CellMovement::pushOut(int16 target[3]) {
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

bool CellMovement::move(int16 position[3], const int16 target[3]) {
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

} // End of namespace Freescape
