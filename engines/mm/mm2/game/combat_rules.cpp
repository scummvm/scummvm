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

#include "mm/mm2/game/combat_rules.h"
#include "common/algorithm.h"
#include "common/endian.h"
#include "common/util.h"
#include "mm/mm2/data/monsters.h"
#include "mm/mm2/utils/random.h"

namespace MM {
namespace MM2 {
namespace Game {

bool setupCombatFrontRanks(byte *resident, uint residentSize) {
	if (!resident || residentSize < 0x10000)
		return false;
	ResidentRandom rng(READ_LE_UINT16(resident + 0x4a14));
	auto roll = [&](uint16 high, uint16 &value) {
		const bool ok = rng.range(10, high, value);
		WRITE_LE_UINT16(resident + 0x4a14, rng.seed());
		return ok;
	};
	uint16 value;
	if (!resident[0x9fc5]) {
		if (!roll(resident[0x39d] ? 69 : 39, value)) return false;
		resident[0x9fc5] = byte(value / 10 + (resident[0x39d] ? int16(READ_LE_UINT16(resident + 0x426)) / 2 : 3));
	}
	if (resident[0x415] == 2) resident[0x9fc5] >>= 1;
	if (resident[0x415] == 3) resident[0x9fc5] <<= 1;
	resident[0x9fc5] = MIN<byte>(resident[0x9fc5], MIN<byte>(resident[0x508], 10));
	if (!resident[0x39d]) {
		if (!roll(79, value)) return false;
		resident[0x549d] = byte((value / 10 + 3) >> 1);
	} else {
		resident[0x549d] = resident[0x426];
		if (resident[0x426] >= 6) {
			if (!roll(39, value)) return false;
			resident[0x549d] = byte((value / 10 >> 1) + resident[0x426] - 2);
		}
	}
	if (resident[0x415] == 3) resident[0x549d] <<= 1;
	if (resident[0x415] == 2) {
		if (int16(READ_LE_UINT16(resident + 0x426)) < 2) resident[0x549d] = 2;
		--resident[0x549d];
	}
	resident[0x549d] = MIN<byte>(resident[0x549d], resident[0x426]);
	return true;
}

bool setupCombatMonsterSlots(byte *resident, uint residentSize, const byte *monsters, uint monsterSize) {
	if (!resident || residentSize < 0x10000 || !monsters || monsterSize < 256 * 26)
		return false;
	for (uint i = 0; i < 11; ++i) {
		resident[0x9f9e + i] = resident[0x9f92 + i] = resident[0x9f86 + i] = 0;
		WRITE_LE_UINT16(resident + 0x9faa + 2 * i, 0);
	}
	const uint count = MIN<uint>(resident[0x508], 11);
	for (uint i = 0; i < count; ++i) {
		const uint id = resident[0x9680 + i];
		if (!Data::decodeEncounterMonster(monsters + 26 * id, 26, resident, residentSize)) return false;
		WRITE_LE_UINT16(resident + 0x9faa + 2 * i, READ_LE_UINT16(resident + 0x9e40));
		resident[0x9f92 + i] = resident[0x9e2f];
		resident[0x9f9e + i] = resident[0x9e26];
	}
	return true;
}

bool beginCombatRound(byte *resident, uint residentSize) {
	if (!resident || residentSize < 0x10000)
		return false;
	Common::fill(resident + 0x5480, resident + 0x548a, 0);
	Common::fill(resident + 0x548c, resident + 0x5494, 0);
	ResidentRandom rng(READ_LE_UINT16(resident + 0x4a14));
	const uint count = MIN<uint>(resident[0x508], 10);
	for (uint i = 0; i < count; ++i) {
		const byte status = resident[0x9f86 + i] & 0xfe;
		if (status) {
			uint16 value;
			const bool ok = rng.range(1, resident[0x9680 + i], value);
			WRITE_LE_UINT16(resident + 0x4a14, rng.seed());
			if (!ok) return false;
			resident[0x9f86 + i] = ((byte(value) & 0xfe) ^ 0xfe) & status;
		}
	}
	return true;
}

bool selectCombatNextTurn(byte *resident, uint residentSize, CombatNextTurn &turn) {
	if (!resident || residentSize < 0x10000 || resident[0x426] > 8)
		return false;
	resident[0x9fd2] = resident[0x548a] = resident[0x9fd0] = resident[0x54a5] = 0;
	const uint count = MIN<uint>(resident[0x508], 10);
	for (uint i = 0; i < count; ++i) {
		if (!resident[0x5480 + i] && resident[0x54a5] < resident[0x9f92 + i]) {
			resident[0x54a5] = resident[0x9f92 + i];
			resident[0x9fd0] = i;
		}
	}
	for (uint i = 0; i < resident[0x426]; ++i) {
		if (resident[0x548c + i]) continue;
		const uint16 slot = READ_LE_UINT16(resident + 0x416 + 2 * i);
		if (slot >= 48) return false;
		const byte speed = resident[0x7e20 + slot * 0x82 + 0x6e];
		if (resident[0x548a] < speed) {
			resident[0x548a] = speed;
			resident[0x9fd2] = i;
		}
	}
	if (resident[0x548a] && resident[0x548a] >= resident[0x54a5])
		turn = kCombatPartyTurn;
	else if (resident[0x54a5])
		turn = kCombatMonsterTurn;
	else
		turn = kCombatRoundDone;
	return true;
}

bool beginCombatPartyTurn(byte *resident, uint residentSize, bool &canAct) {
	if (!resident || residentSize < 0x10000 || resident[0x9fd2] >= 8)
		return false;
	const byte index = resident[0x9fd2];
	const uint16 slot = READ_LE_UINT16(resident + 0x416 + 2 * index);
	if (slot >= 48) return false;
	++resident[0x548c + index];
	canAct = resident[0x7e20 + slot * 0x82 + 0x26] < 0x10;
	return true;
}

bool preparePartyCommands(byte *resident, uint residentSize) {
	if (!resident || residentSize < 0x10000 || resident[0x9fd2] >= 8)
		return false;
	const byte index = resident[0x9fd2];
	const uint16 slot = READ_LE_UINT16(resident + 0x416 + 2 * index);
	if (slot >= 48) return false;
	const byte *character = resident + 0x7e20 + slot * 0x82;
	resident[0x5499] = resident[0x54a0] = resident[0x548b] = resident[0x5495] = 0;
	if (index < resident[0x549d]) ++resident[0x5495];
	if ((character[0x0f] == 2 || index >= resident[0x549d]) && character[0x4e]) ++resident[0x548b];
	if (!(character[0x26] & 2) && character[0x72] && READ_LE_UINT16(character + 0x58)) ++resident[0x54a0];
	return true;
}

bool isPartyCommandAvailable(const byte *resident, uint residentSize, uint16 key) {
	if (!resident || residentSize < 0x10000) return false;
	if (key == 1 || key == 'B' || key == 'D' || key == 'P' || key == 'Q' || key == 'V' ||
			key == 'U' || key == 'E' || key == 'R') return true;
	if ((key == 'A' || key == 'F') && resident[0x5495]) return true;
	if (key == 'S' && resident[0x548b]) return true;
	return key == 'C' && resident[0x54a0];
}

bool checkCombatFinished(const byte *resident, uint residentSize, bool &finished) {
	if (!resident || residentSize < 0x10000) return false;
	const int16 count = int16(READ_LE_UINT16(resident + 0x426));
	if (!resident[0x508] || !count || resident[0x9fc8]) {
		finished = true;
		return true;
	}
	if (count > 8) return false;
	finished = true;
	for (int i = 0; i < count; ++i) {
		const uint16 slot = READ_LE_UINT16(resident + 0x416 + 2 * i);
		if (slot >= 48) return false;
		if (resident[0x7e20 + slot * 0x82 + 0x26] <= 0x10) {
			finished = false;
			break;
		}
	}
	return true;
}

bool attemptCombatEscape(byte *resident, uint residentSize, bool &escaped) {
	if (!resident || residentSize < 0x10000) return false;
	const uint16 count = READ_LE_UINT16(resident + 0x426);
	const byte actor = resident[0x9fd2];
	if (!count || count > 8 || actor >= count) return false;
	ResidentRandom rng(READ_LE_UINT16(resident + 0x4a14));
	uint16 roll;
	if (!rng.range(1, 100, roll)) return false;
	WRITE_LE_UINT16(resident + 0x4a14, rng.seed());
	escaped = byte(roll) < resident[0x5993];
	if (!escaped) return true;
	resident[0x547e] = 1;
	const uint16 remaining = count - 1;
	WRITE_LE_UINT16(resident + 0x426, remaining);
	if (byte(remaining) != actor) {
		WRITE_LE_UINT16(resident + 0x416 + actor * 2, READ_LE_UINT16(resident + 0x416 + remaining * 2));
		resident[0x548c + actor] = resident[0x548c + remaining];
	}
	if (byte(remaining) < resident[0x549d]) resident[0x549d] = byte(remaining);
	resident[0x9fcf] = 0;
	return true;
}

bool exchangeCombatParty(byte *resident, uint residentSize, byte first, byte second) {
	if (!resident || residentSize < 0x10000 || resident[0x426] > 8 ||
			first >= resident[0x426] || second >= resident[0x426])
		return false;
	const uint16 firstOffset = 0x416 + first * 2, secondOffset = 0x416 + second * 2;
	const uint16 savedSlot = READ_LE_UINT16(resident + firstOffset);
	WRITE_LE_UINT16(resident + firstOffset, READ_LE_UINT16(resident + secondOffset));
	WRITE_LE_UINT16(resident + secondOffset, savedSlot);
	const byte savedActed = resident[0x548c + first];
	resident[0x548c + first] = resident[0x548c + second];
	resident[0x548c + second] = savedActed;
	return true;
}

bool isMonsterSpellBlocked(byte effect, byte monsterStatus, byte mapFlags) {
	return effect >= 15 && effect <= 30 && effect != 29 && ((monsterStatus | mapFlags) & 2);
}

bool prepareMonsterSpecial(byte *resident, uint residentSize, byte effect) {
	if (!resident || residentSize < 0x10000 || effect >= 32 || resident[0x9fd0] >= 10)
		return false;
	static const byte reduction[] = {1,1,99,1,1,1,1,1,1,1,1,99,99,99,1,0,
		1,1,1,1,1,1,0,1,0,1,1,1,1,0,1,0};
	static const byte magic[] = {0,0,99,0,0,0,0,0,0,0,1,99,99,99,1,1,
		1,1,1,1,1,1,1,1,1,1,1,1,1,0,1,0};
	static const byte resistance[] = {28,29,99,23,24,25,26,28,29,26,21,99,99,99,26,26,
		21,24,23,0,26,24,0,23,26,0,23,0,0,31,28,0};
	WRITE_LE_UINT16(resident + 0x9fd4, 0);
	resident[0x54ac] = reduction[effect];
	resident[0x54a8] = magic[effect];
	resident[0x54ad] = byte(resistance[effect] - 17);
	if (effect < 2 || (effect > 2 && effect < 9) || effect == 24 || effect == 31) {
		const byte slot = resident[0x9fd0];
		uint16 damage = READ_LE_UINT16(resident + 0x9faa + slot * 2);
		if (resident[0x9680 + slot] < 179) damage >>= 1;
		WRITE_LE_UINT16(resident + 0x9fd4, damage ? damage : 1);
	}
	return true;
}

bool rollSpecialDamage(byte *resident, uint residentSize, uint16 sides) {
	if (!resident || residentSize < 0x10000 || resident[0x9fd0] >= 10 || !sides)
		return false;
	const byte dice = resident[0x9680 + resident[0x9fd0]] >> 4;
	ResidentRandom rng(READ_LE_UINT16(resident + 0x4a14));
	uint16 damage = READ_LE_UINT16(resident + 0x9fd4);
	for (byte i = 0; i < dice; ++i) {
		uint16 roll;
		if (!rng.range(1, sides, roll)) return false;
		damage += roll;
	}
	WRITE_LE_UINT16(resident + 0x4a14, rng.seed());
	WRITE_LE_UINT16(resident + 0x9fd4, uint16(damage * 2 + 1));
	return true;
}

bool rollFrenzyDamage(byte *resident, uint residentSize) {
	if (!resident || residentSize < 0x10000) return false;
	const byte dice = resident[0x9e2e], sides = resident[0x9e2d];
	if (dice && !sides) return false;
	ResidentRandom rng(READ_LE_UINT16(resident + 0x4a14));
	uint16 damage = READ_LE_UINT16(resident + 0x9fd4);
	for (byte i = 0; i < dice; ++i) {
		uint16 roll;
		if (!rng.range(1, sides, roll)) return false;
		damage += roll;
	}
	WRITE_LE_UINT16(resident + 0x4a14, rng.seed());
	WRITE_LE_UINT16(resident + 0x9fd4, damage);
	return true;
}

bool selectSpecialArea(byte *resident, uint residentSize, byte *targets, byte &count) {
	if (!resident || residentSize < 0x10000 || !targets || resident[0x426] > 8) return false;
	for (uint i = 0; i < resident[0x426]; ++i)
		if (READ_LE_UINT16(resident + 0x416 + i * 2) >= 48) return false;
	ResidentRandom rng(READ_LE_UINT16(resident + 0x4a14));
	uint16 roll;
	if (!rng.range(1, 4, roll)) return false;
	count = byte(roll + 3);
	for (uint i = 0; i < resident[0x426]; ++i) {
		const uint16 slot = READ_LE_UINT16(resident + 0x416 + i * 2);
		if (resident[0x7e20 + slot * 0x82 + 0x26] >= 0x80) --count;
	}
	if (resident[0x426] < count) count = resident[0x426];
	if (!count) count = 1;
	if (!rng.range(1, 100, roll)) return false;
	WRITE_LE_UINT16(resident + 0x4a14, rng.seed());
	const uint row = (roll > 39) + (roll > 59) + (roll > 79);
	static const byte orders[4][8] = {
		{0,1,2,3,4,5,6,7}, {7,6,5,4,3,2,1,0},
		{0,2,4,6,1,3,5,7}, {1,3,5,7,0,2,4,6}
	};
	for (uint i = 0; i < count; ++i) targets[i] = orders[row][i];
	return true;
}

bool juggleCombatParty(byte *resident, uint residentSize, byte swaps) {
	if (!resident || residentSize < 0x10000) return false;
	const uint16 count = READ_LE_UINT16(resident + 0x426);
	if (int16(count) <= 2) return true;
	if (count > 8) return false;
	ResidentRandom rng(READ_LE_UINT16(resident + 0x4a14));
	for (byte i = 0; i < swaps; ++i) {
		uint16 first, second;
		if (!rng.range(1, count, first) || !rng.range(1, count, second)) return false;
		const uint16 firstOffset = 0x416 + byte(first - 1) * 2;
		const uint16 secondOffset = 0x416 + byte(second - 1) * 2;
		const uint16 saved = READ_LE_UINT16(resident + secondOffset);
		WRITE_LE_UINT16(resident + secondOffset, READ_LE_UINT16(resident + firstOffset));
		WRITE_LE_UINT16(resident + firstOffset, saved);
	}
	WRITE_LE_UINT16(resident + 0x4a14, rng.seed());
	return true;
}

bool checkSpecialResist(byte *resident, uint residentSize, uint16 character) {
	if (!resident || residentSize < 0x10000) return false;
	ResidentRandom rng(READ_LE_UINT16(resident + 0x4a14));
	auto rollRange = [&](uint16 high, uint16 &value) {
		const bool ok = rng.range(1, high, value);
		WRITE_LE_UINT16(resident + 0x4a14, rng.seed());
		return ok;
	};
	uint16 roll;
	if (!rollRange(100, roll)) return false;
	if (resident[0x54a8] && byte(resident[uint16(character + 0x16)] + resident[0x3d6]) >= byte(roll))
		return true;
	resident[0x54a8] = 0;
	if (resident[0x54ac]) {
		uint16 saveRoll;
		if (!rollRange(100, saveRoll)) return false;
		bool saved = byte(saveRoll) >= 95;
		if (byte(saveRoll) > 5 && byte(saveRoll) < 95) {
			const byte level = resident[uint16(character + 0x20)];
			if (!rollRange(uint16(level + 20), saveRoll)) return false;
			const byte luck = resident[uint16(character + 0x15)];
			uint16 offset = 0x4d84;
			byte modifier = 0xfd;
			uint visited = 0;
			while (resident[offset] < luck) {
				++offset; ++modifier;
				if (++visited == 0x10000) return false;
			}
			byte adjusted = byte(level + modifier);
			if (adjusted < level) adjusted = 2;
			saved = byte(saveRoll) <= adjusted;
		}
		resident[0x54ac] = saved ? 1 : 0;
		if (saved) return true;
	}
	resident[0x54ac] = 0;
	const byte offset = resident[0x54ad];
	if (!offset || byte(resident[uint16(character + offset)] + resident[0x3d7]) < byte(roll))
		resident[0x54ad] = 0;
	return true;
}

bool selectSpecialTarget(byte *resident, uint residentSize) {
	if (!resident || residentSize < 0x10000) return false;
	const uint16 count = READ_LE_UINT16(resident + 0x426);
	if (!count || count > 8) return false;
	for (uint i = 0; i < count; ++i)
		if (READ_LE_UINT16(resident + 0x416 + i * 2) >= 48) return false;
	ResidentRandom rng(READ_LE_UINT16(resident + 0x4a14));
	uint16 roll;
	if (!rng.range(1, count, roll)) return false;
	WRITE_LE_UINT16(resident + 0x4a14, rng.seed());
	byte candidate = byte(roll - 1);
	for (uint i = 0; i < count; ++i) {
		const uint16 slot = READ_LE_UINT16(resident + 0x416 + candidate * 2);
		const uint16 character = 0x7e20 + slot * 0x82;
		resident[0x9fcf] = candidate;
		if (resident[character + 0x26] < 0x80) return true;
		if (++candidate >= byte(count)) candidate = 0;
	}
	return false;
}

bool applySpecialCondition(byte *resident, uint residentSize, uint16 character,
		byte mask, SpecialConditionResult &result) {
	if (!resident || residentSize < 0x10000) return false;
	if (resident[uint16(character + 0x26)] >= 0x80)
		resident[0x54a8] = 1;
	else if (!checkSpecialResist(resident, residentSize, character))
		return false;
	if (resident[0x54a8]) result = kSpecialUnaffected;
	else if (resident[0x54ac] || resident[0x54ad]) result = kSpecialResisted;
	else {
		resident[uint16(character + 0x26)] |= mask;
		result = kSpecialApplied;
	}
	return true;
}

bool applyMonsterCurse(byte *resident, uint residentSize) {
	if (!resident || residentSize < 0x10000 || resident[0x9e24] != 2)
		return false;
	if (!prepareMonsterSpecial(resident, residentSize, 2)) return false;
	if (resident[0x3db] != 0xff)
		++resident[0x3db];
	return true;
}

bool applyPartySpecial(byte *resident, uint residentSize) {
	if (!resident || residentSize < 0x10000 || resident[0x9e24] < 11 || resident[0x9e24] > 13 ||
			resident[0x426] > 8)
		return false;
	const byte effect = resident[0x9e24];
	for (uint i = 0; i < resident[0x426]; ++i)
		if (READ_LE_UINT16(resident + 0x416 + i * 2) >= 48) return false;
	if (!prepareMonsterSpecial(resident, residentSize, effect)) return false;
	uint16 roll = 0;
	if (effect == 13) {
		ResidentRandom rng(READ_LE_UINT16(resident + 0x4a14));
		if (!rng.range(1, 100, roll)) return false;
		WRITE_LE_UINT16(resident + 0x4a14, rng.seed());
	}
	for (uint i = 0; i < resident[0x426]; ++i) {
		const uint16 slot = READ_LE_UINT16(resident + 0x416 + i * 2);
		const uint16 character = 0x7e20 + slot * 0x82;
		if (effect == 11) WRITE_LE_UINT16(resident + character + 0x58, 0);
		else if (effect == 12) {
			if (resident[character + 0x72]) --resident[character + 0x72];
		} else if (roll > 65) {
			if (int16(slot) < 24) WRITE_LE_UINT32(resident + character + 0x66, 0);
			else WRITE_LE_UINT16(resident + character + 0x5c, 0);
		}
	}
	return true;
}

bool beginCombatMonsterTurn(byte *resident, uint residentSize, const byte *monsters,
		uint monsterSize, CombatMonsterTurnStage &stage) {
	if (!resident || residentSize < 0x10000 || !monsters || monsterSize < 256 * 26 || resident[0x9fd0] >= 10)
		return false;
	const byte index = resident[0x9fd0];
	resident[0x9fce] = index;
	++resident[0x5480 + index];
	if (!Data::decodeEncounterMonster(monsters + resident[0x9680 + index] * 26, 26, resident, residentSize))
		return false;
	resident[0x9fd1] = 0;
	const byte status = resident[0x9f86 + index];
	if (status >= 0x80) { stage = kMonsterStatusSpell; return true; }
	if (status & 0xb0) { stage = kMonsterSuppressed; return true; }
	if (!resident[0x9fc4] && resident[0x1036 + resident[0x9e2a]] < resident[0xfc2]) {
		ResidentRandom rng(READ_LE_UINT16(resident + 0x4a14));
		uint16 value;
		const bool ok = rng.range(1, 100, value);
		WRITE_LE_UINT16(resident + 0x4a14, rng.seed());
		if (!ok) return false;
		if (int16(value) < 51) { stage = kMonsterFlee; return true; }
	}
	stage = kMonsterChooseAction;
	return true;
}

bool chooseMonsterAction(byte *resident, uint residentSize, CombatMonsterAction &action) {
	if (!resident || residentSize < 0x10000 || resident[0x9fd0] >= 10) return false;
	const byte index = resident[0x9fd0];
	ResidentRandom rng(READ_LE_UINT16(resident + 0x4a14));
	uint16 value;
	bool ok = rng.range(1, 100, value);
	WRITE_LE_UINT16(resident + 0x4a14, rng.seed());
	if (!ok) return false;
	if (!(resident[0x9f86 + index] & 0x40) && resident[0x9f9e + index] && byte(value) <= resident[0x9e25]) {
		--resident[0x9f9e + index];
		action = kMonsterSpecial;
		return true;
	}
	if (index < resident[0x9fc5]) { action = kMonsterMelee; return true; }
	if (!resident[0x9e32]) { action = kMonsterAdvance; return true; }
	ok = rng.range(1, 100, value);
	WRITE_LE_UINT16(resident + 0x4a14, rng.seed());
	if (!ok) return false;
	action = int16(value) > 80 ? kMonsterAdvance : kMonsterRanged;
	return true;
}

bool selectCombatMeleeTarget(byte *resident, uint residentSize) {
	if (!resident || residentSize < 0x10000 || !resident[0x426] || resident[0x426] > 8) return false;
	bool hasTarget = false;
	for (uint i = 0; i < resident[0x426]; ++i) {
		const uint16 slot = READ_LE_UINT16(resident + 0x416 + 2 * i);
		if (slot >= 48) return false;
		if (!(resident[0x7e20 + slot * 0x82 + 0x26] & 0xc0)) hasTarget = true;
	}
	if (!hasTarget) return false;
	byte attempts = 0;
	do {
		if (attempts < resident[0x549d]) ++resident[0x9fcf];
		else {
			++resident[0x549d];
			if (resident[0x426] < resident[0x549d]) resident[0x549d] = resident[0x426];
		}
		if (resident[0x549d] <= resident[0x9fcf]) resident[0x9fcf] = 0;
		if (resident[0x426] <= resident[0x9fcf]) resident[0x9fcf] = 0;
		++attempts;
		const uint16 slot = READ_LE_UINT16(resident + 0x416 + 2 * resident[0x9fcf]);
		if (!(resident[0x7e20 + slot * 0x82 + 0x26] & 0xc0)) return true;
	} while (attempts);
	return false;
}

bool selectRandomPartyTarget(byte *resident, uint residentSize) {
	if (!resident || residentSize < 0x10000 || !READ_LE_UINT16(resident + 0x426)) return false;
	ResidentRandom rng(READ_LE_UINT16(resident + 0x4a14));
	uint16 value;
	const bool ok = rng.range(1, READ_LE_UINT16(resident + 0x426), value);
	WRITE_LE_UINT16(resident + 0x4a14, rng.seed());
	if (!ok) return false;
	byte candidate = byte(value - 1);
	for (uint attempts = 0; attempts < 65536; ++attempts) {
		auto characterAddress = [&](byte index) {
			const uint16 slot = READ_LE_UINT16(resident + 0x416 + uint(index) * 2);
			return uint16(0x7e20 + slot * 0x82);
		};
		uint16 record = characterAddress(candidate);
		if (resident[uint16(record + 0x26)] >= 0x80) {
			++candidate;
			record = characterAddress(candidate);
			if (resident[0x426] <= candidate) candidate = 0;
		}
		if (resident[0x426] <= resident[0x9fcf]) resident[0x9fcf] = 0;
		if (resident[uint16(record + 0x26)] < 0x80) {
			resident[0x9fcf] = candidate;
			return true;
		}
	}
	return false;
}

bool rollMonsterWeaponAttack(byte *resident, uint residentSize) {
	if (!resident || residentSize < 0x10000 || resident[0x9fd0] >= 10 || resident[0x9fcf] >= 8)
		return false;
	const uint16 slot = READ_LE_UINT16(resident + 0x416 + 2 * resident[0x9fcf]);
	if (slot >= 48) return false;
	const byte *character = resident + 0x7e20 + slot * 0x82;
	WRITE_LE_UINT16(resident + 0x9fd4, 0);
	resident[0x549a] = 0;
	resident[0x549c] = resident[0x9e2e];
	byte threshold = resident[0x103a + (resident[0x9680 + resident[0x9fd0]] >> 4)];
	threshold = threshold < character[0x24] ? 5 : threshold - character[0x24];
	const byte status = resident[0x9f86 + resident[0x9fd0]];
	if (status & 8) threshold >>= 1;
	ResidentRandom rng(READ_LE_UINT16(resident + 0x4a14));
	for (uint i = 0; i < resident[0x549c]; ++i) {
		uint16 value;
		bool ok = rng.range(10, 1009, value);
		WRITE_LE_UINT16(resident + 0x4a14, rng.seed());
		if (!ok) return false;
		if (byte(int16(value) / 10) <= threshold) {
			++resident[0x549a];
			ok = rng.range(1, resident[0x9e2d], value);
			WRITE_LE_UINT16(resident + 0x4a14, rng.seed());
			if (!ok) return false;
			WRITE_LE_UINT16(resident + 0x9fd4, READ_LE_UINT16(resident + 0x9fd4) + value);
		}
	}
	if (status & 4) WRITE_LE_UINT16(resident + 0x9fd4, READ_LE_UINT16(resident + 0x9fd4) >> 1);
	return true;
}

bool advanceCombatMonster(byte *resident, uint residentSize, const byte *monsters,
		uint monsterSize, CombatAdvanceResult &result) {
	if (!resident || residentSize < 0x10000 || !monsters || monsterSize < 256 * 26 ||
			resident[0x9fd0] >= 10 || resident[0x9fc5] > 10) return false;
	const byte current = resident[0x9fd0];
	if (resident[0x9e35]) {
		for (byte candidate = 0; candidate < resident[0x9fc5]; ++candidate) {
			if (candidate == current) continue;
			if (!Data::decodeEncounterMonster(monsters + resident[0x9680 + candidate] * 26, 26, resident, residentSize)) return false;
			if (resident[0x9e35]) continue;
			static const uint16 offsets[] = {0x9f86, 0x9f92, 0x9f9e, 0x5480, 0x9680};
			for (uint i = 0; i < ARRAYSIZE(offsets); ++i) {
				const byte saved = resident[offsets[i] + candidate];
				resident[offsets[i] + candidate] = resident[offsets[i] + current];
				resident[offsets[i] + current] = saved;
			}
			const uint16 hp = READ_LE_UINT16(resident + 0x9faa + candidate * 2);
			WRITE_LE_UINT16(resident + 0x9faa + candidate * 2, READ_LE_UINT16(resident + 0x9faa + current * 2));
			WRITE_LE_UINT16(resident + 0x9faa + current * 2, hp);
			resident[0x9fd0] = candidate;
			result = kCombatAdvanceSwap;
			return true;
		}
	}
	if (!Data::decodeEncounterMonster(monsters + resident[0x9680 + current] * 26, 26, resident, residentSize)) return false;
	ResidentRandom rng(READ_LE_UINT16(resident + 0x4a14));
	uint16 value;
	const bool ok = rng.range(1, 100, value);
	WRITE_LE_UINT16(resident + 0x4a14, rng.seed());
	if (!ok) return false;
	result = kCombatAdvanceWait;
	if (!resident[0x5498] && resident[0x9e3f] && resident[0x508] < 110 && resident[0x508] > 10 &&
			resident[0x9680 + current] == resident[0x968a]) {
		resident[0x508] = byte(resident[0x508] * 2 - 10);
		++resident[0x5498];
		result = kCombatAdvanceExpand;
	}
	return true;
}

bool rollPartyWeaponAttack(byte *resident, uint residentSize, const byte *monsters,
		uint monsterSize, byte target, bool ranged) {
	if (!resident || residentSize < 0x10000 || !monsters || monsterSize < 256 * 26 ||
			resident[0x9fd2] >= 8 || target >= 10) return false;
	const uint16 slot = READ_LE_UINT16(resident + 0x416 + resident[0x9fd2] * 2);
	if (slot >= 48) return false;
	const byte *character = resident + 0x7e20 + slot * 0x82;
	const byte classId = character[0x0f], level = character[0x71];
	if (classId >= 8 || !resident[0x1012 + classId] || !resident[0x101a + classId]) return false;
	resident[0x54a4] = ranged;
	resident[0x9fce] = target;
	if (!Data::decodeEncounterMonster(monsters + resident[0x9680 + target] * 26, 26, resident, residentSize)) return false;
	resident[0x5496] = resident[0x54a1] = resident[0x549f] = resident[0x549a] = 0;
	WRITE_LE_UINT16(resident + 0x9fd4, 0);
	resident[0x54a2] = level / resident[0x1012 + classId];
	resident[0x549b] = level / resident[0x101a + classId] + 1;
	resident[0x549c] = resident[0x549b];
	resident[0x549f] = character[0x4c];
	resident[0x54a3] = character[0x4d];
	ResidentRandom rng(READ_LE_UINT16(resident + 0x4a14));
	auto roll = [&](uint16 high, uint16 &value) {
		const bool ok = rng.range(1, high, value);
		WRITE_LE_UINT16(resident + 0x4a14, rng.seed());
		return ok;
	};
	uint16 value;
	if (ranged) {
		resident[0x54a3] = character[0x4f];
		if (classId == 2) {
			if (!roll(MIN<byte>(level, 100), value)) return false;
			resident[0x54a1] = byte(value);
		} else resident[0x549f] = character[0x4e];
	}
	resident[0x54a1] += resident[0x54a3];
	auto modifier = [&](byte attribute, byte &result) {
		uint16 offset = 0x4d84;
		result = 0xfd;
		uint visited = 0;
		while (resident[offset] < attribute) {
			++offset; ++result;
			if (++visited == 0x10000) return false;
		}
		return true;
	};
	byte adjustment;
	if (!modifier(character[0x6b], adjustment)) return false;
	resident[0x54a1] += adjustment;
	if (!modifier(character[0x6f], adjustment)) return false;
	resident[0x54a3] += adjustment;
	resident[0x54a3] += resident[0x3e3];
	for (uint i = 0; i < resident[0x549b]; ++i) {
		if (!roll(100, value)) return false;
		bool hit = byte(value) < 6;
		if (byte(value) >= 9) {
			uint16 limit = (character[0x26] & 1 ? 3 : 25) + resident[0x54a2];
			limit = MIN<uint16>(limit, 250);
			if (!roll(limit, value)) return false;
			const uint16 attack = value + resident[0x54a3];
			hit = attack > 255 || (attack > 10 && uint16(byte(attack) - resident[0x3db]) < 0x80 &&
					resident[0x9e2c] <= byte(attack));
		}
		if (hit) {
			if (!roll(resident[0x549f], value)) return false;
			byte damage = byte(value + resident[0x54a1]);
			if (damage > 250) damage = 1;
			++resident[0x549a];
			WRITE_LE_UINT16(resident + 0x9fd4, READ_LE_UINT16(resident + 0x9fd4) + damage);
		}
	}
	if (resident[0x549a])
		WRITE_LE_UINT16(resident + 0x9fd4, READ_LE_UINT16(resident + 0x9fd4) + resident[0x3e7]);
	if (!ranged) {
		if (!roll(MIN<byte>(character[0x72], 100) + 100, value)) return false;
		if (classId == 5 && (byte(value) > 90 || byte(value) < 5)) {
			++resident[0x5496];
			WRITE_LE_UINT16(resident + 0x9fd4, READ_LE_UINT16(resident + 0x9fd4) << 1);
		} else if (classId == 6 && (byte(value) > 94 || byte(value) < 5)) {
			resident[0x5496] = 2;
			WRITE_LE_UINT16(resident + 0x9fd4, READ_LE_UINT16(resident + 0x9fd4) << 2);
		}
	}
	return true;
}

bool applyCombatMonsterDamage(byte *resident, uint residentSize, bool &lethal) {
	if (!resident || residentSize < 0x10000) return false;
	if (resident[0x9fce] > 10) resident[0x9fce] = 10;
	const uint index = resident[0x9fce];
	const byte oldStatus = resident[0x9f86 + index];
	resident[0x9f86 + index] = ((oldStatus <= 0x80 ? 0 : oldStatus) & 0xef) | 1;
	const uint16 hp = READ_LE_UINT16(resident + 0x9faa + 2 * index);
	const uint16 damage = READ_LE_UINT16(resident + 0x9fd4);
	lethal = damage >= hp;
	if (!lethal) WRITE_LE_UINT16(resident + 0x9faa + 2 * index, hp - damage);
	return true;
}

bool addCombatMonsterRewards(byte *resident, uint residentSize) {
	if (!resident || residentSize < 0x10000 || resident[0x9fce] > 10) return false;
	const byte id = resident[0x9680 + resident[0x9fce]];
	const int16 count = int16(READ_LE_UINT16(resident + 0x426));
	if (count > 8) return false;
	for (int i = 0; i < count; ++i) {
		const uint16 slot = READ_LE_UINT16(resident + 0x416 + 2 * i);
		if (slot >= 48) return false;
		byte *record = resident + 0x7e20 + slot * 0x82;
		if (record[0x78] && record[0x78] == id && (record[0x7c] & 1)) record[0x7c] |= 2;
	}
	ResidentRandom rng(READ_LE_UINT16(resident + 0x4a14));
	auto roll = [&](uint16 high, uint16 &value) {
		const bool ok = rng.range(1, high, value);
		WRITE_LE_UINT16(resident + 0x4a14, rng.seed());
		return ok;
	};
	uint16 value;
	if (resident[0x9e22]) {
		if (!roll(10, value)) return false;
		WRITE_LE_UINT16(resident + 0x695a, READ_LE_UINT16(resident + 0x695a) + value);
	}
	const byte goldMode = resident[0x9e21];
	if (goldMode) {
		byte scale = id;
		if (goldMode == 2) scale >>= 4;
		if (goldMode > 2) scale >>= 1;
		if (!roll(scale, value)) return false;
		scale += byte(value);
		if (!roll(50, value)) return false;
		if (goldMode == 1) scale = 0;
		WRITE_LE_UINT32(resident + 0x695c, READ_LE_UINT32(resident + 0x695c) + value + 6 + uint16(scale * 256));
	}
	if (resident[0x9e23] && resident[0x5494] <= resident[0x9e23]) {
		resident[0x5497] = id >> 4;
		resident[0x5494] = resident[0x9e23];
	}
	WRITE_LE_UINT32(resident + 0xfbe, READ_LE_UINT32(resident + 0xfbe) + READ_LE_UINT32(resident + 0x9e42));
	return true;
}

bool removeCombatMonsterSlot(byte *resident, uint residentSize) {
	if (!resident || residentSize < 0x10000 || resident[0x9fce] > 10) return false;
	--resident[0x508];
	resident[0x9fc5] = MIN<byte>(resident[0x9fc5], resident[0x508]);
	const uint end = MIN<uint>(resident[0x508], 10);
	if (resident[0x9fce] < 10 && resident[0x508]) {
		for (uint i = resident[0x9fce]; i < end; ++i) {
			resident[0x9f86 + i] = resident[0x9f87 + i];
			resident[0x9f92 + i] = resident[0x9f93 + i];
			resident[0x9f9e + i] = resident[0x9f9f + i];
			WRITE_LE_UINT16(resident + 0x9faa + 2 * i, READ_LE_UINT16(resident + 0x9fac + 2 * i));
			resident[0x5480 + i] = resident[0x5481 + i];
			resident[0x9680 + i] = resident[0x9681 + i];
		}
	}
	return true;
}

bool finishCombatReserveDeath(byte *resident, uint residentSize, bool damageKill) {
	if (!resident || residentSize < 0x10000) return false;
	if (resident[0x9fce] >= 10) {
		const byte remaining = resident[0x508] - 9;
		resident[0x508] = 10;
		const uint32 experience = READ_LE_UINT32(resident + 0x9e42);
		WRITE_LE_UINT32(resident + 0xfbe, READ_LE_UINT32(resident + 0xfbe) + experience * remaining);
	}
	if (damageKill)
		WRITE_LE_UINT16(resident + 0x9fd4, 0xffff);
	return true;
}

bool shareCombatExperience(byte *resident, uint residentSize) {
	if (!resident || residentSize < 0x10000) return false;
	const int16 count = int16(READ_LE_UINT16(resident + 0x426));
	if (count <= 0 || count > 8) return false;
	uint eligible = 0;
	for (int i = 0; i < count; ++i) {
		const uint16 slot = READ_LE_UINT16(resident + 0x416 + 2 * i);
		if (slot >= 48) return false;
		if (resident[0x7e20 + slot * 0x82 + 0x26] < 0x80) ++eligible;
	}
	const uint32 share = eligible ? READ_LE_UINT32(resident + 0xfbe) / eligible : 0;
	WRITE_LE_UINT32(resident + 0xfbe, share);
	for (int i = 0; i < count; ++i) {
		const uint16 slot = READ_LE_UINT16(resident + 0x416 + 2 * i);
		byte *record = resident + 0x7e20 + slot * 0x82;
		if (record[0x26] < 0x80)
			WRITE_LE_UINT32(record + 0x62, READ_LE_UINT32(record + 0x62) + share);
	}
	return true;
}

bool generateVictoryItems(byte *resident, uint residentSize) {
	if (!resident || residentSize < 0x10000) return false;
	ResidentRandom rng(READ_LE_UINT16(resident + 0x4a14));
	auto roll = [&](uint16 high, uint16 &value) {
		const bool ok = rng.range(1, high, value);
		WRITE_LE_UINT16(resident + 0x4a14, rng.seed());
		return ok;
	};
	uint16 value;
	if (!roll(100, value)) return false;
	const byte count = byte(value) < 11 ? 3 : byte(value) < 46 ? 2 : byte(value) < 91 ? 1 : 0;
	for (byte slot = 0; slot < count; ++slot) {
		if (resident[0x5494]) --resident[0x5494];
		if (resident[0x5494] > 2) resident[0x5494] = 2;
		if (!roll(100, value)) return false;
		byte bucket = 0;
		while (bucket < 7 && resident[0x10ea + bucket] < byte(value)) ++bucket;
		if (bucket >= 7) return false;
		const uint table = 0x10f6 + bucket * 4;
		if (!roll(resident[table + 1 + resident[0x5494]], value)) return false;
		const byte item = resident[table] + byte(value);
		resident[0x6950 + slot] = item;
		const uint itemRecord = 0x6960 + uint(item) * 20;
		const byte charges = resident[itemRecord + 15] ? resident[0x10f2 + resident[0x5494]] : 0;
		byte bonus = 0;
		if (resident[itemRecord + 14] != 0xf0 && resident[0x5497] > 1) {
			if (!roll(7, value)) return false;
			bonus = byte(value);
			if (resident[0x5497] < 13) {
				if (!roll(resident[0x5497], value)) return false;
				bonus = byte(value);
			}
			if (resident[0x5497] == 13) {
				if (!roll(21, value)) return false;
				bonus = byte(value + 11);
			}
			if (bonus > 4) {
				if (!roll(100, value)) return false;
				bonus |= byte(value) < 41 ? 0x80 : byte(value) < 71 ? 0x40 : 0xc0;
			}
		}
		resident[0x6953 + slot] = bonus;
		resident[0x6956 + slot] = charges;
	}
	return true;
}

bool restoreCombatPartyState(byte *resident, uint residentSize) {
	if (!resident || residentSize < 0x10000) return false;
	const int16 count = int16(READ_LE_UINT16(resident + 0x426));
	if (count > 8) return false;
	static const byte source[] = {0x10, 0x14, 0x12, 0x11, 0x20, 0x23, 0x13, 0x27, 0x15};
	static const byte destination[] = {0x6b, 0x6f, 0x6d, 0x6c, 0x71, 0x72, 0x6e, 0x73, 0x70};
	for (int i = 0; i < count; ++i) {
		const uint16 slot = READ_LE_UINT16(resident + 0x416 + 2 * i);
		if (slot >= 48) return false;
		byte *record = resident + 0x7e20 + slot * 0x82;
		for (uint j = 0; j < ARRAYSIZE(source); ++j) record[destination[j]] = record[source[j]];
	}
	Common::copy(resident + 0x5976, resident + 0x5986, resident + 0x416);
	WRITE_LE_UINT16(resident + 0x426, READ_LE_UINT16(resident + 0x5974));
	return true;
}

} // namespace Game
} // namespace MM2
} // namespace MM
