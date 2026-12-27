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

#ifndef HOLLYWOOD_TNBT_WALK_H
#define HOLLYWOOD_TNBT_WALK_H

#include "common/array.h"
#include "common/rect.h"

namespace Hollywood {

class ChunkArchive;

namespace NextBigThing {

class RoomMap;
struct RoomInfo;

struct WalkWaypoint {
	Common::Point position;
	// The scene can fix the direction of a leg.
	byte facing;
	// There are twice as many steps when the height of the player changes by this much.
	uint climb;

	WalkWaypoint(Common::Point p, byte direction, uint change) : position(p), facing(direction), climb(change) {}
};

// Chunk 3 of a room gives the points to cross from a zone to the next one, and the zones on the way to any other.
class WalkMap {
public:
	bool load(ChunkArchive &archive, uint chunk);
	void findPath(const RoomInfo &room, const RoomMap &map, Common::Point start, byte startZone, Common::Point target,
			Common::Array<WalkWaypoint> &path) const;
	// Move a target to the nearest floor, up or down.
	static void projectToFloor(const RoomMap &map, const Common::Rect &limits, Common::Point &target);

private:
	enum { kZoneCount = 32, kPointCount = 20, kRouteLength = 30 };

	// The point to cross that is the nearest to the start, and also to the target when there is one.
	Common::Point crossing(byte from, byte to, Common::Point start, const Common::Point *target = nullptr) const;
	byte route(byte from, byte to, uint step) const;
	bool isStraight(const RoomMap &map, Common::Point start, Common::Point target) const;

	Common::Array<byte> _data;
};

class WalkPath {
public:
	static const uint kFrameDuration = 80;

	void reset(Common::Point position, byte frame = 0);
	Common::Array<WalkWaypoint> &waypoints() { return _waypoints; }
	// The strides are for a player of full height, clockwise from north.
	void start(const RoomInfo &room, const RoomMap &map, const byte *strides, byte facing, byte arrivalFacing, bool stop = true);
	// Go on at once to the last steps, or to the end.
	void skipTo(uint left, Common::Point &position, byte &facing);
	void finish(Common::Point &position, byte &facing) { skipTo(0, position, facing); }
	// Advance the walk and return the number of foot contacts.
	uint advance(uint elapsed, Common::Point &position, byte &facing);
	bool active() const { return _index < _steps.size(); }
	uint stepsLeft() const { return _steps.size() - _index; }
	bool goesTo(Common::Point target) const { return active() && _steps.back().position == target; }
	byte frame() const { return _frame; }
	// The sides are only for walking.
	static byte facingTo(Common::Point position, Common::Point target, bool sides);

private:
	struct Step {
		Common::Point position;
		byte facing, frame;
	};

	void append(Step &step, byte frame);
	void appendTurn(Step &step, byte facing);
	void appendLeg(Step &step, Common::Point target, const Common::Array<float> &strides);
	// The length of each stride of a leg: they get shorter as the player goes away.
	static Common::Array<float> findStrides(byte frame, float distance, float stride, int height, int targetHeight, uint climb);

	Common::Point _position;
	Common::Array<WalkWaypoint> _waypoints;
	Common::Array<Step> _steps;
	uint _index = 0, _elapsed = 0;
	byte _frame = 0;
};

} // End of namespace NextBigThing
} // End of namespace Hollywood

#endif
