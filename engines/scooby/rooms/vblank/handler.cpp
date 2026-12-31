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

#include "scooby/rooms/vblank/handler.h"

#include "common/scummsys.h"

#include "common/array.h"

#include "scooby/common/span_utils.h"
#include "scooby/graphics/genesis_asset_decoder.h"
#include "scooby/graphics/tile_cell.h"
#include "scooby/graphics/tile_layer.h"
#include "scooby/rooms/collision_probe.h"
#include "scooby/rooms/room_object.h"
#include "scooby/scooby.h"

namespace Scooby {

void RoomVBlankHandler::handleRoomVBlank() {
	_tileStreamer.updateScrollingAndStreamTiles();

	// Managed-only debug overlay (Console "showWalkArea").
	updateWalkAreaOverlay();

	if (flagIsSet(_state.displayFlags, kDisplayRoomUpdateEnabledMask)) {
		clearFlag(_state.displayFlags, kDisplayRoomUpdateEnabledMask);
		rotateAnimatedPaletteRanges();
		commitPendingActionPromptDuringVBlank();
		_sprites.refreshRoomSprites();

		updateActionPromptTimers();

		if (flagIsSet(_state.displayFlags, kDisplayObjectAnimationsMask)) {
			updateRoomObjectAnimations();
		}

		_roomActorUpdater.updateRoomActorsAndInterface();
		setFlag(_state.displayFlags, kDisplayRoomUpdateEnabledMask);
	}

	_input.pollControllers(_state, InputScreen::Room);
	if (_state.isButtonDown(ControllerButtons::Start)) {
		setFlag(_state.roomScriptFlags, kRoomScriptStartPressedMask);
	}

	if (_state.auxiliaryRetraceCountdown >= 0) {
		_state.auxiliaryRetraceCountdown--;
	}

	clearFlag(_state.displayFlags, kDisplayWaitingForVBlankMask);

	if (_state.retraceCountdown >= 0) {
		_state.retraceCountdown--;
	}
}

void RoomVBlankHandler::updateWalkAreaOverlay() {
	// Managed-only debug overlay (Console "showWalkArea"): the points Shaggy may walk to. The original
	// lead-actor movement tests one point at a time (RoomCollisionProbe::probeLeadActorCollision), and the
	// collision map only blocks walls, so the area shown is the clear region connected to where Shaggy stands.
	if (!g_engine->isWalkAreaShown() || !_state.activeRoomScene || _state.roomWidthTiles == 0 ||
		_state.roomHeightTiles == 0) {
		_walkAreaScene = nullptr;
		return;
	}

	const int roomWidth = _state.roomWidthTiles * 8;
	const int roomHeight = _state.roomHeightTiles * 8;
	const int shaggyX = static_cast<int16>(_state.actorXFixedCoordinates[kShaggyActorSlot] >> 16);
	const int shaggyY = static_cast<int16>(_state.actorYFixedCoordinates[kShaggyActorSlot] >> 16);
	const bool shaggyInRoom = shaggyX >= 0 && shaggyY >= 0 && shaggyX < roomWidth && shaggyY < roomHeight;
	bool rebuildRoom = _walkAreaScene != _state.activeRoomScene.get() || _walkAreaRoomId != _state.roomId ||
					   _walkAreaRoom.size() != static_cast<size_t>(roomWidth * roomHeight);
	// Shaggy moved to another region (scripts can place him anywhere): flood from his new position.
	if (!rebuildRoom && shaggyInRoom && _walkAreaRoom[static_cast<size_t>(shaggyY * roomWidth + shaggyX)] == 0) {
		rebuildRoom = true;
	}

	if (rebuildRoom) {
		_walkAreaScene = _state.activeRoomScene.get();
		_walkAreaRoomId = _state.roomId;
		const int16 maximumX = static_cast<int16>(roomWidth - 1);
		const int16 maximumY = static_cast<int16>(roomHeight - 1);
		RoomCollisionProbe probe(_rom, _state);
		Common::Array<uint8> clear(static_cast<size_t>(roomWidth * roomHeight));
		for (int y = 0; y < roomHeight; y++) {
			for (int x = 0; x < roomWidth; x++) {
				clear[static_cast<size_t>(y * roomWidth + x)] =
					probe.probeShaggyActorCollision(x << 16, y << 16, maximumX, maximumY).isClear ? 1 : 0;
			}
		}

		// Flood the clear points connected to Shaggy; with no clear starting point show every clear point.
		if (!shaggyInRoom || clear[static_cast<size_t>(shaggyY * roomWidth + shaggyX)] == 0) {
			_walkAreaRoom = clear;
		} else {
			_walkAreaRoom = Common::Array<uint8>(static_cast<size_t>(roomWidth * roomHeight), 0);
			Common::Array<int32> pending;
			pending.push_back(shaggyY * roomWidth + shaggyX);
			_walkAreaRoom[static_cast<size_t>(shaggyY * roomWidth + shaggyX)] = 1;
			while (!pending.empty()) {
				int32 point = pending.back();
				pending.pop_back();
				int x = point % roomWidth;
				int y = point / roomWidth;
				const int32 neighbours[4] = {x > 0 ? point - 1 : -1, x + 1 < roomWidth ? point + 1 : -1,
											 y > 0 ? point - roomWidth : -1,
											 y + 1 < roomHeight ? point + roomWidth : -1};
				for (int i = 0; i < 4; i++) {
					int32 next = neighbours[i];
					if (next >= 0 && clear[static_cast<size_t>(next)] != 0 && _walkAreaRoom[static_cast<size_t>(next)] == 0) {
						_walkAreaRoom[static_cast<size_t>(next)] = 1;
						pending.push_back(next);
					}
				}
			}
		}
	}

	const int width = _scene.walkAreaOverlayWidth();
	const int height = TileScene::walkAreaOverlayHeight();
	if (rebuildRoom || _walkAreaCameraX != _state.cameraX || _walkAreaCameraY != _state.cameraY ||
		_walkAreaOverlay.size() != static_cast<size_t>(width * height)) {
		_walkAreaCameraX = _state.cameraX;
		_walkAreaCameraY = _state.cameraY;
		_walkAreaOverlay.resize(static_cast<size_t>(width * height));
		for (int y = 0; y < height; y++) {
			for (int x = 0; x < width; x++) {
				int worldX = x + _state.cameraX;
				int worldY = y + _state.cameraY;
				bool walkable = worldX >= 0 && worldY >= 0 && worldX < roomWidth && worldY < roomHeight &&
								_walkAreaRoom[static_cast<size_t>(worldY * roomWidth + worldX)] != 0;
				_walkAreaOverlay[static_cast<size_t>(y * width + x)] = walkable ? 1 : 0;
			}
		}
	}

	_scene.setWalkAreaOverlay(makeSpan(_walkAreaOverlay));
}

void RoomVBlankHandler::rotateAnimatedPaletteRanges() {
	for (int rangeIndex = static_cast<int>(_state.animatedPaletteRangeCountdowns.size()) - 1; rangeIndex >=
																							  0;
		 rangeIndex--) {
		uint8 rangeMask = static_cast<uint8>(1 << rangeIndex);
		if (flagIsClear(_state.animatedPaletteRangeFlags, rangeMask)) {
			continue;
		}

		_state.animatedPaletteRangeCountdowns[static_cast<size_t>(rangeIndex)]--;
		if (_state.animatedPaletteRangeCountdowns[static_cast<size_t>(rangeIndex)] >= 0) {
			continue;
		}

		_state.animatedPaletteRangeCountdowns[static_cast<size_t>(rangeIndex)] =
			_state.animatedPaletteRangeIntervals[static_cast<size_t>(rangeIndex)];

		uint16 startIndex = _state.animatedPaletteRangeStartIndices[static_cast<size_t>(
			rangeIndex)];
		uint16 colorCount = static_cast<uint16>(
			_state.animatedPaletteRangeEndIndices[static_cast<size_t>(rangeIndex)] - startIndex + 1);
		_scene.rotatePaletteRangeLeft(startIndex, colorCount);
	}
}

void RoomVBlankHandler::commitPendingActionPromptDuringVBlank() {
	if (flagIsClear(_state.displayFlags, kDisplayActionPromptPendingMask)) {
		return;
	}

	clearFlag(_state.displayFlags, kDisplayActionPromptPendingMask);
	_actionMenu.commitActionPromptTiles();
}

void RoomVBlankHandler::updateActionPromptTimers() {
	if (flagIsSet(_state.interactionFlags, kInteractionMenuActiveMask)) {
		return;
	}

	if (flagIsSet(_state.progressStateBytes[0], kProgressInterfaceHiddenMask)) {
		return;
	}

	if (_state.leftActionPromptCountdown >= 0) {
		_state.leftActionPromptCountdown--;
	}

	publishActionPromptCells(_state.leftActionPromptIndex, kLeftActionPromptTemplateOffset,
							 kLeftActionPromptStartRow);

	if (_state.rightActionPromptCountdown >= 0) {
		_state.rightActionPromptCountdown--;
	}

	publishActionPromptCells(_state.rightActionPromptIndex, kRightActionPromptTemplateOffset,
							 kRightActionPromptStartRow);
}

void RoomVBlankHandler::publishActionPromptCells(int16 promptIndex, int templateOffset, int startRow) {
	int16 modeByteOffset = static_cast<int16>(promptIndex *
											  kActionPromptTemplateModeByteStride);
	Common::Array<TileCell> cells(kActionPromptColumnCount);
	for (int row = 0; row < kActionPromptRowCount; row++) {
		int sourceOffset = templateOffset + modeByteOffset + row * kActionPromptTemplateRowByteStride;
		for (int column = 0; column < kActionPromptColumnCount; column++) {
			uint16 packedCell = static_cast<uint16>(
				_rom.readUInt16(sourceOffset + column * static_cast<int>(sizeof(uint16))) +
				_state.actionPromptTileAttributes);
			cells[static_cast<size_t>(column)] = decodeTileCell(
				packedCell);
		}

		_scene.replaceLayerRow(makeSpan(cells), TileLayer::Interface,
							   kActionPromptStartColumn,
							   startRow + row);
	}
}

void RoomVBlankHandler::updateRoomObjectAnimations() {
	int16 roomIdSnapshot = _state.roomId;
	Common::Array<RoomObject> &roomObjects = _state.roomObjects;

	for (size_t objectIndex = 0; objectIndex < roomObjects.size(); objectIndex++) {
		RoomObject &roomObject = roomObjects[objectIndex];

		if (roomObject.animationCountdown >= 0) {
			roomObject.animationCountdown--;
			if (roomObject.animationCountdown < 0) {
				setFlag(roomObject.flags, kRoomObjectAutomaticCodeDueMask);
			} else {
				clearFlag(roomObject.flags, kRoomObjectAutomaticCodeDueMask);
			}
		}

		if (flagIsClear(roomObject.flags, kRoomObjectPatchPendingMask)) {
			continue;
		}

		if (roomIdSnapshot != _state.roomId) {
			continue;
		}

		if (flagIsSet(roomObject.flags, kRoomObjectFixedPositionMask)) {
			continue;
		}

		uint16 originalPatchIndex = static_cast<uint16>(roomObject.tilePatchIndex);
		int16 publishedPatchIndex =
			static_cast<int16>(originalPatchIndex & kRoomObjectPatchDescriptorMask);
		_objectTilePatches.applyRoomObjectTilePatch(publishedPatchIndex);
		if (flagIsSet(publishedPatchIndex, kRoomObjectPatchRestoreMask)) {
			if (flagIsSet(originalPatchIndex, kRoomObjectPatchClearAfterRestoreMask)) {
				roomObject.tilePatchIndex = 0;
			}

			roomObject.tilePatchIndex = static_cast<int16>(
				static_cast<uint16>(roomObject.tilePatchIndex) &
				static_cast<uint16>(~kRoomObjectPatchRestoreMask));
		}

		clearFlag(roomObject.flags, kRoomObjectPatchPendingMask);
	}
}

} // namespace Scooby
