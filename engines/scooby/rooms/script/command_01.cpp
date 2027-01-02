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

// Starts a verb block

namespace Scooby {

void RoomScriptCommandExecutor::executeRoomScriptCommand01VerbBlockStart(int mode, int16 verbMode) {
	int32 commandOffset = _state.roomScriptCurrentOffset;

	// Only a scan with the condition-evaluation gate open, for the verb this block handles, can stop here.
	// Execution mode and every other case jump over the block.
	bool stopDispatch = false;
	if (mode == 0 && flagIsSet(_state.automaticInteractionFlags, kAutomaticInteractionVerbScanMask) &&
		verbMode == _rom.readInt16(commandOffset + 2)) {
		if (verbMode == USE || verbMode == GIVE) {
			// USE clears and GIVE sets the "to" connector bit, so the prompt reads "with" or "to".
			if (verbMode == USE) {
				clearFlag(_state.roomBehaviorFlags, kRoomBehaviorGiveInteractionMask);
			} else {
				setFlag(_state.roomBehaviorFlags, kRoomBehaviorGiveInteractionMask);
			}

			int16 secondObject = _rom.readInt16(commandOffset + 4);
			if (secondObject == 0) {
				// A plain USE or GIVE block matches straight away.
				stopDispatch = true;
			} else if (_state.secondaryInteraction == 0) {
				// The block needs a second object and none is chosen yet: start "with what?" targeting (if it is
				// not already active) and keep scanning.
				setFlag(_state.automaticInteractionFlags, kAutomaticInteractionSecondObjectStartedMask);
				setFlag(_state.interactionFlags, kInteractionChoosingSecondObjectMask);
			} else {
				// A second object is chosen: only the block for that object matches.
				stopDispatch = _state.secondaryInteraction == secondObject;
			}
		} else {
			// Every other verb matches on the verb alone.
			stopDispatch = true;
		}
	}

	if (stopDispatch) {
		// Latch the stop and leave the cursor on this header so the caller runs this block.
		setFlag(_state.automaticInteractionFlags, kAutomaticInteractionStopMask);
		return;
	}

	// Jump over the block: field +6 is its signed length from this header.
	_state.roomScriptCurrentOffset = commandOffset + _rom.readInt16(commandOffset + 6);
}
} // namespace Scooby
