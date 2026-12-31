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

#include "scooby/rooms/script/camera_pan_executor.h"

namespace Scooby {

void RoomScriptCameraPanExecutor::scriptAction0DLockCamera() {
	_state.roomBehaviorFlags |= kRoomBehaviorCameraLockMask;
}

void RoomScriptCameraPanExecutor::scriptAction0EUnlockCamera() {
	_state.roomBehaviorFlags &= static_cast<uint8>(~kRoomBehaviorCameraLockMask);
}

void RoomScriptCameraPanExecutor::scriptAction0FCameraPanRight() {
	_state.roomBehaviorFlags |= kRoomBehaviorCameraLockMask;

	_state.cameraX &= 0xFFFE;
	int16 alignedNextTileX = static_cast<int16>((_state.cameraX + 8) & 0xFFF8);
	int16 cameraTargetX = static_cast<int16>((_state.roomWidthTiles - 32) << 3);
	if (alignedNextTileX >= cameraTargetX) {
		return;
	}

	_state.cameraPanStep = flagIsClear(_state.transitionFlags, kTransitionShaggyAlternateModeMask)
							   ? static_cast<int16>(2)
							   : static_cast<int16>(8);

	_state.cameraPanTargetX = cameraTargetX;
	_state.transitionFlags |= kTransitionCameraPanActiveMask;
	do {
		_actorAnimator.updateActorAnimationFrames();
		if (flagIsSet(_state.transitionFlags, kTransitionCameraPanActiveMask)) {
			if (!_waitForRoomVerticalBlank()) {
				return;
			}
		}
	} while (flagIsSet(_state.transitionFlags, kTransitionCameraPanActiveMask));
}

void RoomScriptCameraPanExecutor::scriptAction10CameraPanLeft() {
	_state.roomBehaviorFlags |= kRoomBehaviorCameraLockMask;

	_state.cameraX &= 0xFFFE;
	if (_state.cameraX == 0) {
		return;
	}

	_state.cameraPanTargetX = 0;
	_state.cameraPanStep = flagIsClear(_state.transitionFlags, kTransitionShaggyAlternateModeMask)
							   ? static_cast<int16>(-2)
							   : static_cast<int16>(-8);

	_state.transitionFlags |= kTransitionCameraPanActiveMask;
	do {
		_actorAnimator.updateActorAnimationFrames();
		if (flagIsSet(_state.transitionFlags, kTransitionCameraPanActiveMask)) {
			if (!_waitForRoomVerticalBlank()) {
				return;
			}
		}
	} while (flagIsSet(_state.transitionFlags, kTransitionCameraPanActiveMask));
}
} // namespace Scooby
