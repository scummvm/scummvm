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

#include "scooby/rooms/script/command_executor.h"

#include "common/scummsys.h"

#include "scooby/rooms/room_object.h"
#include "scooby/sound/gems_audio.h"

namespace Scooby {

RoomScriptCommandExecutor::RoomScriptCommandExecutor(
	const ScoobyDooRom &rom, TileScene &scene, RuntimeState &state,
	const RoomCollisionProbe &collisionProbe, ScriptedRoomMovementExecutor &movement,
	DeterministicRandom &random, FramePresenter &presenter,
	RoomActorAnimator &actorAnimator, RoomVBlankHandler &roomVBlank,
	Common::Functor0<Optional<SessionExit>> &presentRoom,
	Common::Functor0<Optional<SessionExit>> &resetRoomStateForReload,
	Common::Functor0<Optional<SessionExit>> &reloadAndPresentRoom,
	InteractionController &interactions, RoomInterfaceTransitionExecutor &roomInterfaceTransitions,
	DialogueController &dialogue,
	Common::Functor1<int, Optional<SessionExit>> &invokeRoomScriptDispatchCallback,
	ActionMenuController &actionMenu, RoomTileStreamer &tileStreamer,
	Common::Functor1<const Common::Functor0<void> *, bool> &restartApplication)
	: _rom(rom), _state(state), _presenter(presenter), _reloadAndPresentRoom(reloadAndPresentRoom),
	  _resetRoomStateForReload(resetRoomStateForReload),
	  _actorAnimator(actorAnimator), _roomVBlank(roomVBlank),
	  _actionMenu(actionMenu), _scene(scene), _random(random), _dialogue(dialogue), _movement(movement),
	  _invokeRoomScriptDispatchCallback(invokeRoomScriptDispatchCallback),
	  _actorDescriptorCatalog(rom),
	  _actions(rom, scene, state, collisionProbe, random, presenter, actorAnimator,
			   roomVBlank, presentRoom, interactions, roomInterfaceTransitions, tileStreamer,
			   restartApplication),
	  _conditionEvaluator(rom, state), _verbModeSnapshot(0) {
}

Optional<SessionExit> RoomScriptCommandExecutor::execute(uint16 command, int mode,
														 int16 verbModeSnapshot) {
	_verbModeSnapshot = verbModeSnapshot;

	// Ghidra g_apRoomScriptCommandHandlers (ROM 0x00002354-0x000023DB): 34 entries in original index order.
	switch (command) {
	case 0x00:
		scriptCommand00NoOp(mode);
		break;
	case 0x01:
		executeRoomScriptCommand01VerbBlockStart(mode, _verbModeSnapshot);
		break;
	case 0x02:
		scriptCommand02AddPlayerChoiceInteractionLine(mode);
		break;
	case 0x03:
		scriptCommand03IfStatement(mode);
		break;
	case 0x04:
		scriptCommand04IfStatementNested(mode);
		break;
	case 0x05:
		scriptCommand05MoveObject(mode);
		break;
	case 0x06:
		scriptCommand06PlayObjAnim(mode);
		break;
	case 0x07:
		scriptCommand07RefreshObject(mode);
		break;
	case 0x08:
		scriptCommand08SetVariable(mode);
		break;
	case 0x09:
		executeRoomScriptCommand09(mode);
		break;
	case 0x0A:
		scriptCommand0ASetInventoryGfx(mode);
		break;
	case 0x0B:
		scriptCommand0BSetBackgroundGfx(mode);
		break;
	case 0x0C:
		scriptCommand0CRunAction(mode);
		break;
	case 0x0D:
		scriptCommand0DPlayOrStopAudio(mode);
		break;
	case 0x0E: // Shares its Ghidra table target with 0x1B.
	case 0x1B:
		scriptCommand0EOr1BMoveToPosition(mode);
		break;
	case 0x0F:
		scriptCommand0FWalkRelativeTo(mode);
		break;
	case 0x10:
		scriptCommand10Dialog(mode);
		break;
	case 0x11:
		scriptCommand11ChangeRoom(mode);
		break;
	case 0x12:
		scriptCommand12SetObjShape(mode);
		break;
	case 0x13:
		scriptCommand13Jump(mode);
		break;
	case 0x14:
		scriptCommand14SetObjShape(mode);
		break;
	case 0x15:
		scriptCommand15WaitNFrames(mode);
		break;
	case 0x16:
		scriptCommand16HideActor(mode);
		break;
	case 0x17:
		scriptCommand17WaitForObjAnim(mode);
		break;
	case 0x18:
		scriptCommand18ChangeRoomNoFade(mode);
		break;
	case 0x19:
		scriptCommand19ShowActor(mode);
		break;
	case 0x1A:
		executeRoomScriptCommand1ASetupPaletteRotation(mode);
		break;
	case 0x1C:
		executeRoomScriptCommand1CTestIfActorIsMoving(mode);
		break;
	case 0x1D:
		executeRoomScriptCommand1D(mode);
		break;
	case 0x1E:
		executeRoomScriptCommand1E(mode);
		break;
	case 0x1F:
		executeRoomScriptCommand1F(mode);
		break;
	case 0x20:
		executeRoomScriptCommand20StopActorMovement(mode);
		break;
	case 0x21:
		executeRoomScriptCommand21(mode);
		break;
	default:
		error("Room script command 0x%04X is outside the 34-entry handler table", command);
	}

	return _requestedSessionExit;
}

void RoomScriptCommandExecutor::scriptCommand00NoOp(int mode) {
	(void)mode;

	_state.roomScriptCurrentOffset += static_cast<int>(sizeof(uint16));
}

void RoomScriptCommandExecutor::scriptCommand03IfStatement(int mode) {
	(void)mode;
	int commandOffset = _state.roomScriptCurrentOffset;

	if (_conditionEvaluator.evaluateRoomScriptCondition()) {
		_state.roomScriptCurrentOffset = commandOffset + 16;
	} else {
		_state.roomScriptCurrentOffset = commandOffset + _rom.readInt16(commandOffset + 2);
	}
}

void RoomScriptCommandExecutor::scriptCommand04IfStatementNested(int mode) {
	int commandOffset = _state.roomScriptCurrentOffset;

	if (!_conditionEvaluator.evaluateRoomScriptCondition()) {
		_state.roomScriptCurrentOffset = commandOffset + _rom.readInt16(commandOffset + 2);
		return;
	}

	int parentEndOffset = _state.roomScriptEndOffset;
	_state.roomScriptEndOffset = commandOffset + _rom.readInt16(commandOffset + 2);
	_state.roomScriptCurrentOffset = commandOffset + 16;
	_requestedSessionExit = _invokeRoomScriptDispatchCallback(mode);
	if (_requestedSessionExit.hasValue()) {
		return;
	}

	if (flagIsSet(_state.automaticInteractionFlags, kAutomaticInteractionStopMask)) {
		return;
	}

	int nestedCursorOffset = _state.roomScriptCurrentOffset;
	_state.roomScriptEndOffset = parentEndOffset;
	_state.roomScriptCurrentOffset = nestedCursorOffset + _rom.readInt16(commandOffset + 4);
}

void RoomScriptCommandExecutor::scriptCommand06PlayObjAnim(int mode) {
	int commandOffset = _state.roomScriptCurrentOffset;

	if (mode != 0) {
		uint16 objectId = _rom.readUInt16(commandOffset + 2);
		int16 animationOffset = _rom.readInt16(commandOffset + 4);
		switch (objectId) {
		case 1:
			// Shaggy
			_state.actorAnimationOffsets[kShaggyActorSlot] = animationOffset;
			setFlag(_state.actorAnimationRestartFlags, kShaggyActorMask);
			while (true) {
				_actorAnimator.updateActorAnimationFrames();
				if (flagIsClear(_state.actorAnimationRestartFlags, kShaggyActorMask)) {
					break;
				}

				if (!waitForRoomVerticalBlank()) {
					return;
				}
			}

			break;
		case 2:
			// Scooby
			_state.actorAnimationOffsets[kScoobyActorSlot] = animationOffset;
			setFlag(_state.actorAnimationRestartFlags, kScoobyActorMask);
			while (true) {
				_actorAnimator.updateActorAnimationFrames();
				if (flagIsClear(_state.actorAnimationRestartFlags, kScoobyActorMask)) {
					break;
				}

				if (!waitForRoomVerticalBlank()) {
					return;
				}
			}

			break;
		default: {
			RoomObject &roomObject = _state.roomObjects[objectId - 3];
			if (roomObject.fixedPositionIndex >= 0) {
				int actorSlot = static_cast<uint8>(roomObject.fixedPositionIndex) + 2;
				uint8 actorMask = static_cast<uint8>(1 << (actorSlot & 0x07));
				_state.actorAnimationOffsets[actorSlot] = animationOffset;
				_state.actorAnimationDelays[actorSlot] = -1;
				setFlag(_state.actorAnimationRestartFlags, actorMask);
				while (true) {
					_actorAnimator.updateActorAnimationFrames();
					if (flagIsSet(_state.actorGraphicsReadyFlags, actorMask)) {
						break;
					}

					if (!waitForRoomVerticalBlank()) {
						return;
					}
				}
			}

			_state.roomObjects[0].tilePatchIndex = animationOffset;
			break;
		}
		}
	}

	_state.roomScriptCurrentOffset = commandOffset + 6;
}

void RoomScriptCommandExecutor::scriptCommand07RefreshObject(int mode) {
	int commandOffset = _state.roomScriptCurrentOffset;

	if (mode != 0) {
		uint16 objectId = _rom.readUInt16(commandOffset + 2);
		RoomObject &roomObject = _state.roomObjects[objectId - 3];
		if (roomObject.roomId == _state.roomId) {
			setFlag(roomObject.flags, kRoomObjectPatchPendingMask);
		}
		else if (roomObject.roomId == 1) {
			uint16 inventoryCount = static_cast<uint16>(_state.inventoryObjectIndices.size());

			uint16 inventoryPage = static_cast<uint16>(inventoryCount >> 2);
			if (inventoryPage != static_cast<uint16>(_state.menuPage - 1)) {
				_state.menuPage = static_cast<int16>(inventoryPage);
				_actionMenu.commitActionPromptUpdate();
			}
		}
	}

	_state.roomScriptCurrentOffset = commandOffset + 4;
}

void RoomScriptCommandExecutor::scriptCommand0ASetInventoryGfx(int mode) {
	int commandOffset = _state.roomScriptCurrentOffset;

	if (mode != 0) {
		uint16 objectId = _rom.readUInt16(commandOffset + 2);
		RoomObject &roomObject = _state.roomObjects[objectId - 3];
		roomObject.inventoryGraphicIndex = _rom.readInt16(commandOffset + 4);

		if (roomObject.roomId == 1) {
			if (!waitForRoomVerticalBlank()) {
				return;
			}

			_actionMenu.commitActionPromptUpdate();
		}
	}

	_state.roomScriptCurrentOffset = commandOffset + 6;
}

void RoomScriptCommandExecutor::scriptCommand0CRunAction(int mode) {
	int commandOffset = _state.roomScriptCurrentOffset;

	if (mode != 0) {
		_requestedSessionExit = _actions.execute(_rom.readUInt16(commandOffset + 2));
		if (_requestedSessionExit.hasValue()) {
			// The original non-returning action never reaches this command's shared cursor advance.
			return;
		}
	}

	_state.roomScriptCurrentOffset = commandOffset + 4;
}

void RoomScriptCommandExecutor::scriptCommand0DPlayOrStopAudio(int mode) {
	int commandOffset = _state.roomScriptCurrentOffset;

	if (mode != 0) {
		int16 encodedCommand = _rom.readInt16(commandOffset + 2);
		if (encodedCommand < 0) {
			stopAudioPlayback(static_cast<uint16>(encodedCommand) & 0x7FFF);
		} else {
			gemsStartSong(encodedCommand);
		}
	}

	_state.roomScriptCurrentOffset = commandOffset + 4;
}

void RoomScriptCommandExecutor::stopAudioPlayback(int command) {
	gemsStopSong(command);
}

void RoomScriptCommandExecutor::scriptCommand11ChangeRoom(int mode) {
	int commandOffset = _state.roomScriptCurrentOffset;

	if (mode != 0) {
		_state.roomId = _rom.readInt16(commandOffset + 2);
		_state.actorPositionIndices[kShaggyActorSlot] = _rom.readInt16(commandOffset + 6);

		uint8 displayFlags = _state.displayFlags;
		clearFlag(_state.displayFlags, kDisplayRoomUpdateEnabledMask);
		bool fadeCompleted = _presenter.fadePaletteOut(_roomVBlank.beforeRetraceCallback());
		_state.displayFlags = displayFlags;
		if (!fadeCompleted) {
			_requestedSessionExit = SessionExit::HostClosed;
			return;
		}

		_state.initialRoomPositionCoordinateOffset =
			static_cast<int16>(_rom.readUInt16(commandOffset + 4) << 2);
		_requestedSessionExit = _reloadAndPresentRoom();
		if (_requestedSessionExit.hasValue()) {
			// A native non-returning descendant never reaches this handler's final A5 advance.
			return;
		}
	}

	_state.roomScriptCurrentOffset = commandOffset + 8;
}

void RoomScriptCommandExecutor::scriptCommand12SetObjShape(int mode) {
	int commandOffset = _state.roomScriptCurrentOffset;

	if (mode != 0) {
		uint16 objectId = _rom.readUInt16(commandOffset + 2);
		_state.roomObjects[objectId - 3].shapeIndex = _rom.readInt16(commandOffset + 4);
	}

	_state.roomScriptCurrentOffset = commandOffset + 6;
}

void RoomScriptCommandExecutor::scriptCommand13Jump(int mode) {
	int commandOffset = _state.roomScriptCurrentOffset;

	if (mode == 0 && flagIsSet(_state.automaticInteractionFlags, kAutomaticInteractionScanMask)) {
		setFlag(_state.automaticInteractionFlags, kAutomaticInteractionStopMask);
		return;
	}

	_state.roomScriptCurrentOffset = commandOffset + _rom.readInt16(commandOffset + 2);
}

void RoomScriptCommandExecutor::scriptCommand14SetObjShape(int mode) {
	int commandOffset = _state.roomScriptCurrentOffset;

	if (mode != 0) {
		uint16 objectId = _rom.readUInt16(commandOffset + 2);
		_state.roomObjects[objectId - 3].shapeIndex = _rom.readInt16(commandOffset + 4);
	}

	_state.roomScriptCurrentOffset = commandOffset + 6;
}

void RoomScriptCommandExecutor::scriptCommand15WaitNFrames(int mode) {
	int commandOffset = _state.roomScriptCurrentOffset;

	if (mode != 0) {
		_state.retraceCountdown = _rom.readInt16(commandOffset + 2);
		while (true) {
			_actorAnimator.updateActorAnimationFrames();
			if (_state.retraceCountdown < 0) {
				break;
			}

			if (!waitForRoomVerticalBlank()) {
				return;
			}
		}
	}

	_state.roomScriptCurrentOffset = commandOffset + 4;
}

void RoomScriptCommandExecutor::scriptCommand16HideActor(int mode) {
	int commandOffset = _state.roomScriptCurrentOffset;

	if (mode != 0) {
		uint16 objectId = _rom.readUInt16(commandOffset + 2);
		int actorSlot;
		if (objectId == 1) {
			actorSlot = 0;
		} else if (objectId == 2) {
			actorSlot = 1;
		} else {
			RoomObject &roomObject = _state.roomObjects[objectId - 3];
			actorSlot = (static_cast<uint8>(roomObject.fixedPositionIndex) + 2) & 0x07;
		}

		_state.actorVisibilityBlockFlags |= static_cast<uint8>(1 << actorSlot);
	}

	_state.roomScriptCurrentOffset = commandOffset + 4;
}

void RoomScriptCommandExecutor::scriptCommand17WaitForObjAnim(int mode) {
	int commandOffset = _state.roomScriptCurrentOffset;

	if (mode != 0) {
		uint16 objectId = _rom.readUInt16(commandOffset + 2);
		int actorSlot;
		if (objectId == 1) {
			actorSlot = 0;
		} else if (objectId == 2) {
			actorSlot = 1;
		} else {
			RoomObject &roomObject = _state.roomObjects[objectId - 3];
			actorSlot = (static_cast<uint8>(roomObject.fixedPositionIndex) + 2) & 0x07;
		}

		uint8 actorMask = static_cast<uint8>(1 << actorSlot);
		while (true) {
			_actorAnimator.updateActorAnimationFrames();
			if (flagIsSet(_state.actorAnimationHoldFlags, actorMask)) {
				break;
			}

			if (!waitForRoomVerticalBlank()) {
				return;
			}
		}
	}

	_state.roomScriptCurrentOffset = commandOffset + 4;
}

int RoomScriptCommandExecutor::replaceIntegerCoordinate(int coordinate, int16 integer) {
	return (coordinate & 0x0000FFFF) | (static_cast<int>(integer) << 16);
}

bool RoomScriptCommandExecutor::waitForRoomVerticalBlank() {
	_roomVBlank.handleRoomVBlank();
	if (_presenter.waitForVerticalBlank()) {
		return true;
	}

	_requestedSessionExit = SessionExit::HostClosed;
	return false;
}

void RoomScriptCommandExecutor::scriptCommand18ChangeRoomNoFade(int mode) {
	int commandOffset = _state.roomScriptCurrentOffset;

	if (mode != 0) {
		_state.roomId = _rom.readInt16(commandOffset + 2);
		_state.actorPositionIndices[kShaggyActorSlot] = _rom.readInt16(commandOffset + 6);

		_state.initialRoomPositionCoordinateOffset =
			static_cast<int16>(_rom.readUInt16(commandOffset + 4) << 2);
		_requestedSessionExit = _resetRoomStateForReload();
		if (_requestedSessionExit.hasValue()) {
			// A native returning reset has no host-close path; the managed wait hands that result outward.
			return;
		}
	}

	_state.roomScriptCurrentOffset = commandOffset + 8;
}
} // namespace Scooby
