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

#include "scooby/rooms/script/action_executor.h"

#include "common/scummsys.h"
#include "scooby/sound/gems_audio.h"

namespace Scooby {

RoomScriptActionExecutor::RoomScriptActionExecutor(
	const ScoobyDooRom &rom, TileScene &scene, RuntimeState &state,
	const RoomCollisionProbe &collisionProbe, DeterministicRandom &random,
	FramePresenter &presenter, RoomActorAnimator &actorAnimator,
	RoomVBlankHandler &roomVBlank, Common::Functor0<Optional<SessionExit>> &presentRoom,
	InteractionController &interactions, RoomInterfaceTransitionExecutor &roomInterfaceTransitions,
	RoomTileStreamer &tileStreamer,
	Common::Functor1<const Common::Functor0<void> *, bool> &restartApplication)
	: _rom(rom), _state(state), _random(random), _presenter(presenter),
	  _actorAnimator(actorAnimator), _roomVBlank(roomVBlank),
	  _presentRoom(presentRoom), _interactions(interactions), _roomInterfaceTransitions(roomInterfaceTransitions),
	  _waitForRoomVerticalBlankFunctor(this, &RoomScriptActionExecutor::waitForRoomVerticalBlank),
	  _requestSessionExitFunctor(this, &RoomScriptActionExecutor::requestSessionExit),
	  _tryExecuteRoomScriptAction02Functor(this, &RoomScriptActionExecutor::tryExecuteScriptAction02PresentRoom),
	  _scriptAction03FadeOutFunctor(this, &RoomScriptActionExecutor::scriptAction03FadeOut),
	  _action05Or0CExecutor(rom, scene, state, actorAnimator, _waitForRoomVerticalBlankFunctor,
							interactions, roomInterfaceTransitions, tileStreamer),
	  _action1EExecutor(rom, scene, state, presenter, actorAnimator, roomVBlank,
						restartApplication, _requestSessionExitFunctor),
	  _action27Executor(state, presenter, actorAnimator, roomVBlank,
						_requestSessionExitFunctor),
	  _cameraPanExecutor(state, actorAnimator, _waitForRoomVerticalBlankFunctor),
	  _coordinateSpriteExecutor(rom, scene, state),
	  _duelActionExecutor(rom, scene, state, collisionProbe, random, presenter, actorAnimator,
						  roomVBlank, _tryExecuteRoomScriptAction02Functor, _scriptAction03FadeOutFunctor,
						  _requestSessionExitFunctor),
	  _foregroundOverrideExecutor(rom, scene, state, _waitForRoomVerticalBlankFunctor),
	  _pairedActorTransitionExecutor(state, actorAnimator, _waitForRoomVerticalBlankFunctor) {
}

Optional<SessionExit> RoomScriptActionExecutor::execute(uint16 action) {
	// (ROM 0x00002EB4-0x00002FAB): 62 entries in original index order.
	switch (action) {
	case 0x00:
		scriptAction00NoOp();
		break;
	case 0x01:
		executeRoomScriptAction01();
		break;
	case 0x02:
		scriptAction02PresentRoom();
		break;
	case 0x03:
		scriptAction03FadeOut();
		break;
	case 0x04:
		scriptAction04WaitForButtonPress();
		break;
	case 0x05: // Shared with 0x0C.
	case 0x0C:
		_action05Or0CExecutor.executeRoomScriptAction05Or0CScoobyShaggyScaredCloseUpAnim();
		break;
	case 0x06:
		executeRoomScriptAction06();
		break;
	case 0x07:
		_foregroundOverrideExecutor.scriptAction07FlashlightModeOn();
		break;
	case 0x08:
		_foregroundOverrideExecutor.scriptAction08FlashlightModeOff();
		break;
	case 0x09:
		scriptAction09HideScoobyDoo();
		break;
	case 0x0A:
		scriptAction0AShowScoobyDoo();
		break;
	case 0x0B:
		scriptAction0BScoobyDooStartAnimation();
		break;
	case 0x0D:
		_cameraPanExecutor.scriptAction0DLockCamera();
		break;
	case 0x0E:
		_cameraPanExecutor.scriptAction0EUnlockCamera();
		break;
	case 0x0F:
		_cameraPanExecutor.scriptAction0FCameraPanRight();
		break;
	case 0x10:
		_cameraPanExecutor.scriptAction10CameraPanLeft();
		break;
	case 0x11:
		scriptAction11StopShaggyLeadMode();
		break;
	case 0x12:
		scriptAction12StartShaggyLeadMode();
		break;
	case 0x13:
		scriptAction13PlaySfxOnItemUseOrTake();
		break;
	case 0x14:
		scriptAction14PlaySfx2();
		break;
	case 0x15:
		_pairedActorTransitionExecutor.executeRoomScriptAction15();
		break;
	case 0x16:
		_pairedActorTransitionExecutor.executeRoomScriptAction16();
		break;
	case 0x17:
		_coordinateSpriteExecutor.scriptAction17ShowObjectSprite();
		break;
	case 0x18:
		_coordinateSpriteExecutor.scriptAction18ShowObjectAltSprite();
		break;
	case 0x19:
		_coordinateSpriteExecutor.scriptAction19HideObjectSprite();
		break;
	case 0x1A:
		scriptAction1AStartVanBump();
		break;
	case 0x1B:
		scriptAction1BStopVanBump();
		break;
	case 0x1C:
		_roomInterfaceTransitions.finishRoomStartup();
		break;
	case 0x1D:
		_roomInterfaceTransitions.executeRoomScriptAction1D();
		break;
	case 0x1E:
		_action1EExecutor.executeRoomScriptAction1EEndCreditScroll();
		break;
	case 0x1F:
		executeRoomScriptAction1F();
		break;
	case 0x20:
		executeRoomScriptAction20();
		break;
	case 0x21:
		executeRoomScriptAction21();
		break;
	case 0x22:
		executeRoomScriptAction22();
		break;
	case 0x23:
		executeRoomScriptAction23StopScalingActors();
		break;
	case 0x24:
		executeRoomScriptAction24StartScalingActors();
		break;
	case 0x25:
		executeRoomScriptAction25();
		break;
	case 0x26:
		executeRoomScriptAction26();
		break;
	case 0x27:
		_action27Executor.executeRoomScriptAction27();
		break;
	case 0x28:
		executeRoomScriptAction28();
		break;
	case 0x29:
		executeRoomScriptAction29();
		break;
	case 0x2A:
		executeRoomScriptAction2A();
		break;
	case 0x2B:
		executeRoomScriptAction2B();
		break;
	case 0x2C:
		executeRoomScriptAction2C();
		break;
	case 0x2D:
		executeRoomScriptAction2D();
		break;
	case 0x2E:
		executeRoomScriptAction2E();
		break;
	case 0x2F:
		executeRoomScriptAction2F();
		break;
	case 0x30:
		executeRoomScriptAction30();
		break;
	case 0x31:
		executeRoomScriptAction31();
		break;
	case 0x32:
		_duelActionExecutor.executeRoomScriptAction32();
		break;
	case 0x33:
		executeRoomScriptAction33();
		break;
	case 0x34:
		executeRoomScriptAction34();
		break;
	case 0x35:
		executeRoomScriptAction35();
		break;
	case 0x36:
		executeRoomScriptAction36();
		break;
	case 0x37:
		executeRoomScriptAction37();
		break;
	case 0x38:
		executeRoomScriptAction38();
		break;
	case 0x39:
		executeRoomScriptAction39();
		break;
	case 0x3A:
		executeRoomScriptAction3A();
		break;
	case 0x3B:
		executeRoomScriptAction3B();
		break;
	case 0x3C:
		scriptAction3CEnableScoobyAndShaggyWalkingSideBySide();
		break;
	case 0x3D:
		scriptAction3DDisableScoobyAndShaggyWalkingSideBySide();
		break;
	default:
		error("Room script action 0x%04X is outside the 62-entry handler table", action);
	}

	return _requestedSessionExit;
}

// Preserves the intentional no-op action-table entry.
//
// Ghidra: executeRoomScriptAction00 (0x00002FAC).
void RoomScriptActionExecutor::scriptAction00NoOp() {
}

// Enables automatic-interaction gate zero without disturbing the byte's other gates.
//
// Ghidra: executeRoomScriptAction01 (0x0000453E).
void RoomScriptActionExecutor::executeRoomScriptAction01() {
	_state.automaticInteractionFlags |= 0x01;
}

// Calls the separate room-presentation owner without absorbing its original boundary.
//
// Ghidra: executeRoomScriptAction02 (0x00004548).
void RoomScriptActionExecutor::scriptAction02PresentRoom() {
	_requestedSessionExit = _presentRoom();
}

bool RoomScriptActionExecutor::tryExecuteScriptAction02PresentRoom() {
	scriptAction02PresentRoom();
	return !_requestedSessionExit.hasValue();
}

// Fades the palette while preserving the complete display-flag byte around the operation.
//
// Ghidra: executeRoomScriptAction03 (0x0000454E).
void RoomScriptActionExecutor::scriptAction03FadeOut() {
	uint8 displayFlags = _state.displayFlags;
	_state.displayFlags &= 0xBF;

	bool fadeCompleted = _presenter.fadePaletteOut(_roomVBlank.beforeRetraceCallback());
	_state.displayFlags = displayFlags;
	if (!fadeCompleted) {
		_requestedSessionExit = SessionExit::HostClosed;
	}
}

// Advances automatic interactions and actor animation until A or B receives a new press.
//
// Ghidra: executeRoomScriptAction04 (0x00004568).
void RoomScriptActionExecutor::scriptAction04WaitForButtonPress() {
	while (true) {
		_requestedSessionExit = _interactions.processAutomaticInteractions();
		if (_requestedSessionExit.hasValue()) {
			return;
		}

		_actorAnimator.updateActorAnimationFrames();

		// Ghidra 0x00004570-0x00004589: A has priority. A released falls through to B, newly pressed A
		// returns, and held A repeats immediately without sampling either B state.
		if (_state.isButtonDown(ControllerButtons::A)) {
			if ((_state.previousControllerOneInput & 0x40) != 0) {
				return;
			}

			if (!waitForRoomVerticalBlank()) {
				return;
			}

			continue;
		}

		if (!_state.isButtonDown(ControllerButtons::B)) {
			if (!waitForRoomVerticalBlank()) {
				return;
			}

			continue;
		}

		if ((_state.previousControllerOneInput & 0x10) == 0) {
			if (!waitForRoomVerticalBlank()) {
				return;
			}

			continue;
		}

		return;
	}
}

// Finishes the room/interface startup transition when its progress bit remains active.
//
// Ghidra: executeRoomScriptAction06 (0x0000481A).
void RoomScriptActionExecutor::executeRoomScriptAction06() {
	if ((_state.progressStateBytes[0] & 0x02) == 0) {
		return;
	}

	_roomInterfaceTransitions.finishRoomStartup();
}

// Hide Scooby
//
// Ghidra: executeRoomScriptAction09 (0x00004496).
void RoomScriptActionExecutor::scriptAction09HideScoobyDoo() {
	_state.interactionFlags |= 0x80;
	_state.actorVisibilityBlockFlags |= kScoobyActorMask;
}

// Show Scooby
//
// Ghidra: executeRoomScriptAction0A (0x000044A8).
void RoomScriptActionExecutor::scriptAction0AShowScoobyDoo() {
	_state.interactionFlags &= 0x7F;
	_state.actorVisibilityBlockFlags &= static_cast<uint8>(~kScoobyActorMask);
}

// Derives Scooby's animation offset and suspends its normal update path.
//
// Ghidra: executeRoomScriptAction0B (0x00002FFC).
void RoomScriptActionExecutor::scriptAction0BScoobyDooStartAnimation() {
	// Ghidra 0x00002FFC-0x00003003: load slot one's signed position index and add four with word wrap.
	// Ghidra 0x00003004-0x00003009: replace slot one's raw descriptor-relative animation offset.
	_state.actorAnimationOffsets[kScoobyActorSlot] = static_cast<int16>(_state.actorPositionIndices[kScoobyActorSlot] + 4);

	_state.videoFlags |= 0x04;
}

// Suppresses normal Shaggy movement and automatic animation selection.
//
// Ghidra: executeRoomScriptAction11 (0x000043AC).
void RoomScriptActionExecutor::scriptAction11StopShaggyLeadMode() {
	_state.roomBehaviorFlags |= kRoomBehaviorSuspendShaggyMovementMask;
}

// Restores normal Shaggy movement and automatic animation selection.
//
// Ghidra: executeRoomScriptAction12 (0x000043B6).
void RoomScriptActionExecutor::scriptAction12StartShaggyLeadMode() {
	_state.roomBehaviorFlags &= static_cast<uint8>(~kRoomBehaviorSuspendShaggyMovementMask);
}

// Play item use/take sound effect.
//
// Ghidra: executeRoomScriptAction13 (0x00004374).
void RoomScriptActionExecutor::scriptAction13PlaySfxOnItemUseOrTake() {
	uint16 selection = _random.scaleNextRandomValue(2);

	if (selection != 0) {
		gemsStartSong(static_cast<uint16>(selection + 0x26));
		return;
	}

	gemsStartSong(0x25);
}

// Random sfx, used in episode 2
//
// Ghidra: executeRoomScriptAction14 (0x00004390).
void RoomScriptActionExecutor::scriptAction14PlaySfx2() {
	uint16 selection = _random.scaleNextRandomValue(2);

	if (selection != 0) {
		gemsStartSong(static_cast<uint16>(selection + 0x29));
		return;
	}

	gemsStartSong(0x28);
}

// Start vertical screen bump. Used in Mystery Machine intro sequence
//
// Ghidra: executeRoomScriptAction1A (0x00004274).
void RoomScriptActionExecutor::scriptAction1AStartVanBump() {
	_state.scrollAnimationPhaseOffset = -1;
	_state.scrollAnimationDelayCursor = 1;

	_state.scrollAnimationDelay = static_cast<int8>(_rom.readByte(0x3247C));

	_state.roomBehaviorFlags |= kRoomBehaviorVanBumpMask;
}

// Stop vertical screen bump.
//
// Ghidra: executeRoomScriptAction1B (0x00004298).
void RoomScriptActionExecutor::scriptAction1BStopVanBump() {
	_state.roomBehaviorFlags &= static_cast<uint8>(~kRoomBehaviorVanBumpMask);
}

// Reverses lead-actor vertical movement polarity.
//
// Ghidra: executeRoomScriptAction1F (0x000041A2).
void RoomScriptActionExecutor::executeRoomScriptAction1F() {
	_state.transitionFlags |= kTransitionReverseVerticalControlsMask;
}

// Restores normal lead-actor vertical movement polarity.
//
// Ghidra: executeRoomScriptAction20 (0x000041AC).
void RoomScriptActionExecutor::executeRoomScriptAction20() {
	_state.transitionFlags &= static_cast<uint8>(~kTransitionReverseVerticalControlsMask);
}

// Waits for a prioritized direction and publishes its scripted result. Used in Episode 2, Room 23
//
// Ghidra: executeRoomScriptAction21 (0x0000415A).
void RoomScriptActionExecutor::executeRoomScriptAction21() {
	while (true) {
		_actorAnimator.updateActorAnimationFrames();

		if (_state.isButtonDown(ControllerButtons::Left)) {
			_state.roomObjects[0].scriptStateWords[0] = 0;
			break;
		}

		if (_state.isButtonDown(ControllerButtons::Right)) {
			_state.roomObjects[0].scriptStateWords[0] = 1;
			break;
		}

		if (_state.isButtonDown(ControllerButtons::Down)) {
			_state.roomObjects[0].scriptStateWords[0] = 2;
			break;
		}

		if (!waitForRoomVerticalBlank()) {
			return;
		}
	}

	_state.actorAnimationLoopExitFlags |= kShaggyActorMask;
}

// Selects Shaggy's position-dependent animation and waits for its graphics publication.
//
// Ghidra: executeRoomScriptAction22 (0x00004120).
void RoomScriptActionExecutor::executeRoomScriptAction22() {
	if (static_cast<int16>(_state.actorXFixedCoordinates[kShaggyActorSlot] >> 16) < 0x0114) {
		_state.actorAnimationOffsets[kShaggyActorSlot] = 0x0049;
	} else {
		_state.actorAnimationOffsets[kShaggyActorSlot] = 0x004A;
	}

	_state.actorAnimationDelays[kShaggyActorSlot] = -1;
	_state.actorAnimationRestartFlags |= kShaggyActorMask;

	while (true) {
		_actorAnimator.updateActorAnimationFrames();
		if ((_state.actorGraphicsReadyFlags & kShaggyActorMask) != 0) {
			break;
		}

		if (!waitForRoomVerticalBlank()) {
			return;
		}
	}
}

// Stop scaling actors based on their position in the room.
//
// Ghidra: executeRoomScriptAction23 (0x0000410C).
void RoomScriptActionExecutor::executeRoomScriptAction23StopScalingActors() {
	_state.transitionFlags |= kTransitionSkipCompactScaleMask;
}

// Start scaling actors based on their position in the room.
//
// Ghidra: executeRoomScriptAction24 (0x00004116).
void RoomScriptActionExecutor::executeRoomScriptAction24StartScalingActors() {
	_state.transitionFlags &= static_cast<uint8>(~kTransitionSkipCompactScaleMask);
}

// Advances actor animations until actor slot zero's path traversal finishes.
//
// Ghidra: executeRoomScriptAction25 (0x000040FC).
void RoomScriptActionExecutor::executeRoomScriptAction25() {
	while (true) {
		// Ghidra 0x000040FC-0x000040FF: advance every actor animation at least once.
		_actorAnimator.updateActorAnimationFrames();

		// Ghidra 0x00004100-0x00004109: return when slot zero's path is inactive; otherwise retain the
		// complete back edge. The original relies on asynchronous room interrupts to update path state,
		// so service the installed room callback and one clocked host frame before each continuation.
		if ((_state.actorPathActiveFlags & kShaggyActorMask) == 0) {
			break;
		}

		if (!waitForRoomVerticalBlank()) {
			return;
		}
	}

	// Ghidra 0x0000410A-0x0000410B: return after the first observed inactive path state.
}

// Publishes whether actor slot zero's path traversal has finished.
//
// Ghidra: executeRoomScriptAction26 (0x000040E0).
void RoomScriptActionExecutor::executeRoomScriptAction26() {
	// Ghidra 0x000040E0-0x000040E7: initialize the first room object's result to path-still-active zero.
	_state.roomObjects[0].scriptStateWords[0] = 0;

	// Ghidra 0x000040E8-0x000040F1: preserve the active path branch and return with that zero result.
	if ((_state.actorPathActiveFlags & kShaggyActorMask) != 0) {
		return;
	}

	// Ghidra 0x000040F2-0x000040FB: an inactive slot-zero path overwrites the result with one and returns.
	_state.roomObjects[0].scriptStateWords[0] = 1;
}

// Requests an unwind from every nested interaction-action menu after the current script.
//
// Ghidra: executeRoomScriptAction28 (0x00003F4E).
void RoomScriptActionExecutor::executeRoomScriptAction28() {
	// Ghidra 0x00003F4E-0x00003F57: set only the one-shot action-menu unwind flag and return.
	_state.roomScriptFlags |= 0x04;
}

// Enables paired actor-zero and actor-slot-two transition processing.
//
// Ghidra: executeRoomScriptAction29 (0x00003F3A).
void RoomScriptActionExecutor::executeRoomScriptAction29() {
	// Ghidra 0x00003F3A-0x00003F43: set only transition bit three and return.
	_state.transitionFlags |= kTransitionMirrorShaggyMask;
}

// Restores independent actor processing after the paired transition mode.
//
// Ghidra: executeRoomScriptAction2A (0x00003F44).
void RoomScriptActionExecutor::executeRoomScriptAction2A() {
	// Ghidra 0x00003F44-0x00003F4D: clear only transition bit three and return.
	_state.transitionFlags &= static_cast<uint8>(~kTransitionMirrorShaggyMask);
}

// Installs actor zero's alternate direct animation and waits for its graphics publication.
//
// Ghidra: executeRoomScriptAction2B (0x00003ED2).
void RoomScriptActionExecutor::executeRoomScriptAction2B() {
	// Ghidra 0x00003ED2-0x00003ED9: enter the alternate actor-zero transition mode.
	_state.transitionFlags |= kTransitionShaggyAlternateModeMask;

	// Ghidra 0x00003EDA-0x00003EE1: select direct rather than compact frame decoding for actor zero.
	_state.actorCompactFrameFlags &= static_cast<uint8>(~kShaggyActorMask);

	// Ghidra 0x00003EE2-0x00003EF3: install the alternate descriptor and select animation 0x001E.
	_state.actorAnimationDescriptorOffsets[kShaggyActorSlot] = 0xB5D02;
	_state.actorAnimationOffsets[kShaggyActorSlot] = 0x1E;

	// Ghidra 0x00003EF4-0x00003F0B: restart actor zero, update every animation stream, and retain the
	// backward branch until sprite publication sets actor zero's graphics-ready bit. The original loop
	// relies on asynchronous room VBlank interrupts; service its callback and clock on each continuation.
	_state.actorAnimationRestartFlags |= kShaggyActorMask;
	while (true) {
		_actorAnimator.updateActorAnimationFrames();
		if ((_state.actorGraphicsReadyFlags & kShaggyActorMask) != 0) {
			break;
		}

		if (!waitForRoomVerticalBlank()) {
			return;
		}
	}

	// Ghidra 0x00003F0C-0x00003F15: clear display bit seven and return.
	_state.displayFlags &= 0x7F;
}

// Restores actor zero's normal compact descriptor and leaves its alternate transition mode.
//
// Ghidra: executeRoomScriptAction2C (0x00003F16).
void RoomScriptActionExecutor::executeRoomScriptAction2C() {
	// Ghidra 0x00003F16-0x00003F1D: restore compact-frame conversion for actor slot zero.
	_state.actorCompactFrameFlags |= kShaggyActorMask;

	// Ghidra 0x00003F1E-0x00003F27: restore actor zero's normal animation descriptor.
	_state.actorAnimationDescriptorOffsets[kShaggyActorSlot] = 0x32700;

	// Ghidra 0x00003F28-0x00003F2F: leave the alternate actor-zero transition mode.
	_state.transitionFlags &= static_cast<uint8>(~kTransitionShaggyAlternateModeMask);

	// Ghidra 0x00003F30-0x00003F39: clear display bit seven and return.
	_state.displayFlags &= 0x7F;
}

// Suspends actor-zero animation synchronization and fixes the cursor at the transition position.
//
// Ghidra: executeRoomScriptAction2D (0x00003EBE).
void RoomScriptActionExecutor::executeRoomScriptAction2D() {
	// Ghidra 0x00003EBE-0x00003EC7: set only transition bit six and return.
	_state.transitionFlags |= kTransitionCenteredCursorMask;
}

// Restores normal actor-zero animation synchronization and cursor updates.
//
// Ghidra: executeRoomScriptAction2E (0x00003EC8).
void RoomScriptActionExecutor::executeRoomScriptAction2E() {
	// Ghidra 0x00003EC8-0x00003ED1: clear only transition bit six and return.
	_state.transitionFlags &= static_cast<uint8>(~kTransitionCenteredCursorMask);
}

// Queues the first room object's script result as the next scripted interaction.
//
// Ghidra: executeRoomScriptAction2F (0x00003E96).
void RoomScriptActionExecutor::executeRoomScriptAction2F() {
	// Ghidra 0x00003E96-0x00003E9D: set the selected-interaction loop's scripted-processing flag.
	_state.roomScriptFlags |= 0x08;

	// Ghidra 0x00003E9E-0x00003EA7: snapshot the first room object's result word for that loop.
	_state.scriptedInteraction = _state.roomObjects[0].scriptStateWords[0];

	// Ghidra 0x00003EA8-0x00003EA9: return with every other room-script flag and object field intact.
}

// Suppresses random interaction-animation selection until action 0x31 restores it.
//
// Ghidra: executeRoomScriptAction30 (0x00003EAA).
void RoomScriptActionExecutor::executeRoomScriptAction30() {
	// Ghidra 0x00003EAA-0x00003EB3: set only transition bit seven and return.
	_state.transitionFlags |= kTransitionSuppressRandomAnimationMask;
}

// Restores random interaction-animation selection suppressed by action 0x30.
//
// Ghidra: executeRoomScriptAction31 (0x00003EB4).
void RoomScriptActionExecutor::executeRoomScriptAction31() {
	// Ghidra 0x00003EB4-0x00003EBD: clear only transition bit seven and return.
	_state.transitionFlags &= static_cast<uint8>(~kTransitionSuppressRandomAnimationMask);
}

// Selects direct room-object tile-patch transfers without changing other video state.
//
// Ghidra: executeRoomScriptAction33 (0x0000312E).
void RoomScriptActionExecutor::executeRoomScriptAction33() {
	// Ghidra 0x0000312E-0x00003135: set only the direct room-object tile-patch transfer flag.
	_state.videoFlags |= 0x01;

	// Ghidra 0x00003136-0x00003137: return with every other video-state flag preserved.
}

// Restores cached room-object tile-patch application after action 0x33.
//
// Ghidra: executeRoomScriptAction34 (0x00003138).
void RoomScriptActionExecutor::executeRoomScriptAction34() {
	// Ghidra 0x00003138-0x0000313F: clear only the direct room-object tile-patch transfer flag.
	_state.videoFlags &= 0xFE;

	// Ghidra 0x00003140-0x00003141: return with every other video-state flag preserved.
}

// Runs the scripted actor-zero handover and selects actor two's corresponding animation.
//
// Ghidra: executeRoomScriptAction35 (0x0000301E).
void RoomScriptActionExecutor::executeRoomScriptAction35() {
	// Ghidra 0x0000301E-0x0000302F: select actor-zero animation 0x45 and wait until its prior decoded
	// frame is published. The original room VBlank remains active during the busy loop; invoke its callback
	// and clocked host frame once for each managed continuation instead of discarding the wait branch.
	_state.actorAnimationOffsets[kShaggyActorSlot] = 0x45;
	while ((_state.actorTileUploadPendingFlags & kShaggyActorMask) != 0) {
		if (!waitForRoomVerticalBlank()) {
			return;
		}
	}

	// Ghidra 0x00003030-0x0000303D: restart actor zero and immediately advance all animation streams.
	_state.actorAnimationRestartFlags |= kShaggyActorMask;
	_actorAnimator.updateActorAnimationFrames();

	// Ghidra 0x0000303E-0x0000304D: replace only actor zero's signed integer coordinate halves,
	// preserving both fractional low words.
	_state.actorXFixedCoordinates[kShaggyActorSlot] = (_state.actorXFixedCoordinates[kShaggyActorSlot] & 0x0000FFFF) | (0x0128 << 16);
	_state.actorYFixedCoordinates[kShaggyActorSlot] = (_state.actorYFixedCoordinates[kShaggyActorSlot] & 0x0000FFFF) | (0x0040 << 16);

	// Ghidra 0x0000304E-0x00003071: advance until actor zero holds. Interaction bit seven bypasses
	// actor-one traversal waiting; otherwise a still-active path returns through the complete update loop.
	while (true) {
		_actorAnimator.updateActorAnimationFrames();
		if ((_state.actorAnimationHoldFlags & kShaggyActorMask) == 0) {
			if (!waitForRoomVerticalBlank()) {
				return;
			}

			continue;
		}

		if ((_state.interactionFlags & 0x80) != 0) {
			break;
		}

		if ((_state.actorPathActiveFlags & kScoobyActorMask) == 0) {
			break;
		}

		if (!waitForRoomVerticalBlank()) {
			return;
		}
	}

	// Ghidra 0x00003072-0x0000308D: independently resample interaction bit seven and preserve both
	// authored actor-two animation outcomes.
	if ((_state.interactionFlags & 0x80) == 0) {
		_state.actorAnimationOffsets[2] = 0;
	} else {
		_state.actorAnimationOffsets[2] = 4;
	}

	// Ghidra 0x0000308E-0x0000309B: restart actor two and immediately advance all animation streams.
	_state.actorAnimationRestartFlags |= 0x04;
	_actorAnimator.updateActorAnimationFrames();

	// Ghidra 0x0000309C-0x000030A5: block visibility for actors zero and one, then return.
	_state.actorVisibilityBlockFlags |= kShaggyAndScoobyActorMask;
}

// Restores normal actor-slot updates suspended by action 0x0B.
//
// Ghidra: executeRoomScriptAction36 (0x00003014).
void RoomScriptActionExecutor::executeRoomScriptAction36() {
	// Ghidra 0x00003014-0x0000301B: clear only the actor-slot update suspension flag.
	_state.videoFlags &= 0xFB;

	// Ghidra 0x0000301C-0x0000301D: return with every other video flag preserved.
}

// Runs the second scripted actor-zero handover and selects actor two's paired animation.
//
// Ghidra: executeRoomScriptAction37 (0x000030A6).
void RoomScriptActionExecutor::executeRoomScriptAction37() {
	// Ghidra 0x000030A6-0x000030B7: select actor-zero animation 0x47 and wait until its prior decoded
	// frame is published. The original room VBlank remains active during the busy loop; invoke its callback
	// and clocked host frame once for each managed continuation instead of discarding the wait branch.
	_state.actorAnimationOffsets[kShaggyActorSlot] = 0x47;
	while ((_state.actorTileUploadPendingFlags & kShaggyActorMask) != 0) {
		if (!waitForRoomVerticalBlank()) {
			return;
		}
	}

	// Ghidra 0x000030B8-0x000030C5: restart actor zero and immediately advance all animation streams.
	_state.actorAnimationRestartFlags |= kShaggyActorMask;
	_actorAnimator.updateActorAnimationFrames();

	// Ghidra 0x000030C6-0x000030D5: replace only actor zero's signed integer coordinate halves,
	// preserving both fractional low words.
	_state.actorXFixedCoordinates[kShaggyActorSlot] = (_state.actorXFixedCoordinates[kShaggyActorSlot] & 0x0000FFFF) | (0x0058 << 16);
	_state.actorYFixedCoordinates[kShaggyActorSlot] = (_state.actorYFixedCoordinates[kShaggyActorSlot] & 0x0000FFFF) | (0x0050 << 16);

	// Ghidra 0x000030D6-0x000030F9: advance until actor zero holds. Interaction bit seven bypasses
	// actor-one traversal waiting; otherwise a still-active path returns through the complete update loop.
	while (true) {
		_actorAnimator.updateActorAnimationFrames();
		if ((_state.actorAnimationHoldFlags & kShaggyActorMask) == 0) {
			if (!waitForRoomVerticalBlank()) {
				return;
			}

			continue;
		}

		if ((_state.interactionFlags & 0x80) != 0) {
			break;
		}

		if ((_state.actorPathActiveFlags & kScoobyActorMask) == 0) {
			break;
		}

		if (!waitForRoomVerticalBlank()) {
			return;
		}
	}

	// Ghidra 0x000030FA-0x00003115: independently resample interaction bit seven and preserve both
	// authored actor-two animation outcomes.
	if ((_state.interactionFlags & 0x80) == 0) {
		_state.actorAnimationOffsets[2] = 1;
	} else {
		_state.actorAnimationOffsets[2] = 5;
	}

	// Ghidra 0x00003116-0x00003123: restart actor two and immediately advance all animation streams.
	_state.actorAnimationRestartFlags |= 0x04;
	_actorAnimator.updateActorAnimationFrames();

	// Ghidra 0x00003124-0x0000312D: block visibility for actors zero and one, then return.
	_state.actorVisibilityBlockFlags |= kShaggyAndScoobyActorMask;
}

// Disables the low-bit exit gate shared by room-script and dialogue processing.
//
// Ghidra: executeRoomScriptAction38 (0x00002FD6).
void RoomScriptActionExecutor::executeRoomScriptAction38() {
	// Ghidra 0x00002FD6-0x00002FDD: clear only the gate's bit-one component.
	_state.roomScriptFlags &= 0xFD;
	// Ghidra 0x00002FDE-0x00002FDF: return with every other room-script flag preserved.
}

// Arms the low-bit exit gate, latching it immediately for password-restored startup.
//
// Ghidra: executeRoomScriptAction39 (0x00002FE0).
void RoomScriptActionExecutor::executeRoomScriptAction39() {
	// Ghidra 0x00002FE0-0x00002FE7: enable the shared room-script and dialogue exit gate.
	_state.roomScriptFlags |= 0x02;

	// Ghidra 0x00002FE8-0x00002FF1: a clear password-resume bit branches to the shared return
	// without changing room-script bit zero.
	if ((_state.initializationFlags & 0x04) != 0) {
		// Ghidra 0x00002FF2-0x00002FF9: password-restored startup latches the exit immediately.
		_state.roomScriptFlags |= 0x01;
	}

	// Ghidra 0x00002FFA-0x00002FFB: both branches return with room-script bits two through seven intact.
}

// Suppresses interaction-display refreshes until action 0x3B restores them.
//
// Ghidra: executeRoomScriptAction3A (0x00002FC2).
void RoomScriptActionExecutor::executeRoomScriptAction3A() {
	// Ghidra 0x00002FC2-0x00002FC9: set the independent interaction-display suppression flag.
	_state.videoFlags |= 0x20;

	// Ghidra 0x00002FCA-0x00002FCB: return to ExecuteRoomScriptCommand0C.
}

// Restores interaction-display refreshes suppressed by action 0x3A.
//
// Ghidra: executeRoomScriptAction3B (0x00002FCC).
void RoomScriptActionExecutor::executeRoomScriptAction3B() {
	// Ghidra 0x00002FCC-0x00002FD3: clear only the interaction-display suppression flag.
	_state.videoFlags &= 0xDF;

	// Ghidra 0x00002FD4-0x00002FD5: return to ExecuteRoomScriptCommand0C.
}

// Enables actor-slot-one synchronization until action 0x3D restores normal updates.
//
// Ghidra: executeRoomScriptAction3C (0x00002FAE).
void RoomScriptActionExecutor::scriptAction3CEnableScoobyAndShaggyWalkingSideBySide() {
	// Ghidra 0x00002FAE-0x00002FB5: set only the actor-slot-one synchronization flag.
	_state.videoFlags |= 0x40; // Used in maze room. kVideoScoobyShaggySideBySideWalking

	// Ghidra 0x00002FB6-0x00002FB7: return to ExecuteRoomScriptCommand0C.
}

// Restores normal actor-slot-one updates after action 0x3C synchronization.
//
// Ghidra: executeRoomScriptAction3D (0x00002FB8).
void RoomScriptActionExecutor::scriptAction3DDisableScoobyAndShaggyWalkingSideBySide() {
	// Ghidra 0x00002FB8-0x00002FBF: clear only the actor-slot-one synchronization flag.
	_state.videoFlags &= 0xBF;

	// Ghidra 0x00002FC0-0x00002FC1: return to ExecuteRoomScriptCommand0C.
}

bool RoomScriptActionExecutor::waitForRoomVerticalBlank() {
	_roomVBlank.handleRoomVBlank();
	if (_presenter.waitForVerticalBlank()) {
		return true;
	}

	_requestedSessionExit = SessionExit::HostClosed;
	return false;
}
} // namespace Scooby
