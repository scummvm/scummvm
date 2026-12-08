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
 */

#include "common/algorithm.h"
#include "common/array.h"
#include "common/endian.h"
#include "mm/mm2/maps/map_data.h"
#include "mm/mm2/utils/lzw.h"
#include "mm/mm2/utils/resource_file.h"

namespace MM {
namespace MM2 {
namespace Maps {

bool MapData::load() {
	Common::Array<byte> compressedAttributes;
	_attributes.clear();
	_mapFile.clear();
	if (!readResource("attrib.dat", "ATTRIB.DAT", compressedAttributes) ||
			compressedAttributes.size() < 4 || !readResource("map.dat", "MAP.DAT", _mapFile))
		return false;
	const uint32 expectedSize = READ_LE_UINT32(compressedAttributes.data());
	_attributes = decompressLzw(compressedAttributes.data() + 4,
		compressedAttributes.size() - 4);
	return _attributes.size() == expectedSize;
}

bool MapData::loadMapLayer(byte mapIndex, uint layerOffset, byte *destination) const {
	const uint index = mapIndex & 0x3f;
	if (!destination || (layerOffset != 0 && layerOffset != 0x100) || _mapFile.size() < 2)
		return false;
	const uint tableSize = READ_LE_UINT16(_mapFile.data());
	if (tableSize > _mapFile.size() || index * 2 + 2 > tableSize)
		return false;
	const uint offset = READ_LE_UINT16(&_mapFile[index * 2]);
	if (offset + 4 > _mapFile.size())
		return false;
	const Common::Array<byte> decoded = decompressLzw(
		&_mapFile[offset + 4], _mapFile.size() - offset - 4);
	if (decoded.size() != 0x200)
		return false;
	Common::copy(decoded.begin() + layerOffset, decoded.begin() + layerOffset + 0x100, destination);
	return true;
}

bool MapData::loadMapEvents(byte mapIndex, bool outdoor, Common::Array<byte> &events) const {
	Common::Array<byte> file;
	events.clear();
	if (!readResource(outdoor ? "eventso.dat" : "eventsi.dat",
			outdoor ? "EVENTSO.DAT" : "EVENTSI.DAT", file) || file.size() < 0x11c || mapIndex >= 71)
		return false;
	const uint32 offset = READ_LE_UINT32(&file[mapIndex * 4]);
	if (offset > file.size() || file.size() - offset < 4)
		return false;
	const uint expectedSize = READ_LE_UINT16(&file[offset]);
	events = decompressLzw(&file[offset + 4], file.size() - offset - 4);
	return events.size() == expectedSize;
}

const byte *MapData::attributesForMap(byte mapIndex) const {
	const uint offset = uint(mapIndex) * 0x40;
	return offset + 0x40 <= _attributes.size() ? &_attributes[offset] : nullptr;
}

} // namespace Maps
} // namespace MM2
} // namespace MM
