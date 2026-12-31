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

#include "scooby/interactions/action_menu_executor.h"

#include "common/array.h"

#include "scooby/common/span_utils.h"
#include "scooby/graphics/genesis_asset_decoder.h"
#include "scooby/graphics/tile_layer.h"
#include "scooby/interactions/action_registry.h"
#include "scooby/interactions/controller.h"
#include "scooby/interactions/dialogue_text_source.h"
#include "scooby/rooms/script/controller.h"
#include "scooby/scooby.h"

namespace Scooby {

namespace {

// Managed-only mouse support (input/mouse_input.h): finds the unused entry drawn on the choice-strip line
// under pos, using the strip geometry of RoomSpriteRenderer::appendInteractionStripSprites (eight-pixel
// lines from y 0xA8) and the drawing order above, which skips used entries.
const int kInteractionStripTopY = 0xA8;
const int kInteractionStripLineHeight = 8;

bool findInteractionActionAt(const Common::Point &pos, int usedFlags, const Common::Array<int16> &lineCounts,
							 int actionCount, int16 &actionIndex, int16 &actionRow) {
	if (pos.y < kInteractionStripTopY) {
		return false;
	}

	int line = (pos.y - kInteractionStripTopY) / kInteractionStripLineHeight;
	int visibleRow = 0;
	for (int index = 0; index < actionCount && visibleRow < InteractionActionRegistry::capacity; index++) {
		if ((usedFlags & (1 << index)) != 0) {
			continue;
		}

		if (line >= visibleRow && line < visibleRow + lineCounts[index]) {
			actionIndex = static_cast<int16>(index);
			actionRow = static_cast<int16>(visibleRow);
			return true;
		}

		visibleRow += lineCounts[index];
	}

	return false;
}

} // namespace

InteractionActionMenuExecutor::InteractionActionMenuExecutor(
	const ScoobyDooRom &rom, TileScene &scene,
	SharedGraphicsWorkspace &graphicsWorkspace,
	RuntimeState &state, FramePresenter &presenter,
	RoomActorAnimator &actorAnimator, RoomVBlankHandler &roomVBlank,
	InteractionController &interactions, RoomScriptController &roomScripts, DialogueController &dialogue,
	ActionMenuController &actionMenu)
	: _rom(rom), _scene(scene), _graphicsWorkspace(graphicsWorkspace), _state(state), _presenter(presenter),
	  _actorAnimator(actorAnimator), _roomVBlank(roomVBlank),
	  _interactions(interactions), _roomScripts(roomScripts), _dialogue(dialogue),
	  _actionMenu(actionMenu) {
}

Optional<SessionExit> InteractionActionMenuExecutor::runInteractionActionMenu() {
	Optional<SessionExit> initialScanExit = _roomScripts.runRoomScriptInitializationCommands();
	if (initialScanExit.hasValue()) {
		return initialScanExit;
	}

	if (_state.interactionActions.count() == 0) {
		return Optional<SessionExit>();
	}

	// Clear the Window through its original draw boundary, hide the strip,
	// and set only interaction bit two before waiting for any existing transition.
	_dialogue.drawDialogueText(DialogueTextSource(Common::String()));
	_state.interactionStripColumn = -1;
	_state.interactionFlags |= kInteractionMenuActiveMask;

	while (_state.roomInterfaceTransitionCountdown >= 0) {
		if (!waitForRoomRetrace()) {
			return Optional<SessionExit>(SessionExit::HostClosed);
		}
	}

	_state.displayFlags &= static_cast<uint8>(~kDisplayInteractionCursorMask);
	bool savedBlockOnRight = flagIsClear(_state.displayFlags, kDisplayInventoryShownMask);
	int interfaceStartColumn = savedBlockOnRight ? kInterfaceBlockColumnCount : 0;

	_scene.copyPackedLayerRows(_graphicsWorkspace.interfaceTileBlock(), TileLayer::Interface,
							   interfaceStartColumn, kInterfaceBlockStartRow, kInterfaceBlockColumnCount,
							   kInterfaceBlockRowCount);

	fillInteractionTextWindow(interfaceStartColumn);
	if (!runInterfaceTransitionCountdown()) {
		return Optional<SessionExit>(SessionExit::HostClosed);
	}

	InteractionActionMenuFrame currentFrame(_state.roomScriptCurrentOffset, _state.roomScriptEndOffset, 0);
	Common::Array<InteractionActionMenuFrame> parentFrames;
	Common::Array<int16> &lineCounts = _state.interactionActionLineCounts;

	while (true) {
		_state.roomScriptCurrentOffset = currentFrame.scriptStartOffset;
		_state.roomScriptEndOffset = currentFrame.scriptEndOffset;
		Optional<SessionExit> frameScanExit = _roomScripts.runRoomScriptInitializationCommands();
		if (frameScanExit.hasValue()) {
			return frameScanExit;
		}

		if (_state.interactionActions.count() == 0) {
			if (parentFrames.empty()) {
				break;
			}

			currentFrame = parentFrames.back();
			parentFrames.pop_back();
			continue;
		}

		fillInteractionTextWindow(interfaceStartColumn);
		_state.interfaceTileAttributes &= kInterfacePaletteClearMask;
		publishBinaryMaskTiles(6, 0, _state.interfaceTileAttributes);
		while (_state.isButtonDown(ControllerButtons::A) ||
			   _state.isButtonDown(ControllerButtons::B)) {
			if (!waitForRoomRetrace()) {
				return Optional<SessionExit>(SessionExit::HostClosed);
			}
		}

		int16 visibleRow = 0;
		int16 remainingActions = static_cast<int16>(_state.interactionActions.count());
		int actionIndex = 0;
		while (true) {
			if ((currentFrame.usedFlags & (1 << actionIndex)) == 0) {
				int16 horizontalOffset = flagIsClear(_state.displayFlags, kDisplayInventoryShownMask)
											 ? static_cast<int16>(0)
											 : static_cast<int16>(0x20);
				lineCounts[actionIndex] = _dialogue.drawTimedInteractionText(
					DialogueTextSource(_state.interactionActions[actionIndex].labelTextOffset), visibleRow,
					horizontalOffset);
				visibleRow += lineCounts[actionIndex];
			}

			actionIndex++;
			remainingActions--;
			if (remainingActions <= 0 || visibleRow >= InteractionActionRegistry::capacity) {
				break;
			}
		}

		int16 selectedRow = 0;
		_state.interactionStripHeightAttributes = static_cast<uint16>((lineCounts[0] - 1) << 8);
		_state.interactionStripRow = 0;
		_state.interactionStripColumn = 0;
		int16 selectedIndex = remainingActions;
		for (int candidate = InteractionActionRegistry::capacity - 1; candidate >= 0; candidate--) {
			if ((currentFrame.usedFlags & (1 << candidate)) == 0) {
				selectedIndex = static_cast<int16>(candidate);
			}
		}

		// Managed-only mouse support: this choice loop reads hover and clicks itself (input/mouse_input.h).
		MouseInput &mouse = g_engine->getMouseInput();
		MouseInput::Mode previousMouseMode = mouse.mode();
		mouse.setMode(MouseInput::Mode::Handled);
		while (true) {
			_state.displayFlags |= kDisplayWaitingForVBlankMask;
			_actorAnimator.updateActorAnimationFrames();

			// Managed-only mouse support: hovering an entry selects it; clicking it chooses it like B.
			bool mouseChose = false;
			{
				Common::Point click;
				int16 index;
				int16 row;
				if (mouse.takeMoved() &&
					findInteractionActionAt(mouse.contentPosition(), currentFrame.usedFlags, lineCounts,
											_state.interactionActions.count(), index, row)) {
					selectedIndex = index;
					selectedRow = row;
				}

				if (mouse.takeLeftClick(click) &&
					findInteractionActionAt(click, currentFrame.usedFlags, lineCounts,
											_state.interactionActions.count(), index, row)) {
					selectedIndex = index;
					selectedRow = row;
					mouseChose = true;
				}
			}

			bool movedUp = false;
			if (_state.isButtonDown(ControllerButtons::Up) &&
				flagIsSet(_state.previousControllerOneInput, kUpDirectionMask) && selectedIndex != 0) {
				int16 candidate = static_cast<int16>(selectedIndex - 1);
				while (candidate >= 0 && (currentFrame.usedFlags & (1 << candidate)) != 0) {
					candidate--;
				}

				if (candidate >= 0) {
					selectedIndex = candidate;
					selectedRow -= lineCounts[candidate];
					movedUp = true;
				}
			}

			if (!movedUp && _state.isButtonDown(ControllerButtons::Down) &&
				flagIsSet(_state.previousControllerOneInput, kDownDirectionMask)) {
				int16 candidate = static_cast<int16>(selectedIndex + 1);
				if (candidate < _state.interactionActions.count() && candidate <
																		 InteractionActionRegistry::capacity) {
					while ((currentFrame.usedFlags & (1 << candidate)) != 0) {
						candidate++;
						if (candidate == InteractionActionRegistry::capacity) {
							break;
						}
					}

					if (candidate != InteractionActionRegistry::capacity) {
						selectedRow += lineCounts[selectedIndex];
						selectedIndex = candidate;
					}
				}
			}

			_state.interactionStripRow = selectedRow;
			_state.interactionStripHeightAttributes = static_cast<uint16>((lineCounts[selectedIndex] - 1)
																		  << 8);
			while (flagIsSet(_state.displayFlags, kDisplayWaitingForVBlankMask)) {
				if (!waitForRoomRetrace()) {
					return Optional<SessionExit>(SessionExit::HostClosed);
				}
			}

			// Either held action button selects; both released repeat the
			// complete publication loop. The strip is hidden before any selected-entry side effect.
			if (!_state.isButtonDown(ControllerButtons::B) &&
				!_state.isButtonDown(ControllerButtons::A) && !mouseChose) {
				continue;
			}

			_state.interactionStripColumn = -1;
			break;
		}

		// Managed-only mouse support: dialogue after the choice takes clicks again.
		mouse.setMode(previousMouseMode);

		currentFrame.usedFlags |= 1 << selectedIndex;
		const InteractionAction &selectedAction = _state.interactionActions[selectedIndex];
		fillInteractionTextWindow(interfaceStartColumn);
		_state.interfaceTileAttributes &= kInterfacePaletteClearMask;
		publishBinaryMaskTiles(6, 1, _state.interfaceTileAttributes);
		_dialogue.drawDialogueText(DialogueTextSource(selectedAction.labelTextOffset));
		_interactions.chooseRandomShaggyInteractionAnimation();
		_state.interactionFlags |= kInteractionTalkingAnimationMask;
		Optional<SessionExit> dismissalExit = _dialogue.waitForDialogueDismissal();
		if (dismissalExit.hasValue()) {
			return dismissalExit;
		}

		_state.interactionFlags &= static_cast<uint8>(~kInteractionTalkingAnimationMask);
		_state.actorAnimationOffsets[kShaggyActorSlot] = static_cast<int16>(_state.actorPositionIndices[kShaggyActorSlot] + 4);
		_state.actorAnimationRestartFlags |= kShaggyActorMask;

		_state.selectedInteractionActionStateValue = selectedAction.roomObjectStateValue;
		_state.roomScriptCurrentOffset = selectedAction.scriptStartOffset;
		_state.roomScriptEndOffset = selectedAction.scriptStartOffset + selectedAction.scriptLength;

		_dialogue.drawDialogueText(DialogueTextSource(Common::String()));
		uint8 descriptionOptions = static_cast<uint8>(_state.interactionDescriptionFlags);
		uint8 nonzeroPaletteIndex = static_cast<uint8>(descriptionOptions & 0x0F);
		_state.interfaceTileAttributes |= static_cast<uint16>((descriptionOptions & 0x30) << 9);
		publishBinaryMaskTiles(nonzeroPaletteIndex, 1, _state.interfaceTileAttributes);

		int16 roomObjectIndex = static_cast<int16>(_state.currentInteraction - 3);
		if (roomObjectIndex >= 0) {
			int8 fixedPositionIndex = _state.roomObjects[roomObjectIndex].fixedPositionIndex;
			if (fixedPositionIndex >= 0 && _state.selectedInteractionActionStateValue >= 0) {
				int actorIndex = fixedPositionIndex + 2;
				_state.actorAnimationOffsets[actorIndex] = _state.selectedInteractionActionStateValue;
				_state.actorAnimationDelays[actorIndex] = -1;
				_state.actorAnimationRestartFlags |= static_cast<uint8>(1 << actorIndex);
			}
		}

		Optional<SessionExit> responseExit =
			_dialogue.presentDialogueAndWait(DialogueTextSource(selectedAction.responseDialogueOffset));
		if (responseExit.hasValue()) {
			return responseExit;
		}

		_dialogue.drawDialogueText(DialogueTextSource(Common::String()));
		_state.automaticInteractionFlags = 0;
		int32 selectedScriptStartOffset = _state.roomScriptCurrentOffset;
		Optional<SessionExit> executionExit = _roomScripts.runRoomScriptCommands();
		if (executionExit.hasValue()) {
			return executionExit;
		}

		_state.roomScriptCurrentOffset = selectedScriptStartOffset;

		if (flagIsSet(_state.automaticInteractionFlags, kAutomaticInteractionStopMask)) {
			if (parentFrames.empty()) {
				break;
			}

			currentFrame = parentFrames.back();
			parentFrames.pop_back();
			continue;
		}

		if (flagIsSet(_state.roomScriptFlags, kRoomScriptUnwindActionMenuMask)) {
			_state.roomScriptFlags &= static_cast<uint8>(~kRoomScriptUnwindActionMenuMask);
			parentFrames.clear();
			break;
		}

		parentFrames.push_back(currentFrame);
		currentFrame = InteractionActionMenuFrame(_state.roomScriptCurrentOffset, _state.roomScriptEndOffset, 0);
	}

	_state.interactionStripColumn = -1;
	fillInteractionTextWindow(interfaceStartColumn);
	if (!runInterfaceTransitionCountdown()) {
		return Optional<SessionExit>(SessionExit::HostClosed);
	}

	_scene.loadLayerRows(_graphicsWorkspace.interfaceTileBlock(), TileLayer::Interface,
						 interfaceStartColumn, kInterfaceBlockStartRow, kInterfaceBlockColumnCount,
						 kInterfaceBlockRowCount);
	publishBinaryMaskTiles(0x0F, 1,
						   static_cast<uint16>(_state.interfaceTileAttributes &
											   kInterfacePaletteClearMask));

	_state.interactionFlags &= static_cast<uint8>(~kInteractionMenuActiveMask);
	if (!waitForRoomRetrace()) {
		return Optional<SessionExit>(SessionExit::HostClosed);
	}

	_actionMenu.commitActionPromptUpdate();
	_actionMenu.refreshActionPrompts();
	return Optional<SessionExit>();
}

bool InteractionActionMenuExecutor::runInterfaceTransitionCountdown() {
	_state.roomInterfaceTransitionCountdown = 0x10;
	while (true) {
		_actorAnimator.updateActorAnimationFrames();
		if (_state.roomInterfaceTransitionCountdown < 0) {
			return true;
		}

		if (!waitForRoomRetrace()) {
			return false;
		}
	}
}

void InteractionActionMenuExecutor::publishBinaryMaskTiles(uint8 nonzeroPaletteIndex,
														   uint8 zeroPaletteIndex,
														   uint16 destinationAttributes) {
	int firstMaskTileIndex = (destinationAttributes & kInterfaceTileIndexMask) + kInterfaceMaskTileBaseDelta;
	Common::Array<uint8> maskTiles =
		colorise4bppMaskTiles(_rom, nonzeroPaletteIndex, zeroPaletteIndex);
	_scene.loadTilesAt(makeSpan(maskTiles), firstMaskTileIndex);
}

bool InteractionActionMenuExecutor::waitForRoomRetrace() {
	_roomVBlank.handleRoomVBlank();
	return _presenter.waitForVerticalBlank();
}

void InteractionActionMenuExecutor::fillInteractionTextWindow(int startColumn) {
	uint16 replacementCellWord = static_cast<uint16>(
		_state.interfaceTileAttributes + kInterfaceMaskTileBaseDelta);
	TileCell replacementCell = decodeTileCell(replacementCellWord);

	_scene.fillLayerRows(replacementCell, TileLayer::Interface, startColumn, kInterfaceBlockStartRow,
						 kInterfaceBlockColumnCount, kInterfaceBlockRowCount);
}
} // namespace Scooby
