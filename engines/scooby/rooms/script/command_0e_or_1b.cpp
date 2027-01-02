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

// Move an object to a specific location in the room.

namespace Scooby {

void RoomScriptCommandExecutor::scriptCommand0EOr1BMoveToPosition(int mode) {
	int32 commandOffset = _state.roomScriptCurrentOffset;
	uint16 command = _rom.readUInt16(commandOffset);

	if (mode != 0) {
		uint16 encodedObjectId = _rom.readUInt16(commandOffset + 2);
		uint16 objectId = static_cast<uint16>(encodedObjectId & 0x7FFF);
		if (objectId != 0) {
			switch (objectId) {
			case 1: {
				// Shaggy
				Common::Point target = readTargetCoordinates(commandOffset, command);
				int16 movementMode = _rom.readInt16(commandOffset + 4);
				int16 movementArgument = _rom.readInt16(commandOffset + 6);

				if (movementMode < 0) {
					if (!placeActorDirectly(0, target.x, target.y, movementArgument, -1, 0x01)) {
						return;
					}
				} else {
					if (!_movement.moveShaggyActorToRoomPosition(
							target.x, target.y, movementMode, movementArgument,
							encodedObjectId)) {
						requestMovementHostClose();
						return;
					}
				}

				break;
			}
			case 2: {
				// Scooby
				Common::Point target = readTargetCoordinates(commandOffset, command);
				int16 movementMode = _rom.readInt16(commandOffset + 4);
				int16 movementArgument = _rom.readInt16(commandOffset + 6);

				if (movementMode < 0) {
					if (!placeActorDirectly(1, target.x, target.y, movementArgument, 1, 0x02)) {
						return;
					}
				} else {
					if (!_movement.finishScoobyMovement(target.x, target.y, movementMode,
														   movementArgument,
														   encodedObjectId)) {
						requestMovementHostClose();
						return;
					}
				}

				break;
			}
			default: {
				Common::Point target = readTargetCoordinates(commandOffset, command);
				if (!_movement.moveRoomObjectToPosition(objectId, target.x, target.y,
														_rom.readInt16(commandOffset + 4),
														_rom.readInt16(commandOffset + 6),
														encodedObjectId)) {
					requestMovementHostClose();
					return;
				}

				break;
			}
			}
		}
	}

	_state.roomScriptCurrentOffset =
		commandOffset + (command == kIndexedPositionCommand ? kIndexedRecordSize : kImmediateRecordSize);
}

Common::Point RoomScriptCommandExecutor::readTargetCoordinates(
	int commandOffset, uint16 command) {
	if (command != kIndexedPositionCommand) {
		return Common::Point(_rom.readInt16(commandOffset + 8), _rom.readInt16(commandOffset + 10));
	}

	int16 positionByteOffset = static_cast<int16>(_rom.readUInt16(commandOffset + 8) << 2);
	int32 positionOffset = _state.roomPositionCoordinateTableOffset + positionByteOffset;
	return Common::Point(static_cast<int16>(_rom.readInt16(positionOffset) << 3),
							 static_cast<int16>(_rom.readInt16(positionOffset + 2) << 3));
}

bool RoomScriptCommandExecutor::placeActorDirectly(int actorSlot, int16 targetX,
														 int16 targetY,
														 int16 animationOffset,
														 int16 initialDelay,
														 uint8 actorMask) {
	_state.actorXFixedCoordinates[static_cast<size_t>(actorSlot)] =
		replaceIntegerCoordinate(_state.actorXFixedCoordinates[static_cast<size_t>(actorSlot)], targetX);
	_state.actorYFixedCoordinates[static_cast<size_t>(actorSlot)] =
		replaceIntegerCoordinate(_state.actorYFixedCoordinates[static_cast<size_t>(actorSlot)], targetY);
	if (animationOffset < 0) {
		return true;
	}

	_state.actorAnimationOffsets[static_cast<size_t>(actorSlot)] = animationOffset;
	_state.actorAnimationDelays[static_cast<size_t>(actorSlot)] = initialDelay;
	setFlag(_state.actorAnimationRestartFlags, actorMask);
	while (true) {
		_actorAnimator.updateActorAnimationFrames();
		if (flagIsSet(_state.actorGraphicsReadyFlags, actorMask)) {
			return true;
		}

		if (!waitForRoomVerticalBlank()) {
			return false;
		}
	}
}

} // namespace Scooby
