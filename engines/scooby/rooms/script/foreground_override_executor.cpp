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

#include "scooby/rooms/script/foreground_override_executor.h"

#include "common/scummsys.h"

#include "common/array.h"
#include "common/endian.h"

#include "scooby/common/span_utils.h"
#include "scooby/compression/ring_lz_decoder.h"
#include "scooby/graphics/genesis_asset_decoder.h"
#include "scooby/graphics/tile_layer.h"

namespace Scooby {
void RoomScriptForegroundOverrideExecutor::scriptAction07FlashlightModeOn() { // maze sequence. maybe
	while (_state.actorTileUploadPendingFlags != 0) {
		if (!_waitForRoomVerticalBlank()) {
			return;
		}
	}

	setFlag(_state.interactionFlags, kInteractionForegroundOverrideMask);

	Common::Array<uint8> packedTiles = decompressRingLz(
		_rom, kTileStreamOffset);
	uint16 tileBaseAttribute = _state.roomDynamicTileBaseAttribute;
	_scene.loadTilesAt(makeSpan(packedTiles), tileBaseAttribute & kTileIndexMask);

	_scene.fillLayer(
		decodeTileCell(static_cast<uint16>(tileBaseAttribute + 1)),
		TileLayer::Foreground);

	Common::Array<uint8> packedForeground =
		toArray(_rom.readBytes(kForegroundMapOffset, kForegroundMapColumnCount * kForegroundMapRowCount *
												 static_cast<int>(sizeof(uint16))));
	for (size_t byteOffset = 0; byteOffset < packedForeground.size(); byteOffset += sizeof(uint16)) {
		WRITE_BE_UINT16(&packedForeground[byteOffset],
			static_cast<uint16>(READ_BE_UINT16(&packedForeground[byteOffset]) +
								tileBaseAttribute));
	}

	_scene.loadLayerRows(makeSpan(packedForeground), TileLayer::Foreground, 0, 0,
						 kForegroundMapColumnCount, kForegroundMapRowCount);
}

void RoomScriptForegroundOverrideExecutor::scriptAction08FlashlightModeOff() {
	clearFlag(_state.interactionFlags, kInteractionForegroundOverrideMask);
}
} // namespace Scooby
