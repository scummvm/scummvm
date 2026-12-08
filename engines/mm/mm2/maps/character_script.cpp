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
 */

#include "common/endian.h"
#include "mm/mm2/maps/character_script.h"

namespace MM {
namespace MM2 {
namespace Maps {

bool getCharacterScriptField(byte selector, CharacterScriptField &field, int rosterIndex) {
	static const byte offsets[128] = {
		0, 0, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 12, 13, 14, 15,
		16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31,
		0x74, 0x74, 0x6b, 0x6e, 0x6f, 0x6a, 0x71, 0x72, 0x58, 0x58, 0x73, 0x6c, 0x6d, 0x70, 0x15, 0x21,
		0x22, 0x62, 0x62, 0x62, 0x62, 0x5a, 0x5a, 0x23, 0x5c, 0x5c, 0x5e, 0x5e, 0x60, 0x60, 0x66, 0x66,
		0x66, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2a, 0x2b, 0x2c, 0x2d, 0x3a, 0x3b, 0x3c, 0x3d, 0x3e,
		0x3f, 0x2e, 0x2f, 0x30, 0x31, 0x32, 0x33, 0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x34, 0x35, 0x36,
		0x37, 0x38, 0x39, 0x46, 0x47, 0x48, 0x49, 0x4a, 0x4b, 0x4c, 0x4d, 0x4e, 0x4f, 0x50, 0x51, 0x52,
		0x53, 0x54, 0x55, 0x56, 0x79, 0x7a, 0x7b, 0x76, 0x76, 0x78, 0x7c, 0x7d, 0x7e, 0x7f, 0x80, 0x81
	};
	if (selector >= 0x80)
		return false;
	field.isScratch = selector < 2;
	field.scratchValue = 0;
	if (field.isScratch) {
		field.offset = 0;
		field.width = 1;
		field.scratchValue = rosterIndex >= 0 && rosterIndex < 48 ? rosterIndex : 0xff;
		if (selector == 1 && field.scratchValue > 0x17)
			field.scratchValue = 0x80;
		return true;
	}
	field.offset = offsets[selector];
	field.width = 1;
	if (selector == 0x31 || selector == 0x3e)
		field.width = 4;
	if (selector == 0x20 || selector == 0x28 || selector == 0x35 ||
			selector == 0x38 || selector == 0x3a || selector == 0x3c)
		field.width = 2;
	switch (selector) {
	case 0x21: case 0x29: case 0x32: case 0x35: case 0x39:
	case 0x3b: case 0x3d: case 0x3f: case 0x78:
		++field.offset;
		field.width = 1;
		break;
	case 0x33: case 0x40:
		field.offset += 2;
		field.width = 1;
		break;
	case 0x34:
		field.offset += 3;
		field.width = 1;
		break;
	default:
		break;
	}
	return true;
}

bool decodeCharacterField(byte *resident, uint residentSize, uint rosterIndex,
		byte selector, CharacterScriptField &field) {
	if (!resident || residentSize <= 0x9ff3 || rosterIndex >= 48 ||
			!getCharacterScriptField(selector, field, rosterIndex))
		return false;
	const uint16 address = field.isScratch ? 0x9ff0 : 0x7e20 + rosterIndex * 0x82 + field.offset;
	if (uint(address) + field.width > residentSize)
		return false;
	WRITE_LE_UINT16(resident + 0x9ff2, address);
	resident[0x9ff1] = field.width;
	if (field.isScratch)
		resident[0x9ff0] = field.scratchValue;
	else if (field.width == 1)
		resident[0x9ff0] = resident[address];
	else if (field.width == 2)
		WRITE_LE_UINT16(resident + 0x9fee, READ_LE_UINT16(resident + address));
	else
		WRITE_LE_UINT32(resident + 0x9fea, READ_LE_UINT32(resident + address));
	return true;
}

bool processFieldMask(CharacterScriptState &state, const byte *script,
		uint scriptSize, uint &cursor, byte operationMode, byte *resident, uint residentSize) {
	const uint argumentCount = operationMode ? 4 : 3;
	const byte partyCount = state.partyCount;
	if (!script || !state.roster || !state.partySlots || cursor > scriptSize ||
			scriptSize - cursor < argumentCount || partyCount == 0 ||
			partyCount > state.partySlotCount)
		return false;
	if (resident && (residentSize <= 0x9ff3 || state.roster != resident + 0x7e20))
		return false;
	state.selectedMember = state.condition;
	state.writeMask = 0;
	state.condition = 0;
	byte member = script[cursor++];
	state.fieldSelector = script[cursor++];
	state.compareMask = script[cursor++];
	if (operationMode)
		state.writeMask = script[cursor++];
	if (member & 0x80)
		state.writeMask = state.selectedMember;
	member &= 0x7f;
	if (member && member != 9 && member > partyCount)
		member = 1;
	uint remaining = 1;
	if (!member) {
		remaining = partyCount;
		member = partyCount;
	}
	while (remaining--) {
		byte memberIndex = member--;
		if (memberIndex == 9) {
			memberIndex = state.partyMemberSelector;
			if (!memberIndex)
				state.partyMemberSelector = memberIndex = state.selectedMember;
		}
		if (!memberIndex || memberIndex > state.partySlotCount)
			return false;
		const uint rosterIndex = state.partySlots[memberIndex - 1];
		if (rosterIndex >= 48 || rosterIndex * 0x82 + 0x82 > state.rosterSize)
			return false;
		CharacterScriptField field;
		if (!getCharacterScriptField(state.fieldSelector, field, rosterIndex))
			return false;
		byte *value;
		if (field.isScratch) {
			state.scratchValue = field.scratchValue;
			value = &state.scratchValue;
		} else {
			value = state.roster + rosterIndex * 0x82 + field.offset;
		}
		if (resident && !decodeCharacterField(resident, residentSize, rosterIndex, state.fieldSelector, field))
			return false;
		if (!operationMode) {
			state.condition |= state.compareMask ? *value & state.compareMask : *value;
		} else {
			*value = (*value & state.compareMask) | state.writeMask;
			if (resident && field.isScratch)
				resident[0x9ff0] = *value;
		}
	}
	return true;
}

} // namespace Maps
} // namespace MM2
} // namespace MM
