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

#include "scooby/rooms/script/paired_actor_transition_executor.h"

namespace Scooby {

void RoomScriptPairedActorTransitionExecutor::executeRoomScriptAction15() {
	while (true) {
		_actorAnimator.updateActorAnimationFrames();
		if (flagIsSet(_state.actorAnimationHoldFlags, kShaggyActorMask)) {
			break;
		}

		if (!_waitForRoomVerticalBlank()) {
			return;
		}
	}

	int transitionActor = 2;
	while ((_state.activeActorFlags & (1 << transitionActor)) != 0) {
		transitionActor++;
		if (transitionActor == 6) {
			break;
		}
	}

	_state.transitionActorIndex = static_cast<uint16>(transitionActor);

	setFlag(_state.roomBehaviorFlags, kRoomBehaviorPairedActorMask);
	_state.actorTransitionFrameReadyFlags = 0;

	if (!_waitForRoomVerticalBlank()) {
		return;
	}
}

void RoomScriptPairedActorTransitionExecutor::executeRoomScriptAction16() {
	clearFlag(_state.roomBehaviorFlags, kRoomBehaviorPairedActorMask);
}
} // namespace Scooby
