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

#include "scooby/interactions/action.h"
#include "scooby/interactions/action_registry.h"

// Registers the interaction-action menu entry embedded in room-script command 02.

namespace Scooby {

// loads an interaction line that the player can select. Used when talking to Actors.
void RoomScriptCommandExecutor::scriptCommand02AddPlayerChoiceInteractionLine(int mode) {
	int32 commandOffset = _state.roomScriptCurrentOffset;

	if (mode == 0) {
		if (flagIsSet(_state.automaticInteractionFlags, kAutomaticInteractionMenuScanMask)) {
			uint32 interactionTextBaseOffset =
				_rom.readUInt32(_state.activeEpisodeDescriptorOffset + kInteractionTextBaseField);
			if (_state.interactionActions.count() < InteractionActionRegistry::capacity) {
				_state.interactionActions.registerEntry(InteractionAction(
					static_cast<int32>(interactionTextBaseOffset + _rom.readUInt32(commandOffset + 2)),
					static_cast<int32>(interactionTextBaseOffset + _rom.readUInt32(commandOffset + 6)),
					_rom.readInt16(commandOffset + 12),
					static_cast<int16>(_rom.readUInt16(commandOffset + 10) - kNestedScriptField),
					commandOffset + kNestedScriptField));
			}
		}
	}

	_state.roomScriptCurrentOffset = commandOffset + _rom.readInt16(commandOffset + 10);
}
} // namespace Scooby
