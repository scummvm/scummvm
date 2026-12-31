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

#include "scooby/main_menu/controller.h"

#include "common/scummsys.h"

#include "common/array.h"
#include "common/func.h"

#include "scooby/main_menu/selection/debug_unlock_sequence.h"
#include "scooby/sound/gems_audio.h"

namespace Scooby {
const Common::Array<uint16> MainMenuController::kSelectionCursorFrameOffsets{
	0x0000, 0x0010, 0x0020, 0x0010};

MainMenuController::MainMenuController(const ScoobyDooRom &rom, MainMenuPresentation &menuPresentation,
									   MainMenuVBlankHandler &menuVBlank, ControllerInput &input,
									   RuntimeState &state, FramePresenter &presenter,
									   RestartSequence &restartSequence)
	: _rom(rom), _menuPresentation(menuPresentation), _menuVBlank(menuVBlank), _input(input), _state(state),
	  _presenter(presenter), _restartSequence(restartSequence), _menuInputState(state), _passwordDisplay(),
	  _roomObjectSelectionCatalog(rom), _roomSelectionCatalog(rom), _soundTestCatalog(rom),
	  _episodeInitializer(rom, state),
	  _invokeMainMenuVBlankFunctor(this, &MainMenuController::invokeMainMenuVBlank),
	  _roomObjectSelection(_roomObjectSelectionCatalog, menuPresentation, state, *this),
	  _roomSelection(_roomSelectionCatalog, menuPresentation, state, *this),
	  _soundTest(_soundTestCatalog, menuPresentation, input, state, *this),
	  _episodePasswordMenu(_episodeInitializer, menuPresentation, _menuInputState, _passwordDisplay, state,
						   *this) {
}

MainMenuExit MainMenuController::runMainMenu(const Common::Functor0<void> &beforeMenuRetrace) {
	if (!_presenter.fadePaletteOut(&beforeMenuRetrace)) {
		return MainMenuExit::HostClosed;
	}

	clearFlag(_state.initializationFlags, kInitPasswordResumeMask | kInitMenuRevealCompleteMask);
	clearFlag(_state.videoFlags, kVideoMenuLightningMask);
	_selectedRoomId = _state.roomId;
	_wideRevealOffset = 0xE0;
	_narrowRevealOffset = 0xE0;
	clearFlag(_state.videoFlags, kVideoUnusedBit3Mask);
	setFlag(_state.videoFlags, kVideoUnusedBit4Mask);
	setFlag(_state.videoFlags, kVideoScrollBypassMask);
	_menuVBlank.reset();
	_baseTileIndex = _menuPresentation.loadInitialAssets();
	_passwordDisplay.refresh(_state);
	if (!_menuPresentation.fadePaletteIn(_invokeMainMenuVBlankFunctor)) {
		return MainMenuExit::HostClosed;
	}

	setFlag(_state.videoFlags, kVideoMenuLightningMask);
	if (!waitForMainMenuVerticalBlank()) {
		return MainMenuExit::HostClosed;
	}

	if (!runMenuReveal()) {
		return MainMenuExit::HostClosed;
	}

	return prepareOptionsAndDispatch();
}

bool MainMenuController::runMenuReveal() {
	int revealDataPointer = 0x17064;
	for (int remainingFrames = 0x1B; remainingFrames >= 0; remainingFrames--) {
		_state.retraceCountdown = kRevealCountdown;
		if (remainingFrames == 0x1B || remainingFrames == 0x0D) {
			gemsStartSong(0x0B);
		}

		_menuPresentation.stageByteRleData(static_cast<int>(_rom.readUInt32(revealDataPointer)));
		revealDataPointer += static_cast<int>(sizeof(uint32));
		int16 wideRowMaskOffset;
		int16 wideColumnMaskOffset;
		if (!isRevealAnimationEnabled()) {
			wideRowMaskOffset = _wideRevealOffset;
			wideColumnMaskOffset = _wideRevealOffset;
			if (_wideRevealOffset != 0) {
				_wideRevealOffset -= 0x20;
			}
		} else {
			wideRowMaskOffset = _menuPresentation.animatedRowMaskOffset();
			wideColumnMaskOffset = 0;
		}

		_menuPresentation.composeWideMenuRevealTiles(wideRowMaskOffset, wideColumnMaskOffset);
		if (_wideRevealOffset == 0) {
			int16 narrowRowMaskOffset;
			int16 narrowColumnMaskOffset;
			if (!isRevealAnimationEnabled()) {
				narrowRowMaskOffset = _narrowRevealOffset;
				narrowColumnMaskOffset = _narrowRevealOffset;
				if (_narrowRevealOffset == 0) {
					setFlag(_state.initializationFlags, kInitMenuRevealCompleteMask);
				} else {
					_narrowRevealOffset -= 0x20;
				}
			} else {
				narrowRowMaskOffset = _menuPresentation.animatedRowMaskOffset();
				narrowColumnMaskOffset = 0;
			}

			_menuPresentation.composeNarrowMenuRevealTiles(narrowRowMaskOffset, narrowColumnMaskOffset);
		}

		bool skipRemainingReveal = false;
		if (!waitForRevealCommit(skipRemainingReveal)) {
			return false;
		}

		if (skipRemainingReveal) {
			break;
		}

		_menuPresentation.commitRevealSceneBuffers(_wideRevealOffset == 0);
		_menuPresentation.applyMenuSpriteVerticalOffset();

		_menuPresentation.commitStagedMenuPlane();
		_state.retraceCountdown = kRevealCountdown;
	}

	return true;
}

bool MainMenuController::waitForRevealCommit(bool &skipRemainingReveal) {
	while (_state.retraceCountdown >= 0) {
		if (!waitForMainMenuVerticalBlank()) {
			skipRemainingReveal = false;
			return false;
		}

		if (_state.wasButtonDown(ControllerButtons::Start)) {
			skipRemainingReveal = true;
			return true;
		}
	}

	skipRemainingReveal = false;
	return true;
}

MainMenuExit MainMenuController::prepareOptionsAndDispatch() {
	_wideRevealOffset = 0;
	_narrowRevealOffset = 0;
	setFlag(_state.initializationFlags, kInitMenuRevealCompleteMask);
	_menuPresentation.composeWideMenuRevealTiles(0, 0);
	_menuPresentation.composeNarrowMenuRevealTiles(0, 0);
	return presentOptionsAndDispatch();
}

MainMenuExit MainMenuController::presentOptionsAndDispatch() {
	int assetOffset;
	int optionCount;
	DispatchTable dispatchTable;
	if (flagIsClear(_state.initializationFlags, kInitGameInProgressMask)) {
		assetOffset = 0x1896C;
		optionCount = 3;
		dispatchTable = DispatchTable::Primary;
	} else {
		dispatchTable = DispatchTable::Alternate;
		if (flagIsClear(_state.initializationFlags, kInitDebugMenuMask)) {
			assetOffset = 0x18BFA;
			optionCount = 2;
		} else {
			assetOffset = 0x18CBE;
			optionCount = 4;
		}
	}

	_menuPresentation.stageByteRleData(assetOffset);
	if (!waitForPendingCommit()) {
		return MainMenuExit::HostClosed;
	}

	_menuPresentation.commitMenuSceneBuffers();

	_menuPresentation.commitStagedMenuPlane();
	if (flagIsSet(_state.initializationFlags, kInitGameInProgressMask)) {
		_menuPresentation.writeIndexedTileRow(_passwordDisplay.rows()[0], 1, 7);
		_menuPresentation.writeIndexedTileRow(_passwordDisplay.rows()[1], 1, 8);
	}

	Optional<int> selection = selectMainMenuOption(optionCount, _baseTileIndex);
	if (!selection.hasValue()) {
		return MainMenuExit::HostClosed;
	}

	return dispatchSelection(dispatchTable, selection.value());
}

bool MainMenuController::waitForPendingCommit() {
	while (_state.retraceCountdown >= 0) {
		if (!waitForMainMenuVerticalBlank()) {
			return false;
		}
	}

	return true;
}

Optional<int> MainMenuController::presentMenuAndSelectOption(int assetOffset, int optionCount) {
	_menuPresentation.stageByteRleData(assetOffset);

	if (!waitForPendingCommit()) {
		return Optional<int>();
	}

	_state.retraceCountdown = kSelectionCommitCountdown;

	_menuPresentation.commitMenuSceneBuffers();
	_menuPresentation.commitStagedMenuPlane();

	return selectMainMenuOption(optionCount, _baseTileIndex);
}

bool MainMenuController::presentCompressedMenuPlane(int assetOffset) {
	_menuPresentation.stageByteRleData(assetOffset);
	if (!waitForMainMenuVerticalBlank()) {
		return false;
	}

	_menuPresentation.commitStagedMenuPlane();
	return true;
}

bool MainMenuController::waitForFramesBeforeMainMenuVBlank(int frameCounter) {
	return _presenter.waitForFrames(frameCounter, &_invokeMainMenuVBlankFunctor);
}

MainMenuExit MainMenuController::dispatchSelection(DispatchTable dispatchTable, int selection) {
	Common::Functor0Mem<MainMenuExit, EpisodePasswordMenuController> runEpisodeOnePasswordMenuFunctor(
		&_episodePasswordMenu, &EpisodePasswordMenuController::runEpisodeOnePasswordMenu);
	Common::Functor0Mem<MainMenuExit, EpisodePasswordMenuController> runEpisodeTwoPasswordMenuFunctor(
		&_episodePasswordMenu, &EpisodePasswordMenuController::runEpisodeTwoPasswordMenu);
	Common::Functor0Mem<MainMenuExit, MainMenuController> runSoundTestMenuFunctor(
		this, &MainMenuController::runSoundTestMenu);
	Common::Functor0Mem<MainMenuExit, MainMenuController> commitSelectedRoomFunctor(
		this, &MainMenuController::commitSelectedRoomAtCurrentSelection);
	Common::Functor0Mem<MainMenuExit, MainMenuController> confirmRestartFunctor(
		this, &MainMenuController::confirmRestart);
	Common::Functor0Mem<MainMenuExit, MainMenuController> runRoomSelectionMenuFunctor(
		this, &MainMenuController::runRoomSelectionMenu);
	Common::Functor0Mem<MainMenuExit, MainMenuController> runRoomObjectRelocationMenuFunctor(
		this, &MainMenuController::runRoomObjectRelocationMenu);

	Common::Array<Common::Functor0<MainMenuExit> *> targets;
	if (dispatchTable == DispatchTable::Primary) {
		targets.push_back(&runEpisodeOnePasswordMenuFunctor);
		targets.push_back(&runEpisodeTwoPasswordMenuFunctor);
		targets.push_back(&runSoundTestMenuFunctor);
	} else {
		targets.push_back(&commitSelectedRoomFunctor);
		targets.push_back(&confirmRestartFunctor);
		targets.push_back(&runRoomSelectionMenuFunctor);
		targets.push_back(&runRoomObjectRelocationMenuFunctor);
	}

	return (*targets[static_cast<size_t>(selection)])();
}

Optional<int> MainMenuController::selectMainMenuOption(int optionCount, int baseTileIndex) {
	DebugMenuUnlockSequence debugMenuUnlockSequence;
	int cursorFrameIndex = 0;
	int selectionOffset = 0;
	int cursorFrameCountdown = 1;
	int lastSelectionOffset = (optionCount - 1) * kMenuOptionSpacing;
	_menuInputState.beginSelection();
	// Managed-only mouse support: this loop reads hover and clicks itself (input/mouse_input.h).
	MouseModeScope mouseMode(_input.mouse(), MouseInput::Mode::Handled);
	while (true) {
		// stage both menu buffers and advance the original unlock sequence.
		_state.retraceCountdown = kSelectionCommitCountdown;
		_menuPresentation.composeWideMenuRevealTiles(_menuPresentation.animatedRowMaskOffset(), 0);
		_menuPresentation.composeNarrowMenuRevealTiles(_menuPresentation.animatedRowMaskOffset(), 0);
		while (_state.retraceCountdown >= 0) {
			uint8 currentInput = _state.controllerOneInput;
			if (flagIsClear(_state.initializationFlags, kInitDebugMenuMask) &&
				debugMenuUnlockSequence.checkCheatCode(currentInput)) {
				setFlag(_state.initializationFlags, kInitDebugMenuMask);
				gemsStartSong(3);
			}

			// Managed-only mouse support: hovering a row selects it; clicking a row accepts it like Start.
			bool mouseAccepted = false;
			{
				MouseInput &mouse = _input.mouse();
				Common::Point click;
				if (mouse.takeMoved()) {
					Optional<int> row = _menuPresentation.selectionRowAt(mouse.contentPosition(), optionCount,
																		 kMenuOptionSpacing);
					if (row.hasValue()) {
						selectionOffset = row.value() * kMenuOptionSpacing;
					}
				}

				if (mouse.takeLeftClick(click)) {
					Optional<int> row = _menuPresentation.selectionRowAt(click, optionCount, kMenuOptionSpacing);
					if (row.hasValue()) {
						selectionOffset = row.value() * kMenuOptionSpacing;
						mouseAccepted = true;
					}
				}
			}

			if (_menuInputState.wasPressed(ControllerButtons::Up) && selectionOffset != 0) {
				selectionOffset -= kMenuOptionSpacing;
			}

			if (_menuInputState.wasPressed(ControllerButtons::Down) && selectionOffset !=
																		   lastSelectionOffset) {
				selectionOffset += kMenuOptionSpacing;
			}

			if (_menuInputState.wasPressed(ControllerButtons::Start) || mouseAccepted) {
				if (!waitForPendingCommit()) {
					_menuPresentation.updateSelectionCursor(selectionOffset, Optional<uint16>());
					return Optional<int>();
				}

				_menuPresentation.commitMenuSceneBuffers();
				_state.retraceCountdown = kSelectionCommitCountdown;
				int selection = selectionOffset / kMenuOptionSpacing;
				_menuPresentation.updateSelectionCursor(selectionOffset, Optional<uint16>());
				return Optional<int>(selection);
			}

			_menuInputState.captureCurrent();
			if (!waitForMainMenuVerticalBlank()) {
				_menuPresentation.updateSelectionCursor(selectionOffset, Optional<uint16>());
				return Optional<int>();
			}
		}

		_menuPresentation.commitMenuSceneBuffers();
		uint16 cursorAttributes = static_cast<uint16>(
			baseTileIndex + kSelectionCursorFrameOffsets[static_cast<size_t>(cursorFrameIndex)]);
		_menuPresentation.updateSelectionCursor(selectionOffset,
												Optional<uint16>(cursorAttributes));
		cursorFrameCountdown--;
		if (cursorFrameCountdown < 0) {
			cursorFrameCountdown = 1;
			cursorFrameIndex = (cursorFrameIndex + 1) % static_cast<int>(kSelectionCursorFrameOffsets.size());
		}
	}
}

bool MainMenuController::waitForMainMenuVerticalBlank() {
	invokeMainMenuVBlank();
	return _presenter.waitForVerticalBlank();
}

void MainMenuController::invokeMainMenuVBlank() {
	setFlag(_state.displayFlags, kDisplayWaitingForVBlankMask);
	_menuVBlank.handleMainMenuVBlank();
}

MainMenuExit MainMenuController::runSoundTestMenu() {
	return _soundTest.run() ? prepareOptionsAndDispatch() : MainMenuExit::HostClosed;
}

MainMenuExit MainMenuController::commitSelectedRoom(int16 selectedRoomId) {
	if (!_presenter.fadePaletteOut(&_invokeMainMenuVBlankFunctor)) {
		return MainMenuExit::HostClosed;
	}

	setFlag(_state.initializationFlags, kInitGameInProgressMask);
	if (_state.roomId != selectedRoomId) {
		_state.initialRoomPositionCoordinateOffset = 0;
	}

	_state.roomId = selectedRoomId;

	clearFlag(_state.videoFlags, kVideoScrollBypassMask);
	return MainMenuExit::ContinueToRoom;
}

MainMenuExit MainMenuController::confirmRestart() {
	Optional<int> selection = presentMenuAndSelectOption(kRestartMenuAssetOffset, kRestartOptionCount);
	if (!selection.hasValue()) {
		return MainMenuExit::HostClosed;
	}

	if (selection.value() == 0) {
		return prepareOptionsAndDispatch();
	}

	return _restartSequence.run(&_invokeMainMenuVBlankFunctor)
			   ? MainMenuExit::RestartRequested
			   : MainMenuExit::HostClosed;
}

MainMenuExit MainMenuController::runRoomSelectionMenu() {
	while (true) {
		if (!presentCompressedMenuPlane(kRoomSelectionMenuAssetOffset)) {
			return MainMenuExit::HostClosed;
		}

		Optional<int16> selection = _roomSelection.select(_selectedRoomId);
		if (!selection.hasValue()) {
			return MainMenuExit::HostClosed;
		}

		if (selection.value() <= 1) {
			continue;
		}

		_selectedRoomId = selection.value();
		_menuPresentation.restoreMainMenuSpriteLayout();
		return prepareOptionsAndDispatch();
	}
}

MainMenuExit MainMenuController::runRoomObjectRelocationMenu() {
	_menuPresentation.restoreBinaryMaskTiles();
	if (!presentCompressedMenuPlane(kRoomObjectRelocationMenuAssetOffset)) {
		return MainMenuExit::HostClosed;
	}

	Optional<int16> selectedObjectIndex = _roomObjectSelection.select();
	if (!selectedObjectIndex.hasValue()) {
		return MainMenuExit::HostClosed;
	}

	RoomObject &roomObject =
		_state.roomObjects[static_cast<size_t>(selectedObjectIndex.value())];
	Optional<int16> selectedRoomId = _roomSelection.select(roomObject.roomId);
	if (!selectedRoomId.hasValue()) {
		return MainMenuExit::HostClosed;
	}

	if (selectedRoomId.value() != roomObject.roomId) {
		if (roomObject.roomId == kInventoryRoomId) {
			size_t inventoryIndex = 0;
			while (_state.inventoryObjectIndices[inventoryIndex] != selectedObjectIndex.value()) {
				inventoryIndex++;
			}

			while (inventoryIndex < _state.inventoryObjectIndices.size() - 1) {
				_state.inventoryObjectIndices[inventoryIndex] = _state.inventoryObjectIndices[inventoryIndex +
																							  1];
				inventoryIndex++;
			}

			_state.inventoryObjectIndices.pop_back();
		} else if (selectedRoomId.value() == kInventoryRoomId) {
			_state.inventoryObjectIndices.push_back(selectedObjectIndex.value());
		}

		roomObject.roomId = selectedRoomId.value();
	}

	_menuPresentation.restoreMainMenuSpriteLayout();
	return prepareOptionsAndDispatch();
}
} // namespace Scooby
