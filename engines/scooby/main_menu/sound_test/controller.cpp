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

#include "scooby/main_menu/sound_test/controller.h"

#include "common/scummsys.h"

#include "scooby/main_menu/controller.h"
#include "scooby/sound/gems_audio.h"

namespace Scooby {

const char SoundTestController::kHexDigits[17] = "0123456789ABCDEF";

bool SoundTestController::run() {
	ControllerButtons previousBackButton = _input._backButton;
	_input._backButton = ControllerButtons::C;
	// Managed-only mouse support: left click plays, right click leaves, the wheel steps the track.
	MouseModeScope mouseMode(_input.mouse(), MouseInput::Mode::SoundTest);
	bool result = runLoop();
	_input._backButton = previousBackButton;
	_presentation.setTextPriority(false);
	return result;
}

bool SoundTestController::runLoop() {
	uint8 previousInput = _state.previousControllerOneInput;
	composeAnimatedTiles();
	_mainMenu.initializeAudioDriver();
	_presentation.stageByteRleData(kSceneAssetOffset);
	_presentation.setTextPriority(true);
	int group = 0;
	int index = 0;
	int displayedSelection = -1;

	if (!waitForPendingCommit()) {
		return false;
	}

	_state.retraceCountdown = kUpdateCountdown;
	_presentation.commitStagedMenuPlane();
	_presentation.commitMenuSceneBuffers();

	while (true) {
		composeAnimatedTiles();
		while (_state.retraceCountdown >= 0) {
			if (processInput(group, index, previousInput, displayedSelection)) {
				_presentation.setTextPriority(false);
				if (!waitForPendingCommit()) {
					return false;
				}

				_presentation.commitMenuSceneBuffers();
				_mainMenu.initializeAudioDriver();
				gemsStartSong(_state.resumeAudioCommand);
				return true;
			}

			previousInput = _state.controllerOneInput;
			if (!_mainMenu.waitForMainMenuVerticalBlank()) {
				return false;
			}
		}

		_state.retraceCountdown = kUpdateCountdown;
		_presentation.commitMenuSceneBuffers();
		int selection = group * kIndicesPerFullGroup + index;
		if (displayedSelection != selection) {
			displayedSelection = selection;

			if (!_mainMenu.waitForMainMenuVerticalBlank()) {
				return false;
			}

			_presentation.writeBlankTileRow(1, kDisplayRow);
			_presentation.writeCenteredTileRow(_catalog.getName(selection), kDisplayRow);
		}

		_presentation.writeIndexedTile(
			static_cast<uint8>(kHexDigits[static_cast<size_t>(group)]),
			kSelectionColumn, kSelectionRow);
		_presentation.writeIndexedTile(
			static_cast<uint8>(kHexDigits[static_cast<size_t>(index)]),
			kSelectionColumn + 1, kSelectionRow);
	}
}

bool SoundTestController::processInput(int &group, int &index, uint8 previousInput,
									   int displayedSelection) {
	if (wasPressed(ControllerButtons::Up, previousInput)) {
		consumeInputEdge();
		group++;
	}

	if (wasPressed(ControllerButtons::Down, previousInput)) {
		consumeInputEdge();
		group--;
	}

	if (wasPressed(ControllerButtons::Right, previousInput)) {
		consumeInputEdge();
		index++;
	}

	if (wasPressed(ControllerButtons::Left, previousInput)) {
		consumeInputEdge();
		index--;
	}

	normalizeSelection(group, index);
	if (wasPressed(ControllerButtons::B, previousInput)) {
		consumeInputEdge();
		_mainMenu.initializeAudioDriver();
		gemsStartSong(_catalog.getAudioCommand(displayedSelection));
	}

	if (wasPressed(ControllerButtons::A, previousInput)) {
		consumeInputEdge();
		_mainMenu.initializeAudioDriver();
	}

	return wasPressed(ControllerButtons::C, previousInput);
}

void SoundTestController::normalizeSelection(int &group, int &index) {
	if (group == kGroupCount - 1) {
		if (index < 0) {
			group--;
			index &= kIndicesPerFullGroup - 1;
		} else if (index == kLastGroupIndexCount) {
			group = 0;
			index = 0;
		}
	} else if (index < 0) {
		group--;
		index &= kIndicesPerFullGroup - 1;
	} else if (index == kIndicesPerFullGroup) {
		index &= kIndicesPerFullGroup - 1;
		group++;
	}

	if (group < 0) {
		group = kGroupCount - 1;
	} else if (group >= kGroupCount) {
		group = 0;
	}

	if (group == kGroupCount - 1 && index >= kLastGroupIndexCount) {
		index = kLastGroupIndexCount - 1;
	}
}

bool SoundTestController::wasPressed(ControllerButtons button, uint8 previousInput) const {
	uint8 mask = static_cast<uint8>(button);
	return _state.isButtonDown(button) &&
		   ((previousInput & mask) != 0 || (_state.controllerOneAccumulatedChanges & mask) != 0);
}

void SoundTestController::consumeInputEdge() {
	_state.controllerOneAccumulatedChanges = 0;
	_state.controllerOneChangeBaseline = _state.controllerOneInput;
}

bool SoundTestController::waitForPendingCommit() {
	while (_state.retraceCountdown >= 0) {
		if (!_mainMenu.waitForMainMenuVerticalBlank()) {
			return false;
		}
	}

	return true;
}

void SoundTestController::composeAnimatedTiles() {
	_presentation.composeWideMenuRevealTiles(_presentation.animatedRowMaskOffset(), 0);
	_presentation.composeNarrowMenuRevealTiles(_presentation.animatedRowMaskOffset(), 0);
}
} // namespace Scooby
