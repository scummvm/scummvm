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

#include "scooby/rooms/tile_streamer.h"

#include "common/scummsys.h"

#include "common/array.h"

#include "scooby/rooms/scene_data.h"
#include "scooby/common/contracts.h"

namespace Scooby {
namespace {
const Common::Array<uint8> kEmptyPackedCell = {0, 0};
} // namespace

void RoomTileStreamer::drawRoomViewport() {
	SCOOBY_ASSERT(_state.activeRoomScene, "DrawRoomViewport requires an active room scene.");
	const RoomSceneData &room = *_state.activeRoomScene;
	uint16 cameraTileX = static_cast<uint16>(_state.cameraX) >> 3;
	uint16 cameraTileY = static_cast<uint16>(_state.cameraY) >> 3;
	uint16 sourceByteOffset = static_cast<uint16>(
		(cameraTileY * _state.roomWidthTiles + cameraTileX) * static_cast<int>(sizeof(uint16)));
	uint16 sourceRowByteStride =
		static_cast<uint16>(_state.roomWidthTiles * static_cast<int>(sizeof(uint16)));
	int destinationColumn = cameraTileX & (kNameTableColumnCount - 1);
	int destinationStartRow = (cameraTileY + 2) & (kNameTableRowCount - 1);

	publishViewport(makeSpan(room.backgroundCells), TileLayer::Background, sourceByteOffset,
					sourceRowByteStride, destinationColumn, destinationStartRow);

	publishViewport(makeSpan(room.foregroundCells), TileLayer::Foreground, sourceByteOffset,
					sourceRowByteStride, destinationColumn, destinationStartRow);

	streamRoomRightEdgeColumns();
	streamRoomLeftEdgeColumns();
	streamRoomTopEdgeRows();
	streamRoomBottomEdgeRows();
}

void RoomTileStreamer::updateScrollingAndStreamTiles() {
	if (flagIsClear(_state.videoFlags, kVideoScrollBypassMask)) {
		if (flagIsSet(_state.transitionFlags, kTransitionCameraPanActiveMask)) {
			_state.cameraX += _state.cameraPanStep;
			int cameraRemainder = _state.cameraX & 0x07;
			int crossingRemainder = static_cast<int16>(8 + _state.cameraPanStep) & 0x07;
			if (cameraRemainder == crossingRemainder) {
				if (_state.cameraPanStep < 0) {
					setFlag(_state.tileStreamingEdgeFlags, kLeftEdgeMask);
				} else {
					setFlag(_state.tileStreamingEdgeFlags, kRightEdgeMask);
				}
			}

			if (_state.cameraX == _state.cameraPanTargetX) {
				clearFlag(_state.transitionFlags, kTransitionCameraPanActiveMask);
			}
		}

		_state.backgroundHorizontalScroll = static_cast<int16>(-(_state.cameraX & 0x03FF));
		_state.foregroundHorizontalScroll = _state.backgroundHorizontalScroll;
		if (flagIsSet(_state.interactionFlags, kInteractionForegroundOverrideMask)) {
			int16 actorX = static_cast<int16>(_state.actorXFixedCoordinates[kShaggyActorSlot] >> 16);
			_state.foregroundHorizontalScroll = static_cast<int16>(actorX - _state.cameraX - 0x2C);
		}

		_state.backgroundVerticalScroll = static_cast<int16>(_state.cameraY & 0x00FF);
		_state.foregroundVerticalScroll = _state.backgroundVerticalScroll;
		if (flagIsSet(_state.interactionFlags, kInteractionForegroundOverrideMask)) {
			int16 actorY = static_cast<int16>(_state.actorYFixedCoordinates[kShaggyActorSlot] >> 16);
			_state.foregroundVerticalScroll = static_cast<int16>(-(actorY - _state.cameraY - 0x30));
		}

		if (flagIsSet(_state.roomBehaviorFlags, kRoomBehaviorVanBumpMask)) {
			bool applyPhaseOffsets = true;
			if (_state.scrollAnimationPhaseOffset < 0) {
				_state.scrollAnimationDelay--;
				if (_state.scrollAnimationDelay >= 0) {
					applyPhaseOffsets = false;
				} else {
					int8 delayIndex = static_cast<int8>(
						static_cast<uint16>(_state.scrollAnimationDelayCursor) >> 8);
					_state.scrollAnimationDelay =
						static_cast<int8>(_rom.readByte(kRoomScrollPhaseDelaysOffset + delayIndex));
					int16 nextDelayIndex = static_cast<int16>(delayIndex + 1);
					if (nextDelayIndex == kRoomScrollPhaseDelayCount) {
						nextDelayIndex = 0;
					}

					_state.scrollAnimationDelayCursor = static_cast<int16>(
						(static_cast<uint16>(_state.scrollAnimationDelayCursor) & 0x00FF) |
						((static_cast<uint16>(nextDelayIndex) & 0x00FF) << 8));
					_state.scrollAnimationPhaseOffset = 0;
				}
			}

			if (applyPhaseOffsets) {
				int16 phaseOffset = _state.scrollAnimationPhaseOffset;
				_state.scrollAnimationPhaseOffset =
					static_cast<int16>(phaseOffset + static_cast<int>(sizeof(uint16)));
				if (_state.scrollAnimationPhaseOffset == kRoomScrollPhaseTerminalOffset) {
					_state.scrollAnimationPhaseOffset = -1;
				}

				_state.foregroundVerticalScroll += _rom.readInt16(kRoomScrollPhaseOffsetsOffset + phaseOffset);
				_state.backgroundVerticalScroll += _rom.readInt16(kRoomScrollPhaseOffsetsOffset + phaseOffset + static_cast<int>(sizeof(uint16)));
			}
		}

		if (flagIsSet(_state.tileStreamingEdgeFlags, kRightEdgeMask)) {
			streamRoomRightEdgeColumns();
		}

		if (flagIsSet(_state.tileStreamingEdgeFlags, kLeftEdgeMask)) {
			streamRoomLeftEdgeColumns();
		}

		if (flagIsSet(_state.tileStreamingEdgeFlags, kTopEdgeMask)) {
			streamRoomTopEdgeRows();
		}

		if (flagIsSet(_state.tileStreamingEdgeFlags, kBottomEdgeMask)) {
			streamRoomBottomEdgeRows();
		}

		_state.tileStreamingEdgeFlags = 0;
	}

	_scene.setHorizontalOffsets(_state.foregroundHorizontalScroll, _state.backgroundHorizontalScroll);

	_scene.setVerticalOffsets(_state.foregroundVerticalScroll, _state.backgroundVerticalScroll);
}

void RoomTileStreamer::streamRoomRightEdgeColumns() {
	uint16 cameraTileX = static_cast<uint16>(_state.cameraX) >> 3;
	uint16 rightmostCameraTileX = static_cast<uint16>(_state.roomWidthTiles -
													  kViewportWidthTiles);
	if (cameraTileX != rightmostCameraTileX) {
		uint16 cameraTileY = static_cast<uint16>(_state.cameraY) >> 3;
		uint16 sourceX = static_cast<uint16>(cameraTileX + kViewportWidthTiles);

		publishVerticalEdgeColumn(sourceX, cameraTileY);
	}
}

void RoomTileStreamer::streamRoomLeftEdgeColumns() {
	uint16 cameraTileX = static_cast<uint16>(_state.cameraX) >> 3;
	if (cameraTileX != 0) {
		uint16 sourceX = static_cast<uint16>(cameraTileX - 1);
		uint16 cameraTileY = static_cast<uint16>(_state.cameraY) >> 3;

		publishVerticalEdgeColumn(sourceX, cameraTileY);
	}
}

void RoomTileStreamer::streamRoomTopEdgeRows() {
	uint16 cameraTileY = static_cast<uint16>(_state.cameraY) >> 3;
	if (cameraTileY != 0) {
		uint16 cameraTileX = static_cast<uint16>(_state.cameraX) >> 3;
		uint16 sourceX = static_cast<uint16>(cameraTileX - 1);
		uint16 sourceY = static_cast<uint16>(cameraTileY - 1);
		int destinationRow = (cameraTileY + 1) & (kNameTableRowCount - 1);

		publishHorizontalEdgeRow(sourceX, sourceY, destinationRow);
	}
}

void RoomTileStreamer::streamRoomBottomEdgeRows() {
	uint16 cameraTileY = static_cast<uint16>(_state.cameraY) >> 3;
	uint16 bottommostCameraTileY = static_cast<uint16>(_state.roomHeightTiles -
													   kViewportHeightTiles);
	if (cameraTileY != bottommostCameraTileY) {
		uint16 sourceY = static_cast<uint16>(cameraTileY + kViewportHeightTiles);
		uint16 cameraTileX = static_cast<uint16>(_state.cameraX) >> 3;
		uint16 sourceX = static_cast<uint16>(cameraTileX - 1);
		int destinationRow = (sourceY + 2) & (kNameTableRowCount - 1);

		publishHorizontalEdgeRow(sourceX, sourceY, destinationRow);
	}
}

void RoomTileStreamer::publishViewport(Span<const uint8> packedCells, TileLayer layer,
									   int sourceByteOffset, int sourceRowByteStride, int destinationColumn,
									   int destinationStartRow) {
	for (int row = 0; row < kViewportHeightTiles; ++row) {
		_scene.loadLayerRows(
			packedCells.subspan(static_cast<size_t>(sourceByteOffset + row * sourceRowByteStride),
							  static_cast<size_t>(kViewportWidthTiles *
													   static_cast<int>(sizeof(uint16)))),
			layer, destinationColumn, (destinationStartRow + row) & (kNameTableRowCount - 1),
			kViewportWidthTiles,
			1);
	}
}

void RoomTileStreamer::publishColumn(Span<const uint8> packedCells, TileLayer layer,
									 int sourceByteOffset, int sourceRowByteStride, int destinationColumn,
									 int destinationStartRow, int rowCount) {
	for (int row = 0; row < rowCount; ++row) {
		publishMapCell(packedCells, layer, sourceByteOffset + row * sourceRowByteStride, destinationColumn,
					   destinationStartRow + row);
	}
}

void RoomTileStreamer::publishHorizontalEdgeRow(uint16 sourceX, int sourceY, int destinationRow) {
	uint16 sourceRowByteStride =
		static_cast<uint16>(_state.roomWidthTiles * static_cast<int>(sizeof(uint16)));
	int16 sourceByteOffset = static_cast<int16>(sourceY * sourceRowByteStride +
												sourceX * static_cast<int>(sizeof(uint16)));
	int destinationColumn = sourceX & (kNameTableColumnCount - 1);
	int firstSegmentColumnCount = kNameTableColumnCount - destinationColumn;
	if (firstSegmentColumnCount > kEdgeRowWidthTiles) {
		firstSegmentColumnCount = kEdgeRowWidthTiles;
	}

	SCOOBY_ASSERT(_state.activeRoomScene, "PublishHorizontalEdgeRow requires an active room scene.");
	const RoomSceneData &room = *_state.activeRoomScene;
	publishRow(makeSpan(room.backgroundCells), TileLayer::Background, sourceByteOffset,
			   destinationColumn, destinationRow, firstSegmentColumnCount);
	if (flagIsClear(_state.interactionFlags, kInteractionForegroundOverrideMask)) {
		publishRow(makeSpan(room.foregroundCells), TileLayer::Foreground, sourceByteOffset,
				   destinationColumn, destinationRow, firstSegmentColumnCount);
	}

	int16 remainingBalance = static_cast<int16>(firstSegmentColumnCount - kEdgeRowWidthTiles);
	if (remainingBalance >= 0) {
		return;
	}

	int secondSegmentColumnCount = -remainingBalance;
	int secondSourceByteOffset =
		sourceByteOffset + firstSegmentColumnCount * static_cast<int>(sizeof(uint16));
	publishRow(makeSpan(room.backgroundCells), TileLayer::Background, secondSourceByteOffset,
			   0,
			   destinationRow, secondSegmentColumnCount);
	if (flagIsClear(_state.interactionFlags, kInteractionForegroundOverrideMask)) {
		publishRow(makeSpan(room.foregroundCells), TileLayer::Foreground,
				   secondSourceByteOffset,
				   0, destinationRow, secondSegmentColumnCount);
	}
}

void RoomTileStreamer::publishMapCell(Span<const uint8> packedCells, TileLayer layer,
									  int sourceByteOffset, int destinationColumn, int destinationRow) {
	uint32 boundary = static_cast<uint32>(static_cast<int>(packedCells.size()) -
										  static_cast<int>(sizeof(uint16)));
	Span<const uint8> sourceCell =
		static_cast<uint32>(sourceByteOffset) <= boundary
			? packedCells.subspan(static_cast<size_t>(sourceByteOffset), sizeof(uint16))
			: makeSpan(kEmptyPackedCell);
	_scene.loadLayerRows(sourceCell, layer, destinationColumn, destinationRow, 1, 1);
}

void RoomTileStreamer::publishRow(Span<const uint8> packedCells, TileLayer layer,
								  int sourceByteOffset, int destinationColumn, int destinationRow,
								  int columnCount) {
	for (int column = 0; column < columnCount; ++column) {
		publishMapCell(packedCells, layer, sourceByteOffset + column * static_cast<int>(sizeof(uint16)),
					   destinationColumn + column, destinationRow);
	}
}

void RoomTileStreamer::publishVerticalEdgeColumn(uint16 sourceX, int cameraTileY) {
	uint16 sourceRowByteStride =
		static_cast<uint16>(_state.roomWidthTiles * static_cast<int>(sizeof(uint16)));
	int16 sourceByteOffset =
		static_cast<int16>(sourceX * static_cast<int>(sizeof(uint16)) +
						   cameraTileY * sourceRowByteStride - sourceRowByteStride);
	int destinationColumn = sourceX & (kNameTableColumnCount - 1);
	int destinationStartRow = (cameraTileY + 1) & (kNameTableRowCount - 1);
	int firstSegmentRowCount = kNameTableRowCount - destinationStartRow;
	if (firstSegmentRowCount > kEdgeColumnHeightTiles) {
		firstSegmentRowCount = kEdgeColumnHeightTiles;
	}

	SCOOBY_ASSERT(_state.activeRoomScene, "PublishVerticalEdgeColumn requires an active room scene.");
	const RoomSceneData &room = *_state.activeRoomScene;
	publishColumn(makeSpan(room.backgroundCells), TileLayer::Background, sourceByteOffset,
				  sourceRowByteStride, destinationColumn, destinationStartRow, firstSegmentRowCount);
	if (flagIsClear(_state.interactionFlags, kInteractionForegroundOverrideMask)) {
		publishColumn(makeSpan(room.foregroundCells), TileLayer::Foreground, sourceByteOffset,
					  sourceRowByteStride, destinationColumn, destinationStartRow, firstSegmentRowCount);
	}

	int16 remainingBalance = static_cast<int16>(firstSegmentRowCount - kEdgeColumnHeightTiles);
	if (remainingBalance >= 0) {
		return;
	}

	int secondSegmentRowCount = -remainingBalance;
	int secondSourceByteOffset = sourceByteOffset + firstSegmentRowCount * sourceRowByteStride;
	publishColumn(makeSpan(room.backgroundCells), TileLayer::Background,
				  secondSourceByteOffset,
				  sourceRowByteStride, destinationColumn, 0, secondSegmentRowCount);
	if (flagIsClear(_state.interactionFlags, kInteractionForegroundOverrideMask)) {
		publishColumn(makeSpan(room.foregroundCells), TileLayer::Foreground,
					  secondSourceByteOffset, sourceRowByteStride, destinationColumn, 0, secondSegmentRowCount);
	}
}
} // namespace Scooby
