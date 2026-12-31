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

#include "scooby/rooms/interface_transition_executor.h"

#include "scooby/common/span_utils.h"
#include "scooby/graphics/genesis_asset_decoder.h"

namespace Scooby {

void RoomInterfaceTransitionExecutor::executeRoomScriptAction1D() {
	setFlag(_state.progressStateBytes[0], kProgressInterfaceHiddenMask);

	while (_state.roomInterfaceTransitionCountdown >= 0) {
		if (!_waitForRoomVerticalBlank()) {
			return;
		}
	}

	bool savedTileBlockOnRight = saveAndClearInteractionTileBlock();

	_state.roomInterfaceTransitionCountdown = 0x10;

	while (true) {
		_actorAnimator.updateActorAnimationFrames();
		if (_state.roomInterfaceTransitionCountdown < 0) {
			break;
		}

		if (!_waitForRoomVerticalBlank()) {
			return;
		}
	}

	_state.savedInteractionTileBlockOnRight = savedTileBlockOnRight;
}

void RoomInterfaceTransitionExecutor::finishRoomStartup() {
	Optional<bool> savedBlockOnRight = _state.savedInteractionTileBlockOnRight;

	_state.roomInterfaceTransitionCountdown = 0x10;
	while (true) {
		_actorAnimator.updateActorAnimationFrames();
		if (_state.roomInterfaceTransitionCountdown < 0) {
			break;
		}

		if (!_waitForRoomVerticalBlank()) {
			return;
		}
	}

	if (savedBlockOnRight.hasValue()) {
		_scene.loadLayerRows(_graphicsWorkspace.interfaceTileBlock(), TileLayer::Interface,
							 savedBlockOnRight.value() ? kRightInterfaceBlockStartColumn : 0,
							 kInterfaceBlockStartRow, kInterfaceBlockColumnCount, kInterfaceBlockRowCount);
	} else {
		for (int row = 0; row < kInterfaceBlockRowCount; ++row) {
			_scene.overwritePackedPatternBytes(
				_graphicsWorkspace.interfaceTileBlock().subspan(row * kInterfaceBlockRowByteCount,
															  kInterfaceBlockRowByteCount),
				row * kPatternDestinationRowByteStride);
		}
	}

	int firstMaskTileIndex = (_state.interfaceTileAttributes & kInterfaceTileIndexMask) +
							 kInterfaceMaskTileBaseDelta;
	Common::Array<uint8> binaryMaskTiles =
		colorise4bppMaskTiles(_rom, kMaskNonzeroPaletteIndex, kMaskZeroPaletteIndex);
	_scene.loadTilesAt(makeSpan(binaryMaskTiles), firstMaskTileIndex);

	clearFlag(_state.progressStateBytes[0], kProgressInterfaceHiddenMask);
}

bool RoomInterfaceTransitionExecutor::saveAndClearInteractionTileBlock() {
	clearFlag(_state.displayFlags, kDisplayInteractionCursorMask);
	bool savedBlockOnRight = flagIsClear(_state.displayFlags, kDisplayInventoryShownMask);
	int startColumn = savedBlockOnRight ? kRightInterfaceBlockStartColumn : 0;

	_scene.copyPackedLayerRows(_graphicsWorkspace.interfaceTileBlock(), TileLayer::Interface,
							   startColumn,
							   kInterfaceBlockStartRow, kInterfaceBlockColumnCount, kInterfaceBlockRowCount);

	uint16 replacementCellWord = static_cast<uint16>(
		(_state.interfaceTileAttributes & kInterfaceTileIndexMask) + kInterfaceMaskTileBaseDelta);
	TileCell replacementCell = decodeTileCell(replacementCellWord);
	_scene.fillLayerRows(replacementCell, TileLayer::Interface, startColumn, kInterfaceBlockStartRow,
						 kInterfaceBlockColumnCount, kInterfaceBlockRowCount);
	return savedBlockOnRight;
}
} // namespace Scooby
