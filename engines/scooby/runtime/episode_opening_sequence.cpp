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

#include "scooby/runtime/episode_opening_sequence.h"

#include "common/algorithm.h"
#include "common/scummsys.h"

#include "common/array.h"

#include "scooby/compression/ring_lz_decoder.h"
#include "scooby/graphics/genesis_asset_decoder.h"
#include "scooby/sound/gems_audio.h"
#include "scooby/types.h"

namespace Scooby {

const Common::Array<int8> EpisodeOpeningSequence::kScrollDelays{0};
const Common::Array<int16> EpisodeOpeningSequence::kVerticalPhases{0, 1, 1, 1, 2, 2, 2, 1, 1, 1, 0};

bool EpisodeOpeningSequence::runEpisodeOpeningSequence() {
	int episodeAssetRecord = kEpisodeAssetTableOffset + _state.episodeIndex * kEpisodeAssetRecordSize;

	_scene.loadTiles(makeSpan(
		decompressRingLz(
			_rom, static_cast<int>(_rom.readUInt32(episodeAssetRecord)))));
	Common::Array<uint8> backgroundCells = decompressRingLz(
		_rom, static_cast<int>(_rom.readUInt32(episodeAssetRecord + kBackgroundAssetField)));
	Common::Array<uint8> foregroundCells = decompressRingLz(
		_rom, static_cast<int>(_rom.readUInt32(episodeAssetRecord + kForegroundAssetField)));
	_scene.replaceCompleteLayers(makeSpan(backgroundCells), makeSpan(foregroundCells),
								 kLayerColumns,
								 kLayerRows);

	int spriteOffsetTable =
		kOpeningSpriteDescriptorOffset + _rom.readUInt16(
											 kOpeningSpriteDescriptorOffset + kSpriteDescriptorOffsetTableField);
	for (int streamIndex = 0; streamIndex < kOpeningSpriteStreamCount; streamIndex++) {
		int descriptorOffset =
			kOpeningSpriteDescriptorOffset + _rom.readUInt16(
												 spriteOffsetTable + streamIndex * static_cast<int>(sizeof(uint16)));
		int streamOffset =
			kOpeningSpriteDescriptorOffset + static_cast<int>(_rom.readUInt32(
												 descriptorOffset + kSpriteDescriptorDataField));
		Common::Array<uint8> streamTiles = _rom.decompressByteRle(streamOffset);
		_scene.loadTilesAt(makeSpan(streamTiles),
						   kSpriteTileBankStart + streamIndex * kAnimationTileBankStride);
	}

	writeEpisodeOpeningSpriteTable();
	Common::fill(_sequenceState.foregroundLineHorizontalOffsets.begin(),
				 _sequenceState.foregroundLineHorizontalOffsets.end(), 0);
	Common::fill(_sequenceState.backgroundLineHorizontalOffsets.begin(),
				 _sequenceState.backgroundLineHorizontalOffsets.end(), 0);
	_scene.setVerticalOffsets(0, 0);

	_sequenceState.scrollBandBase = 0;
	_sequenceState.scrollAccumulators[1] = 0;
	_sequenceState.scrollAccumulators[3] = 0;
	_sequenceState.scrollAccumulators[5] = 0;
	_sequenceState.scrollAccumulators[7] &= 0xFFFF;
	_sequenceState.spriteYBase = 0x9F;
	_sequenceState.horizontalOffset = -0x9E;
	_sequenceState.animationCountdown = 1;
	_sequenceState.animationTileOffset = 0;
	_sequenceState.leadingSpriteXOffset = 0;
	_sequenceState.verticalPhase = 0;
	updateEpisodeOpeningScene();

	Common::Array<PaletteColor> openingPalette = readPalette(
		_rom, static_cast<int>(_rom.readUInt32(episodeAssetRecord + kOpeningPaletteField)));
	Common::copy(openingPalette.begin(), openingPalette.end(), _state.targetPalette.begin());
	Common::Array<PaletteColor> sharedOverlay =
		readPalette(_rom, kDefaultSharedPaletteOffset,
					kSharedPaletteOverlayCount);
	Common::copy(sharedOverlay.begin(), sharedOverlay.end(), _state.targetPalette.begin() + 1);
	if (_state.episodeIndex == 0) {
		_state.targetPalette[0] = PaletteColor();
	}

	updateEpisodeOpeningScene();
	writeEpisodeOpeningSpriteTable();
	gemsStartSong(0x7C);
	gemsStartSong(0x1E);
	if (!_presenter.fadePaletteIn(makeSpan(_state.targetPalette), &_invokeOpeningVBlankFunctor)) {
		return false;
	}

	_state.scrollAnimationPhaseOffset = 0;
	_state.scrollAnimationDelayCursor = 0;
	_state.scrollAnimationDelay = 0;
	while (true) {
		if (!waitForOpeningVerticalBlank()) {
			return false;
		}

		advanceVerticalPhase();

		updateEpisodeOpeningScene();
		writeEpisodeOpeningSpriteTable();
		_sequenceState.animationCountdown--;
		if (_sequenceState.animationCountdown < 0) {
			_sequenceState.animationTileOffset ^= kAnimationTileBankStride;
			_sequenceState.animationCountdown = 1;
			_sequenceState.horizontalOffset++;
		}

		uint8 currentActionInput = static_cast<uint8>(_state.controllerOneInput & 0xF0);
		uint8 previousActionInput = static_cast<uint8>(_state.previousControllerOneInput & 0xF0);
		if ((currentActionInput != 0xF0 && currentActionInput != previousActionInput) ||
			_sequenceState.horizontalOffset == 0x10E) {
			break;
		}
	}

	if (!_presenter.fadePaletteOut(&_invokeOpeningVBlankFunctor)) {
		return false;
	}

	_state.targetPalette[0] = readPalette(_rom, 0x32480, 1)[0];
	return true;
}

void EpisodeOpeningSequence::advanceVerticalPhase() {
	if (_state.scrollAnimationDelay != 0) {
		_state.scrollAnimationDelay--;
		return;
	}

	_sequenceState.verticalPhase =
		kVerticalPhases[static_cast<size_t>(_state.scrollAnimationPhaseOffset / static_cast<int>(sizeof(
																						 int16)))];
	_state.scrollAnimationPhaseOffset += static_cast<int>(sizeof(int16));
	if (_state.scrollAnimationPhaseOffset ==
		static_cast<int>(kVerticalPhases.size()) * static_cast<int>(sizeof(int16))) {
		_state.scrollAnimationPhaseOffset = 0;
	}

	if (_state.scrollAnimationPhaseOffset != 0) {
		return;
	}

	_state.scrollAnimationDelay = kScrollDelays[static_cast<size_t>(_state.scrollAnimationDelayCursor)];
	_state.scrollAnimationDelayCursor++;
	if (_state.scrollAnimationDelayCursor == static_cast<int>(kScrollDelays.size())) {
		_state.scrollAnimationDelayCursor = 0;
	}
}

void EpisodeOpeningSequence::invokeOpeningVBlank() {
	setFlag(_state.displayFlags, kDisplayWaitingForVBlankMask);
	_inputVBlank.handleInputVBlankTail();
}

void EpisodeOpeningSequence::updateEpisodeOpeningScene() {
	_scene.setLineHorizontalOffsets(makeSpan(_sequenceState.foregroundLineHorizontalOffsets),
									makeSpan(_sequenceState.backgroundLineHorizontalOffsets));

	if (_sequenceState.horizontalOffset >= 0) {
		_sequenceState.scrollBandBase = -0x100;
	}

	Common::Array<int32> &scrollAccumulators = _sequenceState.scrollAccumulators;
	Span<int16> foreground = makeSpan(_sequenceState.foregroundLineHorizontalOffsets);
	Span<int16> background = makeSpan(_sequenceState.backgroundLineHorizontalOffsets);
	if (_state.episodeIndex != 0) {
		scrollAccumulators[7] -= 0x8000;
		scrollAccumulators[0] -= 0xC000;
		scrollAccumulators[1] -= 0x10000;
		scrollAccumulators[2] -= 0x10000;
		scrollAccumulators[3] -= 0x18000;
		scrollAccumulators[4] -= 0x20000;
		scrollAccumulators[5] -= 0x30000;
		scrollAccumulators[6] -= 0x40000;
		fillSpan(background.subspan(0, 104), _sequenceState.scrollBandBase);
		fillSpan(background.subspan(104, 32), static_cast<int16>(scrollAccumulators[7] >> 16));
		fillSpan(background.subspan(136, 25), static_cast<int16>(scrollAccumulators[1] >> 16));
		fillSpan(background.subspan(161, 15), static_cast<int16>(scrollAccumulators[4] >> 16));
		fillSpan(background.subspan(176), static_cast<int16>(scrollAccumulators[5] >> 16));
		fillSpan(foreground.subspan(0, 40), static_cast<int16>(scrollAccumulators[0] >> 16));
		fillSpan(foreground.subspan(40, 16), static_cast<int16>(scrollAccumulators[2] >> 16));
		fillSpan(foreground.subspan(56, 16), static_cast<int16>(scrollAccumulators[3] >> 16));
		fillSpan(foreground.subspan(72), static_cast<int16>(scrollAccumulators[6] >> 16));
		return;
	}

	scrollAccumulators[0] -= 0x8000;
	scrollAccumulators[1] -= 0x10000;
	scrollAccumulators[2] -= 0x20000;
	scrollAccumulators[3] -= 0x40000;
	fillSpan(background.subspan(0, 80), _sequenceState.scrollBandBase);
	fillSpan(background.subspan(80), static_cast<int16>(scrollAccumulators[2] >> 16));
	fillSpan(foreground.subspan(0, 96), static_cast<int16>(scrollAccumulators[0] >> 16));
	fillSpan(foreground.subspan(96, 48), static_cast<int16>(scrollAccumulators[1] >> 16));
	fillSpan(foreground.subspan(144), static_cast<int16>(scrollAccumulators[3] >> 16));
}

bool EpisodeOpeningSequence::waitForOpeningVerticalBlank() {
	invokeOpeningVBlank();
	return _presenter.waitForVerticalBlank();
}

void EpisodeOpeningSequence::writeEpisodeOpeningSpriteTable() {
	Common::Array<SpriteInstance> sprites(kSpriteTableSize);
	Span<SpriteInstance> spriteSpan = makeSpan(sprites);
	writeEpisodeOpeningSpriteGroup(
		spriteSpan.subspan(0, kSpriteGroupSize),
		static_cast<int16>(_sequenceState.leadingSpriteXOffset + 0x7C + _sequenceState.horizontalOffset),
		static_cast<int16>(_sequenceState.verticalPhase + 0x6F + _sequenceState.spriteYBase),
		kSpriteTileBankStart);
	writeEpisodeOpeningSpriteGroup(
		spriteSpan.subspan(static_cast<size_t>(kSpriteGroupSize), kSpriteGroupSize),
		static_cast<int16>(_sequenceState.horizontalOffset + 0x80),
		static_cast<int16>(_sequenceState.spriteYBase + 0x80),
		kSpriteTileBankStart + kAnimationTileBankStride + _sequenceState.animationTileOffset);
	writeEpisodeOpeningSpriteGroup(
		spriteSpan.subspan(static_cast<size_t>(kSpriteGroupSize) * 2, kSpriteGroupSize),
		static_cast<int16>(_sequenceState.horizontalOffset + 0xCA),
		static_cast<int16>(_sequenceState.spriteYBase + 0x79),
		kSpriteTileBankStart + kAnimationTileBankStride * (3 + _sequenceState.verticalPhase));
	_scene.setSpriteVerticalOffset(0);
	_scene.replaceSprites(spriteSpan);
}

void EpisodeOpeningSequence::writeEpisodeOpeningSpriteGroup(Span<SpriteInstance> destination,
															int16 packedX, int16 packedY,
															int tileIndex) {
	for (int index = 0; index < kSpriteGroupSize; index++) {
		int sourceOffset = index * static_cast<int>(sizeof(int16));
		packedY += _rom.readInt16(kSpriteGroupYOffsetTableOffset + sourceOffset);
		uint16 shape = _rom.readUInt16(kSpriteGroupShapeTableOffset + sourceOffset);
		uint16 attributes =
			static_cast<uint16>(tileIndex + _rom.readUInt16(
												kSpriteGroupTileOffsetTableOffset + sourceOffset));
		packedX += _rom.readInt16(kSpriteGroupXOffsetTableOffset + sourceOffset);
		uint16 publishedX = packedX == 0
								? static_cast<uint16>(0xFFFF)
								: static_cast<uint16>(packedX);
		destination[static_cast<size_t>(index)] = SpriteInstance(
			(publishedX & 0x01FF) - kSpriteCoordinateBias,
			(static_cast<uint16>(packedY) & 0x03FF) - kSpriteCoordinateBias, ((shape >> 10) & 0x03) + 1,
			((shape >> 8) & 0x03) + 1, attributes & 0x07FF,
			static_cast<uint8>((attributes >> 13) & 0x03),
			(attributes & 0x0800) != 0, (attributes & 0x1000) != 0, (attributes & 0x8000) != 0);
	}
}
} // namespace Scooby
