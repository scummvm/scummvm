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

#ifndef SCOOBY_ROOMS_SCRIPT_ACTION_1E_EXECUTOR_H
#define SCOOBY_ROOMS_SCRIPT_ACTION_1E_EXECUTOR_H

#include "common/scummsys.h"

#include "common/func.h"

#include "scooby/assets/rom.h"
#include "scooby/graphics/tile_scene.h"
#include "scooby/presentation/frame_presenter.h"
#include "scooby/rooms/actor_animator.h"
#include "scooby/rooms/vblank/handler.h"
#include "scooby/runtime/runtime_state.h"

// End credit sequence logic

namespace Scooby {

class RoomScriptAction1EExecutor {
public:
	RoomScriptAction1EExecutor(const ScoobyDooRom &rom, TileScene &scene,
							   RuntimeState &state, FramePresenter &presenter,
							   RoomActorAnimator &actorAnimator,
							   RoomVBlankHandler &roomVBlank,
							   Common::Functor1<const Common::Functor0<void> *, bool> &restartApplication,
							   Common::Functor1<SessionExit, void> &requestSessionExit)
		: _rom(rom), _scene(scene), _state(state), _presenter(presenter),
		  _actorAnimator(actorAnimator), _roomVBlank(roomVBlank),
		  _restartApplication(restartApplication), _requestSessionExit(requestSessionExit) {
	}

	// Show end credits and hands control to application restart.
	void executeRoomScriptAction1EEndCreditScroll();

private:
	static const int kCellsPerRow = 0x20;
	static const int kCellStreamOffset = 0x29C72;
	static const int kInitialDestinationRow = 0x1C;
	static const int kInitialWaitCounter = 0x1E;
	static const int kLayerRowMask = 0x1F;
	static const int kRowByteCount = 0x40; // kCellsPerRow * sizeof(ushort)
	static const int kScrollRowInterval = 8;
	static const int kTileStreamOffset = 0x296FA;

	bool waitForRoomVerticalBlank();

	const ScoobyDooRom &_rom;
	TileScene &_scene;
	RuntimeState &_state;
	FramePresenter &_presenter;
	RoomActorAnimator &_actorAnimator;
	RoomVBlankHandler &_roomVBlank;
	Common::Functor1<const Common::Functor0<void> *, bool> &_restartApplication;
	Common::Functor1<SessionExit, void> &_requestSessionExit;
};
} // namespace Scooby

#endif // SCOOBY_ROOMS_SCRIPT_ACTION_1E_EXECUTOR_H
