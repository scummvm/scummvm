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

#ifndef MAGICTURN_PATHMANAGER_H
#define MAGICTURN_PATHMANAGER_H

#include "common/array.h"

#include "math/vector3d.h"

namespace Common {
class Serializer;
}

namespace MagicTurn {

/**
 * The paths followed by the objects and by the camera (data.mbc)
 *
 * A path is an array of numbers: a header, which only matters to the scripts, then the points.
 * The scripts also use the paths as tables of numbers and as bounding boxes.
 */
class PathManager {
public:
	struct PathPoint {
		Math::Vector3d position;
		Math::Vector3d angles;
		int userValue; // Its meaning depends on the path
	};

	PathManager();

	/** Get a number of a path. Returns 0 after its end. */
	float getValue(int path, int index) const;
	int getSize(int path) const { return getPath(path).values.size(); }

	/** Get the length of a path in the world */
	float getLength(int path) const { return getPath(path).length; }

	int getPointCount(int path) const;
	Math::Vector3d getPoint(int path, int index) const;
	float getUserValue(int path, int index) const { return getValue(path, kHeaderSize + index * kPointSize + kUserValueOffset); }

	/** Get the point at a distance from the start of a path */
	PathPoint interpolate(int path, float distance) const;

	/** Check if a position is inside the bounding box of the first two points of a path */
	bool isInBox(int path, const Math::Vector3d &position) const;

private:
	enum {
		kHeaderSize = 10,
		kPointSize = 7,
		kAnglesOffset = 3,
		kUserValueOffset = 6
	};

	/** The part of a path between two points */
	struct Segment {
		Math::Vector3d movement;
		Math::Vector3d rotation;
		float start; // Distance from the start of the path
		float length;
	};

	struct Path {
		Common::Array<float> values;
		Common::Array<Segment> segments;
		float length;
	};

	const Path &getPath(int path) const;
	static Math::Vector3d getVector(const Path &path, int point, int offset);
	static void computeSegments(Path &path);

	Common::Array<Path> _paths;
};

/** The recorded movements of the player that are replayed by the cutscenes (path*.dat) */
class ReadPathManager {
public:
	ReadPathManager() : _number(-1) {}

	void open(int number);
	void close();

	/** Get the state of the player at a frame. Returns false after the end of the recording. */
	bool read(int frame, Math::Vector3d &position, Math::Vector3d &angles) const;

	void syncGame(Common::Serializer &s);

private:
	enum {
		kFrameSize = 6
	};

	int _number; // -1 if there is no open recording
	Common::Array<float> _values;
};

} // End of namespace MagicTurn

#endif // MAGICTURN_PATHMANAGER_H
