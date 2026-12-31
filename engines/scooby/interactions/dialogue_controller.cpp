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

#include "scooby/interactions/dialogue_controller.h"

#include "common/scummsys.h"

#include "scooby/interactions/controller.h"
#include "scooby/common/contracts.h"
#include "scooby/graphics/genesis_asset_decoder.h"
#include "scooby/graphics/tile_layer.h"

namespace Scooby {
const Common::Array<uint8> DialogueController::kDialogueCountdownStepBytes{
	0x00, 0x0A, 0x00, 0x05, 0x00, 0x02, 0x00, 0x01, 0x00, 0x00};

void DialogueController::drawDialogueText(const DialogueTextSource &source) {
	_scene.fillWindow(decodeTileCell(_state.blankTileCell));

	int16 remainingLength = measureNullTerminatedString(source);
	_state.textDisplayCountdown = remainingLength;
	int sourceIndex = 0;
	int row = 1;
	uint8 windowPositionBits = kInitialWindowRowCount;

	while (remainingLength > kCenteringWidth) {
		int16 distanceFromWidth = 0;
		int searchIndex = kCenteringWidth + 1;
		while (source.readByte(_rom, sourceIndex + --searchIndex) != kSpace &&
			   source.readByte(_rom, sourceIndex + searchIndex + 1) != kHyphen) {
			distanceFromWidth++;
		}

		int16 lineLength = static_cast<int16>(
			-static_cast<int16>(distanceFromWidth - kCenteringWidth));
		remainingLength -= lineLength;
		writeCenteredLine(source, sourceIndex, lineLength, row);
		row++;
		windowPositionBits++;
	}

	if (remainingLength != 0) {
		writeCenteredLine(source, sourceIndex, remainingLength, row);
	}

	_state.windowVerticalPositionBits = windowPositionBits;
	_scene.setWindowVerticalPosition(windowPositionBits);

	_state.textDisplayCountdown <<= 4;
}

int16 DialogueController::drawTimedInteractionText(const DialogueTextSource &source, int16 row,
												   int16 horizontalOffset) {
	uint16 destinationAddress = static_cast<uint16>(
		kInteractionFirstTextCellAddress + (row << 7) + (horizontalOffset << 1));
	int16 remainingLength = measureNullTerminatedString(source);
	int sourceIndex = 0;
	int16 lineCount = 1;

	while (remainingLength > kInteractionLineWidth) {
		int16 distanceFromWidth = 0;
		int searchIndex = kInteractionLineWidth + 1;
		while (source.readByte(_rom, sourceIndex + --searchIndex) != kSpace &&
			   source.readByte(_rom, sourceIndex + searchIndex + 1) != kHyphen) {
			distanceFromWidth++;
		}

		int16 lineLength = static_cast<int16>(
			-static_cast<int16>(distanceFromWidth - kInteractionLineWidth));
		remainingLength -= lineLength;
		writeInteractionLine(source, sourceIndex, lineLength, destinationAddress);
		destinationAddress += kInterfaceRowByteStride;
		lineCount++;
	}

	if (remainingLength != 0) {
		writeInteractionLine(source, sourceIndex, remainingLength, destinationAddress);
	}

	_state.textDisplayCountdown = static_cast<int16>(static_cast<uint16>(lineCount) * 300);
	return lineCount;
}

void DialogueController::writeInteractionLine(const DialogueTextSource &source, int &sourceIndex,
											  int16 lineLength, uint16 destinationAddress) {
	int16 characterCounter = static_cast<int16>(lineLength - 1);
	do {
		uint16 packedCell = static_cast<uint16>(_state.interfaceTileAttributes +
												source.readByte(_rom, sourceIndex++));
		uint16 cellOffset = static_cast<uint16>(
			static_cast<uint16>(destinationAddress - kInterfaceNameTableAddress) /
			static_cast<int>(sizeof(uint16)));
		_scene.fillLayerRows(decodeTileCell(packedCell),
							 TileLayer::Interface,
							 cellOffset % kInterfacePlaneColumnCount, cellOffset / kInterfacePlaneColumnCount,
							 1, 1);
		destinationAddress += sizeof(uint16);
		characterCounter--;
	} while (characterCounter != -1);
}

void DialogueController::writeCenteredLine(const DialogueTextSource &source, int &sourceIndex,
										   int16 lineLength, int row) {
	uint16 destinationAddress = static_cast<uint16>(
		kFirstTextCellAddress + (row - 1) * kWindowRowByteStride + kCenteringWidth - (lineLength & 0xFFFE));
	int16 characterCounter = static_cast<int16>(lineLength - 1);
	do {
		uint16 packedCell = static_cast<uint16>(_state.interfaceTileAttributes +
												source.readByte(_rom, sourceIndex++));
		uint16 cellOffset = static_cast<uint16>(
			static_cast<uint16>(destinationAddress - kWindowNameTableAddress) /
			static_cast<int>(sizeof(uint16)));
		_scene.setWindowCell(decodeTileCell(packedCell), cellOffset % 32,
							 cellOffset / 32);
		destinationAddress += sizeof(uint16);
		characterCounter--;
	} while (characterCounter != -1);
}

int16 DialogueController::measureNullTerminatedString(const DialogueTextSource &source) {
	int16 length = 0;
	int sourceIndex = 0;

	while (source.readByte(_rom, sourceIndex++) != 0) {
		length++;
	}

	return length;
}

void DialogueController::clearDialogueText() {
	drawDialogueText(DialogueTextSource(Common::String()));
}

Optional<SessionExit> DialogueController::presentDialogueAndWait(
	const DialogueTextSource &source) {
	uint8 dialogueDisplayFlag = static_cast<uint8>(_state.displayFlags & kDisplayInteractionCursorMask);

	clearFlag(_state.displayFlags, kDisplayInteractionCursorMask);
	drawDialogueText(source);
	Optional<SessionExit> requestedExit = waitForDialogueDismissal();
	if (requestedExit.hasValue()) {
		return requestedExit;
	}

	clearDialogueText();

	_scene.setWindowVerticalPosition(kInitialWindowRowCount);
	_state.windowVerticalPositionBits = kInitialWindowRowCount;

	_state.displayFlags |= dialogueDisplayFlag;

	setFlag(_state.interactionFlags, kInteractionRefreshMask);
	return Optional<SessionExit>();
}

Optional<SessionExit> DialogueController::waitForDialogueDismissal() {
	_state.textDisplayCountdown = static_cast<int16>(
		static_cast<uint16>(_state.textDisplayCountdown) >> 1);

	while (true) {
		while (_state.isButtonDown(ControllerButtons::A)) {
			if (!waitForRoomRetrace()) {
				return Optional<SessionExit>(SessionExit::HostClosed);
			}
		}

		if (!_state.isButtonDown(ControllerButtons::B)) {
			break;
		}

		if (!waitForRoomRetrace()) {
			return Optional<SessionExit>(SessionExit::HostClosed);
		}
	}

	while (true) {
		_actorAnimator.updateActorAnimationFrames();
		Optional<SessionExit> automaticInteractionExit = _interactions.processAutomaticInteractions();
		if (automaticInteractionExit.hasValue()) {
			return automaticInteractionExit;
		}

		if (flagIsSet(_state.roomScriptFlags, kRoomScriptSkippableMask) && flagIsSet(_state.roomScriptFlags, kRoomScriptStartPressedMask)) {
			return Optional<SessionExit>();
		}

		if (flagIsSet(_state.interactionFlags, kInteractionTalkingAnimationMask) &&
			flagIsSet(_state.actorAnimationHoldFlags, kActorZeroHoldMask)) {
			_interactions.chooseRandomShaggyInteractionAnimation();
		}

		if (!waitForRoomRetrace()) {
			return Optional<SessionExit>(SessionExit::HostClosed);
		}

		int16 timingOffset = _state.dialogueTimingTableOffset;
		uint16 countdownStep = static_cast<uint16>(
			(kDialogueCountdownStepBytes[static_cast<size_t>(timingOffset)] << 8) |
			kDialogueCountdownStepBytes[static_cast<size_t>(timingOffset + 1)]);
		uint16 countdown = static_cast<uint16>(_state.textDisplayCountdown);
		_state.textDisplayCountdown = static_cast<int16>(countdown - countdownStep);
		if (countdown < countdownStep) {
			return Optional<SessionExit>();
		}

		if (_state.isButtonDown(ControllerButtons::A)) {
			while (_state.isButtonDown(ControllerButtons::A)) {
				if (!waitForRoomRetrace()) {
					return Optional<SessionExit>(SessionExit::HostClosed);
				}
			}

			return Optional<SessionExit>();
		}

		if (!_state.isButtonDown(ControllerButtons::B)) {
			continue;
		}

		while (_state.isButtonDown(ControllerButtons::B)) {
			if (!waitForRoomRetrace()) {
				return Optional<SessionExit>(SessionExit::HostClosed);
			}
		}

		return Optional<SessionExit>();
	}
}

bool DialogueController::waitForRoomRetrace() {
	_roomVBlank.handleRoomVBlank();
	return _presenter.waitForVerticalBlank();
}
} // namespace Scooby
