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

void RoomScriptAction05Or0CExecutor::executeRoomScriptAction05Or0C() {
	// Ghidra 0x000045A4-0x000045B1: preserve the progress-bit-one early-return branch.
	if ((_state.progressStateBytes[0] & 0x02) != 0) {
		return;
	}

	// Ghidra 0x000045B2-0x000045C3: set progress bit one, then preserve Action0C's direct branch to the
	// separate Action1D owner instead of showing the Action05 scared close-up.
	_state.progressStateBytes[0] |= 0x02;
	if (_rom.readUInt16(_state.roomScriptCurrentOffset + static_cast<int>(sizeof(uint16))) ==
		kShortcutAction) {
		_roomInterfaceTransitions.executeRoomScriptAction1D();
		return;
	}

	// Ghidra 0x000045C4-0x000045D1: managed locals replace the saved register set; retain the full-byte
	// actor-upload wait rather than narrowing it to an authored actor mask.
	while (_state.actorTileUploadPendingFlags != 0) {
		if (!_waitForRoomVerticalBlank()) {
			return;
		}
	}

	// Ghidra 0x000045D2-0x000045E7: close the room-update gate, wait one retrace, and replace the original
	// 128 hardware writes wrapping across 64-word CRAM with their logical all-colors-black result.
	_state.displayFlags &= static_cast<uint8>(~kRoomUpdateEnabledMask);
	if (!_waitForRoomVerticalBlank()) {
		return;
	}

	_scene.replacePaletteRange(makeSpan(kBlankPalette), 0);
	int16 savedCameraX = _state.cameraX;
	int16 savedCameraY = _state.cameraY;

	// Ghidra 0x000045E8-0x0000461D: the original reads back the pattern memory the close-up overwrites. The
	// room's layers, scroll offsets and sprite visibility are also saved, because the close-up replaces the
	// logical layers that the original drew straight into VRAM. Everything is put back after the loop below.
	Common::Array<uint8> savedPatternBytes = _scene.readPackedPatternBytes(0, kPatternByteCount);
	TileScene::LayerState savedLayers = _scene.captureLayers();
	bool savedSpritesVisible = _scene.areSpritesVisible();
	_scene.setSpritesVisible(false);
	bool hostClosed = false;
	{
		// Ghidra 0x0000461E-0x0000462D: overwrite exactly 15,422 packed bytes. The absent final two bytes of
		// tile 0x1E1 retain their prior pixels even though the authored maps stop at tile 0x1E0.
		_scene.overwritePackedPatternBytes(_rom.readBytes(kPatternBytesOffset, kPatternByteCount), 0);

		// Ghidra 0x0000462E-0x00004651: save and zero both cameras; new complete layer arrays replace the two
		// hardware plane clears.
		_state.cameraX = 0;
		_state.cameraY = 0;
		Common::Array<uint8> foregroundPlane(static_cast<size_t>(kPlaneColumns) *
											 static_cast<size_t>(kPlaneRows) * sizeof(uint16));
		Common::Array<uint8> backgroundPlane(foregroundPlane.size());

		// Ghidra 0x00004652-0x0000468D: copy the 64x19 foreground map into rows 1-19. For each of 19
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

		// Ghidra 0x0000468E-0x000046B7: stage all 64 authored colors. Sprites stay hidden for the whole
		// close-up, which replaces the original zeroed first sprite-table entry.
		Common::Array<PaletteColor> animatedPalette =
			readPalette(_rom, kPaletteOffset, kPaletteColorCount);

		// Ghidra 0x000046B8-0x00004715: retain both independent active-low button exits, all 201 DBF
		// iterations, the every-fourth-iteration camera bit toggle, every retrace, and each 8-word rotate.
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

		// Ghidra 0x00004716-0x0000471F: blank the temporary palette before room restoration.
		if (!hostClosed) {
			_scene.replacePaletteRange(makeSpan(kBlankPalette), 0);
		}
	}

	// Ghidra 0x00004720-0x0000472F: restore camera Y then X while native interrupts are masked.
	_state.cameraY = savedCameraY;
	_state.cameraX = savedCameraX;

	// Ghidra 0x00004730-0x0000475B: write the saved patterns back, and put back the room's layers, scroll
	// offsets and sprite visibility. This also happens when the host closes mid-animation.
	_scene.overwritePackedPatternBytes(makeSpan(savedPatternBytes), 0);
	_scene.restoreLayers(savedLayers);
	_scene.setSpritesVisible(savedSpritesVisible);
	if (hostClosed) {
		return;
	}

	// Ghidra 0x00004730-0x0000475B: retain the explicit viewport redraw before native register return.
	_tileStreamer.drawRoomViewport();

	// Ghidra 0x0000475C-0x0000476B: preserve both consecutive writes that reopen room updates.
	_state.displayFlags |= kRoomUpdateEnabledMask;
	_state.displayFlags |= kRoomUpdateEnabledMask;

	// Ghidra 0x0000476C-0x0000477B: update actor animation, request interaction refresh through bit one, and
	// call its separate canonical function boundary.
	_actorAnimator.updateActorAnimationFrames();
	_state.interactionFlags |= kInteractionRefreshMask;
	_interactions.refreshInteractionDisplay();

	// Ghidra 0x0000477C-0x00004781: D0=5 gives the original WaitForFrames six retraces.
	if (!waitForFrames(5)) {
		return;
	}

	// Ghidra 0x00004782-0x000047A5: close room updates for one final retrace, republish all 64 room palette
	// colors, and reopen the gate.
	_state.displayFlags &= static_cast<uint8>(~kRoomUpdateEnabledMask);
	if (!_waitForRoomVerticalBlank()) {
		return;
	}

	_scene.replacePaletteRange(makeSpan(_state.targetPalette), 0);
	_state.displayFlags |= kRoomUpdateEnabledMask;

	// Ghidra 0x000047A6-0x000047AB: both completed branches converge on the separate Action1D owner.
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
