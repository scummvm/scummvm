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

#include "scooby/rooms/script/command_executor.h"

#include "common/scummsys.h"

// Owns command 0x0B's room-object shape and tile-patch publication lifecycle.

namespace Scooby {
void RoomScriptCommandExecutor::scriptCommand0BSetBackgroundGfx(int mode) {
	int32 commandOffset = _state.roomScriptCurrentOffset;

	if (mode != 0) {
		uint16 encodedObjectId = _rom.readUInt16(commandOffset + 2);
		uint16 objectId = static_cast<uint16>(encodedObjectId & 0x7FFF);
		RoomObject &roomObject = _state.roomObjects[objectId - 3];
		int16 tilePatchIndex = _rom.readInt16(commandOffset + 4);
		if (flagIsSet(roomObject.flags, kRoomObjectFixedPositionMask)) {
			// a fixed-position object replaces only its tile-patch word.
			roomObject.tilePatchIndex = tilePatchIndex;
		} else {
			// snapshot the prior room ID and retain both command-value outcomes;
			// only a nonzero value replaces the shape word.
			int16 previousRoomId = roomObject.roomId;
			if (tilePatchIndex != 0) {
				roomObject.shapeIndex = tilePatchIndex;
			}

			if (previousRoomId != _state.roomId) {
				roomObject.tilePatchIndex = tilePatchIndex;
			} else {
				bool publishTilePatch = false;
				if (tilePatchIndex == 0) {
					if (roomObject.tilePatchIndex != 0) {
						roomObject.tilePatchIndex = static_cast<int16>(
							static_cast<uint16>(roomObject.tilePatchIndex) | kTilePatchRetirementMask);
						publishTilePatch = true;
					}
				} else {
					roomObject.tilePatchIndex = tilePatchIndex;
					publishTilePatch = true;
				}

				if (publishTilePatch) {
					setFlag(roomObject.flags, kRoomObjectPatchPendingMask);
					if (static_cast<int16>(encodedObjectId) < 0) {
						while (flagIsSet(roomObject.flags, kRoomObjectPatchPendingMask)) {
							if (!waitForRoomVerticalBlank()) {
								return;
							}
						}
					}
				}
			}
		}
	}

	_state.roomScriptCurrentOffset = commandOffset + 6;
}
} // namespace Scooby
