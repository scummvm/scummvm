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
#include "mm/mm2/maps/events.h"

namespace MM {
namespace MM2 {
namespace Maps {

bool scanTileEvents(const byte *events, uint size, byte x, byte y, byte facing, TileEventScan &result) {
	byte facingMask;
	switch (facing) {
	case 'N':
		facingMask = 0x80;
		break;
	case 'E':
		facingMask = 0x40;
		break;
	case 'S':
		facingMask = 0x20;
		break;
	case 'W':
		facingMask = 0x10;
		break;
	default:
		return false;
	}
	if (!events || x >= 16 || y >= 16)
		return false;
	result = {0, false, 0, 0};
	const byte currentTile = y * 16 + x;
	while (result.nextOffset <= size && size - result.nextOffset >= 3) {
		const byte tile = events[result.nextOffset];
		const byte selector = events[result.nextOffset + 1];
		const byte directions = events[result.nextOffset + 2];
		result.nextOffset += 3;
		if (tile == currentTile) {
			++result.matchingTileCount;
			if (directions & facingMask) {
				result.hasScript = true;
				result.scriptSelector = selector;
				return true;
			}
		}
		if (!(tile | selector | directions))
			return true;
	}
	return false;
}

bool locateEventScript(const byte *events, uint size, byte selector, EventScriptLocation &result) {
	if (!events)
		return false;
	uint offset = 0;
	for (;;) {
		if (offset > size || size - offset < 3)
			return false;
		const bool terminator = !(events[offset] | events[offset + 1] | events[offset + 2]);
		offset += 3;
		if (terminator)
			break;
	}
	if (offset > size || size - offset < 2)
		return false;
	const uint end = offset + READ_LE_UINT16(events + offset);
	const uint start = offset + 2;
	if (end > size || start > 0xffff || end > 0xffff)
		return false;
	uint cursor = start;
	uint16 remaining = (int8)selector;
	while (remaining) {
		while (cursor < size && events[cursor] != 0xff)
			++cursor;
		if (cursor == size)
			return false;
		++cursor;
		--remaining;
	}
	if (cursor > 0xffff)
		return false;
	result.start = start;
	result.end = end;
	result.cursor = cursor;
	result.hasOpcode = (int16)result.cursor < (int16)result.end;
	return true;
}

bool PlayEventBlocks::getPlayEventBlock(const byte *&data, uint &size) {
	if (!_loaded)
		return false;
	data = _buffers[_current].data();
	size = _buffers[_current].size();
	return true;
}

bool PlayEventBlocks::loadPlayEventBlock(byte mapIndex, bool outdoor) {
	const uint next = _loaded ? 1 - _current : _current;
	if (!_world.loadMapEvents(mapIndex, outdoor, _buffers[next]))
		return false;
	_current = next;
	_loaded = true;
	return true;
}

} // namespace Maps
} // namespace MM2
} // namespace MM
