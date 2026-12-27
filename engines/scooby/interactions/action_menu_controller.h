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

#ifndef SCOOBY_INTERACTIONS_ACTION_MENU_CONTROLLER_H
#define SCOOBY_INTERACTIONS_ACTION_MENU_CONTROLLER_H

#include "common/algorithm.h"
#include "common/scummsys.h"

#include "common/array.h"
#include "common/func.h"

#include "scooby/assets/rom.h"
#include "scooby/graphics/shared_workspace.h"
#include "scooby/graphics/tile_scene.h"
#include "scooby/runtime/runtime_state.h"

// Owns the action-icon and menu state transitions

namespace Scooby {

class ActionMenuController {
public:
	ActionMenuController(const ScoobyDooRom &rom, TileScene &scene,
						 SharedGraphicsWorkspace &graphicsWorkspace, RuntimeState &state,
						 Common::Functor0<bool> &waitForRoomVerticalBlank)
		: _rom(rom), _scene(scene), _graphicsWorkspace(graphicsWorkspace), _state(state),
		  _waitForRoomVerticalBlank(waitForRoomVerticalBlank),
		  _inventoryCellWorkspace(kInventoryGridCellByteCount) {
		Common::fill(_inventoryCellWorkspace.begin(), _inventoryCellWorkspace.end(), 0);
	}

	// Removes both selected-action icon images before interaction-action rebuilding.
	void refreshSelectedActionIcons();

	// Synchronizes the selected interaction with the action icon shown by the original UI.
	void synchronizeActionIcon();

	// Processes the pending command for the action strip at the bottom of the output frame.
	// Returns false when the host requests shutdown during the command retrace.
	bool updateActionMenu();

	// Stages the selected inventory page's patterns and complete eight-slot cell grid.
	void composeInventoryGrid();

	// Publishes the complete staged inventory pattern set and lower-interface cell block.
	void commitActionPromptTiles();

	// Refreshes both inventory-page navigation prompts from the current page and object table.
	void refreshActionPrompts();

	// Publishes the pending nonzero action icon into its fixed lower-interface slot.
	// mode: low-word template mode; recovered callers use zero, one, or two.
	void drawSelectedActionIcon(int mode);

	// Stages the current inventory page and waits for its retrace publication.
	void commitActionPromptUpdate();

private:
	static const uint8 kAlternateInteractionMask = 0x01;
	static const int kActionIconCellColumnCount = 4;
	static const int kActionIconCellRowCount = 2;
	static const int kActionIconColumnStride = 5;
	static const int kActionIconFirstColumn = 2;
	static const int kActionIconLowerStartRow = 24;
	static const int kActionIconModeByteCount = 0x300;
	static const int kActionIconSourceLowerRowByteOffset = 0x184;
	static const int kActionIconSourceUpperRowByteOffset = 0x84;
	static const int kActionIconUpperStartRow = 22;
	static const uint8 kActionPromptPublicationPendingMask = 0x20;
	static const uint16 kBlankInventoryCell = 0x8000;
	static const int kEpisodeInventoryGraphicTableField = 0x18;
	static const uint16 kFirstInventoryTileAttribute = 0x8580;
	static const int kInventoryGraphicRecordSize = 0x182;
	static const int kInventoryGraphicTileByteCount = 0x180;
	static const int kInventoryGraphicTileCount = 12;
	static const int kInventoryGridCellByteCount = 0xF0;
	static const int kInventoryGridColumnCount = 20;
	static const int kInventoryGridRowByteCount = 0x28;
	static const int kInventoryGridStartColumn = 38;
	static const int kInventoryGridStartRow = 21;
	static const int kInventoryIconColumnCount = 4;
	static const int kInventoryIconRowCount = 3;
	static const int kInventoryPatternDestinationByteOffset = 0xB000;
	static const int kInventorySlotColumnByteCount = 10;
	static const int kInventorySlotCount = 8;
	static const int kInventorySlotRowByteCount = 0x78;
	static const int kInterfaceClearRow = 27;
	static const int kInterfaceColumnCount = 64;
	static const uint8 kMenuDisplayMask = 0x10;
	static const int kRoomInterfaceCellTemplatesOffset = 0x30016;
	static const uint8 kSelectedActionIconRefreshMask = 0x08;

	static const Common::Array<VerbEnum> kActionIconByCommand;

	bool resolveActionIcon(int16 interaction, VerbEnum &actionIcon);

	// Waits for the left prompt to become inactive, then queues its next asset index.
	// mode: prompt update value written by the original D0 word.
	void queueLeftActionPrompt(int16 mode);

	// Waits for the right prompt to become inactive, then queues its next asset index.
	// mode: prompt update value written by the original D0 word.
	void queueRightActionPrompt(int16 mode);

	const ScoobyDooRom &_rom;
	TileScene &_scene;
	SharedGraphicsWorkspace &_graphicsWorkspace;
	RuntimeState &_state;
	Common::Functor0<bool> &_waitForRoomVerticalBlank;

	Common::Array<uint8> _inventoryCellWorkspace;
};
} // namespace Scooby

#endif // SCOOBY_INTERACTIONS_ACTION_MENU_CONTROLLER_H
