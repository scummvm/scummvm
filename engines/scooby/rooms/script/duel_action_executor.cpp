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

#include "scooby/rooms/script/duel_action_executor.h"

#include "common/scummsys.h"
#include "common/algorithm.h"
#include "common/endian.h"

#include "common/array.h"

#include "scooby/common/span_utils.h"
#include "scooby/graphics/genesis_asset_decoder.h"
#include "scooby/graphics/tile_layer.h"
#include "scooby/sound/gems_audio.h"

namespace Scooby {
const Common::Array<int16> DuelRoomScriptActionExecutor::kOppositeDuelFacingDirections{
	4, 5, 6, 7, 0, 1, 2, 3};

const Common::Array<Common::Point>
	DuelRoomScriptActionExecutor::kDuelMovementDeltas{
		{0, 0}, {0, -1}, {0, -2}, {0, -3}, {0, -4}, {0, -5}, {0, -6}, {0, -7}, {0, 0}, {1, -1}, {2, -2}, {3, -3}, {3, -3}, {4, -4}, {4, -4}, {5, -5}, {0, 0}, {1, 0}, {2, 0}, {3, 0}, {4, 0}, {5, 0}, {6, 0}, {7, 0}, {0, 0}, {1, 1}, {2, 2}, {3, 3}, {3, 3}, {4, 4}, {4, 4}, {5, 5}, {0, 0}, {0, 1}, {0, 2}, {0, 3}, {0, 4}, {0, 5}, {0, 6}, {0, 7}, {0, 0}, {-1, 1}, {-2, 2}, {-3, 3}, {-3, 3}, {-4, 4}, {-4, 4}, {-5, 5}, {0, 0}, {-1, 0}, {-2, 0}, {-3, 0}, {-4, 0}, {-5, 0}, {-6, 0}, {-7, 0}, {0, 0}, {-1, -1}, {-2, -2}, {-3, -3}, {-3, -3}, {-4, -4}, {-4, -4}, {-5, -5}};

void DuelRoomScriptActionExecutor::executeRoomScriptAction32() {
	int16 savedFirstActorPositionIndex = _state.actorPositionIndices[kDuelFirstActorSlot];
	initializeDuelPresentation();

	_state.duelStateFlags = kDuelActiveMask;
	setFlag(_state.roomBehaviorFlags, kRoomBehaviorSuspendShaggyMovementMask);
	setFlag(_state.interactionFlags, kInteractionForegroundOverrideMask);
	_state.actorPositionIndices[kDuelFirstActorSlot] = 0;
	Common::fill(_duelMomentum.begin(), _duelMomentum.end(), 0);
	Common::fill(_duelKnockback.begin(), _duelKnockback.end(), 0);
	Common::fill(_duelMomentumCooldowns.begin(), _duelMomentumCooldowns.end(), 0);
	Common::fill(_duelKnockbackCooldowns.begin(), _duelKnockbackCooldowns.end(), 0);
	_duelHealth[kDuelFirstActor] = 0x3F;
	_duelHealth[kDuelSecondActor] = 0x3F;
	_duelTurnCooldown = 0;
	_duelLastTargetFacing = -1;

	buildDuelStatusBarTiles();
	publishDuelStatusTiles();

	_state.actorAnimationDescriptorOffsets[kDuelFirstActorSlot] = kDuelFirstActorDescriptorOffset;
	clearFlag(_state.actorCompactFrameFlags, kShaggyActorMask);
	_state.actorAnimationOffsets[kDuelFirstActorSlot] = 2;
	setFlag(_state.actorAnimationRestartFlags, kShaggyActorMask);
	_state.actorAnimationDelays[kDuelFirstActorSlot] = -1;
	while (true) {
		_actorAnimator.updateActorAnimationFrames();
		if (flagIsSet(_state.actorGraphicsReadyFlags, kShaggyActorMask)) {
			break;
		}

		if (!waitForRoomVerticalBlank()) {
			return;
		}
	}

	stopAudioPlayback(0x58);
	stopAudioPlayback(0x71);
	gemsStartSong(0x7B);
	if (!waitForRoomVerticalBlank()) {
		return;
	}

	if (!_executeAction02()) {
		// Native Action02 always returns; a host or script handover ends the managed session here.
		return;
	}

	gemsStartSong(0x79);
	if (!waitForRoomFrames(0x32)) {
		return;
	}

	gemsStartSong(0x32);
	if (!waitForRoomFrames(0x64)) {
		return;
	}

	int defeatedActorSlot = 0;
	while (true) {
		if (!waitForRoomVerticalBlank()) {
			return;
		}

		_actorAnimator.updateActorAnimationFrames();
		if (_duelHealth[kDuelFirstActor] < 0) {
			defeatedActorSlot = kDuelFirstActorSlot;
			break;
		}

		if (_duelHealth[kDuelSecondActor] < 0) {
			defeatedActorSlot = kDuelSecondActorSlot;
			break;
		}

		if (_state.isButtonDown(ControllerButtons::Start) && (_state.previousControllerOneInput & 0x80) != 0) {
			pauseAudioDriver();
			gemsStartSong(0x59);
			while (_state.isButtonDown(ControllerButtons::Start)) {
				if (!waitForRoomVerticalBlank()) {
					return;
				}
			}

			while (!_state.isButtonDown(ControllerButtons::Start)) {
				if (!waitForRoomVerticalBlank()) {
					return;
				}
			}

			gemsStartSong(0x59);
			resumeAudioDriver();
		}

		publishDuelStatusTiles();
		if (_duelMomentumCooldowns[kDuelFirstActor] != 0) {
			_duelMomentumCooldowns[kDuelFirstActor]--;
		}

		if (_duelMomentumCooldowns[kDuelSecondActor] != 0) {
			_duelMomentumCooldowns[kDuelSecondActor]--;
		}

		if (_duelKnockbackCooldowns[kDuelFirstActor] != 0) {
			_duelKnockbackCooldowns[kDuelFirstActor]--;
		}

		if (_duelKnockbackCooldowns[kDuelSecondActor] != 0) {
			_duelKnockbackCooldowns[kDuelSecondActor]--;
		}

		if (_duelTurnCooldown != 0) {
			_duelTurnCooldown--;
		}

		if (_duelKnockback[kDuelSecondActor] != 0) {
			if (_duelKnockbackCooldowns[kDuelSecondActor] == 0) {
				_duelKnockbackCooldowns[kDuelSecondActor] =
					static_cast<uint8>(7 - _duelKnockback[kDuelSecondActor]);
				_duelKnockback[kDuelSecondActor]--;
			}
		} else {
			clearFlag(_state.duelStateFlags, kDuelSecondActorKnockbackMask);
		}

		if (_duelKnockback[kDuelFirstActor] != 0) {
			if (_duelKnockbackCooldowns[kDuelFirstActor] == 0) {
				_duelKnockbackCooldowns[kDuelFirstActor] =
					static_cast<uint8>(7 - _duelKnockback[kDuelFirstActor]);
				_duelKnockback[kDuelFirstActor]--;
			}
		} else {
			clearFlag(_state.duelStateFlags, kDuelFirstActorKnockbackMask);
		}

		if (_duelMomentumCooldowns[kDuelSecondActor] == 0 && _duelMomentum[kDuelSecondActor] != 7) {
			_duelMomentum[kDuelSecondActor]++;
			_duelMomentumCooldowns[kDuelSecondActor] =
				static_cast<uint8>(_duelMomentum[kDuelSecondActor] + 8);
		}

		if (_state.isButtonDown(ControllerButtons::A) || _state.isButtonDown(ControllerButtons::B)) {
			if (_duelMomentumCooldowns[kDuelFirstActor] == 0 && _duelMomentum[kDuelFirstActor] != 7) {
				_duelMomentum[kDuelFirstActor]++;
				_duelMomentumCooldowns[kDuelFirstActor] =
					static_cast<uint8>(_duelMomentum[kDuelFirstActor] + 8);
			}
		} else if (_duelMomentum[kDuelFirstActor] != 0 && _duelMomentumCooldowns[kDuelFirstActor] == 0) {
			_duelMomentumCooldowns[kDuelFirstActor] =
				static_cast<uint8>(7 - _duelMomentum[kDuelFirstActor]);
			_duelMomentum[kDuelFirstActor]--;
		}

		if ((_duelKnockback[kDuelSecondActor] == 0 || _duelMomentum[kDuelSecondActor] == 0) &&
			(_state.actorAnimationHoldFlags & 0x04) != 0) {
			int16 candidateFacing = _state.actorAnimationOffsets[kDuelSecondActorSlot];
			if (flagIsSet(_state.duelStateFlags, kDuelSecondActorSpinRightMask)) {
				candidateFacing++;
			}

			if (flagIsSet(_state.duelStateFlags, kDuelSecondActorSpinLeftMask)) {
				candidateFacing--;
			}

			candidateFacing &= 0x07;
			int16 targetFacing = lookupDuelFacingDirection();
			if (targetFacing != candidateFacing && _duelTurnCooldown == 0) {
				_duelTurnCooldown = 0x14;
				if (targetFacing != _duelLastTargetFacing) {
					_duelLastTargetFacing = targetFacing;
					int16 directionDifference =
						static_cast<int16>((targetFacing - candidateFacing) & 0x07);
					if ((directionDifference > 4 && flagIsClear(_state.duelStateFlags, kDuelSecondActorSpinRightMask)) ||
						flagIsSet(_state.duelStateFlags, kDuelSecondActorSpinLeftMask)) {
						_duelTurnStep = -1;
					} else {
						_duelTurnStep = 1;
					}
				}

				candidateFacing = static_cast<int16>((candidateFacing + _duelTurnStep) & 0x07);
			}

			if (candidateFacing != _state.actorAnimationOffsets[kDuelSecondActorSlot]) {
				_duelMomentum[kDuelSecondActor]--;
				if (_duelMomentum[kDuelSecondActor] < 0) {
					_duelMomentum[kDuelSecondActor] = 0;
				}

				_state.actorAnimationOffsets[kDuelSecondActorSlot] = candidateFacing;
				_state.actorAnimationRestartFlags |= 0x04;
			}
		}

		if ((_duelKnockback[kDuelFirstActor] != 0 || _duelMomentum[kDuelFirstActor] != 0) &&
			flagIsSet(_state.actorAnimationHoldFlags, kShaggyActorMask)) {
			int16 candidateFacing = _state.actorAnimationOffsets[kDuelFirstActorSlot];
			if (flagIsSet(_state.duelStateFlags, kDuelFirstActorSpinRightMask)) {
				candidateFacing++;
			}

			if (_state.isButtonDown(ControllerButtons::Right)) {
				candidateFacing++;
			}

			if (flagIsSet(_state.duelStateFlags, kDuelFirstActorSpinLeftMask)) {
				candidateFacing--;
			}

			if (_state.isButtonDown(ControllerButtons::Left)) {
				candidateFacing--;
			}

			candidateFacing &= 0x07;
			if (candidateFacing != _state.actorAnimationOffsets[kDuelFirstActorSlot]) {
				_duelMomentum[kDuelFirstActor]--;
				if (_duelMomentum[kDuelFirstActor] < 0) {
					_duelMomentum[kDuelFirstActor] = 0;
				}

				_state.actorAnimationOffsets[kDuelFirstActorSlot] = candidateFacing;
				setFlag(_state.actorAnimationRestartFlags, kShaggyActorMask);
			}
		}

		_duelCollisionFlags &= 0xFC;
		Common::Point secondMomentumDelta = kDuelMovementDeltas[static_cast<size_t>(
			_state.actorAnimationOffsets[kDuelSecondActorSlot] * 8 + _duelMomentum[kDuelSecondActor])];
		Common::Point secondKnockbackDelta = kDuelMovementDeltas[static_cast<size_t>(
			_state.actorPositionIndices[kDuelSecondActorSlot] * 8 + _duelKnockback[kDuelSecondActor])];
		_stagedCollisionX = static_cast<int16>(
			getIntegerCoordinate(_state.actorXFixedCoordinates[kDuelSecondActorSlot]) + secondMomentumDelta.x +
			secondKnockbackDelta.x);
		_stagedCollisionY = static_cast<int16>(
			getIntegerCoordinate(_state.actorYFixedCoordinates[kDuelSecondActorSlot]) + secondMomentumDelta.y +
			secondKnockbackDelta.y);
		_state.actorXFixedCoordinates[kDuelSecondActorSlot] =
			replaceIntegerCoordinate(_state.actorXFixedCoordinates[kDuelSecondActorSlot], _stagedCollisionX);
		_state.actorYFixedCoordinates[kDuelSecondActorSlot] =
			replaceIntegerCoordinate(_state.actorYFixedCoordinates[kDuelSecondActorSlot], _stagedCollisionY);
		if (_collisionProbe.probeStagedCollision(_stagedCollisionX, _stagedCollisionY)) {
			resolveDuelSecondActorImpact();
			_duelCollisionFlags |= 0x02;
		}

		Common::Point firstMomentumDelta = kDuelMovementDeltas[static_cast<size_t>(
			_state.actorAnimationOffsets[kDuelFirstActorSlot] * 8 + _duelMomentum[kDuelFirstActor])];
		Common::Point firstKnockbackDelta = kDuelMovementDeltas[static_cast<size_t>(
			_state.actorPositionIndices[kDuelFirstActorSlot] * 8 + _duelKnockback[kDuelFirstActor])];
		_stagedCollisionX = static_cast<int16>(
			getIntegerCoordinate(_state.actorXFixedCoordinates[kDuelFirstActorSlot]) + firstMomentumDelta.x +
			firstKnockbackDelta.x);
		_stagedCollisionY = static_cast<int16>(
			getIntegerCoordinate(_state.actorYFixedCoordinates[kDuelFirstActorSlot]) + firstMomentumDelta.y +
			firstKnockbackDelta.y);
		_state.actorXFixedCoordinates[kDuelFirstActorSlot] =
			replaceIntegerCoordinate(_state.actorXFixedCoordinates[kDuelFirstActorSlot], _stagedCollisionX);
		_state.actorYFixedCoordinates[kDuelFirstActorSlot] =
			replaceIntegerCoordinate(_state.actorYFixedCoordinates[kDuelFirstActorSlot], _stagedCollisionY);
		if (_collisionProbe.probeStagedCollision(_stagedCollisionX, _stagedCollisionY)) {
			resolveDuelFirstActorImpact();
			_duelCollisionFlags |= 0x01;
		}

		if (testDuelActorOverlap()) {
			resolveDuelActorCollision();
			_state.actorXFixedCoordinates[kDuelFirstActorSlot] = replaceIntegerCoordinate(
				_state.actorXFixedCoordinates[kDuelFirstActorSlot], _duelPreviousXCoordinates[kDuelFirstActor]);
			_state.actorYFixedCoordinates[kDuelFirstActorSlot] = replaceIntegerCoordinate(
				_state.actorYFixedCoordinates[kDuelFirstActorSlot], _duelPreviousYCoordinates[kDuelFirstActor]);
			_state.actorXFixedCoordinates[kDuelSecondActorSlot] = replaceIntegerCoordinate(
				_state.actorXFixedCoordinates[kDuelSecondActorSlot],
				_duelPreviousXCoordinates[kDuelSecondActor]);
			_state.actorYFixedCoordinates[kDuelSecondActorSlot] = replaceIntegerCoordinate(
				_state.actorYFixedCoordinates[kDuelSecondActorSlot],
				_duelPreviousYCoordinates[kDuelSecondActor]);
			_state.actorAnimationOffsets[kDuelFirstActorSlot] = _duelPreviousFacings[kDuelFirstActor];
			_state.actorAnimationOffsets[kDuelSecondActorSlot] = _duelPreviousFacings[kDuelSecondActor];
			_state.actorAnimationRestartFlags |= 0x05;
			_state.actorAnimationDelays[kDuelFirstActorSlot] = -1;
			_state.actorAnimationDelays[kDuelSecondActorSlot] = -1;
		} else {
			if ((_duelCollisionFlags & 0x01) != 0) {
				_state.actorXFixedCoordinates[kDuelFirstActorSlot] = replaceIntegerCoordinate(
					_state.actorXFixedCoordinates[kDuelFirstActorSlot],
					_duelPreviousXCoordinates[kDuelFirstActor]);
				_state.actorYFixedCoordinates[kDuelFirstActorSlot] = replaceIntegerCoordinate(
					_state.actorYFixedCoordinates[kDuelFirstActorSlot],
					_duelPreviousYCoordinates[kDuelFirstActor]);
				_state.actorAnimationOffsets[kDuelFirstActorSlot] = _duelPreviousFacings[kDuelFirstActor];
				_state.actorAnimationDelays[kDuelFirstActorSlot] = -1;
				setFlag(_state.actorAnimationRestartFlags, kShaggyActorMask);
			}

			if ((_duelCollisionFlags & 0x02) != 0) {
				_state.actorXFixedCoordinates[kDuelSecondActorSlot] = replaceIntegerCoordinate(
					_state.actorXFixedCoordinates[kDuelSecondActorSlot],
					_duelPreviousXCoordinates[kDuelSecondActor]);
				_state.actorYFixedCoordinates[kDuelSecondActorSlot] = replaceIntegerCoordinate(
					_state.actorYFixedCoordinates[kDuelSecondActorSlot],
					_duelPreviousYCoordinates[kDuelSecondActor]);
				_state.actorAnimationOffsets[kDuelSecondActorSlot] = _duelPreviousFacings[kDuelSecondActor];
				_state.actorAnimationDelays[kDuelSecondActorSlot] = -1;
				_state.actorAnimationRestartFlags |= 0x04;
			}
		}

		_duelPreviousFacings[kDuelSecondActor] = _state.actorAnimationOffsets[kDuelSecondActorSlot];
		_duelPreviousFacings[kDuelFirstActor] = _state.actorAnimationOffsets[kDuelFirstActorSlot];
		_duelPreviousXCoordinates[kDuelFirstActor] =
			getIntegerCoordinate(_state.actorXFixedCoordinates[kDuelFirstActorSlot]);
		_duelPreviousYCoordinates[kDuelFirstActor] =
			getIntegerCoordinate(_state.actorYFixedCoordinates[kDuelFirstActorSlot]);
		_duelPreviousXCoordinates[kDuelSecondActor] =
			getIntegerCoordinate(_state.actorXFixedCoordinates[kDuelSecondActorSlot]);
		_duelPreviousYCoordinates[kDuelSecondActor] =
			getIntegerCoordinate(_state.actorYFixedCoordinates[kDuelSecondActorSlot]);
		buildDuelStatusBarTiles();
	}

	_state.actorAnimationOffsets[static_cast<size_t>(defeatedActorSlot)] = 8;
	_state.actorAnimationRestartFlags |= static_cast<uint8>(1 << defeatedActorSlot);
	_state.roomObjects[0].scriptStateWords[0] =
		defeatedActorSlot == kDuelSecondActorSlot ? static_cast<int16>(1) : static_cast<int16>(0);

	while (true) {
		_actorAnimator.updateActorAnimationFrames();
		if ((_state.actorAnimationHoldFlags & (1 << defeatedActorSlot)) != 0) {
			break;
		}

		if (!waitForRoomVerticalBlank()) {
			return;
		}
	}

	_executeAction03();
	stopAudioPlayback(0x7B);
	gemsStartSong(0x71);
	_state.actorPositionIndices[kDuelFirstActorSlot] = savedFirstActorPositionIndex;
	clearFlag(_state.interactionFlags, kInteractionForegroundOverrideMask);
	_state.actorAnimationDescriptorOffsets[kDuelFirstActorSlot] = 0x32700;
	setFlag(_state.actorCompactFrameFlags, kShaggyActorMask);
	clearFlag(_state.duelStateFlags, kDuelActiveMask);
	clearFlag(_state.roomBehaviorFlags, kRoomBehaviorSuspendShaggyMovementMask);
}

void DuelRoomScriptActionExecutor::initializeDuelPresentation() {
	Span<uint8> firstTiles = makeSpan(_firstDuelStatusTiles);

	int destinationOffset = 0;
	WRITE_BE_UINT32(&firstTiles[destinationOffset], 0xFF);
	destinationOffset += static_cast<int>(sizeof(uint32));
	for (int index = 0; index < 6; index++) {
		WRITE_BE_UINT32(&firstTiles[destinationOffset], 0xF0);
		destinationOffset += static_cast<int>(sizeof(uint32));
	}

	WRITE_BE_UINT32(&firstTiles[destinationOffset], 0xFF);
	destinationOffset += static_cast<int>(sizeof(uint32));
	WRITE_BE_UINT32(&firstTiles[destinationOffset], 0xFFFFFFFFu);
	destinationOffset += static_cast<int>(sizeof(uint32));
	for (int index = 0; index < 6; index++) {
		WRITE_BE_UINT32(&firstTiles[destinationOffset], 0);
		destinationOffset += static_cast<int>(sizeof(uint32));
	}

	WRITE_BE_UINT32(&firstTiles[destinationOffset], 0xFFFFFFFFu);
	_scene.loadTilesAt(firstTiles.subspan(0, 0x40), 0x7F8);

	destinationOffset = 0;
	for (int group = 0; group < 2; group++) {
		WRITE_BE_UINT16(&firstTiles[destinationOffset], 0x07F8);
		destinationOffset += static_cast<int>(sizeof(uint16));
		for (int index = 0; index < 8; index++) {
			WRITE_BE_UINT16(&firstTiles[destinationOffset], 0x07F9);
			destinationOffset += static_cast<int>(sizeof(uint16));
		}

		WRITE_BE_UINT16(&firstTiles[destinationOffset], 0x0FF8);
		destinationOffset += static_cast<int>(sizeof(uint16));
		WRITE_BE_UINT16(&firstTiles[destinationOffset], _state.blankTileCell);
		destinationOffset += static_cast<int>(sizeof(uint16));
		WRITE_BE_UINT16(&firstTiles[destinationOffset], _state.blankTileCell);
		destinationOffset += static_cast<int>(sizeof(uint16));
	}

	int columnBank = flagIsSet(_state.displayFlags, kDisplayInventoryShownMask) ? 32 : 0;
	_scene.loadLayerRows(firstTiles.subspan(0, 0x30), TileLayer::Foreground, columnBank + 5, 22, 24, 1);
	_scene.loadTilesAt(_rom.readBytes(kDuelPatternTilesOffset, 0x380), kDuelPatternTileIndex);
	for (int row = 0; row < 5; row++) {
		writeDuelFrameCells(kDuelFrameTileOffsetsOffset + row * 0x10, columnBank + 1, row + 22);
		writeDuelFrameCells(kDuelFrameTileOffsetsOffset + row * 0x10 + 8, columnBank + 28, row + 22);
	}
}

void DuelRoomScriptActionExecutor::writeDuelFrameCells(int sourceOffset, int startColumn, int row) {
	Common::Array<TileCell> cells(4);
	for (size_t index = 0; index < cells.size(); ++index) {
		uint16 tileOffset =
			_rom.readUInt16(sourceOffset + static_cast<int>(index) * static_cast<int>(sizeof(uint16)));
		cells[index] =
			decodeTileCell(
				static_cast<uint16>(kDuelPatternTileIndex + tileOffset));
	}

	_scene.replaceLayerRow(makeSpan(cells), TileLayer::Foreground, startColumn, row);
}

void DuelRoomScriptActionExecutor::publishDuelStatusTiles() {
	_scene.loadTilesAt(makeSpan(_firstDuelStatusTiles), 0x518);
	_scene.loadTilesAt(makeSpan(_secondDuelStatusTiles), 0x520);
}

bool DuelRoomScriptActionExecutor::waitForRoomFrames(int frameCounter) {
	for (int remaining = frameCounter; remaining >= 0; remaining--) {
		if (!waitForRoomVerticalBlank()) {
			return false;
		}
	}

	return true;
}

bool DuelRoomScriptActionExecutor::waitForRoomVerticalBlank() {
	_roomVBlank.handleRoomVBlank();
	if (_presenter.waitForVerticalBlank()) {
		return true;
	}

	_requestSessionExit(SessionExit::HostClosed);
	return false;
}

int16 DuelRoomScriptActionExecutor::getIntegerCoordinate(int coordinate) {
	return static_cast<int16>(coordinate >> 16);
}

int16 DuelRoomScriptActionExecutor::halveWordLogically(int16 value) {
	return static_cast<int16>(static_cast<uint16>(value) >> 1);
}

int32 DuelRoomScriptActionExecutor::replaceIntegerCoordinate(
	int32 coordinate, int16 integer) {
	return (coordinate & 0x0000FFFF) | (static_cast<int32>(integer) << 16);
}

void DuelRoomScriptActionExecutor::pauseAudioDriver() {
	gemsPauseAll();
}

void DuelRoomScriptActionExecutor::resumeAudioDriver() {
	gemsResumeAll();
}

void DuelRoomScriptActionExecutor::stopAudioPlayback(int command) {
	gemsStopSong(command);
}

void DuelRoomScriptActionExecutor::buildDuelStatusBarTiles() {
	buildDuelHealthTiles(makeSpan(_firstDuelStatusTiles), _duelHealth[kDuelFirstActor], 0xA0000000u);

	buildDuelHealthTiles(makeSpan(_secondDuelStatusTiles), _duelHealth[kDuelSecondActor], 0x90000000u);
}

void DuelRoomScriptActionExecutor::buildDuelHealthTiles(Span<uint8> tiles, int16 health,
														uint32 firstPixel) {
	for (int tileIndex = 0; tileIndex < 8; tileIndex++) {
		uint32 packedRow = 0;
		uint32 pixel = firstPixel;
		for (int column = 0; column < 8; column++) {
			if (health < 0) {
				continue;
			}

			packedRow |= pixel;
			pixel >>= 4;
			health--;
		}

		Span<uint8> tile = tiles.subspan(static_cast<size_t>(tileIndex * 0x20), 0x20);
		fillSpan(tile, 0);
		for (int row = 2; row < 6; row++) {
			WRITE_BE_UINT32(&tile[row * sizeof(uint32)], packedRow);
		}
	}
}

int16 DuelRoomScriptActionExecutor::lookupDuelFacingDirection() {
	int16 relativeDirection = computeDuelRelativeDirection();

	return kOppositeDuelFacingDirections[static_cast<size_t>(relativeDirection)];
}

int16 DuelRoomScriptActionExecutor::computeDuelRelativeDirection() {
	int16 sector = 0;
	int16 horizontalMagnitude = static_cast<int16>(
		getIntegerCoordinate(_state.actorXFixedCoordinates[kDuelSecondActorSlot]) -
		getIntegerCoordinate(_state.actorXFixedCoordinates[kDuelFirstActorSlot]));
	if (horizontalMagnitude < 0) {
		horizontalMagnitude = static_cast<int16>(-horizontalMagnitude);
		sector = 2;
	}

	int16 verticalMagnitude = static_cast<int16>(
		getIntegerCoordinate(_state.actorYFixedCoordinates[kDuelSecondActorSlot]) -
		getIntegerCoordinate(_state.actorYFixedCoordinates[kDuelFirstActorSlot]));
	if (verticalMagnitude < 0) {
		verticalMagnitude = static_cast<int16>(-verticalMagnitude);
		sector++;
	}

	if ((sector & 0x02) == 0) {
		sector ^= 0x01;
	}

	sector += sector;
	int16 horizontalThresholdMagnitude = horizontalMagnitude;
	int16 verticalThresholdMagnitude = verticalMagnitude;
	if ((sector & 0x02) != 0) {
		SWAP(horizontalMagnitude, verticalMagnitude);
	}

	if (horizontalMagnitude >= verticalMagnitude) {
		sector++;
	}

	int16 thresholdSelector = sector;
	sector += sector;
	thresholdSelector = static_cast<int16>((thresholdSelector + 1) & 0x02);
	if (thresholdSelector == 0) {
		horizontalThresholdMagnitude += horizontalThresholdMagnitude;
	} else {
		verticalThresholdMagnitude += verticalThresholdMagnitude;
	}

	if ((sector & 0x04) != 0) {
		SWAP(horizontalThresholdMagnitude, verticalThresholdMagnitude);
	}

	if (horizontalThresholdMagnitude >= verticalThresholdMagnitude) {
		sector++;
	}

	sector = static_cast<int16>((sector + 1) & 0x0F);
	return static_cast<int16>(static_cast<uint16>(sector) >> 1);
}

void DuelRoomScriptActionExecutor::resolveDuelActorCollision() {
	setFlag(_state.duelStateFlags, kDuelFirstActorKnockedBackMask | kDuelSecondActorKnockedBackMask);
	gemsStartSong(0x72);
	int16 relativeDirection = computeDuelRelativeDirection();
	int16 oppositeDirection = kOppositeDuelFacingDirections[static_cast<size_t>(relativeDirection)];

	int16 secondActorDamage = _duelMomentum[kDuelFirstActor];
	if (relativeDirection != _state.actorAnimationOffsets[kDuelFirstActorSlot]) {
		secondActorDamage = halveWordLogically(secondActorDamage);
	}

	if (oppositeDirection == _state.actorAnimationOffsets[kDuelSecondActorSlot]) {
		secondActorDamage = 0;
	} else if (relativeDirection == _state.actorAnimationOffsets[kDuelSecondActorSlot]) {
		secondActorDamage = halveWordLogically(secondActorDamage);
	}

	_duelHealth[kDuelSecondActor] -= secondActorDamage;

	int16 firstActorDamage = _duelMomentum[kDuelSecondActor];
	if (oppositeDirection != _state.actorAnimationOffsets[kDuelSecondActorSlot]) {
		firstActorDamage = halveWordLogically(firstActorDamage);
	}

	if (relativeDirection == _state.actorAnimationOffsets[kDuelFirstActorSlot]) {
		firstActorDamage = 0;
	} else if (oppositeDirection == _state.actorAnimationOffsets[kDuelFirstActorSlot]) {
		firstActorDamage = halveWordLogically(firstActorDamage);
	}

	_duelHealth[kDuelFirstActor] -= firstActorDamage;
	if (secondActorDamage != firstActorDamage) {
		gemsStartSong(secondActorDamage < firstActorDamage ? 0x28 : 0x25);
	}

	_duelKnockback[kDuelSecondActor] = _duelMomentum[kDuelFirstActor];
	if (_duelKnockback[kDuelSecondActor] < 4) {
		_duelKnockback[kDuelSecondActor] = 4;
	}

	_duelMomentum[kDuelSecondActor] = 0;
	_duelMomentumCooldowns[kDuelSecondActor] = 8;
	_duelKnockbackCooldowns[kDuelSecondActor] = 8;
	setFlag(_state.duelStateFlags, _random.advanceDuelImpactFlagChoice() ? kDuelSecondActorSpinLeftMask : kDuelSecondActorSpinRightMask);

	_state.actorPositionIndices[kDuelSecondActorSlot] = relativeDirection;
	int16 firstActorDirection = kOppositeDuelFacingDirections[static_cast<size_t>(
		relativeDirection)];
	_duelKnockback[kDuelFirstActor] = _duelMomentum[kDuelSecondActor];
	if (_duelKnockback[kDuelFirstActor] < 4) {
		_duelKnockback[kDuelFirstActor] = 4;
	}

	_duelMomentum[kDuelFirstActor] = 0;
	_duelMomentumCooldowns[kDuelFirstActor] = 8;
	_duelKnockbackCooldowns[kDuelFirstActor] = 8;
	setFlag(_state.duelStateFlags, _random.advanceDuelImpactFlagChoice() ? kDuelFirstActorSpinLeftMask : kDuelFirstActorSpinRightMask);
	_state.actorPositionIndices[kDuelFirstActorSlot] = firstActorDirection;
}

void DuelRoomScriptActionExecutor::resolveDuelFirstActorImpact() {
	gemsStartSong(0x60);

	if (flagIsSet(_state.duelStateFlags, kDuelFirstActorKnockedBackMask)) {
		_duelHealth[kDuelFirstActor] -= _duelKnockback[kDuelFirstActor];
		clearFlag(_state.duelStateFlags, kDuelFirstActorKnockedBackMask);
	}

	_duelKnockback[kDuelFirstActor] = _duelMomentum[kDuelFirstActor];
	_duelMomentum[kDuelFirstActor] = 0;
	_duelMomentumCooldowns[kDuelFirstActor] = 8;
	_duelKnockbackCooldowns[kDuelFirstActor] = 8;

	setFlag(_state.duelStateFlags, _random.advanceDuelImpactFlagChoice() ? kDuelFirstActorSpinLeftMask : kDuelFirstActorSpinRightMask);

	_state.actorPositionIndices[kDuelFirstActorSlot] =
		kOppositeDuelFacingDirections[static_cast<size_t>(_state.actorAnimationOffsets[kDuelFirstActorSlot])];
}

void DuelRoomScriptActionExecutor::resolveDuelSecondActorImpact() {
	gemsStartSong(0x60);

	if (flagIsSet(_state.duelStateFlags, kDuelSecondActorKnockedBackMask)) {
		_duelHealth[kDuelSecondActor] -= _duelKnockback[kDuelSecondActor];
		clearFlag(_state.duelStateFlags, kDuelSecondActorKnockedBackMask);
	}

	_duelKnockback[kDuelSecondActor] = _duelMomentum[kDuelSecondActor];
	_duelMomentum[kDuelSecondActor] = 0;
	_duelMomentumCooldowns[kDuelSecondActor] = 8;
	_duelKnockbackCooldowns[kDuelSecondActor] = 8;

	setFlag(_state.duelStateFlags, _random.advanceDuelImpactFlagChoice() ? kDuelSecondActorSpinLeftMask : kDuelSecondActorSpinRightMask);

	_state.actorPositionIndices[kDuelSecondActorSlot] =
		kOppositeDuelFacingDirections[static_cast<size_t>(_state.actorAnimationOffsets[kDuelSecondActorSlot])];
}

bool DuelRoomScriptActionExecutor::testDuelActorOverlap() {
	DuelActorBounds firstBounds = readDuelActorBounds(kDuelFirstActorSlot, kDuelFirstActorDescriptorOffset);

	DuelActorBounds secondBounds = readDuelActorBounds(kDuelSecondActorSlot, kDuelSecondActorDescriptorOffset);

	return intervalsOverlapInclusively(firstBounds.left, firstBounds.right, secondBounds.left,
									   secondBounds.right) &&
		   intervalsOverlapInclusively(firstBounds.top, firstBounds.bottom, secondBounds.top, secondBounds.bottom);
}

DuelRoomScriptActionExecutor::DuelActorBounds DuelRoomScriptActionExecutor::readDuelActorBounds(int actorSlot,
																								int descriptorOffset) {
	int16 frameTableEntryOffset = static_cast<int16>(
		_rom.readUInt16(descriptorOffset + kDuelAnimationFrameTableOffsetField) +
		_state.actorAnimationOffsets[static_cast<size_t>(actorSlot)] * static_cast<int>(sizeof(
																				int16)));
	int16 frameOffset = _rom.readInt16(descriptorOffset + frameTableEntryOffset);
	int boundsOffset = descriptorOffset + frameOffset + kDuelCollisionBoundsFrameOffset;
	int16 actorX = getIntegerCoordinate(
		_state.actorXFixedCoordinates[static_cast<size_t>(actorSlot)]);
	int16 actorY = getIntegerCoordinate(
		_state.actorYFixedCoordinates[static_cast<size_t>(actorSlot)]);

	DuelActorBounds bounds;
	bounds.left = static_cast<int16>(actorX - _rom.readInt16(boundsOffset));
	bounds.top = static_cast<int16>(actorY - _rom.readInt16(
												 boundsOffset + static_cast<int>(sizeof(int16))));
	bounds.right =
		static_cast<int16>(actorX - _rom.readInt16(
										boundsOffset + 2 * static_cast<int>(sizeof(int16))));
	bounds.bottom =
		static_cast<int16>(actorY - _rom.readInt16(
										boundsOffset + 3 * static_cast<int>(sizeof(int16))));
	return bounds;
}

bool DuelRoomScriptActionExecutor::intervalsOverlapInclusively(int16 firstStart, int16 firstEnd,
															   int16 secondStart, int16 secondEnd) {
	return firstStart <= secondStart ? firstEnd >= secondStart : secondEnd >= firstStart;
}
} // namespace Scooby
