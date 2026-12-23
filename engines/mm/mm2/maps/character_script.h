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

struct CharacterScriptField {
	byte offset;
	byte width;
	bool isScratch;
	byte scratchValue;
};

bool getCharacterScriptField(byte selector, CharacterScriptField &field, int rosterIndex = -1);

bool decodeCharacterField(byte *resident, uint residentSize, uint rosterIndex,
	byte selector, CharacterScriptField &field);

struct CharacterScriptState {
	byte *roster;
	uint rosterSize;
	const uint16 *partySlots;
	uint partySlotCount;
	uint16 partyCount;
	byte condition;
	byte selectedMember;
	byte partyMemberSelector;
	byte fieldSelector;
	byte compareMask;
	byte writeMask;
	byte scratchValue;
};

bool processFieldMask(CharacterScriptState &state, const byte *script,
	uint scriptSize, uint &cursor, byte operationMode, byte *resident = nullptr, uint residentSize = 0);

} // namespace Maps
} // namespace MM2
} // namespace MM

#endif
