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

#include "scooby/main_menu/vblank/handler.h"

namespace Scooby {
const Common::Array<int> MainMenuVBlankHandler::kLightningPaletteOffsets{0x16CF8, 0xA4F8, 0xA518, 0xA538};

void MainMenuVBlankHandler::handleMainMenuVBlank() {
	if (flagIsSet(_state.videoFlags, kVideoMenuLightningMask)) {
		advanceLightning();
	}

	_presentation.advanceMenuAnimation(flagIsSet(_state.initializationFlags, kInitMenuRevealCompleteMask));

	handleInputVBlankTail();
}

void MainMenuVBlankHandler::handleInputVBlankTail() {
	_input.pollControllers(_state, InputScreen::Menu);

	if (_state.isButtonDown(ControllerButtons::Start)) {
		_state.roomScriptFlags |= kRoomScriptStartPressedMask;
	}

	if (_state.auxiliaryRetraceCountdown >= 0) {
		_state.auxiliaryRetraceCountdown--;
	}

	_state.displayFlags &= static_cast<uint8>(~kDisplayWaitingForVBlankMask);

	if (_state.retraceCountdown >= 0) {
		_state.retraceCountdown--;
	}
}

void MainMenuVBlankHandler::advanceLightning() {
	if (_lightningDelay < 0) {
		_lightningFrameCountdown--;
		if (_lightningFrameCountdown >= 0) {
			return;
		}

		_lightningFrameCountdown = kLightningFrameCadence;
		_presentation.loadLightningPalette(
			kLightningPaletteOffsets[static_cast<size_t>(_lightningFrameByteOffset /
															  static_cast<int>(sizeof(uint32)))]);
		_lightningFrameByteOffset -= static_cast<int>(sizeof(uint32));
		if (_lightningFrameByteOffset >= 0) {
			return;
		}

		_presentation.restoreLightningPatch(_lightningColumn, _lightningRow, _lightningWidth,
											_lightningHeight);
		_lightningDelay = static_cast<int16>(_random.scaleNextRandomValue(kLightningDelayScale));
		return;
	}

	_lightningDelay--;
	if (_lightningDelay >= 0) {
		return;
	}

	_lightningFrameByteOffset = kLightningInitialFrameByteOffset;
	_lightningFrameCountdown = kLightningFrameCadence;
	_presentation.loadLightningPalette(kLightningInitialPaletteOffset);
	switch (_random.scaleNextRandomValue(3)) {
	case 0:
		activateLightningRegion(0xA59C, 22, 7, 4, 10);
		break;
	case 1:
		activateLightningRegion(0xA5EC, 27, 7, 4, 5);
		break;
	case 2:
		activateLightningRegion(0xA614, 5, 6, 4, 5);
		break;
	default:
		break;
	}
}

void MainMenuVBlankHandler::activateLightningRegion(int sourceOffset, int column, int row, int width,
													int height) {
	_lightningColumn = column;
	_lightningRow = row;
	_lightningWidth = width;
	_lightningHeight = height;
	_presentation.applyLightningPatch(sourceOffset, column, row, width, height);
}
} // namespace Scooby
