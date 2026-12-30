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

#include "common/scummsys.h"

// Start actor moving along a path.

namespace Scooby {

void RoomScriptCommandExecutor::executeRoomScriptCommand21(int mode) {
	int32 commandOffset = _state.roomScriptCurrentOffset;

	if (mode != 0) {
		uint16 objectId = _rom.readUInt16(commandOffset + 4);
		int actorSlot;
		if (objectId == 1) {
			actorSlot = 0;
		} else if (objectId == 2) {
			actorSlot = 1;
		} else {
			const RoomObject &roomObject = _state.roomObjects[objectId - 3];
			actorSlot = roomObject.fixedPositionIndex + 2;
		}

		_state.actorPathStreamOffsets[static_cast<size_t>(actorSlot)] = commandOffset + 8;
		uint8 cadence = static_cast<uint8>(_rom.readUInt16(commandOffset + 6));
		_state.actorPathCadenceCountdowns[static_cast<size_t>(actorSlot)] = static_cast<int8>(
			cadence);
		_state.actorPathCadenceReloads[static_cast<size_t>(actorSlot)] = cadence;
		_state.actorPathRecordOffsets[static_cast<size_t>(actorSlot)] = 0;

		uint8 actorMask = static_cast<uint8>(1 << (actorSlot & 0x07));
		_state.actorAnimationLoopExitFlags &= static_cast<uint8>(~actorMask);
		_state.actorPathActiveFlags |= actorMask;
	}

	_state.roomScriptCurrentOffset = commandOffset + 8 + _rom.readInt16(commandOffset + 2);
}
} // namespace Scooby
