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

#ifndef HOLLYWOOD_RUNAWAY_NAVIGATION_H
#define HOLLYWOOD_RUNAWAY_NAVIGATION_H

#include "common/array.h"
#include "common/rect.h"

namespace Hollywood {

class ChunkArchive;

byte runawayFacingTo(Common::Point position, Common::Point target);

struct RunawayWalkWaypoint {
	Common::Point position;
	float scale = 1.0f;
	float fromScale = 0.0f;
	byte fromZone, toZone;
	byte facing = 0xff;
	int8 stride = -1;

	explicit RunawayWalkWaypoint(Common::Point p, byte from = 0, byte to = 0) : position(p), fromZone(from), toZone(to) {}
};

class RunawayWalkMap {
public:
	enum ZoneCount { kOriginalZones = 21, kSequelZones = 51 };
	static uint pointDataSize(ZoneCount zones);
	static uint routeDataSize(ZoneCount zones);

	RunawayWalkMap(int width, int height, const Common::Array<byte> &mask, const Common::Array<byte> &maps,
			const Common::Array<byte> *routes = nullptr, ZoneCount zoneCount = kOriginalZones, byte fallbackZone = 0);

	// Only the first lookup table describes the floor. Keep the room's tables
	// intact for scripted walks, hotspot tests and drawing.
	template<class CanWalk>
	void restrictZones(CanWalk canWalk) {
		for (byte &zone : _zones) {
			if (zone && !canWalk(zone))
				zone = 0;
		}
	}

	void findPath(Common::Point start, Common::Point target, Common::Array<RunawayWalkWaypoint> &path) const;
	bool projectToFloor(Common::Point &target) const;

private:
	bool walkable(int x, int y) const;
	bool clearPath(Common::Point start, Common::Point end) const;
	byte nearestZone(Common::Point position) const;
	bool findZonePath(Common::Point start, Common::Point target, Common::Array<RunawayWalkWaypoint> &path) const;
	int _width, _height;
	const Common::Array<byte> &_mask;
	byte _zones[256];
	const Common::Array<byte> *_routes;
	ZoneCount _zoneCount;
	byte _fallbackZone;
};

bool loadRunawayMask(ChunkArchive &archive, int width, int height, Common::Array<byte> &mask, Common::Array<byte> &maps, uint chunk = 1);
bool decodeRunawayMask(const Common::Array<byte> &packed, int width, int height, Common::Array<byte> &mask);
bool loadRunawayWalkMap(ChunkArchive &archive, int width, int height, Common::Array<byte> &mask, Common::Array<byte> &maps,
	Common::Array<byte> &routes, uint maskChunk = 1, uint routeChunk = 3,
	RunawayWalkMap::ZoneCount zones = RunawayWalkMap::kOriginalZones);

class RunawayWalkPath {
public:
	enum Style { kRetail, kMuseum, kTurtle };
	static const uint kFrameDuration = 60;
	explicit RunawayWalkPath(Common::Point position = Common::Point()) : _position(position) {}
	void reset(Common::Point position, byte frame = 0);
	void startInPlace(Common::Point position, byte facing, const byte *frames, uint count);
	void clear();

	void findPath(const RunawayWalkMap &map, Common::Point target);
	template<class Scale>
	void findPath(const RunawayWalkMap &map, Common::Point target, Scale scale) {
		findPath(map, target);
		for (RunawayWalkWaypoint &point : _waypoints)
			point.scale = scale(point.position);
	}

	void setTarget(Common::Point target);
	Common::Array<RunawayWalkWaypoint> &waypoints() { return _waypoints; }
	void start(byte facing, byte arrivalFacing, float startScale, Style style = kRetail, bool stop = true);
	void finish(Common::Point &position, byte &facing);
	// Advance the original 60 ms cels and return the number of foot contacts.
	uint advance(uint elapsed, Common::Point &position, byte &facing);
	bool active() const { return _index < _steps.size(); }
	bool isHeadingTo(Common::Point target) const { return active() && !_waypoints.empty() && _waypoints.back().position == target; }
	bool isSingleStep() const;
	byte frame() const { return _frame; }
	byte zone() const { return _zone; }
	uint timeToNextFrame() const { return kFrameDuration - _elapsed; }

private:
	struct Step {
		Common::Point position;
		byte facing, frame, zone = 0;
		Step(Common::Point p, byte direction, byte cel) : position(p), facing(direction), frame(cel) {}
	};
	void appendFrame(Step &step, byte frame);
	void appendTurn(Step &step, byte facing);
	Common::Point _position;
	Common::Array<RunawayWalkWaypoint> _waypoints;
	Common::Array<Step> _steps;
	uint _index = 0, _elapsed = 0;
	byte _frame = 0, _zone = 0;
	bool _footContact = false;
};

class RunawayCamera {
public:
	void reset() { _elapsed = 0; }
	static Common::Point followWalk(Common::Point camera, Common::Point previous, Common::Point position, int height, bool fast);
	Common::Point followIdle(Common::Point camera, Common::Point position, int height, uint elapsed);

private:
	uint _elapsed = 0;
};

} // End of namespace Hollywood

#endif // HOLLYWOOD_RUNAWAY_NAVIGATION_H
