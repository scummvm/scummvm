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

#ifndef CBLOOD_GALAXY_MAP_H
#define CBLOOD_GALAXY_MAP_H

#include "cblood/input.h"
#include "cblood/planar.h"
#include "common/endian.h"

namespace CBlood {

struct GalaxyMap {
	enum {
		kWidth = 256,
		kHeight = 128,
		kLastRow = kHeight - 1,
		kLeft = 30,
		kBottom = 54,
		kImageOffset = 0x22,
		kImageBytes = kHeight * Planar::kPitch,
		kImageTop = 18 * Planar::kPitch,
		kLeftGroup = 2,
		kChartTop = kImageTop + kLeftGroup * Planar::kGroupBytes
	};

	enum Axis {
		kNoReadout,
		kPreview,
		kXAxis,
		kYAxis
	};

	struct Selection {
		Axis axis;
		uint16 x, y;
	};

	uint16 mask = 0, column = 0, row = 0;

	static Selection keyboard(uint16 selected, uint action, uint16 tremor) {
		uint16 x = (byte)selected, y = (byte)(selected >> 8);

		if (tremor)
			return {kNoReadout, x, y};

		switch (action) {
		case kMapUp:
			return {kYAxis, x, (uint16)((y + 1) & kLastRow)};
		case kMapDown:
			return {kYAxis, x, (uint16)((y - 1) & kLastRow)};
		case kMapLeft:
			return {kXAxis, (uint16)((x - 1) & (kWidth - 1)), y};
		case kMapRight:
			return {kXAxis, (uint16)((x + 1) & (kWidth - 1)), y};
		default:
			return {kNoReadout, x, y};
		}
	}

	static uint16 selected(uint16 previous, const Selection &change) {
		if (change.axis == kXAxis)
			return (previous & 0xff00) | (byte)change.x;

		if (change.axis == kYAxis)
			return (previous & 0xff) | ((uint16)(byte)change.y << 8);

		return previous;
	}

	static Selection pointer(uint16 selected, uint16 handX, uint16 dispatchY, byte held) {
		uint16 x = handX - kLeft;

		if ((int16)x < 0)
			x = 0;

		if (x >= kWidth)
			x = kWidth - 1;

		uint16 y = dispatchY - kBottom;

		if ((int16)y < 0)
			return {kNoReadout, x, y};

		if (held & kHandLeft) {
			byte dx = (byte)selected - (byte)x;
			byte dy = (byte)(selected >> 8) - (byte)y;

			if (dx & 128)
				dx = (byte)(-dx);

			if (dy & 128)
				dy = (byte)(-dy);

			if (dx < dy)
				return {kXAxis, x, (uint16)((y & 0xff00) | (byte)(selected >> 8))};

			if (dx > dy)
				return {kYAxis, (byte)selected, y};
		}

		return {kPreview, x, y};
	}

	static void paint(byte *dest, uint16 bits) {
		for (uint plane = 0; plane < 3; ++plane)
			WRITE_BE_UINT16(dest + plane * 2, READ_BE_UINT16(dest + plane * 2) & ~bits);

		WRITE_BE_UINT16(dest + 6, READ_BE_UINT16(dest + 6) | bits);
	}

	static uint16 markerMask(uint mapRow, uint group, bool protectPanels) {
		if (!protectPanels || mapRow < 3 || mapRow > 18)
			return 0xffff;

		if (group == 0)
			return 0xf000;

		if (group == 5)
			return 0x01ff;

		if (group == 14)
			return 0xfff0;

		return group > 5 && group < 14 ? 0xffff : 0;
	}

	static void restoreGroup(byte *dest, const byte *source, uint16 bits) {
		if (bits == 0xffff) {
			memcpy(dest, source, Planar::kGroupBytes);
		} else if (bits) {
			for (int i = 0; i < Planar::kGroupBytes; i += 2)
				WRITE_BE_UINT16(
						dest + i, (READ_BE_UINT16(dest + i) & ~bits) | (READ_BE_UINT16(source + i) & bits));
		}
	}

	void vertical(byte *screen, const byte *backing, byte x, bool protectPanels = false) {
		const uint oldGroup = kLeftGroup + column / Planar::kGroupBytes;

		for (uint y = 0; y < kLastRow; ++y) {
			const uint offset = kLeftGroup * Planar::kGroupBytes + column + y * Planar::kPitch;
			restoreGroup(screen + kImageTop + offset, backing + offset, markerMask(y, oldGroup, protectPanels));
		}

		paint(screen + kChartTop + column + row, markerMask(row / Planar::kPitch, oldGroup, protectPanels));
		column = (x & 0xf0) >> 1;
		mask = 0x8000 >> (x & 15);

		const uint group = kLeftGroup + column / Planar::kGroupBytes;

		for (uint y = 0; y < kLastRow; ++y)
			paint(screen + kChartTop + column + y * Planar::kPitch, mask & markerMask(y, group, protectPanels));
	}

	void horizontal(byte *screen, const byte *backing, byte y, bool protectPanels = false) {
		if (y > kLastRow)
			return;

		const uint oldRow = row / Planar::kPitch;

		for (uint group = 0; group < Planar::kGroupsPerRow; ++group) {
			const uint offset = row + group * Planar::kGroupBytes;
			restoreGroup(screen + kImageTop + offset, backing + offset, markerMask(oldRow, group, protectPanels));
		}

		paint(screen + kChartTop + row + column,
				mask & markerMask(oldRow, kLeftGroup + column / Planar::kGroupBytes, protectPanels));
		row = (kLastRow - y) * Planar::kPitch;

		for (uint group = 0; group < Planar::kGroupsPerRow; ++group)
			paint(screen + kImageTop + row + group * Planar::kGroupBytes,
					markerMask(row / Planar::kPitch, group, protectPanels));
	}
};

} // namespace CBlood

#endif
