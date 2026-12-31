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

#include "scooby/rooms/object_tile_patch_renderer.h"

#include "scooby/rooms/scene_data.h"
#include "scooby/common/contracts.h"

namespace Scooby {

void RoomObjectTilePatchRenderer::applyRoomObjectTilePatch(int16 tilePatchIndex) {
	if (flagIsSet(_state.videoFlags, kVideoDirectTilePatchTransferMask)) {
		transferRoomObjectTilePatch(tilePatchIndex);
		return;
	}

	if (tilePatchIndex == 0) {
		return;
	}

	RoomShapePatch patch = readPatchDescriptor(tilePatchIndex);
	SCOOBY_ASSERT(_state.activeRoomScene, "ApplyRoomObjectTilePatch requires an active room scene.");
	RoomSceneData &room = *_state.activeRoomScene;
	Common::Array<uint8> &workingCells =
		patch.layer == TileLayer::Background ? room.backgroundCells : room.foregroundCells;
	int16 roomRowByteStride =
		static_cast<int16>(_state.roomWidthTiles * static_cast<int>(sizeof(uint16)));
	int16 patchByteOffset = static_cast<int16>(patch.y * roomRowByteStride +
											   patch.x * static_cast<int>(sizeof(uint16)));
	int16 rowGapByteCount =
		static_cast<int16>(roomRowByteStride - patch.width * static_cast<int>(sizeof(uint16)));

	if (tilePatchIndex > 0) {
		copyAuthoredPatch(patch, workingCells, patchByteOffset, rowGapByteCount);
	} else {
		const Common::Array<uint8> &snapshotCells = patch.layer == TileLayer::Background
														? room.backgroundCellSnapshot
														: room.foregroundCellSnapshot;

		restorePatch(workingCells, snapshotCells, patchByteOffset, rowGapByteCount, patch.width, patch.height);
	}

	publishPatchCells(patch, workingCells, patchByteOffset, rowGapByteCount);
}

void RoomObjectTilePatchRenderer::copyAuthoredPatch(const RoomShapePatch &patch,
													Common::Array<uint8> &workingCells,
													int destinationByteOffset, int16 rowGapByteCount) {
	int sourceOffset = patch.recordOffset + kDescriptorTileCellsField;
	int16 remainingRows = static_cast<int16>(patch.height - 1);
	do {
		int16 remainingColumns = static_cast<int16>(patch.width - 1);
		do {
			uint16 cellValue = _rom.readUInt16(sourceOffset);
			workingCells[static_cast<size_t>(destinationByteOffset)] =
				static_cast<uint8>(cellValue >> 8);
			workingCells[static_cast<size_t>(destinationByteOffset + 1)] = static_cast<uint8>(
				cellValue);
			sourceOffset += static_cast<int>(sizeof(uint16));
			destinationByteOffset += static_cast<int>(sizeof(uint16));
			remainingColumns--;
		} while (remainingColumns != -1);

		destinationByteOffset += rowGapByteCount;
		remainingRows--;
	} while (remainingRows != -1);
}

void RoomObjectTilePatchRenderer::restorePatch(Common::Array<uint8> &workingCells,
											   const Common::Array<uint8> &snapshotCells,
											   int patchByteOffset, int16 rowGapByteCount,
											   int16 width, int16 height) {
	int sourceByteOffset = patchByteOffset;
	int destinationByteOffset = patchByteOffset;
	int16 remainingRows = static_cast<int16>(height - 1);
	do {
		int16 remainingColumns = static_cast<int16>(width - 1);
		do {
			workingCells[static_cast<size_t>(destinationByteOffset)] =
				snapshotCells[static_cast<size_t>(sourceByteOffset)];
			workingCells[static_cast<size_t>(destinationByteOffset + 1)] =
				snapshotCells[static_cast<size_t>(sourceByteOffset + 1)];
			sourceByteOffset += static_cast<int>(sizeof(uint16));
			destinationByteOffset += static_cast<int>(sizeof(uint16));
			remainingColumns--;
		} while (remainingColumns != -1);

		sourceByteOffset += rowGapByteCount;
		destinationByteOffset += rowGapByteCount;
		remainingRows--;
	} while (remainingRows != -1);
}

void RoomObjectTilePatchRenderer::publishPatchCells(const RoomShapePatch &patch,
													const Common::Array<uint8> &workingCells,
													int sourceByteOffset, int16 rowGapByteCount) {
	uint16 cameraTileX = static_cast<uint16>(_state.cameraX) >> 3;
	uint16 cameraTileY = static_cast<uint16>(_state.cameraY) >> 3;
	int16 startColumn = static_cast<int16>(patch.x - cameraTileX);
	int16 endColumn = static_cast<int16>(patch.x + patch.width - cameraTileX);
	int16 currentRow = static_cast<int16>(patch.y - cameraTileY);
	int16 endRow = static_cast<int16>(patch.y + patch.height - cameraTileY);

	do {
		int16 currentColumn = startColumn;
		do {
			Span<const uint8> packedCell = makeSpan(workingCells).subspan(static_cast<size_t>(sourceByteOffset), sizeof(uint16));

			if (currentColumn >= kExpandedViewportMinimumCoordinate) {
				if (currentRow >= kExpandedViewportMinimumCoordinate) {
					if (currentColumn < kExpandedViewportMaximumColumn) {
						if (currentRow < kExpandedViewportMaximumRow) {
							int destinationColumn =
								static_cast<uint16>(cameraTileX + currentColumn) & kLayerColumnMask;
							int destinationRow = (static_cast<uint16>(cameraTileY + currentRow) +
												  kLayerRowBias) &
												 kLayerRowMask;
							_scene.loadLayerRows(packedCell, patch.layer, destinationColumn, destinationRow, 1,
												 1);
						}
					}
				}
			}

			sourceByteOffset += static_cast<int>(sizeof(uint16));
			currentColumn++;
		} while (currentColumn != endColumn);

		sourceByteOffset += rowGapByteCount;
		currentRow++;
	} while (currentRow != endRow);
}

RoomObjectTilePatchRenderer::RoomShapePatch RoomObjectTilePatchRenderer::readPatchDescriptor(
	int16 tilePatchIndex) const {
	uint16 descriptorIndex = static_cast<uint16>(tilePatchIndex);
	if (tilePatchIndex < 0) {
		descriptorIndex &= kRestorePatchIndexMask;
	}

	int episodeDescriptorOffset = _state.activeEpisodeDescriptorOffset;
	int shapeDataOffset = static_cast<int>(_rom.readUInt32(episodeDescriptorOffset + kEpisodeRoomShapeDataField));
	int shapeOffsetTableOffset =
		static_cast<int>(_rom.readUInt32(episodeDescriptorOffset + kEpisodeRoomShapeOffsetTableField));
	int16 tableByteOffset =
		static_cast<int16>((descriptorIndex - 1) * static_cast<int>(sizeof(uint32)));
	int recordOffset = shapeDataOffset + static_cast<int>(_rom.readUInt32(
											 shapeOffsetTableOffset + tableByteOffset));
	return RoomShapePatch(recordOffset, _rom.readInt16(recordOffset), _rom.readInt16(recordOffset + 2),
						  _rom.readInt16(recordOffset + 4), _rom.readInt16(recordOffset + 6),
						  _rom.readInt16(recordOffset + kDescriptorPlaneField) == 0
							  ? TileLayer::Background
							  : TileLayer::Foreground);
}

void RoomObjectTilePatchRenderer::transferRoomObjectTilePatch(int16 tilePatchIndex) {
	if (tilePatchIndex == 0) {
		// Zero rejoins the shared positive-path epilogue documented below without publishing cells.
		return;
	}

	RoomShapePatch patch = readPatchDescriptor(tilePatchIndex);
	uint16 destinationRowByteOffset = static_cast<uint16>(
		kLayerRowBias * (kLayerColumnMask + 1) * static_cast<int>(sizeof(uint16)) +
		patch.y * (kLayerColumnMask + 1) * static_cast<int>(sizeof(uint16)) +
		patch.x * static_cast<int>(sizeof(uint16)));
	uint16 rowByteCount =
		static_cast<uint16>(static_cast<uint16>(patch.width) * sizeof(uint16));
	int16 remainingRows = static_cast<int16>(patch.height - 1);

	if (tilePatchIndex > 0) {
		int sourceByteOffset = patch.recordOffset + kDescriptorTileCellsField;
		do {
			publishDirectPatchRow(_rom.readBytes(sourceByteOffset, rowByteCount), patch.layer,
								  destinationRowByteOffset, static_cast<uint16>(patch.width));
			sourceByteOffset += rowByteCount;
			destinationRowByteOffset += (kLayerColumnMask + 1) * static_cast<int>(sizeof(uint16));
			remainingRows--;
		} while (remainingRows != -1);

		return;
	}

	SCOOBY_ASSERT(_state.activeRoomScene, "TransferRoomObjectTilePatch requires an active room scene.");
	const RoomSceneData &room = *_state.activeRoomScene;
	const Common::Array<uint8> &snapshotCells =
		patch.layer == TileLayer::Background
			? room.backgroundCellSnapshot
			: room.foregroundCellSnapshot;
	int16 snapshotByteOffset = static_cast<int16>(
		patch.y * kDirectTransferSnapshotColumnCount * static_cast<int>(sizeof(uint16)) +
		patch.x * static_cast<int>(sizeof(uint16)));
	do {
		publishDirectPatchRow(
			makeSpan(snapshotCells).subspan(static_cast<size_t>(snapshotByteOffset), rowByteCount),
			patch.layer, destinationRowByteOffset, static_cast<uint16>(patch.width));
		snapshotByteOffset += kDirectTransferSnapshotColumnCount * static_cast<int>(sizeof(uint16));
		destinationRowByteOffset += (kLayerColumnMask + 1) * static_cast<int>(sizeof(uint16));
		remainingRows--;
	} while (remainingRows != -1);
}

void RoomObjectTilePatchRenderer::publishDirectPatchRow(Span<const uint8> packedCells,
														TileLayer layer,
														uint16 destinationRowByteOffset,
														uint16 columnCount) {
	for (int column = 0; column < columnCount; ++column) {
		int destinationCellIndex =
			(destinationRowByteOffset / static_cast<int>(sizeof(uint16)) + column) & kLayerCellMask;
		_scene.loadLayerRows(
			packedCells.subspan(static_cast<size_t>(column * static_cast<int>(sizeof(uint16))),
							  sizeof(uint16)),
			layer, destinationCellIndex & kLayerColumnMask, destinationCellIndex / (kLayerColumnMask + 1), 1,
			1);
	}
}
} // namespace Scooby
