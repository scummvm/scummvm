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

// Set/modify a variable

namespace Scooby {

void RoomScriptCommandExecutor::scriptCommand08SetVariable(int mode) {
	int32 commandOffset = _state.roomScriptCurrentOffset;

	if (mode != 0) {
		uint16 flags = _rom.readUInt16(commandOffset + 10);
		uint16 sourceValue;

		if ((flags & 0x04) != 0) {
			int16 sourceByteOffset = _rom.readInt16(commandOffset + 6);
			int sourceBitMask = 1 << (_rom.readUInt16(commandOffset + 8) & 0x07);
			sourceValue = (_state.progressStateBytes[static_cast<size_t>(sourceByteOffset)] &
						   sourceBitMask) != 0
							  ? static_cast<uint16>(1)
							  : static_cast<uint16>(0);
		} else if ((flags & 0x08) != 0) {
			RoomObjectWordAddress source =
				resolveRoomObjectWordAddress(_rom.readUInt16(commandOffset + 8),
											 _rom.readUInt16(commandOffset + 6));
			sourceValue = source.targetRoomObject.readCommandWord(source.byteOffset);
		} else {
			sourceValue = _rom.readUInt16(commandOffset + 6);
			if ((flags & 0x80) != 0) {
				sourceValue = _random.scaleNextRandomValue(sourceValue);
			}
		}

		if ((flags & 0x01) != 0) {
			int16 destinationByteOffset = _rom.readInt16(commandOffset + 2);
			uint16 destinationBit = _rom.readUInt16(commandOffset + 4);
			if ((flags & 0x10) != 0) {
				uint8 destinationBitMask = static_cast<uint8>(1 << (destinationBit & 0x07));
				if (sourceValue != 0) {
					_state.progressStateBytes[static_cast<size_t>(destinationByteOffset)] |=
						destinationBitMask;
				} else {
					_state.progressStateBytes[static_cast<size_t>(destinationByteOffset)] &=
						static_cast<uint8>(~destinationBitMask);
				}
			} else {
				int shiftCount = destinationBit & 0x3F;
				uint16 xorMask = (sourceValue != 0 && shiftCount < 16)
									 ? static_cast<uint16>(1 << shiftCount)
									 : static_cast<uint16>(0);
				_state.xorProgressStateWord(destinationByteOffset, xorMask);
			}
		} else {
			RoomObjectWordAddress destination =
				resolveRoomObjectWordAddress(_rom.readUInt16(commandOffset + 4),
											 _rom.readUInt16(commandOffset + 2));
			uint16 destinationValue = destination.targetRoomObject.readCommandWord(
				destination.byteOffset);
			if ((flags & 0x10) != 0) {
				destinationValue = sourceValue;
			}
			else if ((flags & 0x20) != 0) {
				destinationValue -= sourceValue;
			}
			else if ((flags & 0x40) != 0) {
				destinationValue |= sourceValue;
			} else {
				destinationValue += sourceValue;
			}

			destination.targetRoomObject.writeCommandWord(destination.byteOffset, destinationValue);
		}
	}

	_state.roomScriptCurrentOffset = commandOffset + 12;
}

RoomScriptCommandExecutor::RoomObjectWordAddress RoomScriptCommandExecutor::resolveRoomObjectWordAddress(
	uint16 objectId, uint16 fieldOffset) {
	uint16 tableByteOffset =
		static_cast<uint16>(fieldOffset + (objectId - 3) * RoomObject::kRecordSize);
	tableByteOffset &= 0xFFFE;
	return RoomObjectWordAddress(
		_state.roomObjects[static_cast<size_t>(tableByteOffset / RoomObject::kRecordSize)],
		tableByteOffset % RoomObject::kRecordSize);
}
} // namespace Scooby
