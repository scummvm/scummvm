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

/**
 * Result of scanning three-byte tile entries up to the first facing match or terminator.
 */
struct TileEventScan {
	byte matchingTileCount; ///< Entries seen at this position, including those facing the wrong way.
	bool hasScript;         ///< A position and direction both matched.
	byte scriptSelector;    ///< Script number from the matching entry; only valid if hasScript.
	uint nextOffset;        ///< Byte offset just past the last entry examined.
};

/**
 * Offsets relative to the beginning of an event block, not to the selected script.
 */
struct EventScriptLocation {
	uint16 start;   ///< First byte after the script length word.
	uint16 end;     ///< Exclusive limit computed from that word.
	uint16 cursor;  ///< First opcode after skipping the preceding 0xff-terminated scripts.
	bool hasOpcode; ///< The cursor precedes the limit in the original signed 16-bit comparison.
};

/**
 * Access to the active map or library event block.
 */
class EventBlockServices {
public:
	/**
	 * Allow an event block provider to be destroyed through the script service interface.
	 */
	virtual ~EventBlockServices() {}

	/**
	 * Return a borrowed byte range for the current block, or false before the first load.
	 */
	virtual bool getPlayEventBlock(const byte *&data, uint &size) = 0;

	/**
	 * Select the indoor or outdoor event data for a map. Return false if loading fails.
	 */
	virtual bool loadPlayEventBlock(byte mapId, bool outdoor) = 0;
};

/**
 * Loads into the inactive buffer so a failed load preserves the current event block.
 */
class PlayEventBlocks : public EventBlockServices {
public:
	/**
	 * Borrow the map data source for subsequent indoor and outdoor event loads.
	 */
	explicit PlayEventBlocks(const MapData &world) : _world(world) {}

	/**
	 * Borrow the current buffer, initially empty before a successful load.
	 */
	const Common::Array<byte> &current() const { return _buffers[_current]; }

	/**
	 * Expose the active block's data and byte count. Return false until a load succeeds.
	 */
	bool getPlayEventBlock(const byte *&data, uint &size) override;

	/**
	 * Check whether any event block has been loaded successfully.
	 */
	bool isLoaded() const { return _loaded; }

	/**
	 * Decode the requested map into the alternate buffer and switch buffers only on success.
	 */
	bool loadPlayEventBlock(byte mapIndex, bool outdoor) override;

private:
	const MapData &_world;           ///< Map data borrowed from the engine.
	Common::Array<byte> _buffers[2]; ///< Alternating blocks keep the previous script readable during a load.
	uint _current = 0;               ///< Index of the last successfully loaded buffer.
	bool _loaded = false;            ///< True once a block has been loaded.
};

/**
 * Stop at a matching position and facing or the zero terminator. A successful scan
 * can have no script; check result.hasScript separately.
 */
bool scanTileEvents(const byte *events, uint size, byte x, byte y, byte facing, TileEventScan &result);

/**
 * Find the selected script after the tile table. Reject truncated offsets and missing delimiters.
 */
bool locateEventScript(const byte *events, uint size, byte selector, EventScriptLocation &result);

} // namespace Maps
} // namespace MM2
} // namespace MM

#endif
