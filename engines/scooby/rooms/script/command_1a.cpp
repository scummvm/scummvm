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

#include "scooby/common/span_utils.h"

// Setup palette cycling effect

namespace Scooby {

void RoomScriptCommandExecutor::executeRoomScriptCommand1ASetupPaletteRotation(int mode) {
	int32 commandOffset = _state.roomScriptCurrentOffset;

	if (mode != 0) {
		int16 rangeIndex = _rom.readInt16(commandOffset + 2);
		if (rangeIndex <= 4) {
			int16 interval = _rom.readInt16(commandOffset + 8);
			uint8 rangeMask = static_cast<uint8>(1 << (rangeIndex & 0x07));
			if (interval < 0) {
				_state.animatedPaletteRangeFlags &= static_cast<uint8>(~rangeMask);
				uint16 startIndex = _rom.readUInt16(commandOffset + 4);
				int16 paletteIndexShifted = static_cast<int16>(startIndex << 1);
				int paletteIndex = paletteIndexShifted / static_cast<int>(sizeof(uint16));
				uint16 colorCount =
					static_cast<uint16>(_rom.readUInt16(commandOffset + 6) - startIndex);
				_scene.replacePaletteRange(makeSpan(_state.targetPalette)
											   .subspan(static_cast<size_t>(paletteIndex),
													  static_cast<size_t>(colorCount)),
										   paletteIndex);
			} else {
				_state.animatedPaletteRangeStartIndices[static_cast<size_t>(rangeIndex)] =
					_rom.readUInt16(commandOffset + 4);
				_state.animatedPaletteRangeEndIndices[static_cast<size_t>(rangeIndex)] =
					_rom.readUInt16(commandOffset + 6);
				_state.animatedPaletteRangeCountdowns[static_cast<size_t>(rangeIndex)] = interval;
				_state.animatedPaletteRangeIntervals[static_cast<size_t>(rangeIndex)] = interval;
				_state.animatedPaletteRangeFlags |= rangeMask;
			}
		}
	}

	_state.roomScriptCurrentOffset = commandOffset + 10;
}
} // namespace Scooby
