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

#ifndef SCOOBY_MAIN_MENU_CONTROLLER_H
#define SCOOBY_MAIN_MENU_CONTROLLER_H

#include "common/scummsys.h"

#include "common/array.h"
#include "common/func.h"

#include "scooby/main_menu/presentation.h"
#include "scooby/main_menu/object_selection/catalog.h"
#include "scooby/main_menu/object_selection/controller.h"
#include "scooby/main_menu/passwords/controller.h"
#include "scooby/main_menu/passwords/display_state.h"
#include "scooby/main_menu/room_selection/catalog.h"
#include "scooby/main_menu/room_selection/controller.h"
#include "scooby/assets/rom.h"
#include "scooby/common/optional.h"
#include "scooby/input/controller_input.h"
#include "scooby/presentation/frame_presenter.h"
#include "scooby/runtime/episode_initializer.h"
#include "scooby/runtime/runtime_state.h"
#include "scooby/startup/restart_sequence.h"
#include "scooby/main_menu/selection/input_state.h"
#include "scooby/main_menu/sound_test/catalog.h"
#include "scooby/main_menu/sound_test/controller.h"
#include "scooby/main_menu/vblank/handler.h"
#include "scooby/sound/gems_audio.h"

namespace Scooby {

class MainMenuController {
public:
	MainMenuController(const ScoobyDooRom &rom, MainMenuPresentation &menuPresentation,
					   MainMenuVBlankHandler &menuVBlank, ControllerInput &input,
					   RuntimeState &state, FramePresenter &presenter,
					   RestartSequence &restartSequence);

	MainMenuExit runMainMenu(const Common::Functor0<void> &beforeMenuRetrace);

	// Services shared with the room-object, room, sound-test, and episode-password sub-controllers.

	// Runs one main-menu retrace through the installed callback.
	// Returns false when the host requests shutdown.
	bool waitForMainMenuVerticalBlank();

	bool waitForFramesBeforeMainMenuVBlank(int frameCounter);

	// Publishes a compressed menu plane, then transfers control to the shared option-selection loop.
	// assetOffset: ROM address of the compressed 32x28 menu plane supplied in A0.
	// optionCount: number of selectable rows preserved from the caller's D0 word.
	// Returns the selected zero-based row, or empty after a host close request.
	Optional<int> presentMenuAndSelectOption(int assetOffset, int optionCount);

	MainMenuExit prepareOptionsAndDispatch();

	MainMenuExit commitSelectedRoomAtCurrentSelection() { return commitSelectedRoom(_selectedRoomId); }

	void playAudioCommand(int command) { gemsStartSong(command); }

	void initializeAudioDriver() { gemsStopAll(); }

private:
	enum class DispatchTable {
		Primary,
		Alternate
	};

	static const uint8 kAlternateMenuMask = 0x01;
	static const uint8 kDebugMenuMask = 0x02;
	static const int16 kInventoryRoomId = 1;
	static const uint8 kRevealCompleteMask = 0x10;
	static const uint8 kRevealInputMask = 0xF0;
	static const int kMenuOptionSpacing = 0x18;
	static const int kRevealCountdown = 4;
	static const int kRestartMenuAssetOffset = 0x18F58;
	static const int kRestartOptionCount = 4;
	static const int kRoomObjectRelocationMenuAssetOffset = 0x18E08;
	static const int kRoomSelectionMenuAssetOffset = 0x18DD0;
	static const int kSelectionCommitCountdown = 4;

	// Original executable cursor-frame words at 0x00008F14-0x00008F1B.
	static const Common::Array<uint16> kSelectionCursorFrameOffsets;

	bool runMenuReveal();
	bool waitForRevealCommit(bool &skipRemainingReveal);
	MainMenuExit presentOptionsAndDispatch();
	bool waitForPendingCommit();

	// Decodes and publishes one compressed menu plane after exactly one menu retrace.
	// assetOffset: ROM address of the byte-RLE menu plane supplied through original register A0.
	// Returns false when the host requests shutdown during the recovered wait.
	bool presentCompressedMenuPlane(int assetOffset);

	MainMenuExit dispatchSelection(DispatchTable dispatchTable, int selection);

	Optional<int> selectMainMenuOption(int optionCount, int baseTileIndex);

	void invokeMainMenuVBlank();
	bool isRevealAnimationEnabled() const { return (_state.initializationFlags & kRevealCompleteMask) != 0; }

	// Runs the sound test and resumes the shared options phase at its original tail branch.
	MainMenuExit runSoundTestMenu();

	MainMenuExit commitSelectedRoom(int16 selectedRoomId);

	MainMenuExit confirmRestart();

	MainMenuExit runRoomSelectionMenu();

	// Relocates one selected room object and resumes the shared main-menu option phase.
	// Returns the shared menu continuation or a host-close request from either catalog selector.
	MainMenuExit runRoomObjectRelocationMenu();

	const ScoobyDooRom &_rom;
	MainMenuPresentation &_menuPresentation;
	MainMenuVBlankHandler &_menuVBlank;
	ControllerInput &_input;
	RuntimeState &_state;
	FramePresenter &_presenter;
	RestartSequence &_restartSequence;
	MainMenuInputState _menuInputState;
	PasswordDisplayState _passwordDisplay;
	RoomObjectSelectionCatalog _roomObjectSelectionCatalog;
	RoomSelectionCatalog _roomSelectionCatalog;
	SoundTestCatalog _soundTestCatalog;
	EpisodeInitializer _episodeInitializer;
	Common::Functor0Mem<void, MainMenuController> _invokeMainMenuVBlankFunctor;
	RoomObjectSelectionController _roomObjectSelection;
	RoomSelectionController _roomSelection;
	SoundTestController _soundTest;
	EpisodePasswordMenuController _episodePasswordMenu;

	int _baseTileIndex{};
	int16 _narrowRevealOffset{};

	int16 _selectedRoomId{};
	int16 _wideRevealOffset{};
};
} // namespace Scooby

#endif // SCOOBY_MAIN_MENU_CONTROLLER_H
