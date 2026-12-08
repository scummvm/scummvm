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
#include "mm/mm2/data/persistent_state.h"

namespace MM {
namespace MM2 {
namespace Data {

bool transferPersistentState(byte *resident, uint residentSize, byte *stream,
		uint streamSize, bool load) {
	struct Block { uint16 offset, size; };
	static const Block blocks[] = {
		{0x3a2, 20}, {0x3b6, 20}, {0x416, 16}, {0x426, 2},
		{0x3ca, 2}, {0x3cc, 2}, {0x40e, 2}, {0x410, 2}, {0x412, 2},
		{0x968c, 1920}, {0x3ec, 10}, {0x3f6, 24}, {0x3dc, 4},
		{0x3ce, 1}, {0x3d0, 12}, {0x3e0, 11}, {0x414, 2}
	};
	if (!resident || !stream || streamSize < 0x804 || residentSize < 0x9e0c)
		return false;
	uint streamOffset = 0;
	for (const Block &block : blocks) {
		if (load)
			Common::copy(stream + streamOffset, stream + streamOffset + block.size, resident + block.offset);
		else
			Common::copy(resident + block.offset, resident + block.offset + block.size, stream + streamOffset);
		streamOffset += block.size;
	}
	return true;
}

} // namespace Data
} // namespace MM2
} // namespace MM
