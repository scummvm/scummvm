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

#include "scooby/rooms/script/action_05_or_0c_executor.h"

#include "common/scummsys.h"

#include "scooby/common/span_utils.h"
#include "scooby/graphics/genesis_asset_decoder.h"

namespace Scooby {

const Common::Array<PaletteColor> RoomScriptAction05Or0CExecutor::kBlankPalette(
	RoomScriptAction05Or0CExecutor::kPaletteColorCount);

void RoomScriptAction05Or0CExecutor::executeRoomScriptAction05Or0CScoobyShaggyScaredCloseUpAnim() {
	// Ghidra 0x000045A4-0x000045B1: preserve the progress-bit-one early-return branch.
	if (flagIsSet(_state.progressStateBytes[0], kProgressInterfaceHiddenMask)) {
		return;
	}

	// set progress bit one, then preserve Action0C's direct branch to the
	// separate Action1D owner instead of showing the Action05 scared close-up.
	setFlag(_state.progressStateBytes[0], kProgressInterfaceHiddenMask);
	if (_rom.readUInt16(_state.roomScriptCurrentOffset + static_cast<int>(sizeof(uint16))) ==
		kShortcutAction) {
		_roomInterfaceTransitions.executeRoomScriptAction1D();
		return;
	}

	while (_state.actorTileUploadPendingFlags != 0) {
		if (!_waitForRoomVerticalBlank()) {
			return;
		}
	}

	clearFlag(_state.displayFlags, kDisplayRoomUpdateEnabledMask);
	if (!_waitForRoomVerticalBlank()) {
		return;
	}

	_scene.replacePaletteRange(makeSpan(kBlankPalette), 0);
	int16 savedCameraX = _state.cameraX;
	int16 savedCameraY = _state.cameraY;

	// the original reads back the pattern memory the close-up overwrites. The
	// room's layers, scroll offsets and sprite visibility are also saved, because the close-up replaces the
	// logical layers that the original drew straight into VRAM. Everything is put back after the loop below.
	Common::Array<uint8> savedPatternBytes = _scene.readPackedPatternBytes(0, kPatternByteCount);
	TileScene::LayerState savedLayers = _scene.captureLayers();
	bool savedSpritesVisible = _scene.areSpritesVisible();
	_scene.setSpritesVisible(false);
	bool hostClosed = false;
	{
		_scene.overwritePackedPatternBytes(_rom.readBytes(kPatternBytesOffset, kPatternByteCount), 0);

		_state.cameraX = 0;
		_state.cameraY = 0;
		Common::Array<uint8> foregroundPlane(static_cast<size_t>(kPlaneColumns) *
											 static_cast<size_t>(kPlaneRows) * sizeof(uint16));
		Common::Array<uint8> backgroundPlane(foregroundPlane.size());

		// copy the 64x19 foreground map into rows 1-19. For each of 19
		// background rows, preserve both original writes by copying its 32-cell source into each half.
		Span<const uint8> foregroundMap = _rom.readBytes(
			kForegroundMapOffset, kPlaneColumns * kForegroundMapRows * static_cast<int>(sizeof(uint16)));
		for (size_t i = 0; i < foregroundMap.size(); ++i) {
			foregroundPlane[static_cast<size_t>(kPlaneRowBytes) + i] = foregroundMap[i];
		}

		Span<const uint8> backgroundHalfMap =
			_rom.readBytes(kBackgroundHalfMapOffset, kBackgroundHalfRowBytes * kBackgroundMapRows);
		for (int row = 0; row < kBackgroundMapRows; row++) {
			Span<const uint8> sourceRow =
				backgroundHalfMap.subspan(static_cast<size_t>(row * kBackgroundHalfRowBytes),
										static_cast<size_t>(kBackgroundHalfRowBytes));
			size_t destinationOffset = static_cast<size_t>((row + 1) * kPlaneRowBytes);
			for (size_t i = 0; i < sourceRow.size(); ++i) {
				backgroundPlane[destinationOffset + i] = sourceRow[i];
				backgroundPlane[destinationOffset + static_cast<size_t>(kBackgroundHalfRowBytes) + i] =
					sourceRow[i];
			}
		}

		// Plane publication preserves the inherited H32 mode; the 64-column backing extent exists for the
		// original 256-pixel camera toggle and does not widen the visible viewport to H40.
		_scene.replaceCompleteLayers(makeSpan(backgroundPlane), makeSpan(foregroundPlane),
									 kPlaneColumns, kPlaneRows);

		Common::Array<PaletteColor> animatedPalette =
			readPalette(_rom, kPaletteOffset, kPaletteColorCount);

		int cameraToggleCounter = 3;
		for (int frameCounter = 0xC8; frameCounter >= 0; frameCounter--) {
			if (_state.isButtonDown(ControllerButtons::A)) {
				break;
			}

			if (_state.isButtonDown(ControllerButtons::B)) {
				break;
			}

			cameraToggleCounter--;
			if (cameraToggleCounter < 0) {
				cameraToggleCounter = 3;
				_state.cameraX ^= 0x0100;
			}

			if (!_waitForRoomVerticalBlank()) {
				hostClosed = true;
				break;
			}

			_scene.replacePaletteRange(makeSpan(animatedPalette), 0);
			PaletteColor firstAnimatedColor = animatedPalette[40];
			for (int color = 40; color < 47; color++) {
				animatedPalette[static_cast<size_t>(color)] =
					animatedPalette[static_cast<size_t>(color + 1)];
			}

			animatedPalette[47] = firstAnimatedColor;
		}

		if (!hostClosed) {
			_scene.replacePaletteRange(makeSpan(kBlankPalette), 0);
		}
	}

	_state.cameraY = savedCameraY;
	_state.cameraX = savedCameraX;

	_scene.overwritePackedPatternBytes(makeSpan(savedPatternBytes), 0);
	_scene.restoreLayers(savedLayers);
	_scene.setSpritesVisible(savedSpritesVisible);
	if (hostClosed) {
		return;
	}

	_tileStreamer.drawRoomViewport();

	setFlag(_state.displayFlags, kDisplayRoomUpdateEnabledMask);
	setFlag(_state.displayFlags, kDisplayRoomUpdateEnabledMask);

	_actorAnimator.updateActorAnimationFrames();
	setFlag(_state.interactionFlags, kInteractionRefreshMask);
	_interactions.refreshInteractionDisplay();

	if (!waitForFrames(5)) {
		return;
	}

	clearFlag(_state.displayFlags, kDisplayRoomUpdateEnabledMask);
	if (!_waitForRoomVerticalBlank()) {
		return;
	}

	_scene.replacePaletteRange(makeSpan(_state.targetPalette), 0);
	setFlag(_state.displayFlags, kDisplayRoomUpdateEnabledMask);

	_roomInterfaceTransitions.executeRoomScriptAction1D();
}

bool RoomScriptAction05Or0CExecutor::waitForFrames(int frameCounter) {
	for (int frame = 0; frame <= frameCounter; frame++) {
		if (!_waitForRoomVerticalBlank()) {
			return false;
		}
	}

	return true;
}
} // namespace Scooby
