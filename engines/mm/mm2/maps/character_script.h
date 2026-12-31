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

#ifndef MM_MM2_MAPS_CHARACTER_SCRIPT_H
#define MM_MM2_MAPS_CHARACTER_SCRIPT_H

#include "common/scummsys.h"

namespace MM {
namespace MM2 {
namespace Maps {

/**
 * The part of a character record selected by a script operand.
 */
struct CharacterScriptField {
	byte offset;       ///< Byte offset in the roster record, unless the operand selects scratch storage.
	byte width;        ///< Number of bytes read or written at the offset.
	bool isScratch;    ///< Use the script scratch byte instead of a roster field.
	byte scratchValue; ///< Selector 0 returns the slot or 0xff; selector 1 substitutes 0x80 above slot 23.
};

/**
 * Decode a field selector without modifying a character. Selectors 0 and 1 return
 * a scratch byte derived from the roster slot; selector 1 maps slots above 23 to 0x80.
 */
bool getCharacterScriptField(byte selector, CharacterScriptField &field, int rosterIndex = -1);

/**
 * Cache the field address, width and value in resident memory. Reject slots outside 0 to 47
 * and selectors or field ranges outside the available records.
 */
bool decodeCharacterField(byte *resident, uint residentSize, uint rosterIndex,
	byte selector, CharacterScriptField &field);

/**
 * Character operands and results shared by successive event commands.
 * The tile prompt keeps the party indices alive and borrows the roster from resident memory.
 */
struct CharacterScriptState {
	byte *roster;             ///< First writable character record.
	uint rosterSize;          ///< Bytes available from roster, not the number of characters.
	const uint16 *partySlots; ///< Zero-based roster slots in party order.
	uint partySlotCount;      ///< Number of entries available in partySlots.
	uint16 partyCount;        ///< Number of occupied party positions.
	byte condition;           ///< Result tested by a subsequent conditional command.
	byte selectedMember;      ///< Previous condition, also used as the one-based member choice.
	byte partyMemberSelector; ///< Member to use for selector 9; zero falls back to selectedMember.
	byte fieldSelector;       ///< Operand identifying the field within a record.
	byte compareMask;         ///< Bits tested on a read or retained on a masked write.
	byte writeMask;           ///< Bits set after applying compareMask.
	byte scratchValue;        ///< Temporary operand for operations that do not address a character.
};

/**
 * Consume a member, field and mask at cursor. Mode zero accumulates matching bits;
 * a write also consumes a replacement mask. Member zero visits the party in reverse order.
 */
bool processFieldMask(CharacterScriptState &state, const byte *script,
	uint scriptSize, uint &cursor, byte operationMode, byte *resident = nullptr, uint residentSize = 0);

} // namespace Maps
} // namespace MM2
} // namespace MM

#endif
