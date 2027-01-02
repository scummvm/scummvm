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

#ifndef SCOOBY_MAIN_MENU_SOUND_TEST_CONTROLLER_H
#define SCOOBY_MAIN_MENU_SOUND_TEST_CONTROLLER_H

#include "common/scummsys.h"

#include "common/func.h"

#include "scooby/input/controller_input.h"
#include "scooby/main_menu/presentation.h"
#include "scooby/runtime/runtime_state.h"
#include "scooby/main_menu/sound_test/catalog.h"

namespace Scooby {

class MainMenuController;

class SoundTestController {
public:
	SoundTestController(const SoundTestCatalog &catalog, MainMenuPresentation &presentation,
						ControllerInput &input, RuntimeState &state,
						MainMenuController &mainMenu)
		: _catalog(catalog), _presentation(presentation), _input(input), _state(state),
		  _mainMenu(mainMenu) {
	}

	// Runs the sound-test loop until C returns to the main-menu options.
	// Returns false when the host closes during an original retrace wait.
	bool run();

private:
	static const int kDisplayRow = 0x11;
	static const int kGroupCount = 6;
	static const int kIndicesPerFullGroup = 0x10;
	static const int kLastGroupIndexCount = 7;
	static const int kSceneAssetOffset = 0x18C72;
	static const int kSelectionColumn = 15;
	static const int kSelectionRow = 20;
	static const int kUpdateCountdown = 4;

	// Original executable character lookup at 0x000093FC-0x0000940B.
	static const char kHexDigits[17];

	bool runLoop();
	bool processInput(int &group, int &index, uint8 previousInput, int displayedSelection);
	static void normalizeSelection(int &group, int &index);
	bool wasPressed(ControllerButtons button, uint8 previousInput) const;
	void consumeInputEdge();
	bool waitForPendingCommit();
	void composeAnimatedTiles();

	const SoundTestCatalog &_catalog;
	MainMenuPresentation &_presentation;
	ControllerInput &_input;
	RuntimeState &_state;
	MainMenuController &_mainMenu;
};
} // namespace Scooby

#endif // SCOOBY_MAIN_MENU_SOUND_TEST_CONTROLLER_H
