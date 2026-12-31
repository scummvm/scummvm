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

#include "scooby/rooms/script/coordinate_sprite_executor.h"

#include "common/scummsys.h"

#include "common/array.h"

#include "scooby/common/span_utils.h"

namespace Scooby {

void RoomScriptCoordinateSpriteExecutor::scriptAction17ShowObjectSprite() {
	_state.scriptedCoordinateSprite._tileAttributes = 0x07F8;

	_scene.loadTilesAt(_rom.readBytes(kPrimaryPatternFramesOffset, kPatternPairByteCount), kPatternTileIndex);

	_state.scriptedCoordinateSprite._coordinateOffset = 0;

	_state.scriptedCoordinateSprite._frameDelay = 7;

	setFlag(_state.roomBehaviorFlags, kRoomBehaviorObjectSpriteStopAtEndMask);
	setFlag(_state.roomBehaviorFlags, kRoomBehaviorObjectSpriteVisibleMask);
}

void RoomScriptCoordinateSpriteExecutor::scriptAction18ShowObjectAltSprite() {
	_state.scriptedCoordinateSprite._tileAttributes = 0x47F8;

	Common::Array<uint8> packedTiles(static_cast<size_t>(kPatternFrameByteCount) * 2);
	Span<const uint8> patternFrame =
		_rom.readBytes(kAlternatePatternFrameOffset, kPatternFrameByteCount);
	for (size_t i = 0; i < patternFrame.size(); ++i) {
		packedTiles[i] = patternFrame[i];
		packedTiles[i + static_cast<size_t>(kPatternFrameByteCount)] = patternFrame[i];
	}
	_scene.loadTilesAt(makeSpan(packedTiles), kPatternTileIndex);

	_state.scriptedCoordinateSprite._coordinateOffset = 0;

	setFlag(_state.roomBehaviorFlags, kRoomBehaviorObjectSpriteStopAtEndMask);
	setFlag(_state.roomBehaviorFlags, kRoomBehaviorObjectSpriteVisibleMask);
}

void RoomScriptCoordinateSpriteExecutor::scriptAction19HideObjectSprite() {
	clearFlag(_state.roomBehaviorFlags, kRoomBehaviorObjectSpriteVisibleMask);
}
} // namespace Scooby
