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

#ifndef MM_MM2_MAPS_MAP_DATA_H
#define MM_MM2_MAPS_MAP_DATA_H

#include "common/array.h"
#include "common/scummsys.h"

namespace MM {
namespace MM2 {
namespace Maps {

class MapData {
public:
	const byte *attributesForMap(byte mapIndex) const;

	bool getCellCeiling(byte mapIndex, byte x, byte y, bool &ceiling) const;

	bool load();

	bool loadMapEvents(byte mapIndex, bool outdoor, Common::Array<byte> &events) const;

	bool loadMapLayer(byte mapIndex, uint layerOffset, byte *destination) const;

private:
	Common::Array<byte> _attributes;
	Common::Array<byte> _mapFile;
};

} // namespace Maps
} // namespace MM2
} // namespace MM

#endif
