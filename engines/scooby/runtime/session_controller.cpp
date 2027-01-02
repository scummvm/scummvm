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

#include "scooby/runtime/session_controller.h"

#include "common/algorithm.h"
#include "scooby/scooby.h"

namespace Scooby {

SessionController::SessionController(const ScoobyDooRom &rom, TileScene &scene, IndexedFrame &frame,
									 ControllerInput &input, Graphics::FrameLimiter &limiter, RuntimeState &state,
									 DeterministicRandom &random)
	: _rom(rom), _state(state), _input(input), _roomTileStreamer(_rom, scene, _state),
	  _roomActorInitializer(_rom, _state), _roomObjectTilePatches(_rom, scene, _state),
	  _roomSprites(_rom, scene, _state),
	  _roomVBlank(_rom, _input, _roomObjectTilePatches, scene, _roomSprites, _state, _roomTileStreamer,
				  _actionMenu, _roomActorUpdater),
	  _presenter(scene, frame, limiter), _restartSequence(_state, _presenter), _graphicsWorkspace(),
	  _waitForRoomVerticalBlankFunctor(this, &SessionController::waitForRoomVerticalBlank),
	  _presentRoomFunctor(this, &SessionController::presentRoom),
	  _resetRoomStateForReloadFunctor(this, &SessionController::resetRoomStateForReload),
	  _reloadAndPresentRoomFunctor(this, &SessionController::reloadAndPresentRoom),
	  _restartApplicationFunctor(this, &SessionController::restartApplication),
	  _actionMenu(_rom, scene, _graphicsWorkspace, _state, _waitForRoomVerticalBlankFunctor),
	  _roomCollisionProbe(_rom, _state),
	  _roomActorUpdater(_rom, scene, _state, _roomCollisionProbe, _actionMenu),
	  _actorAnimations(_rom, _state, _waitForRoomVerticalBlankFunctor),
	  _scriptedRoomMovement(_rom, _state, _roomCollisionProbe, _actorAnimations, _waitForRoomVerticalBlankFunctor),
	  _dialogue(_rom, scene, _state, _presenter, _actorAnimations, _roomVBlank, _interactions),
	  _interactions(_rom, _state, _waitForRoomVerticalBlankFunctor, random, _actionMenu, _dialogue,
					_interactionActionMenu, _roomScripts),
	  _roomInterfaceTransitions(_rom, scene, _graphicsWorkspace, _state, _actorAnimations,
								_waitForRoomVerticalBlankFunctor),
	  _roomSceneLoader(_rom, scene, _state, _actionMenu, _roomActorInitializer, _roomInterfaceTransitions,
					   _roomTileStreamer),
	  _roomScripts(_rom, scene, _state, _roomCollisionProbe, _scriptedRoomMovement, random, _presenter,
				   _actorAnimations, _roomVBlank, _presentRoomFunctor, _resetRoomStateForReloadFunctor,
				   _reloadAndPresentRoomFunctor, _interactions, _roomInterfaceTransitions, _dialogue, _actionMenu,
				   _roomTileStreamer, _restartApplicationFunctor),
	  _interactionActionMenu(_rom, scene, _graphicsWorkspace, _state, _presenter,
							 _actorAnimations, _roomVBlank, _interactions, _roomScripts, _dialogue, _actionMenu),
	  _studioLogos(_rom, scene, _presenter, _input, _roomVBlank),
	  _mainMenuPresentation(_rom, scene, _presenter), _mainMenuVBlank(_input, _mainMenuPresentation, random, _state),
	  _episodeOpening(_rom, scene, _presenter, _mainMenuVBlank, _state),
	  _mainMenu(_rom, _mainMenuPresentation, _mainMenuVBlank, _input, _state, _presenter, _restartSequence),
	  _scoobyWander(_rom, random, _state, _scriptedRoomMovement) {
	// Several owners above receive references to members declared after them (for example _roomVBlank
	// receives _actionMenu and _roomActorUpdater, and _dialogue receives _interactions). This is safe
	// because constructors only store these references; none is called until construction completes.
}

Optional<SessionExit> SessionController::runMainMenu() {
	switch (_mainMenu.runMainMenu(*_roomVBlank.beforeRetraceCallback())) {
	case MainMenuExit::ContinueToRoom:
		return Optional<SessionExit>();
	case MainMenuExit::RestartRequested:
		return Optional<SessionExit>(SessionExit::RestartRequested);
	case MainMenuExit::HostClosed:
		return Optional<SessionExit>(SessionExit::HostClosed);
	}

	error("Unhandled main-menu exit.");
	return Optional<SessionExit>(SessionExit::HostClosed); // unreachable, silences -Wreturn-type
}

bool SessionController::waitForRoomVerticalBlank() {
	_roomVBlank.handleRoomVBlank();
	return _presenter.waitForVerticalBlank();
}

Optional<SessionExit> SessionController::resetRoomStateForReload() {
	int32 scriptStartOffset = _state.roomScriptCurrentOffset;
	int32 scriptEndOffset = _state.roomScriptEndOffset;

	_state.controllerOneInput = 0xFF;
	clearFlag(_state.displayFlags, kDisplayInteractionCursorMask);
	_roomSceneLoader.loadRoomScene();
	setFlag(_state.displayFlags, kDisplayObjectAnimationsMask);
	setFlag(_state.displayFlags, kDisplayRoomUpdateEnabledMask);

	_roomVBlank.handleRoomVBlank();

	if (flagIsClear(_state.progressStateBytes[0], kProgressInterfaceHiddenMask)) {
		_actionMenu.refreshActionPrompts();
	}

	_actorAnimations.updateActorAnimationFrames();

	do {
		if (!waitForRoomVerticalBlank()) {
			return Optional<SessionExit>(SessionExit::HostClosed);
		}
	} while (_state.actorTileUploadPendingFlags != 0);

	Optional<SessionExit> requestedExit = _roomScripts.runRoomExitScript();
	if (requestedExit.hasValue()) {
		return requestedExit;
	}

	_state.roomScriptCurrentOffset = scriptStartOffset;
	_state.roomScriptEndOffset = scriptEndOffset;
	return Optional<SessionExit>();
}

Optional<SessionExit> SessionController::reloadAndPresentRoom() {
	Optional<SessionExit> resetExit = resetRoomStateForReload();
	if (resetExit.hasValue()) {
		return resetExit;
	}

	return presentRoom();
}

Optional<SessionExit> SessionController::presentRoom() {
	int32 scriptStartOffset = _state.roomScriptCurrentOffset;
	int32 scriptEndOffset = _state.roomScriptEndOffset;

	setFlag(_state.interactionFlags, kInteractionRefreshMask);
	_interactions.refreshInteractionDisplay();

	if (!waitForRoomVerticalBlank()) {
		return Optional<SessionExit>(SessionExit::HostClosed);
	}

	clearFlag(_state.displayFlags, kDisplayRoomUpdateEnabledMask);
	if (!_presenter.fadePaletteIn(makeSpan(_state.targetPalette), _roomVBlank.beforeRetraceCallback())) {
		return Optional<SessionExit>(SessionExit::HostClosed);
	}

	setFlag(_state.displayFlags, kDisplayRoomUpdateEnabledMask);

	_state.previousInteraction = _state.currentInteraction;
	_state.previousDisplayFlags = _state.displayFlags;
	_state.previousInteractionFlags = _state.interactionFlags;
	_state.previousRoomNameTextOffset = _state.roomNameTextOffset;
	_state.previousInteraction = _state.currentInteraction;
	_state.previousActionIcon = _state.activeVerbIcon;
	_state.previousSecondaryInteraction = _state.secondaryInteraction;

	Optional<SessionExit> requestedExit = _roomScripts.runRoomEntryScript();
	if (requestedExit.hasValue()) {
		return requestedExit;
	}

	_state.roomScriptCurrentOffset = scriptStartOffset;
	_state.roomScriptEndOffset = scriptEndOffset;
	return Optional<SessionExit>();
}

bool SessionController::loadRoomObjectTable() {
	_state.activeEpisodeDescriptorOffset = static_cast<int32>(
		_rom.readUInt32(
			kEpisodeDescriptorTableOffset + _state.episodeIndex * static_cast<int>(sizeof(uint32))));
	int descriptorOffset = _state.activeEpisodeDescriptorOffset;
	int sourceOffset = static_cast<int>(_rom.readUInt32(descriptorOffset + kDescriptorObjectStartField));
	int sourceEndOffset = static_cast<int>(_rom.readUInt32(descriptorOffset + kDescriptorObjectEndField));
	Common::Array<RoomObject> roomObjects;
	_state.inventoryObjectIndices.clear();

	while (sourceOffset != sourceEndOffset) {
		uint16 actionWord = _rom.readUInt16(sourceOffset + 10);
		uint16 flagsWord = _rom.readUInt16(sourceOffset + 12);
		bool hasFixedPosition = flagIsSet(flagsWord, kHasFixedPositionMask);

		RoomObject roomObject;
		roomObject.tilePatchIndex = _rom.readInt16(sourceOffset);
		roomObject.shapeIndex = _rom.readInt16(sourceOffset + 2);
		roomObject.inventoryGraphicIndex = _rom.readInt16(sourceOffset + 4);
		roomObject.roomId = _rom.readInt16(sourceOffset + 6);
		roomObject.positionIndex = _rom.readInt16(sourceOffset + 8);
		roomObject.fixedX = hasFixedPosition
								? _rom.readInt16(sourceOffset + kSourceRecordSize)
								: static_cast<int16>(0);
		roomObject.fixedY = hasFixedPosition
								? _rom.readInt16(
									  sourceOffset + kSourceRecordSize + static_cast<int>(sizeof(int16)))
								: static_cast<int16>(0);
		roomObject.suggestedVerb = static_cast<int8>(actionWord >> 8);
		roomObject.actionArgument = static_cast<uint8>(actionWord);
		roomObject.flags = static_cast<uint8>(flagsWord >> 8);
		roomObject.fixedPositionIndex = -1;

		roomObjects.push_back(roomObject);
		if (roomObject.roomId == kInventoryRoomId) {
			_state.inventoryObjectIndices.push_back(static_cast<int32>(roomObjects.size()) - 1);
		}

		sourceOffset += hasFixedPosition ? kExtendedSourceRecordSize : kSourceRecordSize;
	}

	_state.roomObjects = roomObjects;

	int scriptHeaderOffset = static_cast<int>(_rom.readUInt32(
		descriptorOffset + kDescriptorInitialRoomScriptField));
	_state.roomId = _rom.readInt16(scriptHeaderOffset);
	_state.resumeAudioCommand = _rom.readInt16(scriptHeaderOffset + static_cast<int>(sizeof(int16)));
	_state.roomScriptCurrentOffset = scriptHeaderOffset + kRoomScriptHeaderSize;
	_state.roomScriptEndOffset = _state.roomScriptCurrentOffset + _rom.readInt16(scriptHeaderOffset + 4);

	if (!_episodeOpening.runEpisodeOpeningSequence()) {
		return false;
	}

	stopAudioPlayback(0x1E);
	return true;
}

void SessionController::initializeRoomRuntimeState() {
	_state.actorAnimationDescriptorOffsets[kShaggyActorSlot] = 0x32700;
	_state.actorAnimationDescriptorOffsets[kScoobyActorSlot] = 0x642D0;
	_state.actorSelectedFrameOffsets[kShaggyActorSlot] = 0;
	_state.actorSelectedFrameOffsets[kScoobyActorSlot] = 0;

	_state.activeActorFlags = kShaggyAndScoobyActorMask;
	_state.actorAnimationRestartFlags = kShaggyAndScoobyActorMask;
	_state.actorCompactFrameFlags = kShaggyAndScoobyActorMask;
	_state.actorTileUploadPendingFlags = 0;
	_state.actorMovementFlags = 0;
	_state.actorCompactConversionPendingFlags = 0;
	_state.actorHighPriorityFlags = 0;
	_state.actorVisibilityBlockFlags = 0;
	_state.actorPriorityUpdateBlockFlags = 0;

	Common::fill(_state.actorAnimationOffsets.begin(), _state.actorAnimationOffsets.end(), 0);
	_state.actorAnimationOffsets[kShaggyActorSlot] = 4;
	_state.actorAnimationOffsets[kScoobyActorSlot] = 4;
	Common::fill(_state.actorPositionIndices.begin(), _state.actorPositionIndices.end(), 0);

	Common::fill(_state.actorAnimationDelays.begin(), _state.actorAnimationDelays.end(), static_cast<int16>(-1));
	Common::fill(_state.actorCurrentFrameDataOffsets.begin(), _state.actorCurrentFrameDataOffsets.end(), Optional<int32>());
	Common::fill(_state.actorPendingFrameDataOffsets.begin(), _state.actorPendingFrameDataOffsets.end(), Optional<int32>());

	_state.actorPreviousHorizontalScales[kShaggyActorSlot] = 0;
	_state.actorPreviousHorizontalScales[kScoobyActorSlot] = 0;
	_state.actorPreviousVerticalScales[kShaggyActorSlot] = 0;
	_state.actorPreviousVerticalScales[kScoobyActorSlot] = 0;

	_actorAnimations.updateActorAnimationFrames();
}

SessionExit SessionController::runGame() {
	bool loadingSavedGame = _state._saveGameData.shouldLoadGameData;
	if (loadingSavedGame) {
		// Managed-only save games: resume through the original password path with the password-equivalent
		// progress bytes; the rest of the saved world is applied before the saved room loads (below).
		_state.episodeIndex = _state._saveGameData.episodeIdx;
		Common::copy(_state._saveGameData.progressBytes.begin(),
					 _state._saveGameData.progressBytes.begin() + SaveGameData::kPasswordProgressByteCount,
					 _state.progressStateBytes.begin());
		_state.initialRoomId = _state._saveGameData.roomId;
		setFlag(_state.initializationFlags, kInitGameInProgressMask);
		setFlag(_state.initializationFlags, kInitPasswordResumeMask);
		_state.initialRoomPositionCoordinateOffset = 0;

		clearFlag(_state.videoFlags, kVideoScrollBypassMask);
		_state._saveGameData.shouldLoadGameData = false;
	} else {
		if (!_studioLogos.run()) {
			return SessionExit::HostClosed;
		}

		Optional<SessionExit> initialMenuExit = runMainMenu();
		if (initialMenuExit.hasValue()) {
			return initialMenuExit.value();
		}
	}

	initializeAudioDriver();
	_state.resetRuntimeState(_rom);
	if (!loadRoomObjectTable()) {
		return SessionExit::HostClosed;
	}

	// Managed-only: after the episode opening, a loaded save runs the password-resume scripts that rebuild the
	// world from the progress bytes behind a black screen. Skip presenting those retraces so the saved room
	// appears without the blank pause; presentation resumes before the room fades in. An early exit below
	// discards this session and its presenter, so no other path needs to restore it.
	if (loadingSavedGame) {
		_presenter.setPresentationSuspended(true);
	}

	initializeRoomRuntimeState();
	setFlag(_state.displayFlags, kDisplayInteractionPendingMask);
	clearFlag(_state.roomScriptFlags, kRoomScriptSkipMask);
	Optional<SessionExit> initialScriptExit = _roomScripts.runRoomScriptCommands();
	if (initialScriptExit.hasValue()) {
		return initialScriptExit.value();
	}

	clearFlag(_state.roomScriptFlags, kRoomScriptSkipMask);
	_state.advanceRoomScriptBlock(_rom);
	Optional<SessionExit> entryScriptExit = _roomScripts.runRoomScriptCommands();
	if (entryScriptExit.hasValue()) {
		return entryScriptExit.value();
	}

	clearFlag(_state.displayFlags, kDisplayInteractionPendingMask);
	if (flagIsSet(_state.initializationFlags, kInitPasswordResumeMask)) {
		_state.initialRoomPositionCoordinateOffset = 0;
		_state.roomId = _state.initialRoomId;
		// Managed-only save games: replace the world the password resume scripts rebuilt with the saved one
		// (all progress bytes, room objects, inventory and entry position), so the room loads from it.
		if (loadingSavedGame) {
			_state._saveGameData.applyWorldState(_state);
		}

		Optional<SessionExit> resetExit = resetRoomStateForReload();
		if (resetExit.hasValue()) {
			return resetExit.value();
		}
	}

	_presenter.setPresentationSuspended(false);
	Optional<SessionExit> presentationExit = presentRoom();
	if (presentationExit.hasValue()) {
		return presentationExit.value();
	}

	_roomInterfaceTransitions.finishRoomStartup();

	while (!g_engine->shouldQuit()) {
		if (_state._saveGameData.shouldLoadGameData) {
			return SessionExit::RestartRequested;
		}

		// Native VBLANK can preempt every pass through Ghidra 0x00000D38-0x000013B9. The managed loop
		// services that installed callback and presents one clocked frame before consuming its state.
		// Managed-only: this is the one point where no script or interaction is mid-flight, so allow ScummVM
		// saves during this wait unless an interaction is already queued to run.
		_state.saveAllowed = flagIsClear(_state.displayFlags, kDisplayInteractionPendingMask);
		bool frameCompleted;
		{
			// Managed-only mouse support: this retrace is the idle room loop (input/mouse_input.h).
			MouseModeScope mouseMode(_input.mouse(), MouseInput::Mode::RoomIdle);
			frameCompleted = waitForRoomVerticalBlank();
		}
		_state.saveAllowed = false;
		if (!frameCompleted) {
			return SessionExit::HostClosed;
		}

		Optional<SessionExit> automaticInteractionExit = _interactions.processAutomaticInteractions();
		if (automaticInteractionExit.hasValue()) {
			return automaticInteractionExit.value();
		}

		if (flagIsSet(_state.displayFlags, kDisplayInteractionPendingMask)) {
			Optional<SessionExit> selectedInteractionExit = _interactions.runSelectedInteraction();
			if (selectedInteractionExit.hasValue()) {
				return selectedInteractionExit.value();
			}

			_state.secondaryInteraction = 0;
			if (!waitForRoomVerticalBlank()) {
				return SessionExit::HostClosed;
			}

			clearFlag(_state.displayFlags, kDisplayInteractionPendingMask);
			if (!waitForRoomVerticalBlank()) {
				return SessionExit::HostClosed;
			}

			continue;
		}

		if (_state.isButtonDown(ControllerButtons::Start) && flagIsClear(_state.transitionFlags, kTransitionShaggyAlternateModeMask)) {
			clearFlag(_state.displayFlags, kDisplayRoomUpdateEnabledMask);
			if (!_presenter.fadePaletteOut(_roomVBlank.beforeRetraceCallback())) {
				return SessionExit::HostClosed;
			}

			Optional<SessionExit> menuExit = runMainMenu();
			if (menuExit.hasValue()) {
				return menuExit.value();
			}

			Optional<SessionExit> reloadExit = reloadAndPresentRoom();
			if (reloadExit.hasValue()) {
				return reloadExit.value();
			}

			clearFlag(_state.displayFlags, kDisplayInteractionPendingMask);
			if (!waitForRoomVerticalBlank()) {
				return SessionExit::HostClosed;
			}

			continue;
		}

		_interactions.refreshInteractionDisplay();
		_interactions.snapshotInteractionState();
		if (!_scoobyWander.tryStartRandomMove()) {
			return SessionExit::HostClosed;
		}

		if (flagIsSet(_state.displayFlags, kDisplayInteractionCursorMask)) {
			// Managed-only mouse support: the action-bar retrace inside is also the idle room loop.
			MouseModeScope mouseMode(_input.mouse(), MouseInput::Mode::RoomIdle);
			if (!_interactions.updateCursorInteraction()) {
				return SessionExit::HostClosed;
			}
		} else {
			bool restartRoomLoop = false;
			Optional<SessionExit> automaticUpdateExit = _interactions.updateAutomaticInteraction(
				restartRoomLoop);
			if (automaticUpdateExit.hasValue()) {
				return automaticUpdateExit.value();
			}

			if (restartRoomLoop) {
				continue;
			}
		}

		_actorAnimations.updateActorAnimationFrames();
	}

	return SessionExit::HostClosed;
}
} // namespace Scooby
