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

#include "common/debug.h"
#include "common/file.h"
#include "common/textconsole.h"
#include "common/util.h"

#include "magicturn/detection.h"
#include "magicturn/pathmanager.h"
#include "magicturn/serializer.h"

namespace MagicTurn {

PathManager::PathManager() {
	const uint kOffsetCount = 1000;
	Common::File file;
	if (!file.open("data.mbc"))
		error("Could not open data.mbc");

	// Each path ends where the next one starts
	uint32 offsets[kOffsetCount];
	for (uint i = 0; i < kOffsetCount; i++)
		offsets[i] = file.readUint32LE();
	if (file.eos() || offsets[kOffsetCount - 1] - offsets[0] > file.size() / 4 - kOffsetCount)
		error("data.mbc is too short");

	_paths.resize(kOffsetCount - 1);
	for (uint i = 0; i < _paths.size(); i++) {
		if (offsets[i] > offsets[i + 1])
			error("Invalid offset of path %d", i);
		Path &path = _paths[i];
		path.values.resize(offsets[i + 1] - offsets[i]);
		for (float &value : path.values)
			value = file.readFloatLE();
		computeSegments(path);
	}
}

void PathManager::computeSegments(Path &path) {
	path.length = 0.0f;
	const int count = ((int)path.values.size() - kHeaderSize) / kPointSize;
	for (int i = 0; i + 1 < count; i++) {
		Segment segment;
		segment.movement = getVector(path, i + 1, 0) - getVector(path, i, 0);
		segment.rotation = getVector(path, i + 1, kAnglesOffset) - getVector(path, i, kAnglesOffset);
		for (int j = 0; j < 3; j++) {
			const float angle = segment.rotation.getValue(j);
			if (angle > (float)M_PI)
				segment.rotation.setValue(j, angle - 2.0f * (float)M_PI);
			else if (angle < -(float)M_PI)
				segment.rotation.setValue(j, angle + 2.0f * (float)M_PI);
		}
		segment.start = path.length;
		segment.length = segment.movement.getMagnitude();
		path.length += segment.length;
		path.segments.push_back(segment);
	}
}

const PathManager::Path &PathManager::getPath(int path) const {
	if (path < 0 || (uint)path >= _paths.size())
		error("Invalid path %d", path);
	return _paths[path];
}

Math::Vector3d PathManager::getVector(const Path &path, int point, int offset) {
	const float *values = &path.values[kHeaderSize + point * kPointSize + offset];
	return Math::Vector3d(values[0], values[1], values[2]);
}

float PathManager::getValue(int path, int index) const {
	const Common::Array<float> &values = getPath(path).values;
	return index >= 0 && (uint)index < values.size() ? values[index] : 0.0f;
}

int PathManager::getPointCount(int path) const {
	return MAX<int>(getSize(path) - kHeaderSize, 0) / kPointSize;
}

Math::Vector3d PathManager::getPoint(int path, int index) const {
	if (index < 0 || index >= getPointCount(path))
		error("Invalid point %d of path %d", index, path);
	return getVector(getPath(path), index, 0);
}

PathManager::PathPoint PathManager::interpolate(int pathNumber, float distance) const {
	const Path &path = getPath(pathNumber);
	if (path.segments.empty())
		error("Path %d has no segments", pathNumber);
	uint index = 0;
	while (index + 1 < path.segments.size() && path.segments[index + 1].start <= distance)
		index++;

	const Segment &segment = path.segments[index];
	const float amount = segment.length > 0.0f ? (distance - segment.start) / segment.length : 0.0f;
	PathPoint point;
	point.position = getVector(path, index, 0) + segment.movement * amount;
	point.angles = getVector(path, index, kAnglesOffset) + segment.rotation * amount;
	point.userValue = (int)getUserValue(pathNumber, index);
	return point;
}

bool PathManager::isInBox(int path, const Math::Vector3d &position) const {
	const Math::Vector3d a = getPoint(path, 0);
	const Math::Vector3d b = getPoint(path, 1);
	for (int i = 0; i < 3; i++) {
		const float value = position.getValue(i);
		if (value < MIN(a.getValue(i), b.getValue(i)) || value > MAX(a.getValue(i), b.getValue(i)))
			return false;
	}
	return true;
}

void ReadPathManager::open(int number) {
	_number = number;
	const Common::Path filename(Common::String::format("path%d.dat", number));
	Common::File file;
	if (!file.open(filename))
		error("Could not open %s", filename.toString().c_str());
	debugC(kDebugLoading, "Loading recording %s", filename.toString().c_str());
	_values.resize(file.size() / 4);
	for (float &value : _values)
		value = file.readFloatLE();
}

void ReadPathManager::close() {
	_number = -1;
	_values.clear();
}

bool ReadPathManager::read(int frame, Math::Vector3d &position, Math::Vector3d &angles) const {
	if (frame < 0 || (uint)(frame + 1) * kFrameSize > _values.size())
		return false;
	const float *values = &_values[frame * kFrameSize];
	position.set(values[0], values[1], values[2]);
	angles.set(values[3], values[4], values[5]);
	return true;
}

void ReadPathManager::syncGame(Common::Serializer &s) {
	s.syncAsSint32LE(_number);
	if (s.isLoading()) {
		if (_number >= 0)
			open(_number);
		else
			close();
	}
}

} // End of namespace MagicTurn
