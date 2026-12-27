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

#ifndef SCOOBY_MAIN_MENU_VBLANK_HANDLER_H
#define SCOOBY_MAIN_MENU_VBLANK_HANDLER_H

#include "common/scummsys.h"

#include "common/array.h"

#include "scooby/input/controller_input.h"
#include "scooby/main_menu/presentation.h"
#include "scooby/randomness/deterministic_random.h"
#include "scooby/runtime/runtime_state.h"

// Lightning replaces palette line two from 0x0000A558, then selects one of three plane-B patches:
// 0x0000A59C at (22,7) with size 4x10, 0x0000A5EC at (27,7) with size 4x5, or 0x0000A614 at (5,6)
// with size 4x5. Four three-retrace palette frames end at normal menu palette source 0x00016CF8,
// after which only the selected rectangle is restored from the immutable map.

namespace Scooby {

class MainMenuVBlankHandler {
public:
	MainMenuVBlankHandler(ControllerInput &input, MainMenuPresentation &presentation,
						  DeterministicRandom &random, RuntimeState &state)
		: _input(input), _presentation(presentation), _random(random), _state(state) {
	}

	void reset() {
		_lightningDelay = 0;
		_lightningFrameCountdown = 0;
	}

	// Advances lightning, menu animation, input, shared flags, and both countdowns once per retrace.
	void handleMainMenuVBlank();

	// Runs the shared callback entry installed by the episode opening without advancing menu-only
	// effects.
	void handleInputVBlankTail();

private:
	static const uint8 kMenuAnimationEnabledMask = 0x10;
	static const uint8 kMenuLightningEnabledMask = 0x80;
	static const int kLightningInitialPaletteOffset = 0xA558;
	static const int16 kLightningFrameCadence = 2;
	static const int16 kLightningInitialFrameByteOffset = 0x0C;
	static const uint16 kLightningDelayScale = 0xC8;
	static const Common::Array<int> kLightningPaletteOffsets;

	void advanceLightning();
	void activateLightningRegion(int sourceOffset, int column, int row, int width, int height);

	ControllerInput &_input;
	MainMenuPresentation &_presentation;
	DeterministicRandom &_random;
	RuntimeState &_state;

	int16 _lightningDelay{};

	int16 _lightningFrameCountdown{};

	int16 _lightningFrameByteOffset{};

	int _lightningColumn{};

	int _lightningRow{};

	int _lightningWidth{};

	int _lightningHeight{};
};
} // namespace Scooby

#endif // SCOOBY_MAIN_MENU_VBLANK_HANDLER_H
