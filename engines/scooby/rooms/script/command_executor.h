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

#ifndef SCOOBY_ROOMS_SCRIPT_COMMAND_EXECUTOR_H
#define SCOOBY_ROOMS_SCRIPT_COMMAND_EXECUTOR_H

#include "common/scummsys.h"

#include "common/array.h"
#include "common/func.h"
#include "common/rect.h"

#include "scooby/rooms/actor_animation_descriptor_catalog.h"
#include "scooby/rooms/collision_probe.h"
#include "scooby/rooms/script/action_executor.h"
#include "scooby/rooms/script/condition_evaluator.h"
#include "scooby/rooms/tile_streamer.h"
#include "scooby/assets/rom.h"
#include "scooby/common/optional.h"
#include "scooby/graphics/tile_scene.h"
#include "scooby/interactions/action_menu_controller.h"
#include "scooby/interactions/dialogue_controller.h"
#include "scooby/movement/scripted_room_movement_executor.h"
#include "scooby/presentation/frame_presenter.h"
#include "scooby/randomness/deterministic_random.h"
#include "scooby/rooms/actor_animator.h"
#include "scooby/rooms/vblank/handler.h"
#include "scooby/runtime/runtime_state.h"

// Owns the executable room-script command mapping and its recovered handler boundaries.

namespace Scooby {

class RoomScriptCommandExecutor {
public:
	RoomScriptCommandExecutor(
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
		Common::Functor1<const Common::Functor0<void> *, bool> &restartApplication);

	Optional<SessionExit> execute(uint16 command, int mode,
								  int16 verbModeSnapshot);

private:
	// Consumes the one-word command record without changing command-specific state.
	// mode: ignored because scan and execution modes consume the same record.
	void scriptCommand00NoOp(int mode);

	// Chooses the fixed record end or its authored signed failure displacement.
	// mode: ignored because the shared condition record has the same meaning in either mode.
	void scriptCommand03IfStatement(int mode);

	// Runs a conditional nested script window and merges its resulting cursor into the parent window.
	// mode: selects the scan or execution dispatcher installed by the current script owner.
	void scriptCommand04IfStatementNested(int mode);

	// Selects an actor animation directly or through its fixed-position room object.
	// mode: zero scans past the command; nonzero applies its animation selection.
	void scriptCommand06PlayObjAnim(int mode);

	// Marks an active object pending or aligns the inventory page for an inventory object.
	// mode: zero scans past the command; nonzero applies its object update.
	void scriptCommand07RefreshObject(int mode);

	// Replaces an object's inventory graphic and refreshes inventory prompts when required.
	// mode: zero scans past the command; nonzero applies its object update.
	void scriptCommand0ASetInventoryGfx(int mode);

	// Dispatches one authored nested room-script action and advances past its command record.
	// mode: zero scans past the command; nonzero executes its nested action.
	void scriptCommand0CRunAction(int mode);

	// Routes one encoded audio command to its play or stop boundary.
	// mode: zero scans past the command; nonzero dispatches its audio request.
	void scriptCommand0DPlayOrStopAudio(int mode);

	static void stopAudioPlayback(int command);

	// Reloads a selected room from one explicit room, coordinate, and actor-position record.
	// mode: zero scans the eight-byte record; nonzero performs the fade and room reload.
	void scriptCommand11ChangeRoom(int mode);

	// Replaces one room object's complete shape index word.
	// mode: zero scans the six-byte record; nonzero applies its shape index.
	void scriptCommand12SetObjShape(int mode);

	// Stops automatic-interaction scanning at its marker or follows the marker's signed displacement.
	// mode: zero recognizes an active automatic-interaction scan; nonzero follows the displacement.
	void scriptCommand13Jump(int mode);

	// Replaces one room object's complete shape index word through command slot 0x14.
	// mode: zero scans the six-byte record; nonzero applies its shape index.
	void scriptCommand14SetObjShape(int mode);

	// Advances actor animations for an inclusive authored retrace countdown.
	// mode: zero scans the four-byte record; nonzero performs the timed animation wait.
	void scriptCommand15WaitNFrames(int mode);

	// Blocks visibility for a direct actor or a room object's assigned actor slot.
	// mode: zero scans the four-byte record; nonzero applies its actor visibility block.
	void scriptCommand16HideActor(int mode);

	// Advances animations until a direct actor or room object's assigned actor reaches a hold command.
	// mode: zero scans the four-byte record; nonzero waits for the selected actor hold.
	void scriptCommand17WaitForObjAnim(int mode);

	bool waitForRoomVerticalBlank();

	// Selects a room and opening actor coordinate before resetting its runtime state.
	// mode: zero scans the eight-byte record; nonzero applies the room selection and reset.
	void scriptCommand18ChangeRoomNoFade(int mode);

	// Records the non-returning handover from a nested movement command.
	void requestMovementHostClose() {
		_requestedSessionExit = SessionExit::HostClosed;
	}

	// Records an explicit session-exit request from a nested command owner.
	// exit: the requested session-exit value.
	void requestSessionExit(SessionExit exit) {
		_requestedSessionExit = exit;
	}

	// Shared by the command implementations below.
	static const uint8 kFixedPositionMask = 0x02;
	static int replaceIntegerCoordinate(int coordinate, int16 integer);

	// ---- Command 0x01, implemented in command_01.cpp ----

	// Evaluates the interaction condition in scan mode or follows its signed record displacement.
	// mode: zero evaluates the condition; nonzero skips directly by the record displacement.
	// verbMode: the selected verb (VerbEnum) snapshotted by the scan dispatcher.
	void executeRoomScriptCommand01VerbBlockStart(int mode, int16 verbMode);

	static const uint8 kConditionEvaluationMask = 0x02;
	static const uint8 kSecondaryInteractionLatchMask = 0x20;
	static const uint8 kStopDispatchMask = 0x01;

	// ---- Command 0x02, implemented in command_02.cpp ----

	// Conditionally registers one menu choice, then follows the record's signed cursor displacement.
	// mode: zero scans and may register the entry; nonzero only advances the cursor.
	void scriptCommand02AddPlayerChoiceInteractionLine(int mode);

	static const int kInteractionTextBaseField = 0x20;
	static const int kNestedScriptField = 0x0E;
	static const uint8 kRegistrationEnabledMask = 0x04;

	// ---- Command 0x05, implemented in command_05.cpp ----

	// Relocates one room object and consumes its complete six-byte command record.
	// mode: zero scans the record; any nonzero value applies the relocation.
	void scriptCommand05MoveObject(int mode);

	static const uint8 kCompactActorMask = 0x08;
	static const int kDynamicActorCount = 4;
	static const int kDynamicActorFirstSlot = 2;
	static const int kDynamicActorSlotLimit = kDynamicActorFirstSlot + kDynamicActorCount;
	static const int16 kInventoryRoomId = 1;
	static const uint8 kObjectTilePatchPendingMask = 0x01;

	// Returns false when host closure interrupted a synchronous wait (the caller must abort without consuming
	// the command record), true on normal completion.
	bool relocateFixedObject(RoomObject &roomObject, int16 newRoomId);

	// Returns true when host closure interrupted a synchronous wait (the caller must abort without consuming
	// the command record), false on normal completion.
	bool relocatePortableObject(RoomObject &roomObject, int objectIndex, uint16 encodedObjectId,
								int16 newRoomId);

	// Returns true when host closure interrupted the wait, false otherwise.
	bool refreshActionPromptsAfterRelocation(uint16 encodedObjectId);

	// ---- Command 0x08, implemented in command_08.cpp ----

	// Transfers one selected value through the command's complete source and destination operation matrix.
	// mode: zero scans past the command; nonzero applies its value transfer.
	void scriptCommand08SetVariable(int mode);

	// Preserves a mutable reference to the resolved room-object record and its aligned command-word offset,
	struct RoomObjectWordAddress {
		RoomObject &targetRoomObject;
		int byteOffset;

		RoomObjectWordAddress(RoomObject &newTargetRoomObject, int newByteOffset)
			: targetRoomObject(newTargetRoomObject), byteOffset(newByteOffset) {
		}
	};

	RoomObjectWordAddress resolveRoomObjectWordAddress(uint16 objectId, uint16 fieldOffset);

	// ---- Command 0x09, implemented in command_09.cpp ----

	// Replaces an indexed room-object byte and retires any active action icon.
	// mode: zero scans past the command; nonzero applies its object and icon updates.
	void executeRoomScriptCommand09(int mode);

	static const int kActionIconByteOffset = 0x16;

	// Preserves a mutable reference to the resolved room-object record and its command-byte offset.
	struct RoomObjectByteLocation {
		RoomObject &targetRoomObject;
		int byteOffset;

		RoomObjectByteLocation(RoomObject &newTargetRoomObject, int newByteOffset)
			: targetRoomObject(newTargetRoomObject), byteOffset(newByteOffset) {
		}
	};

	RoomObjectByteLocation resolveRoomObjectByte(uint16 objectId, int8 displacement);

	// ---- Command 0x0B, implemented in command_0b.cpp ----

	// Updates one object's shape and tile patch, optionally waiting for publication.
	// mode: zero scans past the command; nonzero applies its complete object update.
	void scriptCommand0BSetBackgroundGfx(int mode);

	static const uint8 kTilePatchPendingMask = 0x01;
	static const uint16 kTilePatchRetirementMask = 0xC000;

	// ---- Command 0x0E/0x1B, implemented in command_0e_or_1b.cpp ----

	// Places or moves one encoded actor or room object from an indexed or immediate destination.
	// mode: zero scans the record; nonzero executes every identity and movement branch.
	void scriptCommand0EOr1BMoveToPosition(int mode);

	static const uint16 kIndexedPositionCommand = 0x0E;
	static const int kIndexedRecordSize = 10;
	static const int kImmediateRecordSize = 12;

	Common::Point readTargetCoordinates(int commandOffset, uint16 command);
	bool placeActorDirectly(int actorSlot, int16 targetX, int16 targetY,
							int16 animationOffset,
							int16 initialDelay, uint8 actorMask);

	// ---- Command 0x0F, implemented in command_0f.cpp ----

	// Moves one encoded target relative to an actor or room-object coordinate source.
	// mode: zero scans the record; nonzero executes every descriptor, source, and target branch.
	void scriptCommand0FWalkRelativeTo(int mode);

	static const int kEpisodeShapeDataBaseField = 0x1C;
	static const int kEpisodeShapePointerTableField = 0x24;
	static const int kCommand0FRecordSize = 12;

	bool tryResolveTargetAnimationDescriptor(uint16 targetIdentity, int &descriptorOffset);
	Common::Point resolveRelativeDestination(int commandOffset, int animationDescriptorOffset);
	RoomObject &resolveRoomObject(uint16 objectId);
	static int16 getIntegerCoordinate(int fixedCoordinate);

	// Resolves signed coordinates through an animation descriptor's type-two interaction record.
	// animationDescriptorOffset: ROM offset of the selected actor animation descriptor.
	// positionOffset: signed position selector used to index the descriptor's word table.
	// Returns the type-two record's signed X and Y coordinates.
	Common::Point
	findInteractionTypeTwoRecord(int animationDescriptorOffset, int16 positionOffset);

	// ---- Command 0x10, implemented in command_10.cpp ----

	// Presents one authored dialogue with optional hold setup and reversible actor movement.
	// mode: zero scans the eight-byte record; nonzero executes every encoded branch.
	void scriptCommand10Dialog(int mode);

	static const int kDialogueBaseField = 0x20;
	static const int kMaskTileBaseDelta = 0x20;
	static const uint16 kPaletteAttributePreservationMask = 0x9FFF;
	static const int kCommand10RecordSize = 8;

	void generateDialogueMaskTiles(uint8 nonzeroPaletteIndex);
	bool playShaggyActorTurnAnimation(int16 previousPositionIndex, int16 nextPositionIndex);

	// ---- Command 0x19, implemented in command_19.cpp ----

	// Publishes a selected actor's current frame before restoring its visibility.
	// mode: zero scans the four-byte record; nonzero performs the publication transition.
	void scriptCommand19ShowActor(int mode);

	// ---- Command 0x1A, implemented in command_1a.cpp ----

	// Configures, disables, or immediately restores one animated palette range.
	// mode: zero scans the ten-byte record; nonzero evaluates its signed selector and control word.
	void executeRoomScriptCommand1ASetupPaletteRotation(int mode);

	// ---- Command 0x1C, implemented in command_1c.cpp ----

	// Mirrors the selected actor's movement-active bit into progress byte-zero bit two.
	// mode: zero scans the four-byte record; nonzero evaluates every actor-identity branch.
	void executeRoomScriptCommand1CTestIfActorIsMoving(int mode);

	// ---- Command 0x1D, implemented in command_1d.cpp ----

	// Mirrors the selected actor's animation-hold bit into progress byte-zero bit three.
	// mode: zero scans the four-byte record; nonzero evaluates every actor-identity branch.
	void executeRoomScriptCommand1D(int mode);

	// ---- Command 0x1E, implemented in command_1e.cpp ----

	// Selects one lead or companion position-transition animation and optionally waits for its hold.
	// mode: zero scans the six-byte record; nonzero executes every selector and sign branch.
	void executeRoomScriptCommand1E(int mode);

	// ---- Command 0x1F, implemented in command_1f.cpp ----

	// Advances animation until the selected actor has neither movement nor path traversal active.
	// mode: zero scans the four-byte record; nonzero evaluates every identity and wait branch.
	void executeRoomScriptCommand1F(int mode);

	// ---- Command 0x20, implemented in command_20.cpp ----

	// Cancels selected active movement or requests an animation-loop exit when movement is clear.
	// mode: zero scans the four-byte record; nonzero evaluates every identity and state branch.
	void executeRoomScriptCommand20StopActorMovement(int mode);

	// ---- Command 0x21, implemented in command_21.cpp ----

	// Installs an inline path stream and starts traversal for the selected actor.
	// mode: zero scans the variable-length record; nonzero installs all selected path state.
	void executeRoomScriptCommand21(int mode);

	const ScoobyDooRom &_rom;
	RuntimeState &_state;
	FramePresenter &_presenter;
	Common::Functor0<Optional<SessionExit>> &_reloadAndPresentRoom;
	Common::Functor0<Optional<SessionExit>> &_resetRoomStateForReload;
	RoomActorAnimator &_actorAnimator;
	RoomVBlankHandler &_roomVBlank;
	ActionMenuController &_actionMenu;
	TileScene &_scene;
	DeterministicRandom &_random;
	DialogueController &_dialogue;
	ScriptedRoomMovementExecutor &_movement;
	Common::Functor1<int, Optional<SessionExit>> &_invokeRoomScriptDispatchCallback;

	ActorAnimationDescriptorCatalog _actorDescriptorCatalog;
	RoomScriptActionExecutor _actions;
	RoomScriptConditionEvaluator _conditionEvaluator;

	int16 _verbModeSnapshot;
	Optional<SessionExit> _requestedSessionExit;
};
} // namespace Scooby

#endif // SCOOBY_ROOMS_SCRIPT_COMMAND_EXECUTOR_H
