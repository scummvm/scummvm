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

#ifndef SCOOBY_GRAPHICS_SHARED_WORKSPACE_H
#define SCOOBY_GRAPHICS_SHARED_WORKSPACE_H

#include "common/scummsys.h"
#include "common/algorithm.h"

#include "common/array.h"

#include "scooby/common/span_utils.h"

// Shared working memory used by the original game engine to unpack tiles or backup the tile attribute data

namespace Scooby {

class SharedGraphicsWorkspace {
public:
	SharedGraphicsWorkspace() : _bytes(kInventoryPatternByteCount) {
		Common::fill(_bytes.begin(), _bytes.end(), 0);
	}

	Span<uint8> interfaceTileBlock() {
		return Span<uint8>(_bytes.data(), kInterfaceTileBlockByteCount);
	}

	Span<uint8> inventoryPatterns() {
		return Span<uint8>(_bytes.data(), _bytes.size());
	}

private:
	static const size_t kInterfaceTileBlockByteCount = 0x180;
	static const size_t kInventoryPatternByteCount = 0xC00;

	Common::Array<uint8> _bytes;
};
} // namespace Scooby

#endif // SCOOBY_GRAPHICS_SHARED_WORKSPACE_H
