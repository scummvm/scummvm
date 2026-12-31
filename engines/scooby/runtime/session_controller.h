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

#ifndef SCOOBY_RUNTIME_SESSION_CONTROLLER_H
#define SCOOBY_RUNTIME_SESSION_CONTROLLER_H

#include "common/scummsys.h"
#include "graphics/framelimiter.h"

#include "scooby/assets/rom.h"
#include "scooby/common/optional.h"
#include "scooby/graphics/shared_workspace.h"
#include "scooby/graphics/tile_scene.h"
#include "scooby/input/controller_input.h"
#include "scooby/interactions/action_menu_controller.h"
#include "scooby/interactions/action_menu_executor.h"
#include "scooby/interactions/controller.h"
#include "scooby/interactions/dialogue_controller.h"
#include "scooby/main_menu/controller.h"
#include "scooby/main_menu/presentation.h"
#include "scooby/main_menu/vblank/handler.h"
#include "scooby/movement/scooby_wander_controller.h"
#include "scooby/movement/scripted_room_movement_executor.h"
#include "scooby/presentation/frame_presenter.h"
#include "scooby/randomness/deterministic_random.h"
#include "scooby/rooms/actor_animator.h"
#include "scooby/rooms/actor_initializer.h"
#include "scooby/rooms/actor_updater.h"
#include "scooby/rooms/collision_probe.h"
#include "scooby/rooms/interface_transition_executor.h"
#include "scooby/rooms/object_tile_patch_renderer.h"
#include "scooby/rooms/scene_loader.h"
#include "scooby/rooms/script/controller.h"
#include "scooby/rooms/sprite_renderer.h"
#include "scooby/rooms/tile_streamer.h"
#include "scooby/rooms/vblank/handler.h"
#include "scooby/runtime/episode_opening_sequence.h"
#include "scooby/runtime/runtime_state.h"
#include "scooby/sound/gems_audio.h"
#include "scooby/startup/restart_sequence.h"
#include "scooby/startup/studio_logo_sequence.h"

// Owns the C++ recovery of Ghidra RunAdventure at 0x00000BF4 and coordinates its domains.

namespace Scooby {

class SessionController {
public:
	// Binds the recovered runtime state to the verified ROM and the existing video presentation boundary.
	// rom: verified cartridge address space.
	// scene: logical tile scene populated from decoded ROM assets.
	// frame: shared logical output frame.
	// host: raylib window and input owner.
	// limiter: continuous 60 Hz retrace cadence carried forward from the startup sequence.
	// state: runtime state initialized before the startup presentations.
	// random: deterministic random state initialized and warmed before the startup presentations.
	SessionController(const ScoobyDooRom &rom, TileScene &scene,
					  IndexedFrame &frame,
					  ControllerInput &input, Graphics::FrameLimiter &limiter, RuntimeState &state,
					  DeterministicRandom &random);

	// Reimplements Ghidra RunAdventure at 0x00000BF4 from entry through its perpetual frame loop. Audio
	// remains an explicitly deferred nonthrowing boundary.
	// Returns the reset request or host-close condition that ended the recovered control loop.
	SessionExit runGame();

private:
	static const int kDescriptorInitialRoomScriptField = 0x30;
	static const int kDescriptorObjectEndField = 0x08;
	static const int kDescriptorObjectStartField = 0x04;
	static const int kEpisodeDescriptorTableOffset = 0x31AF2;
	static const int kExtendedSourceRecordSize = 18;
	static const uint16 kHasFixedPositionMask = 0x0200;
	static const int16 kInventoryRoomId = 1;
	static const int kRoomScriptHeaderSize = 6;
	static const int kSourceRecordSize = 14;

	Optional<SessionExit> runMainMenu();
	bool waitForRoomVerticalBlank();

	// Loads the selected room state, publishes pending actor graphics, and runs its exit script.
	// Returns a host or nested-script exit request, otherwise no value.
	Optional<SessionExit> resetRoomStateForReload();

	// Reloads the selected room before entering its complete presentation sequence.
	// Returns a host or nested-script exit request, otherwise no value.
	Optional<SessionExit> reloadAndPresentRoom();

	// Refreshes, fades in, and snapshots a loaded room before running its entry script.
	// Returns a host or nested-script exit request, otherwise no value.
	Optional<SessionExit> presentRoom();

	// Binds RestartSequence::run to the recovered RoomScriptActionExecutor restart-application boundary.
	// beforeRetrace: optional callback serviced during the restart-confirmation retrace.
	bool restartApplication(const Common::Functor0<void> *beforeRetrace) {
		return _restartSequence.run(beforeRetrace);
	}

	// Loads the selected episode's mutable object state, script window, and opening handover.
	// Returns false when the host closes during the episode opening.
	bool loadRoomObjectTable();

	static void stopAudioPlayback(int command) { gemsStopSong(command); }

	// Initializes the six actor animation slots and publishes their first room frame.
	void initializeRoomRuntimeState();

	void initializeAudioDriver() { gemsStopAll(); }

	const ScoobyDooRom &_rom;
	RuntimeState &_state;
	ControllerInput &_input;
	RoomTileStreamer _roomTileStreamer;
	RoomActorInitializer _roomActorInitializer;
	RoomObjectTilePatchRenderer _roomObjectTilePatches;
	RoomSpriteRenderer _roomSprites;
	RoomVBlankHandler _roomVBlank;
	FramePresenter _presenter;
	RestartSequence _restartSequence;
	SharedGraphicsWorkspace _graphicsWorkspace;
	Common::Functor0Mem<bool, SessionController> _waitForRoomVerticalBlankFunctor;
	Common::Functor0Mem<Optional<SessionExit>, SessionController> _presentRoomFunctor;
	Common::Functor0Mem<Optional<SessionExit>, SessionController> _resetRoomStateForReloadFunctor;
	Common::Functor0Mem<Optional<SessionExit>, SessionController> _reloadAndPresentRoomFunctor;
	Common::Functor1Mem<const Common::Functor0<void> *, bool, SessionController> _restartApplicationFunctor;
	ActionMenuController _actionMenu;
	RoomCollisionProbe _roomCollisionProbe;
	RoomActorUpdater _roomActorUpdater;
	RoomActorAnimator _actorAnimations;
	ScriptedRoomMovementExecutor _scriptedRoomMovement;
	DialogueController _dialogue;
	InteractionController _interactions;
	RoomInterfaceTransitionExecutor _roomInterfaceTransitions;
	RoomSceneLoader _roomSceneLoader;
	RoomScriptController _roomScripts;
	InteractionActionMenuExecutor _interactionActionMenu;
	StudioLogoSequence _studioLogos;
	MainMenuPresentation _mainMenuPresentation;
	MainMenuVBlankHandler _mainMenuVBlank;
	EpisodeOpeningSequence _episodeOpening;
	MainMenuController _mainMenu;
	ScoobyWanderController _scoobyWander;
};
} // namespace Scooby

#endif // SCOOBY_RUNTIME_SESSION_CONTROLLER_H
