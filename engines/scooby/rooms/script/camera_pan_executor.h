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

#ifndef SCOOBY_ROOMS_SCRIPT_CAMERA_PAN_EXECUTOR_H
#define SCOOBY_ROOMS_SCRIPT_CAMERA_PAN_EXECUTOR_H

#include "common/scummsys.h"

#include "common/func.h"

#include "scooby/rooms/actor_animator.h"
#include "scooby/runtime/runtime_state.h"

// Owns room-script camera-follow control and the shared blocking horizontal-pan lifecycle.

namespace Scooby {
class RoomScriptCameraPanExecutor {
public:
	RoomScriptCameraPanExecutor(RuntimeState &state, RoomActorAnimator &actorAnimator,
								Common::Functor0<bool> &waitForRoomVerticalBlank)
		: _state(state), _actorAnimator(actorAnimator),
		  _waitForRoomVerticalBlank(waitForRoomVerticalBlank) {
	}

	// Locks the current camera origin by disabling automatic following.
	void scriptAction0DLockCamera();

	// Restores automatic horizontal and vertical camera following.
	void scriptAction0EUnlockCamera();

	// Locks automatic following and pans the camera to the room's right edge.
	void scriptAction0FCameraPanRight();

	// Locks automatic following and pans the camera to the room's left edge.
	void scriptAction10CameraPanLeft();

private:
	RuntimeState &_state;
	RoomActorAnimator &_actorAnimator;
	Common::Functor0<bool> &_waitForRoomVerticalBlank;
};
} // namespace Scooby

#endif // SCOOBY_ROOMS_SCRIPT_CAMERA_PAN_EXECUTOR_H
