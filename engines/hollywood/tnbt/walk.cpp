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

#include "common/endian.h"
#include "common/util.h"
#include "hollywood/resource.h"
#include "hollywood/tnbt/room.h"
#include "hollywood/tnbt/walk.h"

namespace Hollywood {
namespace NextBigThing {

bool WalkMap::load(ChunkArchive &archive, uint chunk) {
	return archive.readVariableChunk(chunk, _data) && _data.size() == kZoneCount * kZoneCount * (kPointCount * 8 + kRouteLength);
}

Common::Point WalkMap::crossing(byte from, byte to, Common::Point start, const Common::Point *target) const {
	const byte *points = _data.data() + (from * kZoneCount + to) * kPointCount * 8;
	Common::Point best = start;
	uint bestDistance = 0xffffffff;
	for (uint i = 0; i < kPointCount; ++i, points += 8) {
		const uint32 x = READ_LE_UINT32(points), y = READ_LE_UINT32(points + 4);
		if (x == 0xffff)
			break;
		const Common::Point point(x, y);
		const uint distance = start.sqrDist(point) + (target ? target->sqrDist(point) : 0);
		if (distance < bestDistance) {
			bestDistance = distance;
			best = point;
		}
	}
	return best;
}

byte WalkMap::route(byte from, byte to, uint step) const {
	return _data[kZoneCount * kZoneCount * kPointCount * 8 + (from * kZoneCount + to) * kRouteLength + step];
}

static byte turn(const RoomInfo &room, byte from, byte to, bool right) {
	for (const RoomInfo::Turn &one : room.turns) {
		if (one.from == from && one.to == to)
			return right ? one.right : one.left;
	}
	return 0xff;
}

static bool isNearFloor(const RoomMap &map, Common::Point point) {
	for (int y = -1; y <= 1; ++y) {
		for (int x = -1; x <= 1; ++x) {
			if (map.firstZone(point + Common::Point(x, y)))
				return true;
		}
	}
	return false;
}

bool WalkMap::isStraight(const RoomMap &map, Common::Point start, Common::Point target) const {
	// The original looks at each column, and at each row only when the way goes down more than to the right.
	const int kLongest = 1997;
	const int dx = target.x - start.x, dy = target.y - start.y;
	const float slope = dx ? (float)dy / dx : 0;
	const float offset = dx ? (float)(start.y * target.x - target.y * start.x) / dx : 0;
	const bool rows = !dx || slope > 1;
	const int count = rows ? ABS(dy) : ABS(dx);
	if (count > kLongest)
		return false;
	for (int i = 0; i < count; ++i) {
		Common::Point point = start;
		if (rows) {
			point.y += dy > 0 ? i : -i;
			if (dx)
				point.x = (int)((point.y - offset) / slope);
		} else {
			point.x = MIN(start.x, target.x) + i;
			point.y = (int)(point.x * slope + offset);
		}
		if (!isNearFloor(map, point))
			return false;
	}
	return true;
}

static uint climb(const RoomInfo &room, byte zone, bool last) {
	// The stairs of the pier.
	if (room.id == 203 && zone == 4)
		return last ? 500 : 300;
	if (room.id == 203 && zone == 5)
		return last ? 250 : 150;
	return 850;
}

void WalkMap::findPath(const RoomInfo &room, const RoomMap &map, Common::Point start, byte startZone, Common::Point target,
		Common::Array<WalkWaypoint> &path) const {
	path.clear();
	const byte first = map.firstZone(start) ? map.firstZone(start) : startZone;
	const byte last = map.firstZone(target) ? map.firstZone(target) : first;
	byte zone = first;
	Common::Point position = start;
	for (uint step = 0; zone != last && step < kRouteLength; ++step) {
		if (!room.followsZones && isStraight(map, position, target))
			break;
		const byte next = route(first, last, step);
		if (!next || next >= kZoneCount)
			break;
		Common::Point point = crossing(zone, next, position, &target);
		if (next != last && step + 1 < kRouteLength) {
			// The nearest point is better when the next one is nearer from there.
			const byte following = route(first, last, step + 1);
			const Common::Point nearest = crossing(zone, next, position);
			if (point.sqrDist(crossing(next, following, point)) > nearest.sqrDist(crossing(next, following, nearest)))
				point = nearest;
		}
		path.push_back(WalkWaypoint(point, turn(room, zone, next, false), climb(room, zone, false)));
		position = point;
		zone = next;
	}
	path.push_back(WalkWaypoint(target, turn(room, zone, zone, position.x < target.x), climb(room, zone, true)));
}

void WalkMap::projectToFloor(const RoomMap &map, const Common::Rect &limits, Common::Point &target) {
	target.x = CLIP<int>(target.x, limits.left, limits.right - 1);
	for (int distance = 0; distance < limits.height(); ++distance) {
		for (int side = -1; side <= 1; side += 2) {
			const Common::Point point(target.x, target.y + side * distance);
			if (limits.contains(point) && map.at(RoomMap::kZone, point)) {
				target = point;
				return;
			}
		}
	}
}

static byte nextFrame(byte frame) {
	return frame == 12 ? 1 : frame + 1;
}

void WalkPath::reset(Common::Point position, byte frame) {
	_position = position;
	_frame = frame;
	_waypoints.clear();
	_steps.clear();
	_index = _elapsed = 0;
}

void WalkPath::append(Step &step, byte frame) {
	step.frame = frame;
	_steps.push_back(step);
}

void WalkPath::appendTurn(Step &step, byte facing) {
	// The shortest way, clockwise for a half turn.
	const int direction = (facing + 8 - step.facing) % 8 <= 4 ? 1 : 7;
	while (step.facing != facing) {
		step.facing = (step.facing + direction) % 8;
		_steps.push_back(step);
	}
}

Common::Array<float> WalkPath::findStrides(byte frame, float distance, float stride, int height, int targetHeight, uint climb) {
	const int difference = ABS(targetHeight - height);
	// Like the original, only half of the height at the target counts.
	const float length = stride * (height + targetHeight / 2.0f) / 1000;
	int count = ceilf(distance / length * ((float)difference / climb + 1) - 0.5f);
	// The player can only stop on one foot or on the other: frames 3 and 9.
	for (int i = 1; i < count; ++i)
		frame = nextFrame(frame);
	const uint past = frame % 6;
	if (past == 4 && count > 1) {
		--count;
	} else if (past == 5 && count > 2) {
		count -= 2;
	} else {
		for (; frame % 6 != 3; frame = nextFrame(frame))
			++count;
	}
	Common::Array<float> strides;
	// The player stays where it is when it can already stop, and the target is less than half a step away.
	if (count < 1)
		return strides;
	float total = 0;
	const float change = (float)difference / count;
	for (int i = 1; i <= count; ++i) {
		strides.push_back(stride * (targetHeight > height ? height + i * change : height - i * change) / 1000);
		total += strides.back();
	}
	for (float &one : strides)
		one = one * distance / total;
	return strides;
}

void WalkPath::appendLeg(Step &step, Common::Point target, const Common::Array<float> &strides) {
	if (strides.empty())
		return;
	const Common::Point from = step.position;
	const bool vertical = step.facing == 0 || step.facing == 4;
	const int across = vertical ? ABS(target.x - from.x) : ABS(target.y - from.y);
	const float slide = (float)across / strides.size();
	float along = strides[0], sideways = slide;
	for (uint i = 0; i + 1 < strides.size(); ++i) {
		const int x = vertical ? (int)sideways : (int)along, y = vertical ? (int)along : (int)sideways;
		step.position = Common::Point(target.x > from.x ? from.x + x : from.x - x, target.y > from.y ? from.y + y : from.y - y);
		append(step, step.frame);
		step.frame = nextFrame(step.frame);
		along += strides[i];
		sideways += slide;
	}
	step.position = target;
	append(step, step.frame);
}

byte WalkPath::facingTo(Common::Point position, Common::Point target, bool sides) {
	const int dx = target.x - position.x, dy = target.y - position.y;
	if (!dx || ABS(dy) > ABS(dx))
		return dy > 0 ? 4 : 0;
	if (sides && ABS(dy) < ABS(dx) * 0.176327f)
		return dx > 0 ? 2 : 6;
	return dy >= 0 ? (dx > 0 ? 3 : 5) : (dx > 0 ? 1 : 7);
}

void WalkPath::start(const RoomInfo &room, const RoomMap &map, const byte *strides, byte facing, byte arrivalFacing, bool stop) {
	_steps.clear();
	_index = _elapsed = 0;
	Step step = {_position, facing, _frame};
	for (uint i = 0; i < _waypoints.size(); ++i) {
		const Common::Point target = _waypoints[i].position;
		const bool last = i + 1 == _waypoints.size() || target == _waypoints.back().position;
		if (step.position == target && !step.frame) {
			if (last && arrivalFacing != 0xff && arrivalFacing != facing) {
				append(step, 13);
				append(step, 14);
				appendTurn(step, arrivalFacing);
				append(step, 0);
			}
			continue;
		}
		// Leave the rest, or a stop that has been interrupted, for the frames of the walk.
		switch (step.frame) {
		case 0:
			append(step, 13);
			append(step, 14);
			append(step, 11);
			break;
		case 13:
		case 14:
			append(step, 11);
			break;
		case 15:
			append(step, 15);
			// fall through
		case 16:
			append(step, 3);
			break;
		case 17:
			append(step, 17);
			// fall through
		case 18:
			append(step, 9);
			break;
		default:
			step.frame = nextFrame(step.frame);
			break;
		}
		appendTurn(step, _waypoints[i].facing != 0xff ? _waypoints[i].facing : facingTo(step.position, target, true));
		step.frame = nextFrame(step.frame);
		const float distance = step.facing % 4 ? ABS(target.x - step.position.x) : ABS(target.y - step.position.y);
		appendLeg(step, target, findStrides(step.frame, distance, strides[step.facing], room.playerHeight(map, step.position),
			room.playerHeight(map, target), _waypoints[i].climb));
		if (!last)
			continue;
		if (arrivalFacing != 0xff)
			appendTurn(step, arrivalFacing);
		if (stop) {
			const byte stopFrame = step.frame == 3 ? 15 : 17;
			append(step, stopFrame);
			append(step, stopFrame + 1);
			// At rest the player never faces the sides.
			if (step.facing == 2 || step.facing == 6)
				step.facing = step.facing == 2 ? 3 : 5;
			append(step, 0);
		}
		break;
	}
}

void WalkPath::skipTo(uint left, Common::Point &position, byte &facing) {
	if (left < stepsLeft()) {
		_index = _steps.size() - left - 1;
		_elapsed = 0;
		advance(kFrameDuration, position, facing);
	}
}

uint WalkPath::advance(uint elapsed, Common::Point &position, byte &facing) {
	uint footsteps = 0;
	for (_elapsed += elapsed; _elapsed >= kFrameDuration && active(); _elapsed -= kFrameDuration) {
		const Step &step = _steps[_index++];
		footsteps += step.frame == 2 || step.frame == 8 || step.frame == 15 || !step.frame;
		position = _position = step.position;
		facing = step.facing;
		_frame = step.frame;
	}
	return footsteps;
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
