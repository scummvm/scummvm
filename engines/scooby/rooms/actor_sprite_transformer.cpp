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

#include "scooby/rooms/actor_sprite_transformer.h"

#include "common/array.h"
#include "common/endian.h"

namespace Scooby {
ActorSpriteTransformer::ActorSpriteTransformer(const ScoobyDooRom &rom)
	: _scaleSelectionMasks(
		  toArray(rom.readBytes(kScaleMaskTableOffset, kScaleMaskRecordCount * kScaleMaskRecordSize))) {
}

Common::Array<uint8> ActorSpriteTransformer::expandCompactSprite48UsingPrimaryLayout(
	const Common::Array<uint8> &decodedPixels, int sourceOffset) const {
	Common::Array<uint8> output(static_cast<size_t>(kOutputBytes48), 0);
	for (int sourceRow = 0; sourceRow < kSourceHeight48; ++sourceRow) {
		for (int longword = 0; longword < kOutputLongwordsPerRow48; ++longword) {
			int sourceLongwordOffset = sourceOffset + (sourceRow * kOutputLongwordsPerRow48 + longword) * 8;
			uint16 packedHighWord = 0;
			uint16 packedLowWord = 0;
			for (int pixel = 0; pixel < 4; ++pixel) {
				packedHighWord <<= 4;
				packedHighWord |= decodedPixels[static_cast<size_t>(sourceLongwordOffset + pixel)];
				packedLowWord <<= 4;
				packedLowWord |= decodedPixels[static_cast<size_t>(sourceLongwordOffset + 4 + pixel)];
			}

			int destinationOffset = sourceRow < 32
										? sourceRow * 4 + longword * 0x80
									: sourceRow < 64
										? 0x300 + (sourceRow - 32) * 4 + longword * 0x80
										: 0x600 + (sourceRow - 64) * 4 + longword * 0x40;
			WRITE_BE_UINT16(&output[destinationOffset], packedHighWord);
			WRITE_BE_UINT16(&output[destinationOffset + 2], packedLowWord);
		}
	}

	return output;
}

Common::Array<uint8> ActorSpriteTransformer::expandCompactSprite80UsingSecondaryLayout(
	const Common::Array<uint8> &decodedPixels, int sourceOffset) const {
	Common::Array<uint8> output(static_cast<size_t>(kOutputBytes80), 0);
	for (int sourceRow = 0; sourceRow < kSourceHeight80; ++sourceRow) {
		for (int longword = 0; longword < kOutputLongwordsPerRow80; ++longword) {
			int sourceLongwordOffset = sourceOffset + (sourceRow * kOutputLongwordsPerRow80 + longword) * 8;
			uint16 packedHighWord = 0;
			uint16 packedLowWord = 0;
			for (int pixel = 0; pixel < 4; ++pixel) {
				packedHighWord <<= 4;
				packedHighWord |= decodedPixels[static_cast<size_t>(sourceLongwordOffset + pixel)];
				packedLowWord <<= 4;
				packedLowWord |= decodedPixels[static_cast<size_t>(sourceLongwordOffset + 4 + pixel)];
			}

			int destinationOffset =
				sourceRow < 32
					? sourceRow * 4 + longword * 0x80
					: 0x500 + (sourceRow - 32) * 4 + longword * 0x40;
			WRITE_BE_UINT16(&output[destinationOffset], packedHighWord);
			WRITE_BE_UINT16(&output[destinationOffset + 2], packedLowWord);
		}
	}

	return output;
}

Common::Array<uint8> ActorSpriteTransformer::scaleCompactSprite48(
	const Common::Array<uint8> &decodedPixels,
	int sourceOffset,
	uint16 horizontalScale,
	uint16 verticalScale) const {
	Common::Array<uint8> output(static_cast<size_t>(kOutputBytes48), 0);
	Common::Array<uint8> selectedPixels(kSourceWidth48);
	int destinationRow = 0;
	for (int sourceRow = 0; sourceRow < kSourceHeight48; ++sourceRow) {
		if (!maskSelects(verticalScale, sourceRow)) {
			continue;
		}

		int selectedPixelCount = 0;
		int sourceRowOffset = sourceOffset + sourceRow * kSourceWidth48;
		for (int sourceColumn = 0; sourceColumn < kSourceWidth48; ++sourceColumn) {
			if (maskSelects(horizontalScale, sourceColumn)) {
				selectedPixels[static_cast<size_t>(selectedPixelCount++)] =
					decodedPixels[static_cast<size_t>(sourceRowOffset + sourceColumn)];
			}
		}

		for (int longword = 0; longword < kOutputLongwordsPerRow48; ++longword) {
			uint32 packedPixels = 0;
			int firstPixel = longword * 8;
			for (int pixel = 0; pixel < 8; ++pixel) {
				packedPixels <<= 4;
				int selectedPixel = firstPixel + pixel;
				if (selectedPixel < selectedPixelCount) {
					packedPixels |= selectedPixels[static_cast<size_t>(selectedPixel)];
				}
			}

			int destinationOffset = destinationRow < 32
										? destinationRow * 4 + longword * 0x80
									: destinationRow < 64
										? 0x300 + (destinationRow - 32) * 4 + longword * 0x80
										: 0x600 + (destinationRow - 64) * 4 + longword * 0x40;
			WRITE_BE_UINT32(&output[destinationOffset], packedPixels);
		}

		++destinationRow;
	}

	return output;
}

Common::Array<uint8> ActorSpriteTransformer::scaleCompactSprite80(
	const Common::Array<uint8> &decodedPixels,
	int sourceOffset,
	uint16 horizontalScale,
	uint16 verticalScale) const {
	Common::Array<uint8> output(static_cast<size_t>(kOutputBytes80), 0);
	Common::Array<uint8> selectedPixels(kSourceWidth80);
	int destinationRow = 0;
	for (int sourceRow = 0; sourceRow < kSourceHeight80; ++sourceRow) {
		if (!maskSelects(verticalScale, sourceRow)) {
			continue;
		}

		int selectedPixelCount = 0;
		int sourceRowOffset = sourceOffset + sourceRow * kSourceWidth80;
		for (int sourceColumn = 0; sourceColumn < kSourceWidth80; ++sourceColumn) {
			if (maskSelects(horizontalScale, sourceColumn)) {
				selectedPixels[static_cast<size_t>(selectedPixelCount++)] =
					decodedPixels[static_cast<size_t>(sourceRowOffset + sourceColumn)];
			}
		}

		for (int longword = 0; longword < kOutputLongwordsPerRow80; ++longword) {
			uint32 packedPixels = 0;
			int firstPixel = longword * 8;
			for (int pixel = 0; pixel < 8; ++pixel) {
				packedPixels <<= 4;
				int selectedPixel = firstPixel + pixel;
				if (selectedPixel < selectedPixelCount) {
					packedPixels |= selectedPixels[static_cast<size_t>(selectedPixel)];
				}
			}

			int destinationOffset =
				destinationRow < 32
					? destinationRow * 4 + longword * 0x80
					: 0x500 + (destinationRow - 32) * 4 + longword * 0x40;
			WRITE_BE_UINT32(&output[destinationOffset], packedPixels);
		}

		++destinationRow;
	}

	return output;
}

bool ActorSpriteTransformer::maskSelects(uint16 scale, int sourceIndex) const {
	int maskOffset = scale * kScaleMaskRecordSize + sourceIndex / 8;
	return (_scaleSelectionMasks[static_cast<size_t>(maskOffset)] & (0x80 >> sourceIndex % 8)) != 0;
}
} // namespace Scooby
