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

#ifndef CBLOOD_INPUT_H
#define CBLOOD_INPUT_H

namespace CBlood {

enum InputAction {
	kMapUp = 1,
	kMapDown,
	kMapLeft,
	kMapRight,
	kFlightExit,
	kFlightPause
};

enum HandButton {
	kHandRight = 1,
	kHandLeft = 2
};

enum HandFlag {
	kHandPressed = 0x40,
	kHandLocked = 0x80,
	kHandFixed = kHandLocked | kHandPressed
};

enum ShipControl {
	kTeleport,
	kDisintegrate,
	kSaveLoad,
	kVisionSpace,
	kGalaxyMap,
	kHyperspace,
	kOorxxLanding,
	kDestroyPlanet,
	kGeophoto,
	kReactivate,
	kShipControlCount
};

constexpr unsigned controlBit(ShipControl control) {
	return 1u << control;
}

enum ShipButtons {
	kNoButtons = 0,
	kTeleportButton = controlBit(kTeleport),
	kNavigationButtons = controlBit(kSaveLoad) | controlBit(kVisionSpace) | controlBit(kGalaxyMap),
	kPassengerButtons = kNavigationButtons | controlBit(kDisintegrate),
	kCockpitButtons = kPassengerButtons | controlBit(kReactivate),
	kPlanetButtons = controlBit(kOorxxLanding) | controlBit(kDestroyPlanet) | controlBit(kGeophoto),
	kScanButtons = controlBit(kVisionSpace) | controlBit(kGeophoto),
	kAllButtons = (1u << kShipControlCount) - 1,
	kEndingButtons = kAllButtons & ~(controlBit(kTeleport) | controlBit(kDisintegrate))
};

inline bool hitControl(const unsigned char *bounds, int cursorX, int cursorY, int extraRows = 0) {
	const int x = ((cursorX + 4) >> 1) & 255;
	const int y = cursorY & 255;
	return x >= bounds[0] && x <= bounds[1] && y >= bounds[2] && y <= bounds[3] + extraRows;
}

inline int scaleMouseY(int delta, bool stretched, int &fraction) {
	if (!stretched) {
		fraction = 0;
		return delta;
	}

	const int scaled = delta * 5 + fraction;
	fraction = scaled % 6;
	return scaled / 6;
}

} // namespace CBlood

#endif
