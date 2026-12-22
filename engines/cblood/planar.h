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
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 *
 */

#ifndef CBLOOD_PLANAR_H
#define CBLOOD_PLANAR_H

#include "common/endian.h"

namespace CBlood {
namespace Planar {

enum Palette {
	kTitle,
	kCreature,
	kCockpit,
	kPaletteCount
};

enum {
	kWidth = 320,
	kHeight = 200,
	kPixelsPerGroup = 16,
	kGroupBytes = 8,
	kMaskedPitch = 3 * kGroupBytes,
	kGroupsPerRow = kWidth / kPixelsPerGroup,
	kPitch = kGroupsPerRow * kGroupBytes,
	kScreenBytes = kPitch * kHeight,
	kWindowRow = 15,
	kWindowTop = kWindowRow * kPitch,
	kBackupBytes = 135 * kPitch,
	kStripRows = 5,
	kStripBytes = kStripRows * kGroupBytes
};

static const int kHandMaxX = kWidth - 2 * kPixelsPerGroup;

inline void mergeRows(byte *screen, byte *saved, const byte *source, int destination, int rows, int shift) {
	for (int row = 0; row < rows; ++row, destination += kPitch) {
		if (saved)
			memcpy(saved + row * kMaskedPitch, screen + destination, kMaskedPitch);

		const byte *src = source + row * 16;
		const uint32 mask = READ_BE_UINT32(src);
		const uint16 masks[3] = {
				(uint16)((mask >> shift) >> 16), (uint16)(mask >> shift), (uint16)(mask << (16 - shift))};
		for (int group = 0; group < 3; ++group) {
			byte *dst = screen + destination + group * kGroupBytes;
			WRITE_BE_UINT16(dst + 6, READ_BE_UINT16(dst + 6) | masks[group]);

			for (int plane = 0; plane < 3; ++plane) {
				const uint32 bits = READ_BE_UINT32(src + 4 + plane * 4);
				const uint16 color = group == 0 ? (uint16)((bits >> shift) >> 16)
						: group == 1 ? (uint16)(bits >> shift)
						: (uint16)(bits << (16 - shift));
				byte *word = dst + plane * 2;
				WRITE_BE_UINT16(word, (READ_BE_UINT16(word) & ~masks[group]) | color);
			}
		}
	}
}

inline bool stripFits(uint destination, uint columns) {
	return columns <= kGroupsPerRow &&
			destination <= kScreenBytes - (kStripRows - 1) * kPitch - columns * kGroupBytes;
}

inline bool drawStrip(byte *screen, uint destination, uint columns, const byte *pattern) {
	if (!stripFits(destination, columns))
		return false;

	for (uint row = 0; row < kStripRows; ++row)
		for (uint column = 0; column < columns; ++column)
			memcpy(screen + destination + row * kPitch + column * kGroupBytes,
					pattern + row * kGroupBytes, kGroupBytes);

	return true;
}

template<class Host, class Resources, class Publish>
bool drawStrips(Host &host, Resources &resources, byte *screen, uint32 table, bool animate, Publish publish) {
	const uint placements = resources.stripCount(table);
	byte pattern[kStripBytes];

	if (!animate)
		resources.readStripPattern(Resources::kFinalStrip, pattern);

	for (uint i = 0; i < placements && !host.shouldQuit(); ++i) {
		uint offset, columns;
		resources.readStrip(table, i, offset, columns);
		if (!stripFits(offset, columns))
			return false;

		if (!animate) {
			drawStrip(screen, offset, columns, pattern);
			continue;
		}

		host.waitForDraw();
		for (uint frame = 0; frame < Resources::kStripFrames && !host.shouldQuit(); ++frame) {
			publish(offset, columns, frame % Resources::kFinalStrip);
			host.waitForDraw();
		}

		if (!host.shouldQuit())
			publish(offset, columns, Resources::kFinalStrip);
	}

	return true;
}

} // namespace Planar

} // namespace CBlood

#endif
