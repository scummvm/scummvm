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

#include "cblood/flight_indicators.h"
#include "cblood/planar.h"

namespace CBlood {
namespace FlightIndicators {

static const uint16 kLeftBarMask = 0x3f00;
static const uint16 kRightBarMask = 0x00fc;
static const uint16 kDefenseDots = 0x5555;
static const int kBarHeight = 2;
static const int kLastGroupOffset = kOverlayPitch - kOverlayGroupBytes;
static const int kMaskBytes = 2 * kOverlayGroupBytes;

void clearViewport(byte *screen, byte *overlay) {
	for (int row = 0; row < kViewportRows; ++row)
		memset(screen + kViewportStart + row * Planar::kPitch, 0, kViewportBytes);

	memset(overlay, 0, kViewportRows * kOverlayPitch);
}

bool applyEdgeMask(byte *screen, const byte *descriptor) {
	enum {
		kScreenAddress = 0,
		kKeepMask = 4,
		kPlaneData = 6,
		kLastRow = kPlaneData + Planar::kGroupBytes,
		kPlaneCount = Planar::kGroupBytes / sizeof(uint16)
	};

	const uint32 offset = READ_BE_UINT32(descriptor + kScreenAddress) - Atari::kScreenBase;
	const uint lastRow = READ_BE_UINT16(descriptor + kLastRow);

	if (offset > Planar::kScreenBytes - Planar::kGroupBytes ||
			lastRow > (Planar::kScreenBytes - Planar::kGroupBytes - offset) / Planar::kPitch)
		return false;

	const uint16 mask = READ_BE_UINT16(descriptor + kKeepMask);
	uint16 planes[kPlaneCount];

	for (uint i = 0; i < kPlaneCount; ++i)
		planes[i] = READ_BE_UINT16(descriptor + kPlaneData + i * sizeof(uint16));

	for (uint row = 0; row <= lastRow; ++row) {
		byte *word = screen + offset + row * Planar::kPitch;

		for (uint i = 0; i < kPlaneCount; ++i, word += sizeof(uint16))
			WRITE_BE_UINT16(word, (READ_BE_UINT16(word) & mask) | planes[i]);
	}

	return true;
}

static void addOverlayMask(byte *group, uint16 mask) {
	const uint32 bothPlanes = ((uint32)mask << Planar::kPixelsPerGroup) | mask;
	WRITE_BE_UINT32(group, READ_BE_UINT32(group) | bothPlanes);
}

static const byte *drawMask(byte *overlay, int offset, unsigned shift, const byte *table) {
	const uint32 rows = READ_BE_UINT16(table) + 1u;
	table += sizeof(uint16);

	for (uint32 row = 0; row < rows; ++row) {
		const uint32 bits = READ_BE_UINT16(table);
		table += sizeof(uint16);

		byte *group = overlay + offset + row * kOverlayPitch;
		addOverlayMask(group, (uint16)(bits >> shift));
		addOverlayMask(group + kOverlayGroupBytes, (uint16)(bits << (Planar::kPixelsPerGroup - shift)));
	}

	return table;
}

void blit(byte *screen, byte *overlay) {
	for (int row = 0; row < kViewportRows; ++row) {
		for (int column = 0; column < kViewportGroups; ++column) {
			byte *src = overlay + row * kOverlayPitch + column * kOverlayGroupBytes;
			byte *dst = screen + kViewportStart + row * Planar::kPitch + column * Planar::kGroupBytes;
			WRITE_BE_UINT32(dst, READ_BE_UINT32(src));
			WRITE_BE_UINT32(src, 0);
		}
	}
}

void advance(State &state) {
	state.phase += kPhaseStep;
	state.showDefense = state.warning != 0;

	if (!state.showDefense)
		return;

	const int kAltitudePerSpeed = 8;
	const int kSpeedMargin = 6;
	const int safeSpeed = state.altitude / kAltitudePerSpeed + kSpeedMargin;
	const bool danger = state.altitude > kDangerAltitude || (int16)(safeSpeed - state.speed) < 0;
	const uint16 progress = danger ? state.progress + 1 : state.progress - 1;

	if (progress > kMaxProgress) {
		state.warning = 0;

		if ((int16)progress < 0) {
			state.progress = 0;
			state.showDefense = false;
			return;
		}

		state.damage = kFatalDamage;
		state.syncRequested = true;
	}

	state.progress = progress;
}

static void drawBarSegment(byte *group, uint16 mask) {
	for (int row = 0; row < kBarHeight; ++row)
		addOverlayMask(group + row * kOverlayPitch, mask);
}

static void drawAltitude(byte *overlay, uint16 altitude) {
	const int kScaleTop = 255;
	const int kUnitsPerRow = 2;
	const int16 inverted = (int16)(kScaleTop - altitude);
	const int row = inverted > 0 ? inverted / kUnitsPerRow : 0;
	byte *bar = overlay + kAltitudeBar + (int16)(row * kOverlayPitch);

	drawBarSegment(bar, kLeftBarMask);
	drawBarSegment(bar + kLastGroupOffset, kRightBarMask);
}

static void drawSpeed(byte *overlay, uint16 speed) {
	const uint16 kSpeedLeftMask = SWAP_BYTES_16(kRightBarMask);
	byte *bar = overlay + kSpeedBar;

	for (uint segment = 0; segment < speed; ++segment) {
		const bool rightHalf = (segment % 2 == 0);
		drawBarSegment(bar, rightHalf ? kRightBarMask : kSpeedLeftMask);

		if (rightHalf)
			bar += kOverlayGroupBytes;
	}
}

static void drawDefense(byte *overlay, const byte *masks, const State &state) {
	const int kLineBelowArrows = 2;
	const int fullGroups = state.progress / Planar::kPixelsPerGroup;
	const int partialPixels = state.progress % Planar::kPixelsPerGroup;
	byte *arrows = overlay + state.mouseY * kOverlayPitch;
	byte *line = arrows + kLineBelowArrows * kOverlayPitch;

	for (int group = 0; group < fullGroups; ++group) {
		const int offset = group * kOverlayGroupBytes;
		addOverlayMask(line + offset, kDefenseDots);
		addOverlayMask(line + kLastGroupOffset - offset, kDefenseDots);
	}

	const int offset = fullGroups * kOverlayGroupBytes;
	const int leftShift = Planar::kPixelsPerGroup - partialPixels;
	const int rightShift = leftShift - 1;
	addOverlayMask(line + offset, (uint16)((uint32)kDefenseDots << leftShift));
	addOverlayMask(line + kLastGroupOffset - offset, kDefenseDots >> rightShift);

	const byte *rightArrow = drawMask(arrows, offset, partialPixels, masks);
	drawMask(arrows, kOverlayPitch - kMaskBytes - offset, rightShift, rightArrow);
}

static void drawCursor(byte *overlay, const byte *masks, const State &state) {
	int table = kCursorMask;

	if ((int16)state.phase < 0) {
		const int heading = (int8)state.heading;
		table = heading < 0 ? kLeftMask : kRightMask;

		if (heading >= -kCenterRange && heading <= kCenterRange)
			table = kCenterMask;
	}

	const int kCursorInset = 8;
	const uint16 x = state.mouseX + kCursorInset;
	const int group = x / Planar::kPixelsPerGroup;
	const int offset = state.mouseY * kOverlayPitch + group * kOverlayGroupBytes;
	drawMask(overlay, (int16)offset, x % Planar::kPixelsPerGroup, masks + table);
}

void draw(byte *screen, byte *overlay, const byte *masks, const State &state) {
	drawAltitude(overlay, state.altitude);
	drawSpeed(overlay, state.speed);

	if (state.showDefense)
		drawDefense(overlay, masks, state);

	drawCursor(overlay, masks, state);
	blit(screen, overlay);
}

} // namespace FlightIndicators
} // namespace CBlood
