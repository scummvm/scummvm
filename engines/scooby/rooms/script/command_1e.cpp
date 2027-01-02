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

#include "scooby/rooms/actor_facing_animation.h"

// turn actor to face another position

namespace Scooby {

void RoomScriptCommandExecutor::executeRoomScriptCommand1E(int mode) {
	int32 commandOffset = _state.roomScriptCurrentOffset;

	if (mode != 0) {
		uint16 selector = _rom.readUInt16(commandOffset + 2);
		int16 nextPositionIndex = _rom.readInt16(commandOffset + 4);
		if ((selector & 0x7FFF) == 1) {
			int16 previousPositionIndex = _state.actorPositionIndices[kShaggyActorSlot];
			_state.actorPositionIndices[kShaggyActorSlot] = nextPositionIndex;
			_state.actorAnimationOffsets[kShaggyActorSlot] =
				resolveShaggyTurnAnimation(previousPositionIndex, nextPositionIndex);

			setFlag(_state.actorAnimationRestartFlags, kShaggyActorMask);
			if (static_cast<int16>(selector) < 0) {
				while (true) {
					_actorAnimator.updateActorAnimationFrames();
					if (flagIsSet(_state.actorAnimationHoldFlags, kShaggyActorMask)) {
						break;
					}

					if (!waitForRoomVerticalBlank()) {
						return;
					}
				}
			}
		} else {
			int16 previousPositionIndex = _state.actorPositionIndices[kScoobyActorSlot];
			_state.actorPositionIndices[kScoobyActorSlot] = nextPositionIndex;
			_state.actorAnimationOffsets[kScoobyActorSlot] =
				resolveScoobyTurnAnimation(
					previousPositionIndex, nextPositionIndex);

			if (static_cast<int16>(selector) < 0) {
				setFlag(_state.actorAnimationRestartFlags, kScoobyActorMask);
				while (true) {
					_actorAnimator.updateActorAnimationFrames();
					if (flagIsSet(_state.actorAnimationHoldFlags, kScoobyActorMask)) {
						break;
					}

					if (!waitForRoomVerticalBlank()) {
						return;
					}
				}
				_state.actorPositionIndices[kScoobyActorSlot] = nextPositionIndex;
			}
		}
	}

	_state.roomScriptCurrentOffset = commandOffset + 6;
}

} // namespace Scooby
