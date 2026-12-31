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

#ifndef SCOOBY_ROOMS_INTERFACE_TRANSITION_EXECUTOR_H
#define SCOOBY_ROOMS_INTERFACE_TRANSITION_EXECUTOR_H

#include "common/scummsys.h"

#include "common/func.h"

#include "scooby/assets/rom.h"
#include "scooby/graphics/shared_workspace.h"
#include "scooby/graphics/tile_scene.h"
#include "scooby/rooms/actor_animator.h"
#include "scooby/runtime/runtime_state.h"

// Owns the room/interface tile-block transition, its clocked timing, and its later restoration.

namespace Scooby {

class RoomInterfaceTransitionExecutor {
public:
	// Binds the transition lifecycle to shared room state and its asynchronous update owners.
	// rom: verified cartridge containing the immutable binary-mask source tiles.
	// scene: logical lower-interface layer saved, cleared, and restored by the transition.
	// graphicsWorkspace: aliased packed bytes shared with inventory-pattern composition.
	// state: progress, countdown, and saved tile-block state shared across the transition.
	// actorAnimator: owner of the recovered actor-animation update retained during the wait.
	// waitForRoomVerticalBlank: callback-aware room frame boundary advancing the countdown.
	RoomInterfaceTransitionExecutor(const ScoobyDooRom &rom, TileScene &scene,
									SharedGraphicsWorkspace &graphicsWorkspace,
									RuntimeState &state,
									RoomActorAnimator &actorAnimator,
									Common::Functor0<bool> &waitForRoomVerticalBlank)
		: _rom(rom), _scene(scene), _graphicsWorkspace(graphicsWorkspace), _state(state),
		  _actorAnimator(actorAnimator),
		  _waitForRoomVerticalBlank(waitForRoomVerticalBlank) {
	}

	// Starts the authored interface tile-block transition and retains its restoration side.
	void executeRoomScriptAction1D();

	// Completes the room/interface transition and publishes its shared-workspace transfer.
	void finishRoomStartup();

	// Saves and clears the display-selected half of the lower-interface tile block.
	// Returns true when the right half was selected; otherwise false.
	bool saveAndClearInteractionTileBlock();

private:
	static const int kInterfaceBlockColumnCount = 32;
	static const int kInterfaceBlockRowByteCount = kInterfaceBlockColumnCount * 2;
	static const int kInterfaceBlockRowCount = 6;
	static const int kInterfaceBlockStartRow = 21;
	static const uint16 kInterfaceMaskTileBaseDelta = 0x20;
	static const uint16 kInterfaceTileIndexMask = 0x07FF;
	static const uint8 kMaskNonzeroPaletteIndex = 0x0F;
	static const uint8 kMaskZeroPaletteIndex = 0x01;
	static const int kPatternDestinationRowByteStride = 0x80;
	static const int kRightInterfaceBlockStartColumn = 32;

	const ScoobyDooRom &_rom;
	TileScene &_scene;
	SharedGraphicsWorkspace &_graphicsWorkspace;
	RuntimeState &_state;
	RoomActorAnimator &_actorAnimator;
	Common::Functor0<bool> &_waitForRoomVerticalBlank;
};
} // namespace Scooby

#endif // SCOOBY_ROOMS_INTERFACE_TRANSITION_EXECUTOR_H
