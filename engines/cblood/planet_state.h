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

#ifndef CBLOOD_PLANET_STATE_H
#define CBLOOD_PLANET_STATE_H

#include "common/endian.h"

namespace CBlood {
namespace Planet {

enum View {
	kInactive,
	kRotating,
	kEmpty,
	kScanning
};

enum Action {
	kNoAction,
	kLaunch,
	kStartScan,
	kEndScan,
	kDestroy
};

namespace Depth {

enum Field {
	kRadius = 0,
	kColorStep = 2,
	kColor = 3,
	kLeft = 4,
	kRight = 6,
	kTop = 8,
	kBottom = 10,
	kCircles = 16,
	kPhaseStep = 18,
	kDepthStep = 22,
	kLastPoint = 26,
	kStateBytes = 28
};

enum Point {
	kPixelMask = 0,
	kPixelOffset = 2,
	kX = 4,
	kY = 6,
	kZ = 8,
	kPointSize = 12
};

enum {
	kCapacity = 256,
	kDepthMask = 0xfff,
	kRecedeStep = 0xff00,
	kViewTop = 18,
	kViewRows = 128
};

} // namespace Depth

enum StateField {
	kMapPosition = 0,
	kGridLevel = 4,
	kTerrainSamples = 6,
	kTerrainFlags = 12,
	kBandShift = 14,
	kScanCountdown = 20,
	kSelection = 24,
	kCoordinates = 26,
	kCurve = 28,
	kRotation = 30,
	kPhaseByte = kRotation + 1,
	kTerrainShift = 32,
	kTerrainWarp = 34,
	kStateBytes = 124
};

enum {
	kDestroyed = 0x80,
	kRotationStep = 2,
	kBandCount = 48,
	kQuadrants = 4,
	kFullRadius = 40,
	kCurveInset = 2,
	kFullSpan = kFullRadius - kCurveInset,
	kInitialCountdown = 7
};

inline void select(byte *state, uint16 coordinates) {
	state[kSelection] &= ~kDestroyed;
	WRITE_BE_UINT16(state + kCoordinates, coordinates);
}

template<class Game>
bool resolve(byte *state, Game &game) {
	select(state, game.currentPlanet);
	if (!game.resolvePlanet())
		return false;

	state[kSelection] |= kDestroyed;
	return true;
}

inline uint pointCount(const byte *curve) {
	return kBandCount * (READ_BE_UINT16(curve) + 1) * kQuadrants;
}

inline void rotate(byte *state) {
	state[kPhaseByte] -= kRotationStep;
}

} // namespace Planet
} // namespace CBlood

#endif
