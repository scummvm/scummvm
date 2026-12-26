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

#include "common/scummsys.h"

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

void mergeRows(byte *screen, byte *saved, const byte *source, int destination, int rows, int shift);

inline bool stripFits(uint destination, uint columns) {
	return columns <= kGroupsPerRow &&
			destination <= kScreenBytes - (kStripRows - 1) * kPitch - columns * kGroupBytes;
}

bool drawStrip(byte *screen, uint destination, uint columns, const byte *pattern);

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
