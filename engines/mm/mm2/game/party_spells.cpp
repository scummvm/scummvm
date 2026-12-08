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

#include "mm/mm2/game/party_spells.h"
#include "common/endian.h"
#include "mm/mm2/utils/random.h"

namespace MM {
namespace MM2 {
namespace Game {

bool awakenSpellParty(byte *resident, uint size) {
	if (!resident || size < 0x10000)
		return false;
	const uint16 count = READ_LE_UINT16(resident + 0x426);
	if (count > 8)
		return false;
	for (uint i = 0; i < count; ++i)
		if (READ_LE_UINT16(resident + 0x416 + i * 2) >= 48)
			return false;
	for (uint i = 0; i < count; ++i) {
		const uint16 slot = READ_LE_UINT16(resident + 0x416 + i * 2);
		byte &condition = resident[0x7e20 + slot * 0x82 + 0x26];
		if (condition < 0x80)
			condition &= 0x6f;
	}
	resident[0x397] = 1;
	return true;
}

bool setSpellProtection(byte *resident, uint size, const byte *character, uint characterSize, uint16 spellId) {
	if (!resident || size < 0x10000 || !character || characterSize < 0x72 || (spellId != 13 && spellId != 59))
		return false;
	resident[spellId == 13 ? 0x3d6 : 0x3d7] = byte(character[0x71] + (spellId == 13 ? 10 : 20));
	resident[0x395] = 1;
	resident[0x39b] = 0;
	return true;
}

bool applyCast1Status(byte *resident, uint size, byte *character, uint characterSize,
		uint16 spellId, bool &succeeded) {
	if (!resident || size < 0x10000 || !character || characterSize < 0x82) return false;
	succeeded = true;
	uint16 offset = 0;
	switch (spellId) {
	case 0: case 49: return awakenSpellParty(resident, size);
	case 13: case 59: return setSpellProtection(resident, size, character, characterSize, spellId);
	case 4: case 52:
		if (resident[0x3d5] < 254) ++resident[0x3d5];
		resident[0x39b] = 1; resident[0x395] = 1; return true;
	case 66:
		resident[0x3d5] = resident[0x3d5] < 236 ? byte(resident[0x3d5] + 20) : 255;
		resident[0x39b] = 1; resident[0x395] = 1; return true;
	case 11: offset = 0x3d8; break;
	case 23: offset = 0x3da; break;
	case 29: offset = 0x414; break;
	case 7: case 19: {
		byte &timer = resident[spellId == 7 ? 0x3e0 : 0x3e1];
		if (timer > 250) timer = 255;
		for (uint i = 0; i < character[0x71]; ++i) if (timer < 250) timer += 5;
		resident[0x395] = 1; resident[0x39b] = 0; return true;
	}
	case 63:
		if (character[0x25] < 40) { character[0x25] += 8; resident[0x397] = 1; }
		else succeeded = false;
		return true;
	case 67: resident[0x3d9] = 1; resident[0x395] = 1; resident[0x39b] = 0; return true;
	case 69: resident[0x3dd] = 1; return true;
	case 79: resident[0x3df] = 1; return true;
	case 83: resident[0x3dc] = 1; return true;
	case 89: resident[0x3de] = 1; return true;
	default: return false;
	}
	if (resident[offset] != 255) ++resident[offset];
	resident[0x395] = 1; resident[0x39b] = 0;
	return true;
}

bool healSpellTarget(byte *resident, uint size, byte target, uint16 amount, bool &healed) {
	if (!resident || size < 0x10000 || target >= READ_LE_UINT16(resident + 0x426) || target >= 8)
		return false;
	const uint16 slot = READ_LE_UINT16(resident + 0x416 + target * 2);
	if (slot >= 48)
		return false;
	const uint16 offset = 0x7e20 + slot * 0x82;
	byte *character = resident + offset;
	healed = character[0x26] < 0x80;
	if (!healed)
		return true;
	character[0x26] &= 0x2f;
	uint16 hp = uint16(READ_LE_UINT16(character + 0x5e) + amount);
	const uint16 maximum = READ_LE_UINT16(character + 0x74);
	if (hp > maximum)
		hp = maximum;
	WRITE_LE_UINT16(character + 0x5e, hp);
	if (offset == READ_LE_UINT16(resident + 0x5dd6))
		resident[0x397] = 1;
	return true;
}

bool rollSpellHealing(byte *resident, uint size, byte levels, uint16 &amount) {
	if (!resident || size < 0x10000)
		return false;
	ResidentRandom rng(READ_LE_UINT16(resident + 0x4a14));
	amount = 0;
	while (levels--) {
		uint16 roll;
		if (!rng.range(1, 10, roll)) return false;
		amount = uint16(amount + roll);
	}
	WRITE_LE_UINT16(resident + 0x4a14, rng.seed());
	return true;
}

bool raiseSpellTarget(byte *resident, uint size, byte target, bool &raised) {
	if (!resident || size < 0x10000 || target >= READ_LE_UINT16(resident + 0x426) || target >= 8)
		return false;
	const uint16 slot = READ_LE_UINT16(resident + 0x416 + target * 2);
	const uint16 caster = READ_LE_UINT16(resident + 0x5dd6);
	if (slot >= 48 || caster > 0xff7d)
		return false;
	byte *character = resident + 0x7e20 + slot * 0x82;
	raised = false;
	if (character[0x26] != 0x81)
		return true;
	byte &casterAge = resident[caster + 0x21];
	casterAge = byte(casterAge + 1);
	if (casterAge > 200) casterAge = 200;
	character[0x21] = byte(character[0x21] + 1);
	if (character[0x21] > 200) character[0x21] = 200;
	ResidentRandom rng(READ_LE_UINT16(resident + 0x4a14));
	uint16 roll;
	if (!rng.range(1, 100, roll)) return false;
	WRITE_LE_UINT16(resident + 0x4a14, rng.seed());
	if (roll > 10) {
		character[0x26] = 0;
		WRITE_LE_UINT16(character + 0x5e, 1);
		raised = true;
	} else if (roll == 10) {
		character[0x26] = 0xff;
	}
	return true;
}

bool cureSpellTarget(byte *resident, uint size, byte target, uint16 spellId, bool &cured) {
	if (!resident || size < 0x10000 || target >= READ_LE_UINT16(resident + 0x426) || target >= 8 ||
			(spellId != 64 && spellId != 70 && spellId != 78 && spellId != 81))
		return false;
	const uint16 slot = READ_LE_UINT16(resident + 0x416 + target * 2);
	if (slot >= 48)
		return false;
	const uint16 offset = 0x7e20 + slot * 0x82;
	byte &condition = resident[offset + 0x26];
	cured = spellId == 81 ? condition == 0x82 : condition < 0x80;
	if (!cured)
		return true;
	condition &= spellId == 64 ? 0x77 : spellId == 70 ? 0x7b : 0;
	if (spellId != 81 && offset == READ_LE_UINT16(resident + 0x5dd6))
		resident[0x397] = 1;
	return true;
}

} // namespace Game
} // namespace MM2
} // namespace MM
