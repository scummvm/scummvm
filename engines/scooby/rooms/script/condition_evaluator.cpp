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

#include "scooby/rooms/script/condition_evaluator.h"

namespace Scooby {

// Condition record: 16 bytes shared by commands 0x03 and 0x04. Offsets are from the command word.
//   +0x00  command word (0x03 or 0x04)
//   +0x02  signed skip to the end of the block when the condition is false (read by the command)
//   +0x04  command 0x04 only: signed skip applied after its nested block has run (read by the command)
//   +0x06  left operand, word 1
//   +0x08  left operand, word 2
//   +0x0A  right operand, word 1
//   +0x0C  right operand, word 2
//   +0x0E  flags
//
// flags:
//   bits 0-1  where the left operand comes from. The first set bit wins:
//               bit 0  progress bit. Word 1 is the progress byte index, word 2 the bit number (only its low
//                      three bits are used). The operand is 0 or 1.
//               bit 1  room-object word. Word 1 is the byte offset of the field in the object's 0x1A-byte
//                      record (+0x06 room, +0x0C/+0x0E/+0x10 script state words, ...), word 2 the object id
//                      (3 and up). The offset is added to the record start and rounded down to even, so it can
//                      reach into the next record. Object 1 with field +0x06 reads the current room instead.
//               none   word 1 is a signed immediate value; word 2 is ignored.
//   bits 2-3  where the right operand comes from: bit 2 progress bit, bit 3 room-object word, otherwise
//             immediate, as for the left operand but without the current-room case.
//   bits 4-6  the comparison. The first set bit wins:
//               bit 4  left == right
//               bit 5  left > right (signed)
//               bit 6  left < right (signed)
//               none   left != right
//   bits 7-15 are not used.
//
// Examples from the ROM:
//   flags 0x12, left 0x0006/0x001D, right 0x0006  object 29's room == 6 (the Mine Car is in The Mine)
//   flags 0x12, left 0x0006/0x0001, right 0x000B  the current room == 11 (Outside the Hotel)
//   flags 0x12, left 0x000C/0x0003, right 0x0000  object 3's first script state word == 0 (action 0x21's
//                                                 result in the Fun House)
//   flags 0x11, left 0x000C/0x0004, right 0x0000  progress byte 0x0C, bit 4 is clear
bool RoomScriptConditionEvaluator::evaluateRoomScriptCondition() {
	int commandOffset = _state.roomScriptCurrentOffset;
	uint16 flags = _rom.readUInt16(commandOffset + 14);
	int16 left;

	// Ghidra 0x00002796-0x000027A9: load the selector and give left progress-bit and object-word sources
	// priority over the immediate field.
	if ((flags & 0x01) != 0) {
		// Ghidra 0x000027B2-0x000027CF: read the signed progress byte offset, test the selected bit modulo
		// eight, and normalize both bit outcomes to signed word zero or one.
		int16 byteOffset = _rom.readInt16(commandOffset + 6);
		int bitMask = 1 << (_rom.readUInt16(commandOffset + 8) & 0x07);
		left = 0;
		if ((_state.progressStateBytes[static_cast<size_t>(byteOffset)] & bitMask) != 0) {
			left = 1;
		}
	} else if ((flags & 0x02) != 0) {
		// Ghidra 0x000027D0-0x00002807: preserve both RoomId-special-case branches; every other
		// identity/field pair uses the wrapped and aligned typed room-object projection.
		uint16 fieldOffset = _rom.readUInt16(commandOffset + 6);
		uint16 objectId = _rom.readUInt16(commandOffset + 8);
		if (objectId == 1) {
			if (fieldOffset == 6) {
				left = _state.roomId;
			} else {
				left = readRoomObjectConditionWord(fieldOffset, objectId);
			}
		} else {
			left = readRoomObjectConditionWord(fieldOffset, objectId);
		}
	} else {
		// Ghidra 0x000027AA-0x000027B1: the default left source is the signed immediate at +6.
		left = _rom.readInt16(commandOffset + 6);
	}

	int16 right;

	// Ghidra 0x00002808-0x00002817: give right progress-bit and object-word sources priority over the
	// immediate field independently from the left selector.
	if ((flags & 0x04) != 0) {
		// Ghidra 0x00002820-0x0000283D: normalize both outcomes of the selected progress bit.
		int16 byteOffset = _rom.readInt16(commandOffset + 10);
		int bitMask = 1 << (_rom.readUInt16(commandOffset + 12) & 0x07);
		right = 0;
		if ((_state.progressStateBytes[static_cast<size_t>(byteOffset)] & bitMask) != 0) {
			right = 1;
		}
	} else if ((flags & 0x08) != 0) {
		// Ghidra 0x0000283E-0x0000285B: the right object source always uses the wrapped table projection and
		// has no RoomId special case.
		right = readRoomObjectConditionWord(_rom.readUInt16(commandOffset + 10),
											_rom.readUInt16(commandOffset + 12));
	} else {
		// Ghidra 0x00002818-0x0000281F: the default right source is the signed immediate at +0x0A.
		right = _rom.readInt16(commandOffset + 10);
	}

	// Ghidra 0x0000285C-0x0000286F: comparison bit four has first priority and tests equality.
	if ((flags & 0x10) != 0) {
		if (right != left) {
			return false;
		}

		return true;
	}

	// Ghidra 0x00002870-0x00002881: comparison bit five has second priority and tests signed left > right.
	if ((flags & 0x20) != 0) {
		if (left > right) {
			return true;
		}

		return false;
	}

	// Ghidra 0x00002882-0x00002893: comparison bit six has third priority and tests signed left < right.
	if ((flags & 0x40) != 0) {
		if (left < right) {
			return true;
		}

		return false;
	}

	// Ghidra 0x00002894-0x0000289F: no comparison bit selects inequality; direct managed returns replace the
	// original shared D3 result, terminal TST.W, and RTS for every comparison branch.
	if (right == left) {
		return false;
	}

	return true;
}

int16 RoomScriptConditionEvaluator::readRoomObjectConditionWord(uint16 fieldOffset,
																uint16 objectId) const {
	uint16 tableByteOffset =
		static_cast<uint16>(fieldOffset + (objectId - 3) * RoomObject::kRecordSize);
	tableByteOffset &= 0xFFFE;
	return _state.roomObjects[tableByteOffset / RoomObject::kRecordSize].readScriptConditionWord(
		tableByteOffset % RoomObject::kRecordSize);
}
} // namespace Scooby
