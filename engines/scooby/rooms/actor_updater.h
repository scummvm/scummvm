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

#ifndef SCOOBY_ROOMS_ACTOR_UPDATER_H
#define SCOOBY_ROOMS_ACTOR_UPDATER_H

#include "common/scummsys.h"

#include "common/array.h"
#include "common/func.h"
#include "common/rect.h"

#include "scooby/rooms/collision_probe.h"
#include "scooby/assets/rom.h"
#include "scooby/graphics/tile_scene.h"
#include "scooby/interactions/action_menu_controller.h"
#include "scooby/movement/actor_point.h"
#include "scooby/runtime/runtime_state.h"

// Owns room actor movement, path traversal, priority, camera following, and interactive cursor state.

namespace Scooby {

class RoomActorUpdater {
public:
	// Binds the room actor state machine to its ROM tables, logical scene, and action-icon boundary.
	// rom: verified cartridge containing path streams, interface cells, and coordinate data.
	// scene: logical scene replacing direct interface name-table writes.
	// state: shared six-slot actor, input, camera, and interaction state.
	// collisionProbe: shared decoder for room collision cells and their per-pixel masks.
	// actionMenu: owner of the distinct original action-icon renderer invoked in mode zero.
	RoomActorUpdater(const ScoobyDooRom &rom, TileScene &scene, RuntimeState &state,
					 const RoomCollisionProbe &collisionProbe, ActionMenuController &actionMenu)
		: _rom(rom), _scene(scene), _state(state), _collisionProbe(collisionProbe),
		  _actionMenu(actionMenu) {
	}

	// Services every room actor and the interactive lower interface once.
	void updateRoomActorsAndInterface();

private:
	static const uint8 kActorAnimationHoldMask = 0x01;
	static const uint8 kActorGraphicsReadyMask = 0x01;
	static const uint8 kCursorDownMask = 0x02;
	static const uint8 kCursorLeftMask = 0x04;
	static const uint8 kCursorRightMask = 0x08;
	static const uint8 kDirectionMask = 0x0F;
	static const int kLowerInterfaceColumnCount = 10;
	static const int kLowerInterfaceRowCount = 7;
	static const int kLowerInterfaceSourceRowByteStride = 0x80;
	static const int kLowerInterfaceStartColumn = 27;
	static const int kLowerInterfaceStartRow = 21;
	static const int kLowerInterfaceClosingCellsOffset = 0x3034C;
	static const int kLowerInterfaceOpeningCellsOffset = 0x3004C;
	static const int kRoomObjectFirstInteraction = 3;

	void updateShaggyActorPath();
	bool updateInterfaceTransitionAndCursor();
	void advanceRoomInterfaceTransition();
	void publishLowerInterfaceCells(int sourceOffset);
	void updateInteractionCursor();
	void updateMenuCommandFromCursor();
	void closeInteractionInterface();
	void updateShaggyActorAndCamera();
	bool updateShaggyControlledCandidate(int &candidateX, int &candidateY, uint32 stepMagnitude,
									   int16 maximumX, int16 maximumY);
	void moveShaggyLeft(int &candidateX, uint32 stepMagnitude);
	void moveShaggyRight(int &candidateX, uint32 stepMagnitude, int16 maximumX);
	bool moveShaggyUp(int &candidateY, uint32 movementMagnitude, int16 maximumY,
					bool horizontalDirectionHeld);
	void moveShaggyDown(int &candidateY, uint32 movementMagnitude, int16 maximumY,
					  bool horizontalDirectionHeld);
	void updateShaggyIdleAnimation();
	void adjustShaggyMovementAroundCollision(int &candidateX, int &candidateY, int16 maximumX,
										   int16 maximumY, int16 retainedDataRegister);
	void beginShaggyVerticalCollisionAdjustment(int candidateX, int candidateY, int16 movementStep);
	void beginShaggyHorizontalCollisionAdjustment(int candidateX, int candidateY, int16 movementStep);
	void advanceShaggyScriptedMovement();
	void beginNextShaggyMovementPoint(const ActorMovementPoint &point);
	void updateCameraAndInteractionEntry(int16 maximumX, int16 maximumY);
	void updateCameraX(int16 maximumX);
	void updateCameraY(int16 maximumY);
	void tryOpenInteractionInterface();
	void setCenteredCursor();
	void updateScoobyActor();
	void advanceScoobyScriptedMovement();
	void beginNextScoobyMovementPoint(const ActorMovementPoint &point);
	void updateActorPrioritiesAndScales();
	void updateCompactActorScale(int actor, int16 &retainedPreviousScaleRow);
	void updateDynamicActors();
	void advanceDynamicActorMovement(int actor);
	void updateStandardActorPath(int actor);
	void endActorPathAtTerminal(int actor);
	Common::Point readAndAdvancePathRecord(int actor);
	void clearActorPath(int actor);
	void updateActorPriority(int actor);
	void requestActorAnimation(int actor, int16 animationOffset);
	void setActorIntegerCoordinates(int actor, int16 x, int16 y);
	bool isNewPress(ControllerButtons button) const;
	static int32 scaleMovementStep(uint16 scale, uint16 multiplier,
								   int16 movementStep);
	static uint8 actorMask(int actor);
	static int32 composePackedTargetCoordinate(const Common::Array<int16> &targets, int actor,
											   uint16 followingWord);
	static bool hasFlag(uint8 flags, int actor);
	static int16 getIntegerCoordinate(int32 fixedCoordinate);
	static int32 replaceIntegerCoordinate(int32 fixedCoordinate, int16 integerCoordinate);

	// Classifies active-low directional input after a blocked lead-actor move.
	// retainedDataRegister: incoming D0 word returned unchanged when no direction is pressed.
	// Returns the recovered direction index, or retainedDataRegister with no direction.
	int16 getControllerDirectionIndex(int16 retainedDataRegister);

	const ScoobyDooRom &_rom;
	TileScene &_scene;
	RuntimeState &_state;
	const RoomCollisionProbe &_collisionProbe;
	ActionMenuController &_actionMenu;
};
} // namespace Scooby

#endif // SCOOBY_ROOMS_ACTOR_UPDATER_H
