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

#ifndef SCOOBY_INTERACTIONS_ACTION_MENU_EXECUTOR_H
#define SCOOBY_INTERACTIONS_ACTION_MENU_EXECUTOR_H

#include "common/scummsys.h"

#include "common/func.h"

#include "scooby/assets/rom.h"
#include "scooby/common/optional.h"
#include "scooby/graphics/shared_workspace.h"
#include "scooby/graphics/tile_scene.h"
#include "scooby/interactions/action.h"
#include "scooby/interactions/action_menu_controller.h"
#include "scooby/interactions/dialogue_controller.h"
#include "scooby/presentation/frame_presenter.h"
#include "scooby/rooms/actor_animator.h"
#include "scooby/rooms/vblank/handler.h"
#include "scooby/runtime/runtime_state.h"

// Owns interaction-action choice presentation, nested script frames, and interface restoration.

namespace Scooby {

class InteractionController;
class RoomScriptController;

class InteractionActionMenuExecutor {
public:

	InteractionActionMenuExecutor(
		const ScoobyDooRom &rom, TileScene &scene,
		SharedGraphicsWorkspace &graphicsWorkspace, RuntimeState &state,
		FramePresenter &presenter, RoomActorAnimator &actorAnimator,
		RoomVBlankHandler &roomVBlank, InteractionController &interactions,
		RoomScriptController &roomScripts, DialogueController &dialogue,
		ActionMenuController &actionMenu);

	// Runs registered interaction actions until the current or every nested script frame closes.
	Optional<SessionExit> runInteractionActionMenu();

private:
	static const uint8 kAutomaticFrameUnwindMask = 0x01;
	static const uint8 kDisplaySideMask = 0x10;
	static const uint8 kDownDirectionMask = 0x02;
	static const int kInterfaceBlockColumnCount = 32;
	static const int kInterfaceBlockRowCount = 6;
	static const int kInterfaceBlockStartRow = 21;
	static const int kInterfaceMaskTileBaseDelta = 0x20;
	static const uint16 kInterfacePaletteClearMask = 0x9FFF;
	static const uint16 kInterfaceTileIndexMask = 0x07FF;
	static const uint8 kInteractionAnimationMask = 0x10;
	static const uint8 kInteractionMenuActiveMask = 0x04;
	static const uint8 kInteractionStripPublicationMask = 0x01;
	static const uint8 kRoomScriptMenuExitMask = 0x04;
	static const uint8 kUpDirectionMask = 0x01;

	struct InteractionActionMenuFrame {
		int32 scriptStartOffset;
		int32 scriptEndOffset;
		uint8 usedFlags;

		InteractionActionMenuFrame(int32 newScriptStartOffset, int32 newScriptEndOffset,
								   uint8 newUsedFlags)
			: scriptStartOffset(newScriptStartOffset), scriptEndOffset(newScriptEndOffset), usedFlags(newUsedFlags) {
		}
	};

	bool runInterfaceTransitionCountdown();

	void publishBinaryMaskTiles(uint8 nonzeroPaletteIndex, uint8 zeroPaletteIndex,
								uint16 destinationAttributes);
	bool waitForRoomRetrace();

	// Fills the selected interface half with the interaction mask tile cell.
	// startColumn: caller-retained left or right 32-column interface destination.
	void fillInteractionTextWindow(int startColumn);

	const ScoobyDooRom &_rom;
	TileScene &_scene;
	SharedGraphicsWorkspace &_graphicsWorkspace;
	RuntimeState &_state;
	FramePresenter &_presenter;
	RoomActorAnimator &_actorAnimator;
	RoomVBlankHandler &_roomVBlank;
	InteractionController &_interactions;
	RoomScriptController &_roomScripts;
	DialogueController &_dialogue;
	ActionMenuController &_actionMenu;
};
} // namespace Scooby

#endif // SCOOBY_INTERACTIONS_ACTION_MENU_EXECUTOR_H
