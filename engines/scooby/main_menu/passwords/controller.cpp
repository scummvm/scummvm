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

#include "scooby/main_menu/passwords/controller.h"

#include "common/scummsys.h"
#include "common/algorithm.h"

#include "common/array.h"

#include "scooby/main_menu/passwords/display_state.h"
#include "scooby/main_menu/controller.h"
#include "scooby/scooby.h"

namespace Scooby {

MainMenuExit EpisodePasswordMenuController::runSharedEpisodePasswordMenu() {
	_episodeInitializer.initialize(_state.episodeIndex);
	int promptPlaneOffset = _state.episodeIndex == 0
								? kEpisodeOneMenuPlaneOffset
								: kEpisodeTwoMenuPlaneOffset;
	Optional<int> selection = _mainMenu.presentMenuAndSelectOption(promptPlaneOffset, kPromptOptionCount);
	if (!selection.hasValue()) {
		return MainMenuExit::HostClosed;
	}

	if (selection.value() == 0) {
		return _mainMenu.commitSelectedRoomAtCurrentSelection();
	}

	if (selection.value() == 2) {
		return _mainMenu.prepareOptionsAndDispatch();
	}

	_presentation.stageByteRleData(kPasswordGridMenuPlaneOffset);
	while (_state.retraceCountdown >= 0) {
		if (!_mainMenu.waitForMainMenuVerticalBlank()) {
			return MainMenuExit::HostClosed;
		}
	}

	_state.retraceCountdown = kSelectionCommitCountdown;
	_presentation.commitMenuSceneBuffers();
	_passwordDisplay.refresh(_state);
	_presentation.commitStagedMenuPlane();
	int16 gridColumn = 0;
	int16 gridRow = 0;
	int16 passwordRow = 0;
	int16 passwordPosition = 0;
	// Managed-only mouse support: this loop reads hover and clicks itself (input/mouse_input.h).
	MouseInput &mouse = g_engine->getMouseInput();
	MouseModeScope mouseMode(mouse, MouseInput::Mode::Handled);
	while (true) {
		_state.retraceCountdown = kSelectionCommitCountdown;
		_presentation.composeWideMenuRevealTiles(_presentation.animatedRowMaskOffset(), 0);
		_presentation.composeNarrowMenuRevealTiles(_presentation.animatedRowMaskOffset(), 0);
		while (_state.retraceCountdown >= 0) {
			// Managed-only mouse support: hovering a grid entry selects it and clicking it activates it like B;
			// clicking a character of the entered password moves the entry cursor there.
			bool mouseActivated = false;
			{
				Common::Point click;
				int column;
				int row;
				if (mouse.takeMoved() && _presentation.passwordGridCellAt(mouse.contentPosition(), kGridColumnCount,
																		  kGridRowCount, column, row)) {
					gridColumn = static_cast<int16>(column);
					gridRow = static_cast<int16>(row);
				}

				if (mouse.takeLeftClick(click)) {
					int displayPosition;
					if (_presentation.passwordGridCellAt(click, kGridColumnCount, kGridRowCount, column, row)) {
						gridColumn = static_cast<int16>(column);
						gridRow = static_cast<int16>(row);
						mouseActivated = true;
					} else if (_presentation.passwordEntryPositionAt(click, kDisplayPositionCount, displayPosition, row) &&
							   displayPosition % 6 != 5) {
						// Display positions add one gap after every five characters (displayPosition below).
						passwordRow = static_cast<int16>(row);
						passwordPosition = static_cast<int16>(displayPosition - displayPosition / 6);
					}
				}
			}

			if (_inputState.acceptBufferedPress(ControllerButtons::Up)) {
				gridRow--;
				if (gridRow < 0) {
					gridRow = kGridRowCount - 1;
				}
			}

			if (_inputState.acceptBufferedPress(ControllerButtons::Down)) {
				gridRow++;
				if (gridRow >= kGridRowCount) {
					gridRow = 0;
				}
			}

			if (_inputState.acceptBufferedPress(ControllerButtons::Right)) {
				gridColumn = static_cast<int16>((gridColumn + 1) & (kGridColumnCount - 1));
			}

			if (_inputState.acceptBufferedPress(ControllerButtons::Left)) {
				gridColumn = static_cast<int16>((gridColumn - 1) & (kGridColumnCount - 1));
			}

			// dispatch or insert a symbol.
			if (_inputState.wasAnyPressed(kActivationButtonsMask) || mouseActivated) {
				if (gridRow == kGridRowCount - 1) {
					Optional<MainMenuExit> exit = runPasswordGridAction(
						gridColumn, passwordPosition, passwordRow);
					if (exit.hasValue()) {
						return exit.value();
					}
				} else {
					_mainMenu.playAudioCommand(0x27);
					_passwordDisplay.insertSymbol(
						passwordRow, passwordPosition,
						kPasswordSymbols[gridRow * kGridColumnCount + gridColumn]);
					passwordPosition++;
					if (passwordPosition >= kPasswordPositionCount) {
						passwordPosition = 0;
						passwordRow ^= 1;
					}
				}
			}

			_inputState.captureCurrent();
			if (!_mainMenu.waitForMainMenuVerticalBlank()) {
				return MainMenuExit::HostClosed;
			}
		}

		_presentation.commitMenuSceneBuffers();
		int displayPosition = passwordPosition + passwordPosition / 5;
		_presentation.updatePasswordGridCursors(gridColumn, gridRow, displayPosition, passwordRow);
		_presentation.writePriorityTileRow(_passwordDisplay.rows()[0], kDisplayColumn, kFirstDisplayRow);
		_presentation.writePriorityTileRow(_passwordDisplay.rows()[1], kDisplayColumn, kFirstDisplayRow + 1);
	}
}

Optional<MainMenuExit> EpisodePasswordMenuController::runPasswordGridAction(
	int16 actionIndex,
	int16 &passwordPosition,
	int16 &passwordRow) {
	switch (actionIndex) {
	case 0:
		return movePasswordCursorLeft(passwordPosition);
	case 1:
		return movePasswordCursorRight(passwordPosition);
	case 2:
	case 3:
		return togglePasswordCursorRow(passwordRow);
	case 4:
		return restorePasswordEntryFromCurrentState(passwordPosition, passwordRow);
	case 5:
		return validatePasswordEntry();
	case 6:
		return noOpPasswordGridAction();
	default:
		return exitPasswordGridToMenu();
	}
}

Optional<MainMenuExit> EpisodePasswordMenuController::noOpPasswordGridAction() {
	return Optional<MainMenuExit>();
}

// Leaves the password grid and resumes the title-option phase.
Optional<MainMenuExit> EpisodePasswordMenuController::exitPasswordGridToMenu() {
	if (!_mainMenu.waitForMainMenuVerticalBlank()) {
		return Optional<MainMenuExit>(MainMenuExit::HostClosed);
	}

	_presentation.updateSelectionCursor(0, Optional<uint16>());

	return Optional<MainMenuExit>(_mainMenu.prepareOptionsAndDispatch());
}

const int kPasswordStateByteCount = 29;

bool readNextPasswordBit(Span<const uint8> symbols, int &bitOffset) {
	// reload each five-bit symbol and align its first bit to the high side.
	int symbolIndex = bitOffset / 5;
	int bitIndex = 4 - bitOffset % 5;

	// advance the cursor and return the shifted bit through managed state.
	bitOffset++;
	return symbolIndex < static_cast<int>(symbols.size()) &&
		   (symbols[static_cast<size_t>(symbolIndex)] & (1 << bitIndex)) != 0;
}


void decodePasswordSymbolXorChain(Span<uint8> packedPassword) {
	// recover the five-bit room from checksum XOR original prefix.
	uint8 previousEncodedByte = packedPassword[0];
	packedPassword[0] = static_cast<uint8>((packedPassword[1] ^ previousEncodedByte) & 0x1F);

	// invert all 29 chained state bytes using encoded predecessors.
	for (int index = 0; index < kPasswordStateByteCount; index++) {
		size_t packedIndex = static_cast<size_t>(index + 2);
		uint8 encodedByte = packedPassword[packedIndex];
		packedPassword[packedIndex] = static_cast<uint8>(encodedByte ^ previousEncodedByte);
		previousEncodedByte = encodedByte;
	}
}

uint8 readPasswordByteFromSymbols(Span<const uint8> symbols, int &bitOffset) {
	uint8 result = 0;

	for (int bit = 0; bit < 8; bit++) {
		result = static_cast<uint8>((result << 1) | (readNextPasswordBit(symbols, bitOffset)
														 ? 1
														 : 0));
	}

	return result;
}

// Validates the entered password and installs its room and progress state.
Optional<MainMenuExit> EpisodePasswordMenuController::validatePasswordEntry() {
	Common::Array<uint8> symbols(static_cast<size_t>(kPasswordPositionCount * kPasswordRowCount));
	int destinationIndex = 0;
	for (int rowIndex = 0; rowIndex < kPasswordRowCount; rowIndex++) {
		for (int symbolIndex = 0; symbolIndex < kPasswordPositionCount; symbolIndex++) {
			int displayIndex = symbolIndex + symbolIndex / kSymbolsPerGroup;
			char rowCharacter = _passwordDisplay.rows()[static_cast<size_t>(rowIndex)][static_cast<size_t>(displayIndex)];
			const char *found = strchr(kPasswordSymbols, rowCharacter);
			symbols[static_cast<size_t>(destinationIndex++)] =
				static_cast<uint8>(found - kPasswordSymbols);
		}
	}

	// rebuild 32 bytes, then invert the original prefix-XOR chain.
	Common::Array<uint8> packedPassword(kPackedPasswordByteCount);
	int bitOffset = 0;
	for (int index = 0; index < static_cast<int>(packedPassword.size()); index++) {
		packedPassword[static_cast<size_t>(index)] =
			readPasswordByteFromSymbols(makeSpan(symbols), bitOffset);
	}

	decodePasswordSymbolXorChain(makeSpan(packedPassword));

	uint8 roomByte = packedPassword[0];
	uint8 expectedChecksum = packedPassword[1];
	uint8 rollingByte = static_cast<uint8>((roomByte << 2) | (roomByte >> 7));
	bool carry = (roomByte & 0x40) != 0;
	for (int index = 0; index < kPasswordStateByteCount; index++) {
		uint8 previousRollingByte = rollingByte;
		rollingByte = static_cast<uint8>(((rollingByte << 1) | (carry ? 1 : 0)) ^
										 packedPassword[static_cast<size_t>(index + 2)]);
		carry = (previousRollingByte & 0x80) != 0;
	}

	if (rollingByte != expectedChecksum) {
		// reject with command 5 and return to the grid loop.
		_mainMenu.playAudioCommand(5);
		return Optional<MainMenuExit>();
	}

	// discard the grid return, accept with command 0x59, and wait 61 retraces.
	_mainMenu.playAudioCommand(0x59);
	if (!_mainMenu.waitForFramesBeforeMainMenuVBlank(kValidPasswordWaitCounter)) {
		return Optional<MainMenuExit>(MainMenuExit::HostClosed);
	}

	_state.initializationFlags |= kPasswordResumeMask;
	Common::fill(_state.progressStateBytes.begin(), _state.progressStateBytes.end(), 0);
	Common::copy(packedPassword.begin() + 2, packedPassword.begin() + 2 + kPasswordStateByteCount,
			  _state.progressStateBytes.begin());
	_state.initialRoomId = roomByte;

	return Optional<MainMenuExit>(_mainMenu.commitSelectedRoomAtCurrentSelection());
}

// Moves the active password position left with wrap from zero to 24.
Optional<MainMenuExit> EpisodePasswordMenuController::movePasswordCursorLeft(
	int16 &passwordPosition) {
	_mainMenu.playAudioCommand(0x75);

	passwordPosition--;
	if (passwordPosition < 0) {
		passwordPosition = kPasswordPositionCount - 1;
	}

	return Optional<MainMenuExit>();
}

// Moves the active password position right with wrap from 24 to zero.
Optional<MainMenuExit> EpisodePasswordMenuController::movePasswordCursorRight(
	int16 &passwordPosition) {
	_mainMenu.playAudioCommand(0x75);

	passwordPosition++;
	if (passwordPosition > kPasswordPositionCount - 1) {
		passwordPosition = 0;
	}

	return Optional<MainMenuExit>();
}

// Switches the active password-entry row.
Optional<MainMenuExit> EpisodePasswordMenuController::togglePasswordCursorRow(
	int16 &passwordRow) {
	_mainMenu.playAudioCommand(0x75);

	passwordRow ^= 1;
	return Optional<MainMenuExit>();
}

// Restores both password rows from current state and resets the entry cursors.
Optional<MainMenuExit> EpisodePasswordMenuController::restorePasswordEntryFromCurrentState(
	int16 &passwordPosition, int16 &passwordRow) {
	_mainMenu.playAudioCommand(0x63);
	_passwordDisplay.refresh(_state);

	passwordPosition = 0;
	passwordRow = 0;
	return Optional<MainMenuExit>();
}
} // namespace Scooby
