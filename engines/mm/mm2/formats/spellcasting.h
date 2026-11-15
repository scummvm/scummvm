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
 */

#ifndef MM_MM2_FORMATS_SPELLCASTING_H
#define MM_MM2_FORMATS_SPELLCASTING_H

#include "common/scummsys.h"
#include "common/endian.h"
#include "mm/mm2/formats/resident_random.h"

namespace MM {
namespace MM2 {
namespace Formats {

struct CombatSpellEffect {
	bool selectMonster = true;
	bool rearOnly = false;
	bool areaReserve = false;
	byte count = 1;
	byte kind = 0;
	byte sides = 0;
	byte bonus = 0;
	byte status = 0;
	uint16 fixedDamage = 0;
	uint16 randomLow = 0;
	uint16 randomHigh = 0;
	uint16 randomBonus = 0;
};

inline bool getCombatSpellEffect(uint16 spellId, CombatSpellEffect &effect) {
	effect = CombatSpellEffect();
	switch (spellId) {
	case 2: effect.sides = 5; effect.bonus = 1; break;
	case 3: effect.randomLow = 1; effect.randomHigh = 5; effect.randomBonus = 3; effect.kind = 1; break;
	case 6: effect.status = 4; effect.kind = 5; effect.count = 0; break;
	case 8: effect.randomLow = 1; effect.randomHigh = 9; effect.randomBonus = 7; effect.kind = 2; break;
	case 9: break;
	case 14: effect.sides = 5; effect.bonus = 3; effect.kind = 4; break;
	case 17: effect.sides = 5; effect.bonus = 1; effect.kind = 2; effect.count = 4; break;
	case 18: effect.status = 5; effect.kind = 6; effect.count = 0; effect.rearOnly = true; break;
	case 20: effect.bonus = 6; effect.kind = 3; break;
	case 21: effect.status = 6; effect.count = 5; break;
	case 22: effect.sides = 5; effect.bonus = 1; effect.kind = 1; effect.count = 6; effect.rearOnly = true; break;
	case 26: effect.fixedDamage = 100; effect.rearOnly = true; break;
	case 27: effect.status = 8; effect.count = 3; effect.kind = 6; break;
	case 28: effect.sides = 7; effect.bonus = 1; effect.count = 10; break;
	case 31: effect.status = 9; effect.count = 3; break;
	case 33: effect.bonus = 10; effect.kind = 3; effect.count = 3; effect.rearOnly = true; break;
	case 35: effect.bonus = 20; effect.kind = 2; break;
	case 36: effect.sides = 11; effect.bonus = 1; effect.count = 10; effect.selectMonster = false; break;
	case 39: effect.status = 0xff; effect.count = 10; effect.selectMonster = false; break;
	case 40: effect.sides = 21; effect.bonus = 19; effect.kind = 1; break;
	case 41: effect.sides = 9; effect.bonus = 7; effect.count = 10; effect.kind = 2; effect.selectMonster = false; break;
	case 42: effect.randomLow = 1; effect.randomHigh = 21; effect.randomBonus = 24; effect.selectMonster = false; effect.areaReserve = true; break;
	case 44: effect.fixedDamage = 1000; break;
	case 45: effect.sides = 16; effect.bonus = 4; effect.count = 10; effect.kind = 1; effect.selectMonster = false; break;
	case 46: effect.randomLow = 1; effect.randomHigh = 161; effect.randomBonus = 39; effect.selectMonster = false; effect.areaReserve = true; break;
	case 48: effect.status = 3; effect.kind = 6; effect.count = 10; effect.selectMonster = false; break;
	case 58: effect.randomLow = 1; effect.randomHigh = 12; effect.randomBonus = 3; break;
	case 60: effect.status = 1; effect.kind = 6; effect.count = 0; break;
	case 61: effect.status = 2; effect.count = 10; effect.selectMonster = false; break;
	case 62: effect.fixedDamage = 25; effect.count = 5; effect.kind = 3; effect.rearOnly = true; break;
	case 65: effect.status = 5; effect.count = 5; effect.kind = 6; break;
	case 68: effect.randomLow = 1; effect.randomHigh = 49; effect.randomBonus = 11; effect.count = 3; effect.kind = 4; effect.rearOnly = true; break;
	case 74: effect.status = 7; break;
	case 75: effect.randomLow = 1; effect.randomHigh = 33; effect.randomBonus = 7; effect.count = 10; effect.selectMonster = false; break;
	case 77: effect.status = 5; effect.count = 10; effect.kind = 6; effect.selectMonster = false; break;
	case 82: effect.status = 7; effect.kind = 3; break;
	case 84: effect.status = 7; effect.kind = 4; break;
	case 85: effect.randomLow = 255; effect.randomHigh = 400; effect.kind = 1; break;
	case 86: effect.randomLow = 1; effect.randomHigh = 91; effect.randomBonus = 9; effect.count = 10; effect.selectMonster = false; break;
	case 88: effect.status = 7; effect.kind = 1; break;
	case 90: effect.count = 2; break;
	default: return false;
	}
	return true;
}

inline bool getKnownSpellId(const byte *character, uint size, byte level, byte number, uint16 &spellId) {
	static const byte bases[] = {0, 7, 14, 20, 26, 31, 36, 40, 44};
	static const byte counts[] = {7, 7, 6, 6, 5, 5, 4, 4, 4};
	if (!character || size < 0x73 || level == 0 || level > 9 || number == 0 || number > counts[level - 1])
		return false;
	const byte index = bases[level - 1] + number - 1;
	if (!(character[0x51 + index / 8] & (1 << (index % 8))))
		return false;
	spellId = index + ((character[0x0f] == 2 || character[0x0f] == 4) ? 0 : 48);
	return true;
}

inline uint16 computeSpellPointCost(byte encoding, byte currentLevel, byte effectiveLevel, uint16 spellId) {
	const uint16 fixedCost = encoding & 0x0f;
	if (fixedCost)
		return fixedCost;
	const uint16 multiplier = (encoding & 0x30) >> 4;
	if (multiplier)
		return currentLevel * multiplier;
	if (effectiveLevel > 10 && spellId != 42 && spellId != 46)
		effectiveLevel = 10;
	return ((encoding & 0x40) ? 10 : 8) + effectiveLevel;
}

inline bool checkSpellRequirements(byte *resident, uint residentSize, const byte *character, uint characterSize,
		const byte *metadata, uint16 spellId, bool ceiling, byte &error) {
	if (!resident || residentSize < 0x10000 || !character || characterSize < 0x73 || !metadata)
		return false;
	error = 0;
	const uint16 pointCost = computeSpellPointCost(metadata[1], character[0x71], resident[0x508], spellId);
	WRITE_LE_UINT16(resident + 0x9e0c, pointCost);
	const byte restriction = metadata[0] >> 6;
	if (restriction == 3)
		return false;
	if (restriction == 1 && resident[0x3ce] != 2) {
		error = 3;
		return false;
	}
	if (restriction == 2 && resident[0x3ce] == 2) {
		error = 2;
		return false;
	}
	if ((metadata[1] & 0x80) && resident[0x39d] != 1 && ceiling) {
		error = 4;
		return false;
	}
	uint16 gemCost = metadata[0] & 0x3f;
	if (gemCost > 50)
		gemCost = 100;
	WRITE_LE_UINT16(resident + 0x9e46, gemCost);
	if (gemCost > READ_LE_UINT16(character + 0x5c)) {
		error = 5;
		return false;
	}
	if (pointCost > READ_LE_UINT16(character + 0x58)) {
		error = 6;
		return false;
	}
	return true;
}

inline bool applySpellCosts(byte *resident, uint residentSize, byte *character, uint characterSize) {
	if (!resident || residentSize < 0x10000 || !character || characterSize < 0x5e)
		return false;
	const uint16 gems = READ_LE_UINT16(character + 0x5c);
	const uint16 points = READ_LE_UINT16(character + 0x58);
	const uint16 gemCost = READ_LE_UINT16(resident + 0x9e46);
	const uint16 pointCost = READ_LE_UINT16(resident + 0x9e0c);
	WRITE_LE_UINT16(character + 0x5c, uint16(gems - gemCost));
	if (pointCost <= points)
		WRITE_LE_UINT16(character + 0x58, points - pointCost);
	WRITE_LE_UINT16(resident + 0x9e0c, 0);
	WRITE_LE_UINT16(resident + 0x9e46, 0);
	if (!resident[0x395])
		resident[0x397] = 1;
	return true;
}

inline bool awakenSpellParty(byte *resident, uint size) {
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

inline bool setSpellProtection(byte *resident, uint size, const byte *character, uint characterSize, uint16 spellId) {
	if (!resident || size < 0x10000 || !character || characterSize < 0x72 || (spellId != 13 && spellId != 59))
		return false;
	resident[spellId == 13 ? 0x3d6 : 0x3d7] = byte(character[0x71] + (spellId == 13 ? 10 : 20));
	resident[0x395] = 1;
	resident[0x39b] = 0;
	return true;
}

inline bool applyCast1Status(byte *resident, uint size, byte *character, uint characterSize,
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

inline bool applyCombatSpell(byte *resident, uint size, const byte *character, uint characterSize,
		uint16 spellId, bool &succeeded) {
	if (!resident || size < 0x10000 || !character || characterSize < 0x72)
		return false;
	succeeded = true;
	uint16 counter = 0;
	switch (spellId) {
	case 16: counter = 0x3e4; break;
	case 24: counter = 0x3e5; break;
	case 43: counter = 0x3e6; break;
	case 50: counter = 0x3e3; break;
	case 25:
		if (resident[0x59a0] & 8) succeeded = false;
		else ++resident[0x9fc8];
		return true;
	case 32:
		if (resident[0x59a0] & 1) succeeded = false;
		else ++resident[0x9fc4];
		return true;
	case 73:
		resident[0x3e7] = byte(resident[0x3e7] + (character[0x71] >> 1));
		return true;
	default:
		return false;
	}
	if (resident[counter] != 0xff) ++resident[counter];
	return true;
}

inline bool healSpellTarget(byte *resident, uint size, byte target, uint16 amount, bool &healed) {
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

inline bool rollSpellHealing(byte *resident, uint size, byte levels, uint16 &amount) {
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

inline bool raiseSpellTarget(byte *resident, uint size, byte target, bool &raised) {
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

inline bool cureSpellTarget(byte *resident, uint size, byte target, uint16 spellId, bool &cured) {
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

} // namespace Formats
} // namespace MM2
} // namespace MM

#endif
