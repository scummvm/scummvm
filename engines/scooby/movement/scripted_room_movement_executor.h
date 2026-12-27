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

#ifndef SCOOBY_MOVEMENT_SCRIPTED_ROOM_MOVEMENT_EXECUTOR_H
#define SCOOBY_MOVEMENT_SCRIPTED_ROOM_MOVEMENT_EXECUTOR_H

#include "common/scummsys.h"

#include "common/func.h"
#include "common/rect.h"

#include "scooby/assets/rom.h"
#include "scooby/rooms/actor_animator.h"
#include "scooby/rooms/collision_probe.h"
#include "scooby/runtime/runtime_state.h"

// Owns the original actor and room-object movement boundaries shared by room-script opcodes.

namespace Scooby {

struct MovementResult {
	bool completed;
	int16 positionIndex;

	MovementResult() : completed(false), positionIndex(0) {
	}

	MovementResult(bool newCompleted, int16 newPositionIndex) : completed(newCompleted),
														        positionIndex(newPositionIndex) {
	}
};

class ScriptedRoomMovementExecutor {
public:
	ScriptedRoomMovementExecutor(const ScoobyDooRom &rom, RuntimeState &state,
								 const RoomCollisionProbe &collisionProbe,
								 RoomActorAnimator &actorAnimator,
								 Common::Functor0<bool> &waitForRoomVerticalBlank)
		: _rom(rom), _state(state), _collisionProbe(collisionProbe),
		  _actorAnimator(actorAnimator),
		  _waitForRoomVerticalBlank(waitForRoomVerticalBlank) {
	}

	// Moves one room object and its attached dynamic actor to a scripted target.
	// objectId: one-based object identity after the caller masks encoded bit 15.
	// targetX/targetY: signed target coordinates written to the mutable room-object record.
	// movementMode: negative places directly; nonnegative scales and starts dynamic movement.
	// animationOffset: negative retains animation; nonnegative selects and restarts it.
	// encodedObjectId: original command identity whose sign suppresses movement waiting.
	// Returns false when host closure interrupts a synchronous movement wait.
	bool moveRoomObjectToPosition(uint16 objectId, int16 targetX, int16 targetY,
								  int16 movementMode, int16 animationOffset,
								  uint16 encodedObjectId);

	// Chooses and starts a direct or waypoint-routed lead-actor movement.
	// targetX/targetY: signed final coordinates in room pixels.
	// movementScale: signed movement multiplier forwarded to each selected route segment.
	// animationBias: zero derives a directional animation; nonzero biases the selected position.
	// encodedObjectId: original command identity whose sign suppresses completion waiting.
	// Returns false when host closure interrupts a callback-aware movement wait.
	bool moveShaggyActorToRoomPosition(int16 targetX, int16 targetY, int16 movementScale,
									 int16 animationBias, uint16 encodedObjectId);

	// Starts a companion move and optionally waits through movement and its final animation.
	// targetX/targetY: signed final coordinates in room pixels.
	// movementMode: signed movement mode or scale forwarded to route selection.
	// destinationBias: animation or destination bias forwarded to route selection.
	// encodedObjectId: a negative encoded word suppresses completion waiting.
	// Returns false when host closure interrupts one of the clocked waits.
	bool finishScoobyMovement(int16 targetX, int16 targetY, int16 movementMode,
								 int16 destinationBias, uint16 encodedObjectId);

	// Chooses and starts a direct or waypoint-routed companion-actor movement.
	// targetX/targetY: signed final coordinates in room pixels.
	// movementScale: signed movement multiplier forwarded to each selected route segment.
	// animationBias: zero derives a directional animation; nonzero biases the selected position.
	// Returns the host-completion state and semantic directional position selected for the first segment.
	MovementResult moveScoobyToRoomPosition(int16 targetX, int16 targetY,
											int16 movementScale,
											int16 animationBias);

	// Starts one companion movement segment and waits for its initial graphics publication.
	// targetX/targetY: signed target integer coordinates.
	// movementScale: signed scale forwarded to the companion velocity calculation.
	// animationBias: zero selects the directional matrix; nonzero offsets the new position.
	// resetMovementPointIndex: selects full entry 0x5AD8; otherwise enters at 0x5AE0.
	// Returns the host-completion state and semantic directional position selected for the segment.
	MovementResult moveScoobyActorDirectly(int16 targetX, int16 targetY,
											  int16 movementScale,
											  int16 animationBias, bool resetMovementPointIndex);

private:
	static const int kRouteWaypointDataOffset = 0x20;

	struct VelocityResult {
		int16 horizontalStep;
		int16 verticalStep;
		int16 positionIndex;

		VelocityResult() : horizontalStep(0), verticalStep(0), positionIndex(0) {
		}

		VelocityResult(int16 newHorizontalStep, int16 newVerticalStep, int16 newPositionIndex)
			: horizontalStep(newHorizontalStep), verticalStep(newVerticalStep), positionIndex(newPositionIndex) {
		}
	};

	// The route helpers below take actorSlot, which must be kShaggyActorSlot or kScoobyActorSlot.

	// Chooses how an actor reaches the target. Returns false when it should move straight there, with
	// firstDestination set to the target. Returns true when it should go via one or two route waypoints: the
	// remaining route points are queued, the actor's movement point index is set, and firstDestination is the
	// first waypoint.
	bool planActorRoute(int actorSlot, int16 targetX, int16 targetY, int16 movementScale,
						Common::Point &firstDestination);

	// Starts one movement segment towards the target and waits until its starting animation is shown. Then
	// marks the actor as moving. Returns the host-completion state and the segment's directional position.
	MovementResult startActorMovementSegment(int actorSlot, int16 targetX, int16 targetY, int16 movementScale,
											 int16 animationBias, bool resetMovementPointIndex);

	// Waits until the actor's movement finishes, then plays its standing animation for positionIndex and waits
	// until that has started. Returns false when the host closes during either wait.
	bool waitForActorMovementAndStop(int actorSlot, int16 positionIndex);

	// Starts Shaggy's movement segment and, unless encodedObjectId is negative, waits for it to finish.
	bool moveShaggyActorDirectly(int16 targetX, int16 targetY, int16 movementScale,
								 int16 animationBias, uint16 encodedObjectId,
								 bool resetMovementPointIndex);

	// Returns one of the active room's two route waypoints (waypointIndex 0 or 1) in room pixels.
	Common::Point readRouteWaypoint(int waypointIndex) const;

	// Returns bit N set when waypoint N has a clear path from the actor.
	uint16 classifyWaypointVisibility(int actorSlot);

	// Fills the step and position fields of one queued route point (movementPointIndex 0 or 1) for the segment
	// from a route waypoint (waypointIndex 0 or 1) to the given target. The point's target is set by the caller.
	void buildRouteSegment(int actorSlot, int movementPointIndex, int waypointIndex, int16 targetX,
						   int16 targetY, int16 movementScale);

	// Calculates the steps and directional position for a segment from a 16.16 origin to the target, and
	// stores the steps as the actor's current movement steps.
	VelocityResult computeActorMovementVelocity(int actorSlot, int originXFixed, int originYFixed,
												int16 targetX, int16 targetY, int16 movementScale);

	static uint16 divideUnsignedWordPreservingOverflow(uint32 dividend, uint16 divisor);

	// The trace functions return true when the path hits a collision.
	bool traceActorPathToTarget(int actorSlot, int16 targetX, int16 targetY);
	bool tracePathFromWaypoint(int waypointIndex, int16 targetX, int16 targetY);
	bool tracePathFromStagedOrigin(int originXFixed, int originYFixed, int16 targetX,
								   int16 targetY);

	// The actor's queued route points, queued route point index, and current movement steps.
	Common::Array<ActorMovementPoint> &actorMovementPoints(int actorSlot);
	void setActorMovementPointIndex(int actorSlot, int16 index);
	void setActorMovementSteps(int actorSlot, int16 horizontalStep, int16 verticalStep);

	static int replaceIntegerCoordinate(int fixedCoordinate, int16 integerCoordinate);
	static int16 getIntegerCoordinate(int fixedCoordinate);
	static int calculateNormalizedMinorStep(int16 minorMagnitude, int16 majorMagnitude);

	const ScoobyDooRom &_rom;
	RuntimeState &_state;
	const RoomCollisionProbe &_collisionProbe;
	RoomActorAnimator &_actorAnimator;
	Common::Functor0<bool> &_waitForRoomVerticalBlank;
};
} // namespace Scooby

#endif // SCOOBY_MOVEMENT_SCRIPTED_ROOM_MOVEMENT_EXECUTOR_H
