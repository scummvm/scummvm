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

#include "scooby/movement/scripted_room_movement_executor.h"

#include "scooby/rooms/actor_facing_animation.h"
#include "scooby/common/contracts.h"

namespace Scooby {

bool ScriptedRoomMovementExecutor::moveRoomObjectToPosition(uint16 objectId, int16 targetX,
															int16 targetY, int16 movementMode,
															int16 animationOffset,
															uint16 encodedObjectId) {
	RoomObject &roomObject = _state.roomObjects[static_cast<uint16>(objectId - 3)];
	roomObject.fixedX = targetX;
	roomObject.fixedY = targetY;
	if (roomObject.fixedPositionIndex < 0) {
		return true;
	}

	uint8 dynamicActorIndex = static_cast<uint8>(roomObject.fixedPositionIndex);
	int actorSlot = dynamicActorIndex + 2;
	uint8 actorMask = static_cast<uint8>(1 << (actorSlot & 0x07));
	int32 baseHorizontalStep = _state.roomObjectActorHorizontalSteps[dynamicActorIndex];

	if (movementMode < 0) {
		_state.actorXFixedCoordinates[actorSlot] =
			replaceIntegerCoordinate(_state.actorXFixedCoordinates[actorSlot], targetX);
		_state.actorYFixedCoordinates[actorSlot] =
			replaceIntegerCoordinate(_state.actorYFixedCoordinates[actorSlot], targetY);
		if (animationOffset < 0) {
			return true;
		}

		_state.actorAnimationOffsets[actorSlot] = animationOffset;
		_state.actorAnimationDelays[actorSlot] = -1;
		_state.actorAnimationRestartFlags |= actorMask;
		while (true) {
			_actorAnimator.updateActorAnimationFrames();
			if (flagIsSet(_state.actorGraphicsReadyFlags, actorMask)) {
				return true;
			}

			if (!_waitForRoomVerticalBlank()) {
				return false;
			}
		}
	}

	int32 horizontalStep = baseHorizontalStep;
	int16 repeatCounter = static_cast<int16>(movementMode - 2);
	if (repeatCounter >= 0) {
		do {
			horizontalStep = horizontalStep + baseHorizontalStep;
			repeatCounter--;
		} while (repeatCounter != -1);
	}

	_state.roomObjectActorHorizontalSteps[dynamicActorIndex] = horizontalStep;
	_state.roomObjectActorVerticalSteps[dynamicActorIndex] =
		static_cast<int32>(static_cast<uint32>(horizontalStep) >> 1);

	_state.actorTargetXCoordinates[actorSlot] = targetX;
	_state.actorTargetYCoordinates[actorSlot] = targetY;

	// a negative animation skips only animation replacement; every nonnegative
	// value starts at delay -1 and requests restart before movement becomes active.
	if (animationOffset >= 0) {
		_state.actorAnimationOffsets[actorSlot] = animationOffset;
		_state.actorAnimationDelays[actorSlot] = -1;
		_state.actorAnimationRestartFlags |= actorMask;
	}

	// set movement active unconditionally. Encoded bit 15 returns without
	// waiting, while preserving every movement and optional animation side effect above.
	_state.actorMovementFlags |= actorMask;
	if (static_cast<int16>(encodedObjectId) < 0) {
		return true;
	}

	while (true) {
		_actorAnimator.updateActorAnimationFrames();
		if (flagIsClear(_state.actorMovementFlags, actorMask)) {
			return true;
		}

		if (!_waitForRoomVerticalBlank()) {
			return false;
		}
	}
}

bool ScriptedRoomMovementExecutor::moveShaggyActorToRoomPosition(int16 targetX, int16 targetY,
															   int16 movementScale,
															   int16 animationBias,
															   uint16 encodedObjectId) {
	_state.actorMovementFlags &= static_cast<uint8>(~kShaggyActorMask);
	if (getIntegerCoordinate(_state.actorXFixedCoordinates[kShaggyActorSlot]) == targetX &&
		getIntegerCoordinate(_state.actorYFixedCoordinates[kShaggyActorSlot]) == targetY) {
		return true;
	}

	Common::Point destination;
	bool routed = planActorRoute(kShaggyActorSlot, targetX, targetY, movementScale, destination);
	return moveShaggyActorDirectly(destination.x, destination.y, movementScale, animationBias, encodedObjectId,
								   !routed);
}

bool ScriptedRoomMovementExecutor::finishScoobyMovement(int16 targetX, int16 targetY,
														int16 movementMode,
														int16 destinationBias,
														uint16 encodedObjectId) {
	MovementResult result = moveScoobyToRoomPosition(targetX, targetY, movementMode, destinationBias);
	if (!result.completed) {
		return false;
	}

	if (static_cast<int16>(encodedObjectId) < 0) {
		return true;
	}

	return waitForActorMovementAndStop(kScoobyActorSlot, result.positionIndex);
}

MovementResult ScriptedRoomMovementExecutor::moveScoobyToRoomPosition(int16 targetX, int16 targetY,
																	  int16 movementScale,
																	  int16 animationBias) {
	_state.actorMovementFlags &= static_cast<uint8>(~kScoobyActorMask);
	_state.interactionFlags &= static_cast<uint8>(~kInteractionScoobyWanderTurnMask);
	if (getIntegerCoordinate(_state.actorXFixedCoordinates[kScoobyActorSlot]) == targetX &&
		getIntegerCoordinate(_state.actorYFixedCoordinates[kScoobyActorSlot]) == targetY) {
		return MovementResult(true, _state.actorPositionIndices[kScoobyActorSlot]);
	}

	Common::Point destination;
	bool routed = planActorRoute(kScoobyActorSlot, targetX, targetY, movementScale, destination);
	return moveScoobyActorDirectly(destination.x, destination.y, movementScale, animationBias, !routed);
}

MovementResult ScriptedRoomMovementExecutor::moveScoobyActorDirectly(int16 targetX, int16 targetY,
																	 int16 movementScale,
																	 int16 animationBias,
																	 bool resetMovementPointIndex) {
	return startActorMovementSegment(kScoobyActorSlot, targetX, targetY, movementScale, animationBias,
									 resetMovementPointIndex);
}

bool ScriptedRoomMovementExecutor::moveShaggyActorDirectly(int16 targetX, int16 targetY,
														   int16 movementScale, int16 animationBias,
														   uint16 encodedObjectId,
														   bool resetMovementPointIndex) {
	// display bit three is cleared while Shaggy's segment starts and moves, then put back.
	uint8 savedDisplayBit = static_cast<uint8>(_state.displayFlags & kDisplayInteractionCursorMask);
	_state.displayFlags &= static_cast<uint8>(~kDisplayInteractionCursorMask);
	MovementResult result = startActorMovementSegment(kShaggyActorSlot, targetX, targetY, movementScale,
													  animationBias, resetMovementPointIndex);
	if (!result.completed) {
		return false;
	}

	// a negative encoded identity leaves movement asynchronous.
	if (static_cast<int16>(encodedObjectId) >= 0 &&
		!waitForActorMovementAndStop(kShaggyActorSlot, result.positionIndex)) {
		return false;
	}

	_state.displayFlags = static_cast<uint8>((_state.displayFlags & ~kDisplayInteractionCursorMask) | savedDisplayBit);
	return true;
}

bool ScriptedRoomMovementExecutor::planActorRoute(int actorSlot, int16 targetX, int16 targetY,
												  int16 movementScale, Common::Point &firstDestination) {
	firstDestination = Common::Point(targetX, targetY);

	// progress bit four, a clear path to the target, or no visible waypoint all mean moving straight there.
	if (flagIsSet(_state.progressStateBytes[0], kProgressDirectMovementMask) || !traceActorPathToTarget(actorSlot, targetX, targetY)) {
		return false;
	}

	uint16 visibleWaypoints = classifyWaypointVisibility(actorSlot);
	if (visibleWaypoints == 0) {
		return false;
	}

	// Pick the waypoint to route through: the only visible one, or with both visible, the one whose raw
	// coordinates have the larger squared magnitude (32-bit wrapping, as in the original).
	int waypointIndex;
	if (visibleWaypoints == 3) {
		int waypointDataOffset = _state.roomMovementDataOffset + kRouteWaypointDataOffset;
		int16 firstWaypointRawX = _rom.readInt16(waypointDataOffset);
		int16 firstWaypointRawY = _rom.readInt16(waypointDataOffset + 2);
		int16 secondWaypointRawX = _rom.readInt16(waypointDataOffset + 4);
		int16 secondWaypointRawY = _rom.readInt16(waypointDataOffset + 6);
		int firstSquaredMagnitude = firstWaypointRawX * firstWaypointRawX + firstWaypointRawY * firstWaypointRawY;
		int secondSquaredMagnitude =
			secondWaypointRawX * secondWaypointRawX + secondWaypointRawY * secondWaypointRawY;
		waypointIndex = firstSquaredMagnitude < secondSquaredMagnitude ? 1 : 0;
	} else {
		// Mask one uses the first waypoint; every other nonzero mask (two) uses the second.
		waypointIndex = visibleWaypoints == 1 ? 0 : 1;
	}

	Common::Array<ActorMovementPoint> &points = actorMovementPoints(actorSlot);

	// Two segments, actor -> waypoint -> target, when the waypoint has a clear path to the target.
	if (!tracePathFromWaypoint(waypointIndex, targetX, targetY)) {
		points[0].targetX = targetX;
		points[0].targetY = targetY;
		buildRouteSegment(actorSlot, 0, waypointIndex, targetX, targetY, movementScale);
		setActorMovementPointIndex(actorSlot, 1);
		firstDestination = readRouteWaypoint(waypointIndex);
		return true;
	}

	// Otherwise, with only one waypoint visible, try three segments through the other waypoint as well:
	// actor -> waypoint -> other waypoint -> target. With both visible, or when the other waypoint is also
	// blocked from the target, move straight to the target.
	int otherWaypointIndex = 1 - waypointIndex;
	if (visibleWaypoints == 3 || tracePathFromWaypoint(otherWaypointIndex, targetX, targetY)) {
		return false;
	}

	// The route points are queued in reverse order: point 1 is used first.
	Common::Point otherWaypoint = readRouteWaypoint(otherWaypointIndex);
	points[0].targetX = targetX;
	points[0].targetY = targetY;
	buildRouteSegment(actorSlot, 0, otherWaypointIndex, targetX, targetY, movementScale);
	points[1].targetX = otherWaypoint.x;
	points[1].targetY = otherWaypoint.y;
	buildRouteSegment(actorSlot, 1, waypointIndex, otherWaypoint.x, otherWaypoint.y, movementScale);
	setActorMovementPointIndex(actorSlot, 2);
	firstDestination = readRouteWaypoint(waypointIndex);
	return true;
}

MovementResult ScriptedRoomMovementExecutor::startActorMovementSegment(int actorSlot, int16 targetX,
																	   int16 targetY, int16 movementScale,
																	   int16 animationBias,
																	   bool resetMovementPointIndex) {
	uint8 actorMask = static_cast<uint8>(1 << actorSlot);

	// only a direct move resets the queue; a routed move keeps the prepared reverse-order route points.
	if (resetMovementPointIndex) {
		setActorMovementPointIndex(actorSlot, 0);
	}

	// install the target and calculate this segment's velocity from the actor's current position.
	_state.actorTargetXCoordinates[actorSlot] = targetX;
	_state.actorTargetYCoordinates[actorSlot] = targetY;
	VelocityResult velocity = computeActorMovementVelocity(actorSlot, _state.actorXFixedCoordinates[actorSlot],
														   _state.actorYFixedCoordinates[actorSlot], targetX,
														   targetY, movementScale);
	int16 positionIndex = velocity.positionIndex;

	// zero bias uses the authored previous-to-next walking animation; every nonzero signed bias wraps with
	// the new position.
	int16 previousPositionIndex = _state.actorPositionIndices[actorSlot];
	if (animationBias != 0) {
		_state.actorAnimationOffsets[actorSlot] = static_cast<int16>(positionIndex + animationBias);
	} else if (actorSlot == kShaggyActorSlot) {
		_state.actorAnimationOffsets[actorSlot] = resolveShaggyWalkingAnimation(previousPositionIndex, positionIndex);
	} else {
		_state.actorAnimationOffsets[actorSlot] = resolveScoobyWalkingAnimation(previousPositionIndex, positionIndex);
	}

	// restart immediately, update at least once, and wait until the restart is consumed and the graphics are
	// published, then mark the actor as moving.
	_state.actorPositionIndices[actorSlot] = positionIndex;
	_state.actorAnimationDelays[actorSlot] = -1;
	_state.actorAnimationRestartFlags |= actorMask;
	while (true) {
		_actorAnimator.updateActorAnimationFrames();
		if (flagIsClear(_state.actorAnimationRestartFlags, actorMask) &&
			flagIsSet(_state.actorGraphicsReadyFlags, actorMask)) {
			break;
		}

		if (!_waitForRoomVerticalBlank()) {
			return MovementResult(false, positionIndex);
		}
	}

	_state.actorMovementFlags |= actorMask;
	return MovementResult(true, positionIndex);
}

bool ScriptedRoomMovementExecutor::waitForActorMovementAndStop(int actorSlot, int16 positionIndex) {
	uint8 actorMask = static_cast<uint8>(1 << actorSlot);

	// wait at least once until the room callback clears the complete routed movement.
	while (true) {
		_actorAnimator.updateActorAnimationFrames();
		if (flagIsClear(_state.actorMovementFlags, actorMask)) {
			break;
		}

		if (!_waitForRoomVerticalBlank()) {
			return false;
		}
	}

	// select position plus four, restart at delay -1, and wait only for the restart to be consumed.
	_state.actorAnimationOffsets[actorSlot] = static_cast<int16>(positionIndex + 4);
	_state.actorAnimationDelays[actorSlot] = -1;
	_state.actorAnimationRestartFlags |= actorMask;
	while (true) {
		_actorAnimator.updateActorAnimationFrames();
		if (flagIsClear(_state.actorAnimationRestartFlags, actorMask)) {
			return true;
		}

		if (!_waitForRoomVerticalBlank()) {
			return false;
		}
	}
}

Common::Point ScriptedRoomMovementExecutor::readRouteWaypoint(int waypointIndex) const {
	// The two signed waypoint pairs follow the eight wander entries in the room's movement data, in 8-pixel units.
	int waypointOffset = _state.roomMovementDataOffset + kRouteWaypointDataOffset +
						 waypointIndex * 2 * static_cast<int>(sizeof(int16));
	return Common::Point(static_cast<int16>(_rom.readInt16(waypointOffset) << 3),
						 static_cast<int16>(_rom.readInt16(waypointOffset + sizeof(int16)) << 3));
}

uint16 ScriptedRoomMovementExecutor::classifyWaypointVisibility(int actorSlot) {
	// set bit N when waypoint N has a clear actor-to-waypoint path.
	uint16 visibility = 0;
	for (int waypointIndex = 0; waypointIndex < 2; ++waypointIndex) {
		Common::Point waypoint = readRouteWaypoint(waypointIndex);
		if (!traceActorPathToTarget(actorSlot, waypoint.x, waypoint.y)) {
			visibility |= 1 << waypointIndex;
		}
	}

	return visibility;
}

void ScriptedRoomMovementExecutor::buildRouteSegment(int actorSlot, int movementPointIndex, int waypointIndex,
													 int16 targetX, int16 targetY, int16 movementScale) {
	// stage the waypoint as signed 16.16 coordinates with zero fractional halves.
	Common::Point waypoint = readRouteWaypoint(waypointIndex);
	VelocityResult velocity = computeActorMovementVelocity(actorSlot, waypoint.x << 16, waypoint.y << 16,
														   targetX, targetY, movementScale);

	ActorMovementPoint &point = actorMovementPoints(actorSlot)[movementPointIndex];
	point.horizontalStep = velocity.horizontalStep;
	point.verticalStep = velocity.verticalStep;
	point.positionIndex = velocity.positionIndex;
}

ScriptedRoomMovementExecutor::VelocityResult
ScriptedRoomMovementExecutor::computeActorMovementVelocity(
	int actorSlot, int originXFixed, int originYFixed, int16 targetX, int16 targetY, int16 movementScale) {
	// preserve inputs, calculate wrapping word deltas and magnitudes, and classify
	// direction with the original signed comparison of the magnitude words.
	int16 horizontalDelta =
		static_cast<int16>(targetX - static_cast<int16>(originXFixed >> 16));
	int16 verticalDelta = static_cast<int16>(targetY - static_cast<int16>(originYFixed >>
																		  16));
	verticalDelta <<= 1;
	uint16 horizontalMagnitude =
		static_cast<uint16>(horizontalDelta < 0 ? -horizontalDelta : horizontalDelta);
	uint16 verticalMagnitude = static_cast<uint16>(verticalDelta < 0
													   ? -verticalDelta
													   : verticalDelta);
	int16 positionIndex;
	if (static_cast<int16>(verticalMagnitude) >= static_cast<int16>(horizontalMagnitude)) {
		positionIndex = verticalDelta < 0 ? static_cast<int16>(2) : static_cast<int16>(3);
	} else {
		positionIndex = horizontalDelta < 0 ? static_cast<int16>(1) : static_cast<int16>(0);
	}

	// shift the scale as one wrapping word and zero-extend both magnitudes before
	// converting them into 24.8 unsigned division numerators.
	uint16 shiftedScale = static_cast<uint16>(movementScale << 8);
	uint32 scaledHorizontalMagnitude = static_cast<uint32>(horizontalMagnitude) << 8;
	uint32 scaledVerticalMagnitude = static_cast<uint32>(verticalMagnitude) << 8;
	int16 horizontalStep;
	int16 verticalStep;

	// select zero-axis branches first; otherwise compare the signed low quotient
	// words produced by both unsigned divisions.
	if (scaledVerticalMagnitude == 0) {
		// a zero wrapped Y magnitude produces a signed unit X step.
		horizontalStep = horizontalDelta < 0
							 ? static_cast<int16>(-0x100)
							 : static_cast<int16>(0x100);
		verticalStep = 0;
	} else if (scaledHorizontalMagnitude == 0) {
		// a zero wrapped X magnitude produces a signed unit Y step.
		horizontalStep = 0;
		verticalStep = verticalDelta < 0 ? static_cast<int16>(-0x100) : static_cast<int16>(0x100);
	} else {
		uint16 horizontalQuotient =
			divideUnsignedWordPreservingOverflow(scaledHorizontalMagnitude, shiftedScale);
		uint16 verticalQuotient = divideUnsignedWordPreservingOverflow(
			scaledVerticalMagnitude, shiftedScale);
		if (static_cast<int16>(verticalQuotient) > static_cast<int16>(horizontalQuotient)) {
			// normalize X against the dominant Y quotient and restore signs.
			horizontalStep = static_cast<int16>(
				divideUnsignedWordPreservingOverflow(scaledHorizontalMagnitude, verticalQuotient));
			verticalStep = 0x100;
			if (horizontalDelta < 0) {
				horizontalStep = static_cast<int16>(-horizontalStep);
			}

			if (verticalDelta < 0) {
				verticalStep = static_cast<int16>(-verticalStep);
			}
		} else {
			// normalize Y against the dominant X quotient and restore signs.
			horizontalStep = 0x100;
			verticalStep = static_cast<int16>(
				divideUnsignedWordPreservingOverflow(scaledVerticalMagnitude, horizontalQuotient));
			if (horizontalDelta < 0) {
				horizontalStep = static_cast<int16>(-horizontalStep);
			}

			if (verticalDelta < 0) {
				verticalStep = static_cast<int16>(-verticalStep);
			}
		}
	}

	// restore the original scale, retain signed-word multiplication and
	// truncation, publish both steps, and return the outputs.
	horizontalStep *= movementScale;
	verticalStep *= movementScale;
	setActorMovementSteps(actorSlot, horizontalStep, verticalStep);
	return VelocityResult(horizontalStep, verticalStep, positionIndex);
}

uint16 ScriptedRoomMovementExecutor::divideUnsignedWordPreservingOverflow(uint32 dividend,
																		  uint16 divisor) {
	// The original M68K DIVU.W traps on a zero divisor; authored movement data never supplies one, so this
	// project fails fast rather than emulating the trap (exceptions are disallowed).
	SCOOBY_ASSERT(divisor != 0, "DivideUnsignedWordPreservingOverflow requires a nonzero divisor.");
	uint32 quotient = dividend / divisor;
	// DIVU leaves the destination register unchanged when its quotient does not fit in the low word.
	return quotient <= 0xFFFFu ? static_cast<uint16>(quotient) : static_cast<uint16>(dividend);
}

bool ScriptedRoomMovementExecutor::traceActorPathToTarget(int actorSlot, int16 targetX, int16 targetY) {
	return tracePathFromStagedOrigin(_state.actorXFixedCoordinates[actorSlot],
									 _state.actorYFixedCoordinates[actorSlot], targetX, targetY);
}

bool ScriptedRoomMovementExecutor::tracePathFromWaypoint(int waypointIndex, int16 targetX, int16 targetY) {
	// stage the waypoint as signed 16.16 coordinates with zero fractional halves.
	Common::Point waypoint = readRouteWaypoint(waypointIndex);
	return tracePathFromStagedOrigin(waypoint.x << 16, waypoint.y << 16, targetX, targetY);
}

bool ScriptedRoomMovementExecutor::tracePathFromStagedOrigin(int originXFixed, int originYFixed,
															 int16 targetX, int16 targetY) {
	int16 deltaX = static_cast<int16>(targetX - getIntegerCoordinate(originXFixed));
	int16 deltaY = static_cast<int16>(targetY - getIntegerCoordinate(originYFixed));
	int16 magnitudeX = deltaX < 0 ? static_cast<int16>(-deltaX) : deltaX;
	int16 magnitudeY = deltaY < 0 ? static_cast<int16>(-deltaY) : deltaY;

	int stepX;
	int stepY;
	if (deltaX != 0 && deltaY != 0) {
		// normalize the signed-minor axis with unsigned DIVU.W semantics, select
		// exactly one signed 16.16 unit axis, and preserve equal-magnitude quotient overflow.
		if (magnitudeY > magnitudeX) {
			stepX = calculateNormalizedMinorStep(magnitudeX, magnitudeY);
			stepY = 0x10000;
		} else {
			stepX = 0x10000;
			stepY = calculateNormalizedMinorStep(magnitudeY, magnitudeX);
		}

		if (deltaX < 0) {
			stepX = -stepX;
		}

		if (deltaY < 0) {
			stepY = -stepY;
		}
	} else {
		// axis-aligned paths use zero on the matching axis and one signed
		// fixed-point unit on the other; coincident endpoints retain the original positive Y unit.
		stepX = deltaX == 0 ? 0 : (deltaX < 0 ? -0x10000 : 0x10000);
		stepY = deltaX == 0 ? (deltaY < 0 ? -0x10000 : 0x10000) : 0;
	}

	// copy the complete origin into collision scratch and probe before moving.
	int stagedXFixed = originXFixed;
	int stagedYFixed = originYFixed;
	while (true) {
		if (_collisionProbe.probeStagedCollision(getIntegerCoordinate(stagedXFixed),
												 getIntegerCoordinate(stagedYFixed))) {
			return true;
		}

		// advance both wrapped longwords, then require X and Y to reach or pass
		// their signed targets in sequence before leaving the loop.
		stagedXFixed = stagedXFixed + stepX;
		stagedYFixed = stagedYFixed + stepY;
		int16 stagedX = getIntegerCoordinate(stagedXFixed);
		if (stepX < 0 ? targetX < stagedX : targetX > stagedX) {
			continue;
		}

		int16 stagedY = getIntegerCoordinate(stagedYFixed);
		if (stepY < 0 ? targetY < stagedY : targetY > stagedY) {
			continue;
		}

		return false;
	}
}

Common::Array<ActorMovementPoint> &ScriptedRoomMovementExecutor::actorMovementPoints(int actorSlot) {
	SCOOBY_ASSERT(actorSlot == kShaggyActorSlot || actorSlot == kScoobyActorSlot,
				  "Route points exist only for Shaggy and Scooby.");
	return actorSlot == kShaggyActorSlot ? _state.shaggyActorMovementPoints : _state.scoobyActorMovementPoints;
}

void ScriptedRoomMovementExecutor::setActorMovementPointIndex(int actorSlot, int16 index) {
	if (actorSlot == kShaggyActorSlot) {
		_state.shaggyActorMovementPointIndex = index;
	} else {
		_state.scoobyActorMovementPointIndex = index;
	}
}

void ScriptedRoomMovementExecutor::setActorMovementSteps(int actorSlot, int16 horizontalStep,
														 int16 verticalStep) {
	if (actorSlot == kShaggyActorSlot) {
		_state.shaggyActorHorizontalMovementStep = horizontalStep;
		_state.shaggyActorVerticalMovementStep = verticalStep;
	} else {
		_state.scoobyActorHorizontalMovementStep = horizontalStep;
		_state.scoobyActorVerticalMovementStep = verticalStep;
	}
}

int ScriptedRoomMovementExecutor::replaceIntegerCoordinate(int fixedCoordinate, int16 integerCoordinate) {
	return (fixedCoordinate & 0x0000FFFF) | (integerCoordinate << 16);
}

int16 ScriptedRoomMovementExecutor::getIntegerCoordinate(int fixedCoordinate) {
	return static_cast<int16>(fixedCoordinate >> 16);
}

int ScriptedRoomMovementExecutor::calculateNormalizedMinorStep(int16 minorMagnitude,
															   int16 majorMagnitude) {
	uint32 dividend = static_cast<uint32>(static_cast<uint16>(minorMagnitude)) << 16;
	uint16 divisor = static_cast<uint16>(majorMagnitude);
	return dividend >= (static_cast<uint32>(divisor) << 16)
			   ? static_cast<int>(dividend & 0xFFFFu)
			   : static_cast<int>(static_cast<uint16>(dividend / divisor));
}
} // namespace Scooby
