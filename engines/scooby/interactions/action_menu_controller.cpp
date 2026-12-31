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

#include "scooby/interactions/action_menu_controller.h"

#include "common/scummsys.h"

#include "common/endian.h"

#include "scooby/common/span_utils.h"
#include "scooby/graphics/tile_cell.h"
#include "scooby/graphics/tile_layer.h"
#include "scooby/rooms/room_object.h"

namespace Scooby {
const Common::Array<VerbEnum> ActionMenuController::kActionIconByCommand{NONE, TAKE, LOOK, OPEN, PUSH, EAT, GIVE, TALK, SHUT, PULL, USE};

namespace {
void copyBytes(Span<const uint8> source, Span<uint8> destination) {
	for (size_t i = 0; i < source.size(); ++i) {
		destination[i] = source[i];
	}
}
} // namespace

void ActionMenuController::refreshSelectedActionIcons() {
	_state.displayFlags &= static_cast<uint8>(~kDisplayInteractionCursorMask);
	_state.pendingVerbIcon = _state.activeVerbIcon;
	drawSelectedActionIcon(0);

	_state.pendingVerbIcon = _state.cachedVerbIcon;
	drawSelectedActionIcon(0);
}

void ActionMenuController::synchronizeActionIcon() {
	VerbEnum previousActionIcon = NONE;
	if (_state.previousInteraction != _state.currentInteraction &&
		resolveActionIcon(_state.previousInteraction, previousActionIcon) &&
		previousActionIcon != _state.activeVerbIcon) {
		_state.pendingVerbIcon = previousActionIcon;
		drawSelectedActionIcon(0);
	}

	VerbEnum currentActionIcon = NONE;
	if (_state.activeVerbIcon == 0 && resolveActionIcon(_state.currentInteraction, currentActionIcon)) {
		_state.cachedVerbIcon = currentActionIcon;
		if (currentActionIcon != 0) {
			_state.pendingVerbIcon = currentActionIcon;
			drawSelectedActionIcon(2);
		}
	}
}

bool ActionMenuController::updateActionMenu() {
	int16 command = _state.menuCommand;
	if (flagIsClear(_state.displayFlags, kDisplayInventoryShownMask)) { // action menu
		if (command == 0) {
			return true;
		}

		if (_state.isButtonDown(ControllerButtons::B)) {
			VerbEnum selectedAction = kActionIconByCommand[static_cast<size_t>(command)];
			if (_state.activeVerbIcon == 0) {
				_state.pendingVerbIcon = _state.cachedVerbIcon;
				drawSelectedActionIcon(0);
			}

			if (selectedAction != _state.activeVerbIcon) {
				_state.pendingVerbIcon = _state.activeVerbIcon;
				drawSelectedActionIcon(0);
				_state.interactionFlags &= static_cast<uint8>(~kInteractionChoosingSecondObjectMask);
				_state.activeVerbIcon = selectedAction;
				_state.pendingVerbIcon = selectedAction;
				drawSelectedActionIcon(1);
			}
		}

		_state.menuCommand = 0;
		return _waitForRoomVerticalBlank();
	}

	// inventory mode
	if (command == 5 || command == 10) { // inventory page up/down buttons
		if (flagIsClear(_state.interactionFlags, kInteractionChoosingSecondObjectMask)) {
			_state.currentInteraction = 0;
		} else {
			_state.secondaryInteraction = 0;
		}

		if (_state.isButtonDown(ControllerButtons::B)) {
			if (command == 10) { // down button
				int16 lastPage = _state.inventoryObjectIndices.empty()
									 ? static_cast<int16>(0)
									 : static_cast<int16>((static_cast<int>(_state.inventoryObjectIndices.size()) - 1) >> 2);
				if (!_state.inventoryObjectIndices.empty() && lastPage != _state.menuPage) {
					_state.menuPage++;
					queueRightActionPrompt(1);
					commitActionPromptUpdate();
				}
			} else if (_state.menuPage != 0) { // up button
				_state.menuPage--;
				queueLeftActionPrompt(1);
				commitActionPromptUpdate();
			}

			refreshActionPrompts();
		}
	} else {
		int16 adjustedCommand = command > 4 ? static_cast<int16>(command - 1) : command;
		int menuIndex = _state.menuPage * 4 + adjustedCommand;
		int16 interaction = menuIndex == 0 || menuIndex > static_cast<int>(_state.inventoryObjectIndices.size())
								? static_cast<int16>(0)
								: static_cast<int16>(_state.inventoryObjectIndices[static_cast<size_t>(
														 menuIndex - 1)] +
													 3);
		if (flagIsClear(_state.interactionFlags, kInteractionChoosingSecondObjectMask)) {
			_state.currentInteraction = interaction;
		} else {
			_state.secondaryInteraction =
				interaction == _state.currentInteraction ? static_cast<int16>(0) : interaction;
		}
	}

	_state.menuCommand = 0;
	return _waitForRoomVerticalBlank();
}

bool ActionMenuController::resolveActionIcon(int16 interaction, VerbEnum &actionIcon) {
	if (interaction == 0) {
		actionIcon = NONE;
		return false;
	}

	actionIcon = interaction < 3
					 ? LOOK
					 : static_cast<VerbEnum>(_state.roomObjects[interaction - 3].suggestedVerb);
	return true;
}

void ActionMenuController::composeInventoryGrid() {
	int16 itemCount = static_cast<int16>(_state.inventoryObjectIndices.size());
	if (itemCount != 0) {
		int16 lastPage = static_cast<int16>(static_cast<uint16>(itemCount - 1) >> 2);
		if (lastPage < _state.menuPage) {
			_state.menuPage = lastPage;
		}
	}

	int composedSlotCount = 0;

	if (itemCount != 0) {
		int16 lastItemIndex = static_cast<int16>(itemCount - 1);
		int16 pageStart = static_cast<int16>(_state.menuPage << 2);
		if (pageStart <= lastItemIndex) {
			int16 remainingLastIndex = static_cast<int16>(lastItemIndex - pageStart);
			int16 inventoryListIndex = pageStart;
			int graphicTableOffset = static_cast<int>(
				_rom.readUInt32(_state.activeEpisodeDescriptorOffset + kEpisodeInventoryGraphicTableField));
			int patternDestinationOffset = 0;

			do {
				int32 roomObjectIndex =
					_state.inventoryObjectIndices[static_cast<size_t>(inventoryListIndex++)];
				int16 graphicIndex =
					_state.roomObjects[static_cast<size_t>(roomObjectIndex)].inventoryGraphicIndex;
				if (graphicIndex != 0) {
					int graphicRecordOffset = graphicTableOffset + static_cast<int16>(
																	   static_cast<uint16>(graphicIndex - 1) * kInventoryGraphicRecordSize);
					uint16 graphicAttributes = _rom.readUInt16(graphicRecordOffset);
					copyBytes(_rom.readBytes(graphicRecordOffset + static_cast<int>(sizeof(uint16)),
											 kInventoryGraphicTileByteCount),
							  _graphicsWorkspace.inventoryPatterns().subspan(
								  static_cast<size_t>(patternDestinationOffset),
								  static_cast<size_t>(kInventoryGraphicTileByteCount)));
					patternDestinationOffset += kInventoryGraphicTileByteCount;

					int slotByteOffset = (composedSlotCount % 4) * kInventorySlotColumnByteCount;
					if (composedSlotCount >= 4) {
						slotByteOffset += kInventorySlotRowByteCount;
					}

					uint16 firstTileCell = static_cast<uint16>(
						(kFirstInventoryTileAttribute + composedSlotCount * kInventoryGraphicTileCount) |
						graphicAttributes);
					for (int row = 0; row < kInventoryIconRowCount; row++) {
						for (int column = 0; column < kInventoryIconColumnCount; column++) {
							uint16 cell = static_cast<uint16>(
								firstTileCell + column * kInventoryIconRowCount + row);
							WRITE_BE_UINT16(&_inventoryCellWorkspace[slotByteOffset + row * kInventoryGridRowByteCount +
								column * sizeof(uint16)], cell);
						}

						WRITE_BE_UINT16(&_inventoryCellWorkspace[slotByteOffset + row * kInventoryGridRowByteCount +
							kInventoryIconColumnCount * sizeof(uint16)], kBlankInventoryCell);
					}
				}

				composedSlotCount++;
				remainingLastIndex--;
			} while (remainingLastIndex >= 0 && composedSlotCount != kInventorySlotCount);
		}
	}

	// clear every trailing slot as three rows of four cells plus one blank separator cell.
	for (int slot = composedSlotCount; slot < kInventorySlotCount; slot++) {
		int slotByteOffset = (slot % 4) * kInventorySlotColumnByteCount;
		if (slot >= 4) {
			slotByteOffset += kInventorySlotRowByteCount;
		}

		for (int row = 0; row < kInventoryIconRowCount; row++) {
			for (int column = 0; column <= kInventoryIconColumnCount; column++) {
				WRITE_BE_UINT16(&_inventoryCellWorkspace[slotByteOffset + row * kInventoryGridRowByteCount +
					column * sizeof(uint16)], kBlankInventoryCell);
			}
		}
	}
}

void ActionMenuController::commitActionPromptTiles() {
	_scene.overwritePackedPatternBytes(_graphicsWorkspace.inventoryPatterns(), kInventoryPatternDestinationByteOffset);

	_scene.loadLayerRows(makeSpan(_inventoryCellWorkspace), TileLayer::Interface,
						 kInventoryGridStartColumn, kInventoryGridStartRow, kInventoryGridColumnCount,
						 kInventoryIconRowCount * 2);

	Common::Array<TileCell> blankCells(kInterfaceColumnCount);
	_scene.replaceLayerRow(makeSpan(blankCells), TileLayer::Interface, 0, kInterfaceClearRow);
}

void ActionMenuController::refreshActionPrompts() {
	int16 leftMode = 0;
	if (_state.menuPage == 0) {
		leftMode = 2;
	}

	queueLeftActionPrompt(leftMode);

	// Inventory live in room 1
	int16 inventoryObjectCount = 0;
	for (size_t index = 0; index < _state.roomObjects.size(); index++) {
		const RoomObject &roomObject = _state.roomObjects[index];
		if (roomObject.roomId == 1) {
			inventoryObjectCount++;
		}
	}

	int16 rightMode = 0;
	if (inventoryObjectCount == 0) {
		rightMode = 2;
	} else {
		int16 lastPage = static_cast<int16>(static_cast<uint16>(inventoryObjectCount - 1) >> 2);
		if (lastPage == _state.menuPage) {
			rightMode = 2;
		}
	}

	queueRightActionPrompt(rightMode);
}

// highlight an action that can be taken for this object in room
void ActionMenuController::drawSelectedActionIcon(int mode) {
	if (_state.pendingVerbIcon == 0) {
		return;
	}

	int iconIndex = 0;
	while (kActionIconByCommand[static_cast<size_t>(iconIndex + 1)] != _state.pendingVerbIcon) {
		iconIndex++;
	}

	bool lowerBand = iconIndex > 4;
	if (lowerBand) {
		iconIndex -= 5;
	}

	int startColumn = kActionIconFirstColumn + iconIndex * kActionIconColumnStride;
	int startRow = lowerBand ? kActionIconLowerStartRow : kActionIconUpperStartRow;
	int sourceCellByteOffset = (lowerBand ? kActionIconSourceLowerRowByteOffset : kActionIconSourceUpperRowByteOffset) +
							   iconIndex * kActionIconColumnStride * static_cast<int>(sizeof(uint16));
	uint16 modeByteOffset =
		static_cast<uint16>(static_cast<uint16>(mode) * kActionIconModeByteCount);
	int sourceOffset =
		kRoomInterfaceCellTemplatesOffset + static_cast<int16>(sourceCellByteOffset + modeByteOffset);

	Common::Array<uint8> packedCells(kActionIconCellColumnCount * kActionIconCellRowCount *
									 sizeof(uint16));
	Span<uint8> packedCellsSpan = makeSpan(packedCells);
	for (int row = 0; row < kActionIconCellRowCount; row++) {
		for (int column = 0; column < kActionIconCellColumnCount; column++) {
			uint16 packedCell = static_cast<uint16>(
				_rom.readUInt16(sourceOffset + row * kInterfaceColumnCount * static_cast<int>(sizeof(uint16)) +
								column * static_cast<int>(sizeof(uint16))) +
				_state.actionPromptTileAttributes);
			WRITE_BE_UINT16(&packedCellsSpan[(row * kActionIconCellColumnCount + column) * sizeof(uint16)], packedCell);
		}
	}

	_scene.loadLayerRows(packedCellsSpan, TileLayer::Interface, startColumn, startRow,
						 kActionIconCellColumnCount, kActionIconCellRowCount);
}

void ActionMenuController::queueLeftActionPrompt(int16 mode) {
	while (_state.leftActionPromptCountdown >= 0) {
		if (!_waitForRoomVerticalBlank()) {
			return;
		}
	}

	_state.leftActionPromptCountdown = 8;
	_state.leftActionPromptIndex = mode;
}

void ActionMenuController::queueRightActionPrompt(int16 mode) {
	while (_state.rightActionPromptCountdown >= 0) {
		if (!_waitForRoomVerticalBlank()) {
			return;
		}
	}

	_state.rightActionPromptCountdown = 8;
	_state.rightActionPromptIndex = mode;
}

void ActionMenuController::commitActionPromptUpdate() {
	while (flagIsSet(_state.actorTileUploadPendingFlags, kShaggyActorMask)) {
		if (!_waitForRoomVerticalBlank()) {
			return;
		}
	}

	composeInventoryGrid();

	_state.displayFlags |= kDisplayActionPromptPendingMask;
	while (flagIsSet(_state.displayFlags, kDisplayActionPromptPendingMask)) {
		if (!_waitForRoomVerticalBlank()) {
			return;
		}
	}
}
} // namespace Scooby
