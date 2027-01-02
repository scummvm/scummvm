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

#include "scooby/rooms/script/controller.h"

namespace Scooby {

RoomScriptController::RoomScriptController(
	const ScoobyDooRom &rom, TileScene &scene, RuntimeState &state,
	const RoomCollisionProbe &collisionProbe, ScriptedRoomMovementExecutor &movement,
	DeterministicRandom &random, FramePresenter &presenter,
	RoomActorAnimator &actorAnimator, RoomVBlankHandler &roomVBlank,
	Common::Functor0<Optional<SessionExit>> &presentRoom,
	Common::Functor0<Optional<SessionExit>> &resetRoomStateForReload,
	Common::Functor0<Optional<SessionExit>> &reloadAndPresentRoom, InteractionController &interactions,
	RoomInterfaceTransitionExecutor &roomInterfaceTransitions, DialogueController &dialogue,
	ActionMenuController &actionMenu, RoomTileStreamer &tileStreamer,
	Common::Functor1<const Common::Functor0<void> *, bool> &restartApplication)
	: _rom(rom), _state(state),
	  _invokeRoomScriptDispatchCallbackFunctor(this, &RoomScriptController::invokeRoomScriptDispatchCallback),
	  _commands(rom, scene, state, collisionProbe, movement, random, presenter, actorAnimator,
				roomVBlank, presentRoom, resetRoomStateForReload, reloadAndPresentRoom,
				interactions, roomInterfaceTransitions, dialogue, _invokeRoomScriptDispatchCallbackFunctor,
				actionMenu, tileStreamer, restartApplication) {
}

Optional<SessionExit> RoomScriptController::runRoomScriptInitializationCommands() {
	_state.automaticInteractionFlags = kAutomaticInteractionMenuScanMask;
	_state.interactionActions.reset();

	int scriptStartOffset = _state.roomScriptCurrentOffset;
	int scriptEndOffset = _state.roomScriptEndOffset;

	Optional<SessionExit> requestedExit = dispatchRoomScriptCommands();
	if (requestedExit.hasValue()) {
		return requestedExit;
	}

	_state.roomScriptCurrentOffset = scriptStartOffset;
	_state.roomScriptEndOffset = scriptEndOffset;
	return Optional<SessionExit>();
}

Optional<SessionExit> RoomScriptController::dispatchRoomScriptCommands() {
	while (true) {
		if (_state.roomScriptEndOffset <= _state.roomScriptCurrentOffset) {
			return Optional<SessionExit>();
		}

		uint16 command = _rom.readUInt16(_state.roomScriptCurrentOffset);
		Optional<SessionExit> requestedExit = _commands.execute(
			command, 0, _state.selectedVerb);
		if (requestedExit.hasValue()) {
			return requestedExit;
		}

		if (flagIsSet(_state.automaticInteractionFlags, kAutomaticInteractionStopMask)) {
			return Optional<SessionExit>();
		}
	}
}

Optional<SessionExit> RoomScriptController::invokeRoomScriptDispatchCallback(int mode) {
	if (mode == 0) {
		return dispatchRoomScriptCommands();
	}

	return runRoomScriptCommands();
}

Optional<SessionExit> RoomScriptController::runRoomExitScript() {
	uint8 previousDisplayFlags = _state.displayFlags;

	int16 roomRecordByteOffset =
		static_cast<int16>(static_cast<uint16>(_state.roomId - 2) * kRoomRecordByteCount);
	int roomRecordTableOffset =
		static_cast<int>(_rom.readUInt32(_state.activeEpisodeDescriptorOffset + kEpisodeRoomRecordTableField));
	int relativeScriptOffset =
		static_cast<int>(_rom.readUInt32(roomRecordTableOffset + roomRecordByteOffset + kRoomExitScriptField));
	int scriptHeaderOffset =
		static_cast<int>(_rom.readUInt32(_state.activeEpisodeDescriptorOffset + kEpisodeRoomScriptBaseField)) +
		relativeScriptOffset;
	int16 scriptLength = _rom.readInt16(scriptHeaderOffset);
	_state.roomScriptCurrentOffset = scriptHeaderOffset + kRoomScriptHeaderByteCount;
	_state.roomScriptEndOffset = _state.roomScriptCurrentOffset + scriptLength;

	setFlag(_state.displayFlags, kDisplayInteractionPendingMask);
	Optional<SessionExit> requestedExit = runRoomScriptCommands();
	if (requestedExit.hasValue()) {
		// Original non-returning targets never reach native restoration; hand their managed exit outward.
		return requestedExit;
	}

	_state.displayFlags |= static_cast<uint8>(previousDisplayFlags & kDisplayInteractionPendingMask);
	return Optional<SessionExit>();
}

Optional<SessionExit> RoomScriptController::runRoomEntryScript() {
	uint8 previousDisplayFlags = _state.displayFlags;

	int16 roomRecordByteOffset =
		static_cast<int16>(static_cast<uint16>(_state.roomId - 2) * kRoomRecordByteCount);
	int roomRecordTableOffset =
		static_cast<int>(_rom.readUInt32(_state.activeEpisodeDescriptorOffset + kEpisodeRoomRecordTableField));
	int relativeScriptOffset =
		static_cast<int>(_rom.readUInt32(roomRecordTableOffset + roomRecordByteOffset + kRoomEntryScriptField));
	int scriptHeaderOffset =
		static_cast<int>(_rom.readUInt32(_state.activeEpisodeDescriptorOffset + kEpisodeRoomScriptBaseField)) +
		relativeScriptOffset;
	int16 scriptLength = _rom.readInt16(scriptHeaderOffset);
	_state.roomScriptCurrentOffset = scriptHeaderOffset + kRoomScriptHeaderByteCount;
	_state.roomScriptEndOffset = _state.roomScriptCurrentOffset + scriptLength;

	setFlag(_state.displayFlags, kDisplayInteractionPendingMask);
	Optional<SessionExit> requestedExit = runRoomScriptCommands();
	if (requestedExit.hasValue()) {
		return requestedExit;
	}

	_state.displayFlags |= static_cast<uint8>(previousDisplayFlags & kDisplayInteractionPendingMask);
	return Optional<SessionExit>();
}

Optional<SessionExit> RoomScriptController::runRoomScriptCommands() {
	while (true) {
		if ((_state.roomScriptFlags & kRoomScriptSkipMask) == kRoomScriptSkipMask) {
			return Optional<SessionExit>();
		}

		if (_state.roomScriptEndOffset <= _state.roomScriptCurrentOffset) {
			return Optional<SessionExit>();
		}

		uint16 command = _rom.readUInt16(_state.roomScriptCurrentOffset);
		Optional<SessionExit> requestedExit = _commands.execute(
			command, 1, _state.selectedVerb);
		if (requestedExit.hasValue()) {
			// A native non-returning target hands process control back to the managed application loop.
			return requestedExit;
		}

		if (flagIsSet(_state.automaticInteractionFlags, kAutomaticInteractionStopMask) || _state.roomScriptCurrentOffset >= _state.roomScriptEndOffset) {
			return Optional<SessionExit>();
		}
	}
}
} // namespace Scooby
