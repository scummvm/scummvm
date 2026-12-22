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

#ifndef CBLOOD_FLIGHT_INDICATORS_H
#define CBLOOD_FLIGHT_INDICATORS_H

#include "cblood/atari_layout.h"
#include "cblood/planar.h"
#include "common/endian.h"

namespace CBlood {
namespace FlightIndicators {

enum {
	kOverlayGroupBytes = 2 * sizeof(uint16),
	kViewportGroups = 16,
	kOverlayPitch = kViewportGroups * kOverlayGroupBytes,
	kViewportRows = 127,
	kViewportStart = 18 * Planar::kPitch + 2 * Planar::kGroupBytes,
	kViewportBytes = kViewportGroups * Planar::kGroupBytes,
	kAltitudeBar = 8 * kOverlayPitch,
	kSpeedBar = 122 * kOverlayPitch + 2 * kOverlayGroupBytes,
	kMaxProgress = 127,
	kDangerAltitude = 240,
	kFatalDamage = 0x8080,
	kPhaseStep = 0x2000,
	kCursorMask = 0x1a,
	kRightMask = 0x2e,
	kLeftMask = 0x42,
	kCenterMask = 0x56,
	kCenterRange = 9
};

void clearViewport(byte *screen, byte *overlay);

bool applyEdgeMask(byte *screen, const byte *descriptor);

struct State {
	uint16 altitude, speed, heading, mouseX, mouseY;
	uint16 phase, warning, progress, damage;
	bool syncRequested, showDefense;
};

void blit(byte *screen, byte *overlay);

void advance(State &state);

void draw(byte *screen, byte *overlay, const byte *masks, const State &state);

} // namespace FlightIndicators
} // namespace CBlood

#endif
