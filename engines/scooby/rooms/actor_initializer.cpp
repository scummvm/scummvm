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

#include "scooby/rooms/actor_initializer.h"

#include "common/algorithm.h"

namespace Scooby {
void RoomActorInitializer::initializeRoomActors() {
	_state.actorVisibilityBlockFlags &= kShaggyAndScoobyActorMask;
	_state.actorAnimationLoopExitFlags = 0;
	_state.actorPathActiveFlags = 0;
	_state.randomMoveTimer = 100;
	clearFlag(_state.interactionFlags, kInteractionScoobyWanderTurnMask);

	Common::fill(_state.actorStagedAnimationDelays.begin(), _state.actorStagedAnimationDelays.end(), -1);
	Common::fill(_state.actorAnimationDelays.begin(), _state.actorAnimationDelays.end(), -1);

	_state.shaggyActorWalkingAnimationLatchFlags = 0;
	clearFlag(_state.actorMovementFlags, kShaggyAndScoobyActorMask);
	_state.shaggyActorIdleAnimationTimer = 300;

	_state.actorAnimationOffsets[kShaggyActorSlot] = static_cast<int16>(_state.actorPositionIndices[kShaggyActorSlot] + 4);
	if (flagIsClear(_state.interactionFlags, kInteractionScoobyHiddenMask)) {
		_state.actorAnimationOffsets[kScoobyActorSlot] = static_cast<int16>(_state.actorPositionIndices[kShaggyActorSlot] + 4);
	}

	_state.actorPositionUpdateFlags = 0;
	uint8 activeActorFlags = kShaggyAndScoobyActorMask;
	uint8 animationRestartFlags = kShaggyAndScoobyActorMask;
	uint8 compactFrameFlags = kShaggyAndScoobyActorMask;
	int actorSlot = kDynamicActorFirstSlot;

	for (size_t objectIndex = 0; objectIndex < _state.roomObjects.size(); ++objectIndex) {
		RoomObject &roomObject = _state.roomObjects[objectIndex];

		if (flagIsClear(roomObject.flags, kRoomObjectFixedPositionMask)) {
			continue;
		}

		roomObject.fixedPositionIndex = -1;
		if (roomObject.roomId != _state.roomId) {
			continue;
		}

		int descriptorOffset;
		int descriptorCatalogIndex;
		if (!_descriptorCatalog.tryResolve(roomObject.shapeIndex, descriptorOffset, descriptorCatalogIndex)) {
			continue;
		}

		int dynamicActorIndex = actorSlot - kDynamicActorFirstSlot;
		uint8 actorMask = static_cast<uint8>(1 << actorSlot);
		uint32 horizontalStep = _descriptorCatalog.readHorizontalStep(descriptorCatalogIndex);
		setFlag(activeActorFlags, actorMask);
		setFlag(animationRestartFlags, actorMask);
		if (flagIsSet(roomObject.flags, kRoomObjectCompactActorMask)) {
			setFlag(compactFrameFlags, actorMask);
		}

		_state.roomObjectActorHorizontalSteps[dynamicActorIndex] = static_cast<int32>(horizontalStep);
		_state.roomObjectActorVerticalSteps[dynamicActorIndex] = static_cast<int32>(horizontalStep >> 1);
		_state.actorXFixedCoordinates[actorSlot] =
			(_state.actorXFixedCoordinates[actorSlot] & 0xFFFF) | (roomObject.fixedX << 16);
		_state.actorYFixedCoordinates[actorSlot] =
			(_state.actorYFixedCoordinates[actorSlot] & 0xFFFF) | (roomObject.fixedY << 16);
		_state.actorTargetXCoordinates[actorSlot] = roomObject.fixedX;
		_state.actorTargetYCoordinates[actorSlot] = roomObject.fixedY;
		roomObject.fixedPositionIndex = static_cast<int8>(dynamicActorIndex);
		_state.actorAnimationOffsets[actorSlot] = roomObject.tilePatchIndex;
		_state.actorAnimationDescriptorOffsets[actorSlot] = descriptorOffset;

		++actorSlot;
		if (actorSlot == kDynamicActorSlotLimit) {
			break;
		}
	}

	_state.activeActorFlags = activeActorFlags;
	_state.actorAnimationRestartFlags = animationRestartFlags;
	_state.actorCompactFrameFlags = compactFrameFlags;
	_state.actorTileUploadPendingFlags = 0;
	_state.actorCompactConversionPendingFlags = 0;
	if (flagIsSet(_state.interactionFlags, kInteractionScoobyHiddenMask)) {
		setFlag(_state.actorVisibilityBlockFlags, kScoobyActorMask);
	}
}
} // namespace Scooby
