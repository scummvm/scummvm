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
 */

#include "mm/mm2/formats/world.h"

namespace MM {
namespace MM2 {
namespace Formats {

bool PlayEventBlocks::loadPlayEventBlock(byte mapIndex, bool outdoor) {
	const uint next = _loaded ? 1 - _current : _current;
	if (!_world.loadMapEvents(mapIndex, outdoor, _buffers[next]))
		return false;
	_current = next;
	_loaded = true;
	return true;
}

bool PlayEventBlocks::getPlayEventBlock(const byte *&data, uint &size) {
	if (!_loaded)
		return false;
	data = _buffers[_current].data();
	size = _buffers[_current].size();
	return true;
}

} // namespace Formats
} // namespace MM2
} // namespace MM
