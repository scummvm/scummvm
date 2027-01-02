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

#include "scooby/rooms/script/action_27_executor.h"

#include "common/scummsys.h"

#include "common/array.h"
#include "scooby/sound/gems_audio.h"

namespace Scooby {

void RoomScriptAction27Executor::executeRoomScriptAction27() {
	setFlag(_state.transitionFlags, kTransitionHighestActorFirstMask);
	int16 horizontalStep = 0;
	_state.controllerOneInput = 0xFF;
	if ((_state.actorPathActiveFlags & 0x04) == 0) {
		_state.actorPathRecordOffsets[kPathActorSlot] = 0;
	}

	while (true) {
		_state.retraceCountdown = 0;
		_actorAnimator.updateActorAnimationFrames();
		if (_state.isButtonDown(ControllerButtons::Left)) {
			horizontalStep = -2;
		}

		if (_state.isButtonDown(ControllerButtons::Right)) {
			horizontalStep = 2;
		}

		int16 candidateX = static_cast<int16>(
			getIntegerWord(_state.actorXFixedCoordinates[kMovingActorSlot]) + horizontalStep);
		if (candidateX >= kMinimumX && candidateX <= kMaximumX) {
			setPairedActorX(candidateX);
		}

		ControllerButtons testedButton;
		if (_state.isButtonDown(ControllerButtons::A)) {
			testedButton = ControllerButtons::A;
		} else if (_state.isButtonDown(ControllerButtons::B)) {
			testedButton = ControllerButtons::B;
		} else {
			while (_state.retraceCountdown >= 0) {
				if (!waitForRoomVerticalBlank()) {
					return;
				}
			}

			continue;
		}

		if (!_state.isButtonDown(testedButton)) {
			while (true) {
				if (!waitForRoomVerticalBlank()) {
					return;
				}

				candidateX = static_cast<int16>(
					getIntegerWord(_state.actorXFixedCoordinates[kMovingActorSlot]) + horizontalStep);
				if (candidateX < kMinimumX || candidateX > kMaximumX) {
					break;
				}

				setPairedActorX(candidateX);
			}
		}

		break;
	}

	int16 movingActorY = getIntegerWord(_state.actorYFixedCoordinates[kMovingActorSlot]);
	do {
		setIntegerWord(_state.actorYFixedCoordinates, kMovingActorSlot, movingActorY);
		if (!waitForRoomVerticalBlank()) {
			return;
		}

		movingActorY += 2;
	} while (movingActorY < kTargetY);
	setIntegerWord(_state.actorYFixedCoordinates, kMovingActorSlot, kTargetY);

	uint16 pathRecordOffset = _state.actorPathRecordOffsets[kPathActorSlot];
	bool success = getIntegerWord(_state.actorXFixedCoordinates[kMovingActorSlot]) == kMaximumX
					   ? (pathRecordOffset >= 0x005C && pathRecordOffset <= 0x0078)
					   : (pathRecordOffset >= 0x00F8 && pathRecordOffset <= 0x0114);

	if (success) {
		gemsStartSong(0x63);
		_state.actorAnimationOffsets[kMovingActorSlot] = 0x1C;
		_state.roomObjects[0].scriptStateWords[0] = 1;
	} else {
		_state.actorAnimationOffsets[kMovingActorSlot] = 0x1B;
		_state.roomObjects[0].scriptStateWords[0] = 0;
	}

	_state.actorAnimationRestartFlags |= 0x08;
	while (true) {
		_actorAnimator.updateActorAnimationFrames();
		if ((_state.actorAnimationHoldFlags & 0x08) != 0) {
			break;
		}

		if (!waitForRoomVerticalBlank()) {
			return;
		}
	}

	gemsStartSong(0x62);
	if (_state.roomObjects[0].scriptStateWords[0] != 0) {
		_state.actorVisibilityBlockFlags |= 0x04;
	}

	do {
		if (!waitForRoomVerticalBlank()) {
			return;
		}

		movingActorY =
			static_cast<int16>(getIntegerWord(_state.actorYFixedCoordinates[kMovingActorSlot]) - 1);
		setIntegerWord(_state.actorYFixedCoordinates, kMovingActorSlot, movingActorY);
	} while (movingActorY != 0);

	clearFlag(_state.transitionFlags, kTransitionHighestActorFirstMask);
	clearFlag(_state.displayFlags, kDisplayRoomUpdateEnabledMask);
	if (!_presenter.fadePaletteOut(_roomVBlank.beforeRetraceCallback())) {
		_requestSessionExit(SessionExit::HostClosed);
		return;
	}

	setFlag(_state.displayFlags, kDisplayRoomUpdateEnabledMask);
	_state.actorVisibilityBlockFlags &= 0xFB;
}

int16 RoomScriptAction27Executor::getIntegerWord(int coordinate) {
	return static_cast<int16>(coordinate >> 16);
}

void RoomScriptAction27Executor::setIntegerWord(Common::Array<int32> &coordinates, int actorSlot,
												int16 integer) {
	coordinates[static_cast<size_t>(actorSlot)] =
		(coordinates[static_cast<size_t>(actorSlot)] & 0x0000FFFF) | (static_cast<int32>(integer) << 16);
}

void RoomScriptAction27Executor::setPairedActorX(int16 integer) {
	setIntegerWord(_state.actorXFixedCoordinates, kMovingActorSlot, integer);
	setIntegerWord(_state.actorXFixedCoordinates, kPairedActorSlot, integer);
}

bool RoomScriptAction27Executor::waitForRoomVerticalBlank() {
	_roomVBlank.handleRoomVBlank();
	if (_presenter.waitForVerticalBlank()) {
		return true;
	}

	_requestSessionExit(SessionExit::HostClosed);
	return false;
}
} // namespace Scooby
