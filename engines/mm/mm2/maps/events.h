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

#ifndef MM_MM2_MAPS_EVENTS_H
#define MM_MM2_MAPS_EVENTS_H

#include "common/array.h"
#include "common/scummsys.h"
#include "mm/mm2/maps/map_data.h"

namespace MM {
namespace MM2 {
namespace Maps {

struct TileEventScan {
	byte matchingTileCount;
	bool hasScript;
	byte scriptSelector;
	uint nextOffset;
};

struct EventScriptLocation {
	uint16 start;
	uint16 end;
	uint16 cursor;
	bool hasOpcode;
};

class EventBlockServices {
public:
	virtual ~EventBlockServices() {}

	virtual bool getPlayEventBlock(const byte *&data, uint &size) = 0;

	virtual bool loadPlayEventBlock(byte mapId, bool outdoor) = 0;
};

class PlayEventBlocks : public EventBlockServices {
public:
	explicit PlayEventBlocks(const MapData &world) : _world(world) {}

	const Common::Array<byte> &current() const { return _buffers[_current]; }

	bool getPlayEventBlock(const byte *&data, uint &size) override;

	bool isLoaded() const { return _loaded; }

	bool loadPlayEventBlock(byte mapIndex, bool outdoor) override;

private:
	const MapData &_world;
	Common::Array<byte> _buffers[2];
	uint _current = 0;
	bool _loaded = false;
};

bool scanTileEvents(const byte *events, uint size, byte x, byte y, byte facing, TileEventScan &result);

bool locateEventScript(const byte *events, uint size, byte selector, EventScriptLocation &result);

} // namespace Maps
} // namespace MM2
} // namespace MM

#endif
