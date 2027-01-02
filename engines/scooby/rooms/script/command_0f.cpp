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

// Owns relative room-script movement across actor and room-object coordinate sources.

namespace Scooby {

void RoomScriptCommandExecutor::scriptCommand0FWalkRelativeTo(int mode) {
	int32 commandOffset = _state.roomScriptCurrentOffset;

	if (mode != 0) {
		uint16 encodedTargetIdentity = _rom.readUInt16(commandOffset + 2);
		uint16 targetIdentity = static_cast<uint16>(encodedTargetIdentity & 0x7FFF);

		int animationDescriptorOffset = 0;
		if (tryResolveTargetAnimationDescriptor(targetIdentity, animationDescriptorOffset)) {
			Common::Point target = resolveRelativeDestination(commandOffset, animationDescriptorOffset);
			int16 movementArgument = _rom.readInt16(commandOffset + 6);
			int16 movementModeOrScale = _rom.readInt16(commandOffset + 10);

			switch (targetIdentity) {
			case 1:
				// shaggy
				if (!_movement.moveShaggyActorToRoomPosition(target.x, target.y, movementModeOrScale,
														   movementArgument, encodedTargetIdentity)) {
					requestMovementHostClose();
					return;
				}

				_state.actorPositionIndices[kShaggyActorSlot] = resolveRoomObject(_rom.readUInt16(commandOffset + 4)).positionIndex;
				break;
			case 2:
				// scooby
				if (!_movement
						 .moveScoobyActorDirectly(target.x, target.y, movementModeOrScale, movementArgument,
													 true)
						 .completed) {
					requestMovementHostClose();
					return;
				}

				_state.actorPositionIndices[kScoobyActorSlot] = resolveRoomObject(_rom.readUInt16(commandOffset + 4)).positionIndex;
				break;
			default:
				if (!_movement.moveRoomObjectToPosition(targetIdentity, target.x, target.y, movementModeOrScale,
														movementArgument, encodedTargetIdentity)) {
					requestMovementHostClose();
					return;
				}

				break;
			}
		}
	}

	_state.roomScriptCurrentOffset = commandOffset + kCommand0FRecordSize;
}

bool RoomScriptCommandExecutor::tryResolveTargetAnimationDescriptor(uint16 targetIdentity,
																	  int &descriptorOffset) {
	if (targetIdentity == 1) {
		descriptorOffset = _state.actorAnimationDescriptorOffsets[kShaggyActorSlot];
		return true;
	}

	if (targetIdentity == 2) {
		descriptorOffset = _state.actorAnimationDescriptorOffsets[kScoobyActorSlot];
		return true;
	}

	RoomObject &targetObject = resolveRoomObject(targetIdentity);
	int catalogIndex = -1;
	return _actorDescriptorCatalog.tryResolve(targetObject.shapeIndex, descriptorOffset, catalogIndex);
}

Common::Point RoomScriptCommandExecutor::resolveRelativeDestination(
	int commandOffset, int animationDescriptorOffset) {
	uint16 sourceIdentity = _rom.readUInt16(commandOffset + 4);
	int16 relativeX = _rom.readInt16(commandOffset + 8);
	if (sourceIdentity == 1) {
		return Common::Point(
			static_cast<int16>(relativeX + getIntegerCoordinate(_state.actorXFixedCoordinates[kShaggyActorSlot])),
			getIntegerCoordinate(_state.actorYFixedCoordinates[kShaggyActorSlot]));
	}

	if (sourceIdentity == 2) {
		return Common::Point(
			static_cast<int16>(relativeX + getIntegerCoordinate(_state.actorXFixedCoordinates[kScoobyActorSlot])),
			getIntegerCoordinate(_state.actorYFixedCoordinates[kScoobyActorSlot]));
	}

	RoomObject &sourceObject = resolveRoomObject(sourceIdentity);
	int16 positionOffset = static_cast<int16>(relativeX + sourceObject.positionIndex);
	Common::Point descriptor = findInteractionTypeTwoRecord(animationDescriptorOffset, positionOffset);
	if (flagIsSet(sourceObject.flags, kRoomObjectFixedPositionMask)) {
		return Common::Point(static_cast<int16>((descriptor.x << 1) + sourceObject.fixedX),
								   sourceObject.fixedY);
	}

	int32 episodeDescriptorOffset = _state.activeEpisodeDescriptorOffset;
	int shapePointerTableOffset =
		static_cast<int>(_rom.readUInt32(episodeDescriptorOffset + kEpisodeShapePointerTableField));
	int16 shapePointerByteOffset = static_cast<int16>((sourceObject.shapeIndex - 1) << 2);
	int shapeOffset = static_cast<int>(_rom.readUInt32(shapePointerTableOffset + shapePointerByteOffset) +
									   _rom.readUInt32(episodeDescriptorOffset + kEpisodeShapeDataBaseField));
	return Common::Point(static_cast<int16>(descriptor.x + _rom.readInt16(shapeOffset + 8)),
							   static_cast<int16>(descriptor.y + _rom.readInt16(shapeOffset + 10)));
}

RoomObject &RoomScriptCommandExecutor::resolveRoomObject(uint16 objectId) {
	return _state.roomObjects[objectId - 3];
}

int16 RoomScriptCommandExecutor::getIntegerCoordinate(int fixedCoordinate) {
	return static_cast<int16>(fixedCoordinate >> 16);
}

Common::Point RoomScriptCommandExecutor::findInteractionTypeTwoRecord(
	int animationDescriptorOffset, int16 positionOffset) {
	int16 positionTableEntryOffset = static_cast<int16>(
		_rom.readInt16(animationDescriptorOffset + static_cast<int>(sizeof(int16))) + (positionOffset << 1));
	int interactionEntryOffset =
		animationDescriptorOffset + _rom.readInt16(animationDescriptorOffset + positionTableEntryOffset);

	while (_rom.readInt16(interactionEntryOffset) != 2) {
		interactionEntryOffset += static_cast<int>(sizeof(int32));
	}

	int interactionRecordOffset =
		animationDescriptorOffset + _rom.readInt16(
										interactionEntryOffset + static_cast<int>(sizeof(int16)));
	return Common::Point(_rom.readInt16(interactionRecordOffset + 0x0E),
							   _rom.readInt16(interactionRecordOffset + 0x10));
}
} // namespace Scooby
