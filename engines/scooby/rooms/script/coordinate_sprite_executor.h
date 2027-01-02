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

#ifndef SCOOBY_ROOMS_SCRIPT_COORDINATE_SPRITE_EXECUTOR_H
#define SCOOBY_ROOMS_SCRIPT_COORDINATE_SPRITE_EXECUTOR_H

#include "common/scummsys.h"

#include "scooby/assets/rom.h"
#include "scooby/graphics/tile_scene.h"
#include "scooby/runtime/runtime_state.h"

// Owns room-script setup and teardown for the optional coordinate-driven sprite.

namespace Scooby {

class RoomScriptCoordinateSpriteExecutor {
public:
	RoomScriptCoordinateSpriteExecutor(const ScoobyDooRom &rom, TileScene &scene,
									   RuntimeState &state)
		: _rom(rom), _scene(scene), _state(state) {
	}

	// Starts the primary coordinate-sprite presentation with its authored two-frame sequence.
	void scriptAction17ShowObjectSprite();

	// Starts the alternate coordinate-sprite presentation with two copies of its authored frame.
	void scriptAction18ShowObjectAltSprite();

	// Suppresses the optional scripted coordinate sprite while preserving its prepared state.
	void scriptAction19HideObjectSprite();

private:
	static const int kAlternatePatternFrameOffset = 0x322BE;
	static const int kPatternFrameByteCount = 0x80;
	static const int kPatternPairByteCount = 0x100;
	static const int kPatternTileIndex = 0x7F8;
	static const int kPrimaryPatternFramesOffset = 0x321BE;

	const ScoobyDooRom &_rom;
	TileScene &_scene;
	RuntimeState &_state;
};
} // namespace Scooby

#endif // SCOOBY_ROOMS_SCRIPT_COORDINATE_SPRITE_EXECUTOR_H
