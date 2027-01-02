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

#include "common/algorithm.h"
#include "common/endian.h"
#include "common/file.h"
#include "hollywood/resource.h"
#include "hollywood/tnbt/room.h"
#include "hollywood/tnbt/scenes/scene.h"

namespace Hollywood {
namespace NextBigThing {

bool RoomMap::load(ChunkArchive &archive, uint chunk, int width, int height) {
	Common::Array<byte> packed;
	if (!archive.readVariableChunk(chunk, packed) || packed.size() % 4 ||
			!archive.readVariableChunk(chunk + 1, _maps) || _maps.size() != kMapCount * kMapSize)
		return false;
	_firstMaps = _maps;
	_width = width;
	_height = height;
	_areas.resize(width * height);
	uint offset = 0;
	// Some rooms have more rows of areas than the background: like the original, stop at the last row.
	for (uint i = 0; i < packed.size() && offset < _areas.size(); i += 4) {
		const uint length = MIN<uint>(READ_LE_UINT16(&packed[i + 2]), _areas.size() - offset);
		Common::fill(_areas.begin() + offset, _areas.begin() + offset + length, READ_LE_UINT16(&packed[i]));
		offset += length;
	}
	return offset == _areas.size();
}

int RoomMap::area(Common::Point position) const {
	const bool inside = position.x >= 0 && position.x < _width && position.y >= 0 && position.y < _height;
	return inside ? _areas[position.y * _width + position.x] : -1;
}

byte RoomMap::at(Map map, Common::Point position) const {
	const int index = area(position);
	return index < 0 ? 0 : _maps[map * kMapSize + index];
}

byte RoomMap::firstZone(Common::Point position) const {
	const int index = area(position);
	return index < 0 ? 0 : _firstMaps[index];
}

void RoomMap::change(Map map, byte from, byte to) {
	for (uint i = map * kMapSize; i < (map + 1u) * kMapSize; ++i) {
		if (_firstMaps[i] == from)
			_maps[i] = to;
	}
}

bool RoomMap::contains(Map map, byte value) const {
	// The close-ups have no maps.
	if (_maps.empty())
		return false;
	const auto first = _maps.begin() + map * kMapSize, last = first + kMapSize;
	return Common::find(first, last, value) != last;
}

static Common::Point readPoint(Common::File &file) {
	const uint16 x = file.readUint16LE(), y = file.readUint16LE();
	return Common::Point(x, y);
}

static Common::Rect readRect(Common::File &file) {
	const Common::Point topLeft = readPoint(file), bottomRight = readPoint(file);
	return Common::Rect(topLeft.x, topLeft.y, bottomRight.x, bottomRight.y);
}

static void readPlanes(Common::File &file, Common::HashMap<byte, RoomInfo::Plane> &planes) {
	planes.clear();
	for (uint count = file.readByte(); count; --count) {
		RoomInfo::Plane &plane = planes[file.readByte()];
		float points[3][3];
		for (float (&point)[3] : points) {
			for (float &value : point)
				value = file.readFloatLE();
		}
		const float *origin = points[0];
		const float ax = points[1][0] - origin[0], ay = points[1][1] - origin[1], az = points[1][2] - origin[2];
		const float bx = points[2][0] - origin[0], by = points[2][1] - origin[1], bz = points[2][2] - origin[2];
		plane.x = ay * bz - az * by;
		plane.y = az * bx - ax * bz;
		plane.z = ax * by - ay * bx;
		plane.offset = -(origin[0] * plane.x + origin[1] * plane.y + origin[2] * plane.z);
		if (!plane.z)
			plane.z = 1;
	}
}

bool RoomInfo::load(const Room &room) {
	Common::File file;
	if (!file.open("RESOURCE.TAB"))
		return false;
	const uint count = file.readByte();
	// The close-up of the armchair is a part of the dining room, and it is not in the file.
	const uint described = room.id == kArmchair ? kDiningRoom : room.id;
	uint index = 0;
	while (index < count && file.readUint16LE() != described)
		++index;
	if (index == count || !file.seek(1 + count * 2 + index * 4) || !file.seek(file.readUint32LE()))
		return false;

	id = room.id;
	width = file.readUint16LE();
	height = file.readUint16LE();
	scrolling = readRect(file);
	scrollingPlayer = readRect(file);
	readPlanes(file, heights);
	readPlanes(file, slopes);
	const uint groups = file.readByte();
	if (groups > kLightGroups)
		return false;
	for (uint group = 0; group < kLightGroups; ++group) {
		lights[group].clear();
		for (uint entries = group < groups ? file.readByte() : 0; entries; --entries) {
			Light &light = lights[group][file.readByte()];
			for (uint16 (&corner)[3] : light.corners) {
				for (uint16 &color : corner)
					color = file.readUint16LE();
			}
			file.read(light.shadow, sizeof(light.shadow));
		}
	}

	for (uint spot = 0; spot < kHotspotCount; ++spot) {
		hotspots[spot] = Hotspot();
		hotspots[spot].name = spot;
	}
	for (uint entries = file.readByte(); entries; --entries) {
		const uint spot = file.readByte();
		if (spot >= kHotspotCount)
			return false;
		Hotspot &hotspot = hotspots[spot];
		hotspot.verbs = file.readByte();
		hotspot.verb = file.readByte();
		hotspot.arrow = file.readByte();
		hotspot.arrowDirection = file.readByte();
		hotspot.walkPoint = readPoint(file);
		hotspot.turnPoint = readPoint(file);
		hotspot.markerPoint = readPoint(file);
		hotspot.namePoint = readPoint(file);
		file.skip(3);
		hotspot.facing = file.readByte();
		hotspot.leavesAtOnce = file.readByte();
		file.skip(1);
	}
	// The scenes know what each action does. The number of its function in the original is not needed.
	for (uint items = 0; items < 2; ++items) {
		for (uint entries = file.readByte(); entries; --entries) {
			const uint spot = file.readByte(), action = file.readByte();
			file.skip(2);
			const byte approach = file.readByte();
			if (spot >= kHotspotCount || (!items && action >= ARRAYSIZE(hotspots[spot].approaches)))
				return false;
			if (items)
				hotspots[spot].itemApproaches[action] = approach;
			else
				hotspots[spot].approaches[action] = approach;
		}
	}
	// What the program of the original knows.
	_room = &room;
	texts = id;
	background = 0;
	maps = 1;
	routes = 3;
	hasPlayer = room.sprites >= 0;
	sprites = hasPlayer ? room.sprites : 0;
	floor = Common::Rect(room.floor.left, room.floor.top, room.floor.right ? room.floor.right + 1 : width,
		room.floor.bottom ? room.floor.bottom + 1 : height);
	covers.clear();
	for (byte cover : room.covers) {
		if (cover)
			covers.push_back(cover);
	}
	for (uint i = 0; i < room.exitCount; ++i)
		hotspots[room.exits[i].spot].exit = room.exits[i].room * 10 + room.exits[i].way;
	followsZones = false;
	turns.clear();
	return !file.err() && !file.eos();
}

const Entrance *RoomInfo::findEntrance(uint way) const {
	for (uint i = 0; i < _room->entranceCount; ++i) {
		if (_room->entrances[i].way == way)
			return &_room->entrances[i];
	}
	return nullptr;
}

static int scroll(int position, int first, int last, int cameraFirst, int cameraLast) {
	const int length = last - first;
	return CLIP<int>(cameraFirst + (length ? (position - first) * (cameraLast - cameraFirst) / length : 0), cameraFirst, cameraLast);
}

Common::Point RoomInfo::camera(Common::Point position) const {
	return Common::Point(scroll(position.x, scrollingPlayer.left, scrollingPlayer.right, scrolling.left, scrolling.right),
		scroll(position.y, scrollingPlayer.top, scrollingPlayer.bottom, scrolling.top, scrolling.bottom));
}

uint RoomInfo::playerHeight(const RoomMap &map, Common::Point position) const {
	// In front of the mansion the road goes up and then down.
	const byte plane = id == kMansion ? position.x > 1900 : map.at(RoomMap::kHeight, position);
	// Like the original, where a plane goes below zero the player has the full height.
	const uint16 thousandths = (int)heights.getValOrDefault(plane).at(position);
	return id == 304 || id == 309 ? thousandths : MIN<uint>(thousandths, 1000);
}

float RoomInfo::playerSlope(const RoomMap &map, Common::Point position) const {
	return slopes.getValOrDefault(map.at(RoomMap::kSlope, position)).at(position);
}

RoomInfo::PlayerLight RoomInfo::playerLight(const RoomMap &map, Common::Point position) const {
	PlayerLight result = {};
	for (float (&corner)[3] : result.corners) {
		for (float &color : corner)
			color = 1;
	}
	uint shadows = 0;
	for (uint group = 0; group < kLightGroups; ++group) {
		const byte index = map.at((RoomMap::Map)(RoomMap::kLight + group), position);
		if (!lights[group].contains(index))
			continue;
		const Light &light = lights[group][index];
		for (uint corner = 0; corner < 4; ++corner) {
			for (uint color = 0; color < 3; ++color)
				result.corners[corner][color] *= light.corners[corner][color] / 255.0f;
		}
		// The first group has no shadow.
		if (!group)
			continue;
		++shadows;
		for (uint i = 0; i < 4; ++i)
			result.shadow[i] += light.shadow[i];
	}
	for (float &value : result.shadow)
		value /= MAX(1u, shadows);
	return result;
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
