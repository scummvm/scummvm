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

#include "common/algorithm.h"
#include "common/endian.h"
#include "common/util.h"
#include "mm/mm2/data/characters.h"
#include "mm/mm2/data/equipment.h"
#include "mm/mm2/data/monsters.h"
#include "mm/mm2/data/resident.h"
#include "mm/mm2/game/combat_rules.h"
#include "mm/mm2/game/damage.h"
#include "mm/mm2/game/encounter_rules.h"
#include "mm/mm2/game/monster_touch.h"
#include "mm/mm2/utils/random.h"

namespace MM {
namespace MM2 {
namespace Game {

static const byte kSpecialDamageReduction[] = {1, 1, 99, 1, 1, 1, 1, 1, 1, 1, 1, 99, 99, 99, 1, 0,
	1, 1, 1, 1, 1, 1, 0, 1, 0, 1, 1, 1, 1, 0, 1, 0};

static const byte kSpecialMagicChecks[] = {0, 0, 99, 0, 0, 0, 0, 0, 0, 0, 1, 99, 99, 99, 1, 1,
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0};

static const byte kSpecialResistanceFields[] = {28, 29, 99, 23, 24, 25, 26, 28, 29, 26, 21, 99, 99, 99, 26, 26,
	21, 24, 23, 0, 26, 24, 0, 23, 26, 0, 23, 0, 0, 31, 28, 0};

static const byte kAreaTargetOrders[4][8] = {
	{0, 1, 2, 3, 4, 5, 6, 7}, {7, 6, 5, 4, 3, 2, 1, 0},
	{0, 2, 4, 6, 1, 3, 5, 7}, {1, 3, 5, 7, 0, 2, 4, 6}
};

static const uint16 kMonsterSlotFields[] = {
	Data::kMonsterConditions, Data::kMonsterSpeeds, Data::kMonsterSpecialUsesLeft, Data::kMonsterActed,
	Data::kEncounterMonsterIds
};
static const byte kBaseCombatFields[] = {
	Data::kBaseMight, Data::kBaseAccuracy, Data::kBasePersonality, Data::kBaseIntelligence, Data::kBaseLevel,
	Data::kBaseSpellLevel, Data::kBaseSpeed, Data::kBaseEndurance, Data::kBaseLuck
};
static const byte kCurrentCombatFields[] = {
	Data::kCurrentMight, Data::kCurrentAccuracy, Data::kCurrentPersonality, Data::kCurrentIntelligence,
	Data::kCurrentLevel, Data::kCurrentSpellLevel, Data::kCurrentSpeed, Data::kCurrentEndurance,
	Data::kCurrentLuck
};

bool chooseFirstTarget(byte *state) {
	ResidentRandom rng(READ_LE_UINT16(&state[Data::kRandomSeed]));
	uint16 first;
	const bool valid = rng.range(1, READ_LE_UINT16(&state[Data::kPartyCount]), first);
	WRITE_LE_UINT16(&state[Data::kRandomSeed], rng.seed());
	if (!valid)
		return false;
	state[Data::kTargetPartyMember] = (byte)(first - 1);
	return true;
}

uint16 recordCombatVictory(byte *state) {
	const uint16 counter = READ_LE_UINT16(&state[Data::kBattlesWon]) + 1;
	WRITE_LE_UINT16(&state[Data::kBattlesWon], counter);
	return counter;
}

bool rollMonsterSpecial(byte *state, uint size, byte effect, byte index, bool area, byte &juggleCount) {
	if (!Game::prepareMonsterSpecial(state, size, effect))
		return false;
	juggleCount = 0;
	if (effect == 14) {
		ResidentRandom juggleRng(READ_LE_UINT16(&state[Data::kRandomSeed]));
		uint16 roll;
		if (!juggleRng.range(1, 8, roll))
			return false;
		WRITE_LE_UINT16(&state[Data::kRandomSeed], juggleRng.seed());
		juggleCount = (byte)roll;
	}
	if (effect == 9) {
		WRITE_LE_UINT16(&state[Data::kAttackDamage],
			(READ_LE_UINT16(&state[Data::kMonsterHitPoints + index * 2]) >> 1) + 1);
	} else if (effect == 29) {
		if (!Game::rollFrenzyDamage(state, size))
			return false;
	} else if (effect == 25)
		WRITE_LE_UINT16(&state[Data::kAttackDamage], 1000);
	else if (effect == 27) {
		ResidentRandom damageRng(READ_LE_UINT16(&state[Data::kRandomSeed]));
		uint16 roll;
		if (!damageRng.range(1, 15, roll))
			return false;
		WRITE_LE_UINT16(&state[Data::kRandomSeed], damageRng.seed());
		WRITE_LE_UINT16(&state[Data::kAttackDamage], roll + 1);
	} else if ((!area || effect == 14 || effect == 17 || effect == 18 || effect == 22 || effect == 26) &&
			!Game::rollSpecialDamage(state, size,
			effect == 14 ? 3 : effect == 15 || effect == 17 || effect == 18 ? 6 : effect == 22 ? 12 : effect == 26 ? 20 : effect == 21 ? 40 : 50)) return false;
	return true;
}

bool setupCombatFrontRanks(byte *resident, uint residentSize) {
	if (!resident || residentSize < 0x10000)
		return false;
	ResidentRandom rng(READ_LE_UINT16(resident + Data::kRandomSeed));
	auto roll = [&](uint16 high, uint16 &value) {
		const bool ok = rng.range(10, high, value);
		WRITE_LE_UINT16(resident + Data::kRandomSeed, rng.seed());
		return ok;
	};
	uint16 value;
	if (!resident[Data::kMonstersInMelee]) {
		if (!roll(resident[Data::kOutdoors] ? 69 : 39, value))
			return false;
		resident[Data::kMonstersInMelee] = (byte)(value / 10 + (resident[Data::kOutdoors] ? READ_LE_INT16(resident + Data::kPartyCount) / 2 : 3));
	}
	if (resident[Data::kEncounterMode] == Data::kPartySurprises)
		resident[Data::kMonstersInMelee] >>= 1;
	if (resident[Data::kEncounterMode] == Data::kMonstersSurprise)
		resident[Data::kMonstersInMelee] <<= 1;
	resident[Data::kMonstersInMelee] = MIN<byte>(resident[Data::kMonstersInMelee], MIN<byte>(resident[Data::kEncounterMonsterCount], 10));
	if (!resident[Data::kOutdoors]) {
		if (!roll(79, value))
			return false;
		resident[Data::kMembersInMelee] = (byte)((value / 10 + 3) >> 1);
	} else {
		resident[Data::kMembersInMelee] = resident[Data::kPartyCount];
		if (resident[Data::kPartyCount] >= 6) {
			if (!roll(39, value))
				return false;
			resident[Data::kMembersInMelee] = (byte)((value / 10 >> 1) + resident[Data::kPartyCount] - 2);
		}
	}
	if (resident[Data::kEncounterMode] == Data::kMonstersSurprise)
		resident[Data::kMembersInMelee] <<= 1;
	if (resident[Data::kEncounterMode] == Data::kPartySurprises) {
		if (READ_LE_INT16(resident + Data::kPartyCount) < 2)
			resident[Data::kMembersInMelee] = 2;
		--resident[Data::kMembersInMelee];
	}
	resident[Data::kMembersInMelee] = MIN<byte>(resident[Data::kMembersInMelee], resident[Data::kPartyCount]);
	return true;
}

bool setupCombatMonsterSlots(byte *resident, uint residentSize, const byte *monsters, uint monsterSize) {
	if (!resident || residentSize < 0x10000 || !monsters || monsterSize < 256 * 26)
		return false;
	for (uint i = 0; i < 11; ++i) {
		resident[Data::kMonsterSpecialUsesLeft + i] = resident[Data::kMonsterSpeeds + i] = resident[Data::kMonsterConditions + i] = 0;
		WRITE_LE_UINT16(resident + Data::kMonsterHitPoints + 2 * i, 0);
	}
	const uint count = MIN<uint>(resident[Data::kEncounterMonsterCount], 11);
	for (uint i = 0; i < count; ++i) {
		const uint id = resident[Data::kEncounterMonsterIds + i];
		if (!Data::decodeEncounterMonster(monsters + 26 * id, 26, resident, residentSize))
			return false;
		WRITE_LE_UINT16(resident + Data::kMonsterHitPoints + 2 * i, READ_LE_UINT16(resident + Data::kDecodedMonsterHitPoints));
		resident[Data::kMonsterSpeeds + i] = resident[Data::kMonsterSpeed];
		resident[Data::kMonsterSpecialUsesLeft + i] = resident[Data::kMonsterSpecialUses];
	}
	return true;
}

bool beginCombatRound(byte *resident, uint residentSize) {
	if (!resident || residentSize < 0x10000)
		return false;
	Common::fill(resident + Data::kMonsterActed, resident + Data::kFastestMemberSpeed, 0);
	Common::fill(resident + Data::kPartyActed, resident + Data::kPartyActed + 8, 0);
	ResidentRandom rng(READ_LE_UINT16(resident + Data::kRandomSeed));
	const uint count = MIN<uint>(resident[Data::kEncounterMonsterCount], 10);
	for (uint i = 0; i < count; ++i) {
		const byte status = resident[Data::kMonsterConditions + i] & 0xfe;
		if (status) {
			uint16 value;
			const bool ok = rng.range(1, resident[Data::kEncounterMonsterIds + i], value);
			WRITE_LE_UINT16(resident + Data::kRandomSeed, rng.seed());
			if (!ok)
				return false;
			resident[Data::kMonsterConditions + i] = (((byte)value & 0xfe) ^ 0xfe) & status;
		}
	}
	return true;
}

bool selectCombatNextTurn(byte *resident, uint residentSize, CombatNextTurn &turn) {
	if (!resident || residentSize < 0x10000 || resident[Data::kPartyCount] > 8)
		return false;
	resident[Data::kActingPartyMember] = resident[Data::kFastestMemberSpeed] = resident[Data::kActingMonster] = resident[Data::kFastestMonsterSpeed] = 0;
	const uint count = MIN<uint>(resident[Data::kEncounterMonsterCount], 10);
	for (uint i = 0; i < count; ++i) {
		if (!resident[Data::kMonsterActed + i] && resident[Data::kFastestMonsterSpeed] < resident[Data::kMonsterSpeeds + i]) {
			resident[Data::kFastestMonsterSpeed] = resident[Data::kMonsterSpeeds + i];
			resident[Data::kActingMonster] = i;
		}
	}
	for (uint i = 0; i < resident[Data::kPartyCount]; ++i) {
		if (resident[Data::kPartyActed + i])
			continue;
		const uint16 slot = READ_LE_UINT16(resident + Data::kPartyRosterIndices + 2 * i);
		if (slot >= 48)
			return false;
		const byte speed = resident[Data::kRoster + slot * Data::kCharacterRecordSize + Data::kCurrentSpeed];
		if (resident[Data::kFastestMemberSpeed] < speed) {
			resident[Data::kFastestMemberSpeed] = speed;
			resident[Data::kActingPartyMember] = i;
		}
	}
	if (resident[Data::kFastestMemberSpeed] && resident[Data::kFastestMemberSpeed] >= resident[Data::kFastestMonsterSpeed])
		turn = kCombatPartyTurn;
	else if (resident[Data::kFastestMonsterSpeed])
		turn = kCombatMonsterTurn;
	else
		turn = kCombatRoundDone;
	return true;
}

bool beginCombatPartyTurn(byte *resident, uint residentSize, bool &canAct) {
	if (!resident || residentSize < 0x10000 || resident[Data::kActingPartyMember] >= 8)
		return false;
	const byte index = resident[Data::kActingPartyMember];
	const uint16 slot = READ_LE_UINT16(resident + Data::kPartyRosterIndices + 2 * index);
	if (slot >= 48)
		return false;
	++resident[Data::kPartyActed + index];
	canAct = resident[Data::kRoster + slot * Data::kCharacterRecordSize + Data::kCondition] < Data::kAsleep;
	return true;
}

bool preparePartyCommands(byte *resident, uint residentSize) {
	if (!resident || residentSize < 0x10000 || resident[Data::kActingPartyMember] >= 8)
		return false;
	const byte index = resident[Data::kActingPartyMember];
	const uint16 slot = READ_LE_UINT16(resident + Data::kPartyRosterIndices + 2 * index);
	if (slot >= 48)
		return false;
	const byte *character = resident + Data::kRoster + slot * Data::kCharacterRecordSize;
	resident[0x5499] = resident[Data::kSpellcastingAvailable] = resident[Data::kMissileAttackAvailable] = resident[Data::kMeleeAttackAvailable] = 0;
	if (index < resident[Data::kMembersInMelee])
		++resident[Data::kMeleeAttackAvailable];
	if ((character[Data::kClass] == Data::kArcher || index >= resident[Data::kMembersInMelee]) && character[Data::kMissileDamageDieSides])
		++resident[Data::kMissileAttackAvailable];
	if (!(character[Data::kCondition] & Data::kSilenced) && character[Data::kCurrentSpellLevel] && READ_LE_UINT16(character + Data::kSpellPoints))
		++resident[Data::kSpellcastingAvailable];
	return true;
}

bool isPartyCommandAvailable(const byte *resident, uint residentSize, uint16 key) {
	if (!resident || residentSize < 0x10000)
		return false;
	if (key == 1 || key == 'B' || key == 'D' || key == 'P' || key == 'Q' || key == 'V' ||
			key == 'U' || key == 'E' || key == 'R') return true;
	if ((key == 'A' || key == 'F') && resident[Data::kMeleeAttackAvailable])
		return true;
	if (key == 'S' && resident[Data::kMissileAttackAvailable])
		return true;
	return key == 'C' && resident[Data::kSpellcastingAvailable];
}

bool checkCombatFinished(const byte *resident, uint residentSize, bool &finished) {
	if (!resident || residentSize < 0x10000)
		return false;
	const int16 count = READ_LE_INT16(resident + Data::kPartyCount);
	if (!resident[Data::kEncounterMonsterCount] || !count || resident[Data::kTimeDistortionCounter]) {
		finished = true;
		return true;
	}
	if (count > 8)
		return false;
	finished = true;
	for (int i = 0; i < count; ++i) {
		const uint16 slot = READ_LE_UINT16(resident + Data::kPartyRosterIndices + 2 * i);
		if (slot >= 48)
			return false;
		if (resident[Data::kRoster + slot * Data::kCharacterRecordSize + Data::kCondition] <= Data::kAsleep) {
			finished = false;
			break;
		}
	}
	return true;
}

bool attemptCombatEscape(byte *resident, uint residentSize, bool &escaped) {
	if (!resident || residentSize < 0x10000)
		return false;
	const uint16 count = READ_LE_UINT16(resident + Data::kPartyCount);
	const byte actor = resident[Data::kActingPartyMember];
	if (!count || count > 8 || actor >= count)
		return false;
	ResidentRandom rng(READ_LE_UINT16(resident + Data::kRandomSeed));
	uint16 roll;
	if (!rng.range(1, 100, roll))
		return false;
	WRITE_LE_UINT16(resident + Data::kRandomSeed, rng.seed());
	escaped = (byte)roll < resident[Data::kEscapeChance];
	if (!escaped)
		return true;
	resident[Data::kPartyMemberEscaped] = 1;
	const uint16 remaining = count - 1;
	WRITE_LE_UINT16(resident + Data::kPartyCount, remaining);
	if ((byte)remaining != actor) {
		WRITE_LE_UINT16(resident + Data::kPartyRosterIndices + actor * 2, READ_LE_UINT16(resident + Data::kPartyRosterIndices + remaining * 2));
		resident[Data::kPartyActed + actor] = resident[Data::kPartyActed + remaining];
	}
	if ((byte)remaining < resident[Data::kMembersInMelee])
		resident[Data::kMembersInMelee] = (byte)remaining;
	resident[Data::kTargetPartyMember] = 0;
	return true;
}

bool exchangeCombatParty(byte *resident, uint residentSize, byte first, byte second) {
	if (!resident || residentSize < 0x10000 || resident[Data::kPartyCount] > 8 ||
			first >= resident[Data::kPartyCount] || second >= resident[Data::kPartyCount])
		return false;
	const uint16 firstOffset = Data::kPartyRosterIndices + first * 2, secondOffset = Data::kPartyRosterIndices + second * 2;
	const uint16 savedSlot = READ_LE_UINT16(resident + firstOffset);
	WRITE_LE_UINT16(resident + firstOffset, READ_LE_UINT16(resident + secondOffset));
	WRITE_LE_UINT16(resident + secondOffset, savedSlot);
	const byte savedActed = resident[Data::kPartyActed + first];
	resident[Data::kPartyActed + first] = resident[Data::kPartyActed + second];
	resident[Data::kPartyActed + second] = savedActed;
	return true;
}

bool isMonsterSpellBlocked(byte effect, byte monsterStatus, byte mapFlags) {
	return effect >= 15 && effect <= 30 && effect != 29 && ((monsterStatus | mapFlags) & 2);
}

bool prepareMonsterSpecial(byte *resident, uint residentSize, byte effect) {
	if (!resident || residentSize < 0x10000 || effect >= 32 || resident[Data::kActingMonster] >= 10)
		return false;
	WRITE_LE_UINT16(resident + Data::kAttackDamage, 0);
	resident[Data::kCheckDamageReduction] = kSpecialDamageReduction[effect];
	resident[Data::kCheckMagicResistance] = kSpecialMagicChecks[effect];
	resident[Data::kDamageResistance] = (byte)(kSpecialResistanceFields[effect] - 17);
	if (effect < 2 || (effect > 2 && effect < 9) || effect == 24 || effect == 31) {
		const byte slot = resident[Data::kActingMonster];
		uint16 damage = READ_LE_UINT16(resident + Data::kMonsterHitPoints + slot * 2);
		if (resident[Data::kEncounterMonsterIds + slot] < 179)
			damage >>= 1;
		WRITE_LE_UINT16(resident + Data::kAttackDamage, damage ? damage : 1);
	}
	return true;
}

bool rollSpecialDamage(byte *resident, uint residentSize, uint16 sides) {
	if (!resident || residentSize < 0x10000 || resident[Data::kActingMonster] >= 10 || !sides)
		return false;
	const byte dice = resident[Data::kEncounterMonsterIds + resident[Data::kActingMonster]] >> 4;
	ResidentRandom rng(READ_LE_UINT16(resident + Data::kRandomSeed));
	uint16 damage = READ_LE_UINT16(resident + Data::kAttackDamage);
	for (byte i = 0; i < dice; ++i) {
		uint16 roll;
		if (!rng.range(1, sides, roll))
			return false;
		damage += roll;
	}
	WRITE_LE_UINT16(resident + Data::kRandomSeed, rng.seed());
	WRITE_LE_UINT16(resident + Data::kAttackDamage, (uint16)(damage * 2 + 1));
	return true;
}

bool rollFrenzyDamage(byte *resident, uint residentSize) {
	if (!resident || residentSize < 0x10000)
		return false;
	const byte dice = resident[Data::kMonsterDamageDice], sides = resident[Data::kMonsterDamageDieSides];
	if (dice && !sides)
		return false;
	ResidentRandom rng(READ_LE_UINT16(resident + Data::kRandomSeed));
	uint16 damage = READ_LE_UINT16(resident + Data::kAttackDamage);
	for (byte i = 0; i < dice; ++i) {
		uint16 roll;
		if (!rng.range(1, sides, roll))
			return false;
		damage += roll;
	}
	WRITE_LE_UINT16(resident + Data::kRandomSeed, rng.seed());
	WRITE_LE_UINT16(resident + Data::kAttackDamage, damage);
	return true;
}

bool selectSpecialArea(byte *resident, uint residentSize, byte *targets, byte &count) {
	if (!resident || residentSize < 0x10000 || !targets || resident[Data::kPartyCount] > 8)
		return false;
	for (uint i = 0; i < resident[Data::kPartyCount]; ++i) {
		if (READ_LE_UINT16(resident + Data::kPartyRosterIndices + i * 2) >= 48)
			return false;
	}
	ResidentRandom rng(READ_LE_UINT16(resident + Data::kRandomSeed));
	uint16 roll;
	if (!rng.range(1, 4, roll))
		return false;
	count = (byte)(roll + 3);
	for (uint i = 0; i < resident[Data::kPartyCount]; ++i) {
		const uint16 slot = READ_LE_UINT16(resident + Data::kPartyRosterIndices + i * 2);
		if (resident[Data::kRoster + slot * Data::kCharacterRecordSize + Data::kCondition] >= Data::kTerminalCondition)
			--count;
	}
	if (resident[Data::kPartyCount] < count)
		count = resident[Data::kPartyCount];
	if (!count)
		count = 1;
	if (!rng.range(1, 100, roll))
		return false;
	WRITE_LE_UINT16(resident + Data::kRandomSeed, rng.seed());
	const uint row = (roll > 39) + (roll > 59) + (roll > 79);
	for (uint i = 0; i < count; ++i)
		targets[i] = kAreaTargetOrders[row][i];
	return true;
}

bool juggleCombatParty(byte *resident, uint residentSize, byte swaps) {
	if (!resident || residentSize < 0x10000)
		return false;
	const uint16 count = READ_LE_UINT16(resident + Data::kPartyCount);
	if ((int16)count <= 2)
		return true;
	if (count > 8)
		return false;
	ResidentRandom rng(READ_LE_UINT16(resident + Data::kRandomSeed));
	for (byte i = 0; i < swaps; ++i) {
		uint16 first, second;
		if (!rng.range(1, count, first) || !rng.range(1, count, second))
			return false;
		const uint16 firstOffset = Data::kPartyRosterIndices + (byte)(first - 1) * 2;
		const uint16 secondOffset = Data::kPartyRosterIndices + (byte)(second - 1) * 2;
		const uint16 saved = READ_LE_UINT16(resident + secondOffset);
		WRITE_LE_UINT16(resident + secondOffset, READ_LE_UINT16(resident + firstOffset));
		WRITE_LE_UINT16(resident + firstOffset, saved);
	}
	WRITE_LE_UINT16(resident + Data::kRandomSeed, rng.seed());
	return true;
}

bool checkSpecialResist(byte *resident, uint residentSize, uint16 character) {
	if (!resident || residentSize < 0x10000)
		return false;
	ResidentRandom rng(READ_LE_UINT16(resident + Data::kRandomSeed));
	auto rollRange = [&](uint16 high, uint16 &value) {
		const bool ok = rng.range(1, high, value);
		WRITE_LE_UINT16(resident + Data::kRandomSeed, rng.seed());
		return ok;
	};
	uint16 roll;
	if (!rollRange(100, roll))
		return false;
	if (resident[Data::kCheckMagicResistance] && (byte)(resident[(uint16)(character + Data::kMagicResistance)] + resident[Data::kProtectionFromMagic]) >= (byte)roll)
		return true;
	resident[Data::kCheckMagicResistance] = 0;
	if (resident[Data::kCheckDamageReduction]) {
		uint16 saveRoll;
		if (!rollRange(100, saveRoll))
			return false;
		bool saved = (byte)saveRoll >= 95;
		if ((byte)saveRoll > 5 && (byte)saveRoll < 95) {
			const byte level = resident[(uint16)(character + Data::kBaseLevel)];
			if (!rollRange((uint16)(level + 20), saveRoll))
				return false;
			const byte luck = resident[(uint16)(character + Data::kBaseLuck)];
			uint16 offset = Data::kAttributeModifierThresholds;
			byte modifier = 0xfd;
			uint visited = 0;
			while (resident[offset] < luck) {
				++offset;
				++modifier;
				if (++visited == 0x10000)
					return false;
			}
			byte adjusted = (byte)(level + modifier);
			if (adjusted < level)
				adjusted = 2;
			saved = (byte)saveRoll <= adjusted;
		}
		resident[Data::kCheckDamageReduction] = saved ? 1 : 0;
		if (saved)
			return true;
	}
	resident[Data::kCheckDamageReduction] = 0;
	const byte offset = resident[Data::kDamageResistance];
	if (!offset || (byte)(resident[(uint16)(character + offset)] + resident[Data::kProtectionFromElements]) < (byte)roll)
		resident[Data::kDamageResistance] = 0;
	return true;
}

bool selectSpecialTarget(byte *resident, uint residentSize) {
	if (!resident || residentSize < 0x10000)
		return false;
	const uint16 count = READ_LE_UINT16(resident + Data::kPartyCount);
	if (!count || count > 8)
		return false;
	for (uint i = 0; i < count; ++i) {
		if (READ_LE_UINT16(resident + Data::kPartyRosterIndices + i * 2) >= 48)
			return false;
	}
	ResidentRandom rng(READ_LE_UINT16(resident + Data::kRandomSeed));
	uint16 roll;
	if (!rng.range(1, count, roll))
		return false;
	WRITE_LE_UINT16(resident + Data::kRandomSeed, rng.seed());
	byte candidate = (byte)(roll - 1);
	for (uint i = 0; i < count; ++i) {
		const uint16 slot = READ_LE_UINT16(resident + Data::kPartyRosterIndices + candidate * 2);
		const uint16 character = Data::kRoster + slot * Data::kCharacterRecordSize;
		resident[Data::kTargetPartyMember] = candidate;
		if (resident[character + Data::kCondition] < Data::kTerminalCondition)
			return true;
		if (++candidate >= (byte)count)
			candidate = 0;
	}
	return false;
}

bool applySpecialCondition(byte *resident, uint residentSize, uint16 character,
		byte mask, SpecialConditionResult &result) {
	if (!resident || residentSize < 0x10000)
		return false;
	if (resident[(uint16)(character + Data::kCondition)] >= Data::kTerminalCondition)
		resident[Data::kCheckMagicResistance] = 1;
	else if (!checkSpecialResist(resident, residentSize, character))
		return false;
	if (resident[Data::kCheckMagicResistance])
		result = kSpecialUnaffected;
	else if (resident[Data::kCheckDamageReduction] || resident[Data::kDamageResistance])
		result = kSpecialResisted;
	else {
		resident[(uint16)(character + Data::kCondition)] |= mask;
		result = kSpecialApplied;
	}
	return true;
}

bool applyMonsterCurse(byte *resident, uint residentSize) {
	if (!resident || residentSize < 0x10000 || resident[Data::kMonsterSpecialAttack] != 2)
		return false;
	if (!prepareMonsterSpecial(resident, residentSize, 2))
		return false;
	if (resident[Data::kPartyAttackCurse] != 0xff)
		++resident[Data::kPartyAttackCurse];
	return true;
}

bool applyPartySpecial(byte *resident, uint residentSize) {
	if (!resident || residentSize < 0x10000 || resident[Data::kMonsterSpecialAttack] < 11 || resident[Data::kMonsterSpecialAttack] > 13 ||
			resident[Data::kPartyCount] > 8)
		return false;
	const byte effect = resident[Data::kMonsterSpecialAttack];
	for (uint i = 0; i < resident[Data::kPartyCount]; ++i) {
		if (READ_LE_UINT16(resident + Data::kPartyRosterIndices + i * 2) >= 48)
			return false;
	}
	if (!prepareMonsterSpecial(resident, residentSize, effect))
		return false;
	uint16 roll = 0;
	if (effect == 13) {
		ResidentRandom rng(READ_LE_UINT16(resident + Data::kRandomSeed));
		if (!rng.range(1, 100, roll))
			return false;
		WRITE_LE_UINT16(resident + Data::kRandomSeed, rng.seed());
	}
	for (uint i = 0; i < resident[Data::kPartyCount]; ++i) {
		const uint16 slot = READ_LE_UINT16(resident + Data::kPartyRosterIndices + i * 2);
		const uint16 character = Data::kRoster + slot * Data::kCharacterRecordSize;
		if (effect == 11)
			WRITE_LE_UINT16(resident + character + Data::kSpellPoints, 0);
		else if (effect == 12) {
			if (resident[character + Data::kCurrentSpellLevel])
				--resident[character + Data::kCurrentSpellLevel];
		} else if (roll > 65) {
			if ((int16)slot < 24)
				WRITE_LE_UINT32(resident + character + Data::kGold, 0);
			else
				WRITE_LE_UINT16(resident + character + Data::kGems, 0);
		}
	}
	return true;
}

bool beginCombatMonsterTurn(byte *resident, uint residentSize, const byte *monsters,
		uint monsterSize, CombatMonsterTurnStage &stage) {
	if (!resident || residentSize < 0x10000 || !monsters || monsterSize < 256 * 26 || resident[Data::kActingMonster] >= 10)
		return false;
	const byte index = resident[Data::kActingMonster];
	resident[Data::kTargetMonster] = index;
	++resident[Data::kMonsterActed + index];
	if (!Data::decodeEncounterMonster(monsters + resident[Data::kEncounterMonsterIds + index] * 26, 26, resident, residentSize))
		return false;
	resident[Data::kSuppressMonsterTouch] = 0;
	const byte status = resident[Data::kMonsterConditions + index];
	if (status >= 0x80) {
		stage = kMonsterStatusSpell;
		return true;
	}
	if (status & 0xb0) {
		stage = kMonsterSuppressed;
		return true;
	}
	if (!resident[Data::kEntrapmentCounter] && resident[Data::kMonsterFleeThresholds + resident[Data::kMonsterFleeTier]] < resident[Data::kHighestHalfLevel]) {
		ResidentRandom rng(READ_LE_UINT16(resident + Data::kRandomSeed));
		uint16 value;
		const bool ok = rng.range(1, 100, value);
		WRITE_LE_UINT16(resident + Data::kRandomSeed, rng.seed());
		if (!ok)
			return false;
		if ((int16)value < 51) {
			resident[Data::kMonsterFled] = 1;
			stage = kMonsterFlee;
			return true;
		}
	}
	stage = kMonsterChooseAction;
	return true;
}

bool chooseMonsterAction(byte *resident, uint residentSize, CombatMonsterAction &action) {
	if (!resident || residentSize < 0x10000 || resident[Data::kActingMonster] >= 10)
		return false;
	resident[Data::kMonsterRemovalPending] = 1;
	const byte index = resident[Data::kActingMonster];
	ResidentRandom rng(READ_LE_UINT16(resident + Data::kRandomSeed));
	uint16 value;
	bool ok = rng.range(1, 100, value);
	WRITE_LE_UINT16(resident + Data::kRandomSeed, rng.seed());
	if (!ok)
		return false;
	if (!(resident[Data::kMonsterConditions + index] & 0x40) && resident[Data::kMonsterSpecialUsesLeft + index] && (byte)value <= resident[Data::kMonsterSpecialChance]) {
		--resident[Data::kMonsterSpecialUsesLeft + index];
		action = kMonsterSpecial;
		return true;
	}
	if (index < resident[Data::kMonstersInMelee]) {
		action = kMonsterMelee;
		return true;
	}
	if (!resident[Data::kMonsterHasRangedAttack]) {
		action = kMonsterAdvance;
		return true;
	}
	ok = rng.range(1, 100, value);
	WRITE_LE_UINT16(resident + Data::kRandomSeed, rng.seed());
	if (!ok)
		return false;
	action = (int16)value > 80 ? kMonsterAdvance : kMonsterRanged;
	return true;
}

bool selectCombatMeleeTarget(byte *resident, uint residentSize) {
	if (!resident || residentSize < 0x10000 || !resident[Data::kPartyCount] || resident[Data::kPartyCount] > 8)
		return false;
	bool hasTarget = false;
	for (uint i = 0; i < resident[Data::kPartyCount]; ++i) {
		const uint16 slot = READ_LE_UINT16(resident + Data::kPartyRosterIndices + 2 * i);
		if (slot >= 48)
			return false;
		if (!(resident[Data::kRoster + slot * Data::kCharacterRecordSize + Data::kCondition] & (Data::kUnconscious | Data::kTerminalCondition)))
			hasTarget = true;
	}
	if (!hasTarget)
		return false;
	byte attempts = 0;
	do {
		if (attempts < resident[Data::kMembersInMelee])
			++resident[Data::kTargetPartyMember];
		else {
			++resident[Data::kMembersInMelee];
			if (resident[Data::kPartyCount] < resident[Data::kMembersInMelee])
				resident[Data::kMembersInMelee] = resident[Data::kPartyCount];
		}
		if (resident[Data::kMembersInMelee] <= resident[Data::kTargetPartyMember])
			resident[Data::kTargetPartyMember] = 0;
		if (resident[Data::kPartyCount] <= resident[Data::kTargetPartyMember])
			resident[Data::kTargetPartyMember] = 0;
		++attempts;
		const uint16 slot = READ_LE_UINT16(resident + Data::kPartyRosterIndices + 2 * resident[Data::kTargetPartyMember]);
		if (!(resident[Data::kRoster + slot * Data::kCharacterRecordSize + Data::kCondition] & (Data::kUnconscious | Data::kTerminalCondition)))
			return true;
	} while (attempts);
	return false;
}

bool selectRandomPartyTarget(byte *resident, uint residentSize) {
	if (!resident || residentSize < 0x10000 || !READ_LE_UINT16(resident + Data::kPartyCount))
		return false;
	ResidentRandom rng(READ_LE_UINT16(resident + Data::kRandomSeed));
	uint16 value;
	const bool ok = rng.range(1, READ_LE_UINT16(resident + Data::kPartyCount), value);
	WRITE_LE_UINT16(resident + Data::kRandomSeed, rng.seed());
	if (!ok)
		return false;
	byte candidate = (byte)(value - 1);
	for (uint attempts = 0; attempts < 65536; ++attempts) {
		auto characterAddress = [&](byte index) {
			const uint16 slot = READ_LE_UINT16(resident + Data::kPartyRosterIndices + (uint)index * 2);
			return (uint16)(Data::kRoster + slot * Data::kCharacterRecordSize);
		};
		uint16 record = characterAddress(candidate);
		if (resident[(uint16)(record + Data::kCondition)] >= Data::kTerminalCondition) {
			++candidate;
			record = characterAddress(candidate);
			if (resident[Data::kPartyCount] <= candidate)
				candidate = 0;
		}
		if (resident[Data::kPartyCount] <= resident[Data::kTargetPartyMember])
			resident[Data::kTargetPartyMember] = 0;
		if (resident[(uint16)(record + Data::kCondition)] < Data::kTerminalCondition) {
			resident[Data::kTargetPartyMember] = candidate;
			return true;
		}
	}
	return false;
}

bool rollMonsterWeaponAttack(byte *resident, uint residentSize) {
	if (!resident || residentSize < 0x10000 || resident[Data::kActingMonster] >= 10 || resident[Data::kTargetPartyMember] >= 8)
		return false;
	const uint16 slot = READ_LE_UINT16(resident + Data::kPartyRosterIndices + 2 * resident[Data::kTargetPartyMember]);
	if (slot >= 48)
		return false;
	const byte *character = resident + Data::kRoster + slot * Data::kCharacterRecordSize;
	WRITE_LE_UINT16(resident + Data::kAttackDamage, 0);
	resident[Data::kAttackHits] = 0;
	resident[Data::kAttackSwings] = resident[Data::kMonsterDamageDice];
	byte threshold = resident[Data::kMonsterHitChances + (resident[Data::kEncounterMonsterIds + resident[Data::kActingMonster]] >> 4)];
	threshold = threshold < character[Data::kArmorClass] ? 5 : threshold - character[Data::kArmorClass];
	const byte status = resident[Data::kMonsterConditions + resident[Data::kActingMonster]];
	if (status & 8)
		threshold >>= 1;
	ResidentRandom rng(READ_LE_UINT16(resident + Data::kRandomSeed));
	for (uint i = 0; i < resident[Data::kAttackSwings]; ++i) {
		uint16 value;
		bool ok = rng.range(10, 1009, value);
		WRITE_LE_UINT16(resident + Data::kRandomSeed, rng.seed());
		if (!ok)
			return false;
		if ((byte)((int16)value / 10) <= threshold) {
			++resident[Data::kAttackHits];
			ok = rng.range(1, resident[Data::kMonsterDamageDieSides], value);
			WRITE_LE_UINT16(resident + Data::kRandomSeed, rng.seed());
			if (!ok)
				return false;
			WRITE_LE_UINT16(resident + Data::kAttackDamage, READ_LE_UINT16(resident + Data::kAttackDamage) + value);
		}
	}
	if (status & 4)
		WRITE_LE_UINT16(resident + Data::kAttackDamage, READ_LE_UINT16(resident + Data::kAttackDamage) >> 1);
	return true;
}

bool advanceCombatMonster(byte *resident, uint residentSize, const byte *monsters,
		uint monsterSize, CombatAdvanceResult &result) {
	if (!resident || residentSize < 0x10000 || !monsters || monsterSize < 256 * 26 ||
			resident[Data::kActingMonster] >= 10 || resident[Data::kMonstersInMelee] > 10) return false;
	const byte current = resident[Data::kActingMonster];
	if (resident[Data::kMonsterTakesFrontRank]) {
		for (byte candidate = 0; candidate < resident[Data::kMonstersInMelee]; ++candidate) {
			if (candidate == current)
				continue;
			if (!Data::decodeEncounterMonster(monsters + resident[Data::kEncounterMonsterIds + candidate] * 26, 26, resident, residentSize))
				return false;
			if (resident[Data::kMonsterTakesFrontRank])
				continue;
			for (uint i = 0; i < ARRAYSIZE(kMonsterSlotFields); ++i) {
				const byte saved = resident[kMonsterSlotFields[i] + candidate];
				resident[kMonsterSlotFields[i] + candidate] = resident[kMonsterSlotFields[i] + current];
				resident[kMonsterSlotFields[i] + current] = saved;
			}
			const uint16 hp = READ_LE_UINT16(resident + Data::kMonsterHitPoints + candidate * 2);
			WRITE_LE_UINT16(resident + Data::kMonsterHitPoints + candidate * 2, READ_LE_UINT16(resident + Data::kMonsterHitPoints + current * 2));
			WRITE_LE_UINT16(resident + Data::kMonsterHitPoints + current * 2, hp);
			resident[Data::kActingMonster] = candidate;
			result = kCombatAdvanceSwap;
			return true;
		}
	}
	if (!Data::decodeEncounterMonster(monsters + resident[Data::kEncounterMonsterIds + current] * 26, 26, resident, residentSize))
		return false;
	ResidentRandom rng(READ_LE_UINT16(resident + Data::kRandomSeed));
	uint16 value;
	const bool ok = rng.range(1, 100, value);
	WRITE_LE_UINT16(resident + Data::kRandomSeed, rng.seed());
	if (!ok)
		return false;
	result = kCombatAdvanceWait;
	if (!resident[Data::kMonstersMultiplied] && resident[Data::kMonsterMultiplies] && resident[Data::kEncounterMonsterCount] < 110 && resident[Data::kEncounterMonsterCount] > 10 &&
			resident[Data::kEncounterMonsterIds + current] == resident[Data::kReserveMonsterId]) {
		resident[Data::kEncounterMonsterCount] = (byte)(resident[Data::kEncounterMonsterCount] * 2 - 10);
		++resident[Data::kMonstersMultiplied];
		result = kCombatAdvanceExpand;
	}
	return true;
}

bool rollPartyWeaponAttack(byte *resident, uint residentSize, const byte *monsters,
		uint monsterSize, byte target, bool ranged) {
	if (!resident || residentSize < 0x10000 || !monsters || monsterSize < 256 * 26 ||
			resident[Data::kActingPartyMember] >= 8 || target >= 10) return false;
	const uint16 slot = READ_LE_UINT16(resident + Data::kPartyRosterIndices + resident[Data::kActingPartyMember] * 2);
	if (slot >= 48)
		return false;
	const byte *character = resident + Data::kRoster + slot * Data::kCharacterRecordSize;
	const byte classId = character[Data::kClass], level = character[Data::kCurrentLevel];
	if (classId >= 8 || !resident[Data::kLevelsPerAttackBonus + classId] || !resident[Data::kLevelsPerExtraSwing + classId])
		return false;
	resident[Data::kRangedAttack] = ranged;
	resident[Data::kTargetMonster] = target;
	if (!Data::decodeEncounterMonster(monsters + resident[Data::kEncounterMonsterIds + target] * 26, 26, resident, residentSize))
		return false;
	resident[Data::kWeaponHitKind] = resident[Data::kWeaponDamageBonus] = resident[Data::kWeaponDieSides] = resident[Data::kAttackHits] = 0;
	WRITE_LE_UINT16(resident + Data::kAttackDamage, 0);
	resident[Data::kLevelAttackBonus] = level / resident[Data::kLevelsPerAttackBonus + classId];
	resident[Data::kWeaponSwingCount] = level / resident[Data::kLevelsPerExtraSwing + classId] + 1;
	resident[Data::kAttackSwings] = resident[Data::kWeaponSwingCount];
	resident[Data::kWeaponDieSides] = character[Data::kMeleeDamageDieSides];
	resident[Data::kWeaponBonus] = character[Data::kMeleeWeaponBonus];
	ResidentRandom rng(READ_LE_UINT16(resident + Data::kRandomSeed));
	auto roll = [&](uint16 high, uint16 &value) {
		const bool ok = rng.range(1, high, value);
		WRITE_LE_UINT16(resident + Data::kRandomSeed, rng.seed());
		return ok;
	};
	uint16 value;
	if (ranged) {
		resident[Data::kWeaponBonus] = character[Data::kMissileWeaponBonus];
		if (classId == Data::kArcher) {
			if (!roll(MIN<byte>(level, 100), value))
				return false;
			resident[Data::kWeaponDamageBonus] = (byte)value;
		} else
			resident[Data::kWeaponDieSides] = character[Data::kMissileDamageDieSides];
	}
	resident[Data::kWeaponDamageBonus] += resident[Data::kWeaponBonus];
	auto modifier = [&](byte attribute, byte &result) {
		uint16 offset = Data::kAttributeModifierThresholds;
		result = 0xfd;
		uint visited = 0;
		while (resident[offset] < attribute) {
			++offset;
			++result;
			if (++visited == 0x10000)
				return false;
		}
		return true;
	};
	byte adjustment;
	if (!modifier(character[Data::kCurrentMight], adjustment))
		return false;
	resident[Data::kWeaponDamageBonus] += adjustment;
	if (!modifier(character[Data::kCurrentAccuracy], adjustment))
		return false;
	resident[Data::kWeaponBonus] += adjustment;
	resident[Data::kWeaponBonus] += resident[Data::kBlessCounter];
	for (uint i = 0; i < resident[Data::kWeaponSwingCount]; ++i) {
		if (!roll(100, value))
			return false;
		bool hit = (byte)value < 6;
		if ((byte)value >= 9) {
			uint16 limit = (character[Data::kCondition] & Data::kCursed ? 3 : 25) + resident[Data::kLevelAttackBonus];
			limit = MIN<uint16>(limit, 250);
			if (!roll(limit, value))
				return false;
			const uint16 attack = value + resident[Data::kWeaponBonus];
			hit = attack > 255 || (attack > 10 && (uint16)((byte)attack - resident[Data::kPartyAttackCurse]) < 0x80 &&
					resident[Data::kMonsterArmorClass] <= (byte)attack);
		}
		if (hit) {
			if (!roll(resident[Data::kWeaponDieSides], value))
				return false;
			byte damage = (byte)(value + resident[Data::kWeaponDamageBonus]);
			if (damage > 250)
				damage = 1;
			++resident[Data::kAttackHits];
			WRITE_LE_UINT16(resident + Data::kAttackDamage, READ_LE_UINT16(resident + Data::kAttackDamage) + damage);
		}
	}
	if (resident[Data::kAttackHits])
		WRITE_LE_UINT16(resident + Data::kAttackDamage, READ_LE_UINT16(resident + Data::kAttackDamage) + resident[Data::kHolyBonusCounter]);
	if (!ranged) {
		if (!roll(MIN<byte>(character[Data::kCurrentSpellLevel], 100) + 100, value))
			return false;
		if (classId == Data::kRobber && ((byte)value > 90 || (byte)value < 5)) {
			++resident[Data::kWeaponHitKind];
			WRITE_LE_UINT16(resident + Data::kAttackDamage, READ_LE_UINT16(resident + Data::kAttackDamage) << 1);
		} else if (classId == Data::kNinja && ((byte)value > 94 || (byte)value < 5)) {
			resident[Data::kWeaponHitKind] = 2;
			WRITE_LE_UINT16(resident + Data::kAttackDamage, READ_LE_UINT16(resident + Data::kAttackDamage) << 2);
		}
	}
	return true;
}

bool applyCombatMonsterDamage(byte *resident, uint residentSize, bool &lethal) {
	if (!resident || residentSize < 0x10000)
		return false;
	if (resident[Data::kTargetMonster] > 10)
		resident[Data::kTargetMonster] = 10;
	const uint index = resident[Data::kTargetMonster];
	const byte oldStatus = resident[Data::kMonsterConditions + index];
	resident[Data::kMonsterConditions + index] = ((oldStatus <= 0x80 ? 0 : oldStatus) & 0xef) | 1;
	const uint16 hp = READ_LE_UINT16(resident + Data::kMonsterHitPoints + 2 * index);
	const uint16 damage = READ_LE_UINT16(resident + Data::kAttackDamage);
	lethal = damage >= hp;
	if (!lethal)
		WRITE_LE_UINT16(resident + Data::kMonsterHitPoints + 2 * index, hp - damage);
	return true;
}

bool addCombatMonsterRewards(byte *resident, uint residentSize) {
	if (!resident || residentSize < 0x10000 || resident[Data::kTargetMonster] > 10)
		return false;
	const byte id = resident[Data::kEncounterMonsterIds + resident[Data::kTargetMonster]];
	const int16 count = READ_LE_INT16(resident + Data::kPartyCount);
	if (count > 8)
		return false;
	for (int i = 0; i < count; ++i) {
		const uint16 slot = READ_LE_UINT16(resident + Data::kPartyRosterIndices + 2 * i);
		if (slot >= 48)
			return false;
		byte *record = resident + Data::kRoster + slot * Data::kCharacterRecordSize;
		if (record[Data::kQuestTargetId] && record[Data::kQuestTargetId] == id && (record[Data::kQuestFlags] & 1))
			record[Data::kQuestFlags] |= 2;
	}
	ResidentRandom rng(READ_LE_UINT16(resident + Data::kRandomSeed));
	auto roll = [&](uint16 high, uint16 &value) {
		const bool ok = rng.range(1, high, value);
		WRITE_LE_UINT16(resident + Data::kRandomSeed, rng.seed());
		return ok;
	};
	uint16 value;
	if (resident[Data::kMonsterDropsGems]) {
		if (!roll(10, value))
			return false;
		WRITE_LE_UINT16(resident + Data::kPendingGems, READ_LE_UINT16(resident + Data::kPendingGems) + value);
	}
	const byte goldMode = resident[Data::kMonsterGoldTier];
	if (goldMode) {
		byte scale = id;
		if (goldMode == 2)
			scale >>= 4;
		if (goldMode > 2)
			scale >>= 1;
		if (!roll(scale, value))
			return false;
		scale += (byte)value;
		if (!roll(50, value))
			return false;
		if (goldMode == 1)
			scale = 0;
		WRITE_LE_UINT32(resident + Data::kPendingGold, READ_LE_UINT32(resident + Data::kPendingGold) + value + 6 + (uint16)(scale * 256));
	}
	if (resident[Data::kMonsterLootTier] && resident[Data::kLootItemTier] <= resident[Data::kMonsterLootTier]) {
		resident[Data::kLootMonsterTier] = id >> 4;
		resident[Data::kLootItemTier] = resident[Data::kMonsterLootTier];
	}
	WRITE_LE_UINT32(resident + Data::kBattleExperience, READ_LE_UINT32(resident + Data::kBattleExperience) + READ_LE_UINT32(resident + Data::kDecodedMonsterExperience));
	return true;
}

bool removeCombatMonsterSlot(byte *resident, uint residentSize) {
	if (!resident || residentSize < 0x10000 || resident[Data::kTargetMonster] > 10)
		return false;
	--resident[Data::kEncounterMonsterCount];
	resident[Data::kMonstersInMelee] = MIN<byte>(resident[Data::kMonstersInMelee], resident[Data::kEncounterMonsterCount]);
	const uint end = MIN<uint>(resident[Data::kEncounterMonsterCount], 10);
	if (resident[Data::kTargetMonster] < 10 && resident[Data::kEncounterMonsterCount]) {
		for (uint i = resident[Data::kTargetMonster]; i < end; ++i) {
			resident[Data::kMonsterConditions + i] = resident[Data::kMonsterConditions + 1 + i];
			resident[Data::kMonsterSpeeds + i] = resident[Data::kMonsterSpeeds + 1 + i];
			resident[Data::kMonsterSpecialUsesLeft + i] = resident[Data::kMonsterSpecialUsesLeft + 1 + i];
			WRITE_LE_UINT16(resident + Data::kMonsterHitPoints + 2 * i, READ_LE_UINT16(resident + 0x9fac + 2 * i));
			resident[Data::kMonsterActed + i] = resident[Data::kMonsterActed + 1 + i];
			resident[Data::kEncounterMonsterIds + i] = resident[Data::kEncounterMonsterIds + 1 + i];
		}
	}
	return true;
}

bool finishCombatReserveDeath(byte *resident, uint residentSize, bool damageKill) {
	if (!resident || residentSize < 0x10000)
		return false;
	if (resident[Data::kTargetMonster] >= 10) {
		const byte remaining = resident[Data::kEncounterMonsterCount] - 9;
		resident[Data::kEncounterMonsterCount] = 10;
		const uint32 experience = READ_LE_UINT32(resident + Data::kDecodedMonsterExperience);
		WRITE_LE_UINT32(resident + Data::kBattleExperience, READ_LE_UINT32(resident + Data::kBattleExperience) + experience * remaining);
	}
	if (damageKill)
		WRITE_LE_UINT16(resident + Data::kAttackDamage, 0xffff);
	return true;
}

bool shareCombatExperience(byte *resident, uint residentSize) {
	if (!resident || residentSize < 0x10000)
		return false;
	const int16 count = READ_LE_INT16(resident + Data::kPartyCount);
	if (count <= 0 || count > 8)
		return false;
	uint eligible = 0;
	for (int i = 0; i < count; ++i) {
		const uint16 slot = READ_LE_UINT16(resident + Data::kPartyRosterIndices + 2 * i);
		if (slot >= 48)
			return false;
		if (resident[Data::kRoster + slot * Data::kCharacterRecordSize + Data::kCondition] < Data::kTerminalCondition)
			++eligible;
	}
	const uint32 share = eligible ? READ_LE_UINT32(resident + Data::kBattleExperience) / eligible : 0;
	WRITE_LE_UINT32(resident + Data::kBattleExperience, share);
	for (int i = 0; i < count; ++i) {
		const uint16 slot = READ_LE_UINT16(resident + Data::kPartyRosterIndices + 2 * i);
		byte *record = resident + Data::kRoster + slot * Data::kCharacterRecordSize;
		if (record[Data::kCondition] < Data::kTerminalCondition)
			WRITE_LE_UINT32(record + Data::kExperience, READ_LE_UINT32(record + Data::kExperience) + share);
	}
	return true;
}

bool generateVictoryItems(byte *resident, uint residentSize) {
	if (!resident || residentSize < 0x10000)
		return false;
	ResidentRandom rng(READ_LE_UINT16(resident + Data::kRandomSeed));
	auto roll = [&](uint16 high, uint16 &value) {
		const bool ok = rng.range(1, high, value);
		WRITE_LE_UINT16(resident + Data::kRandomSeed, rng.seed());
		return ok;
	};
	uint16 value;
	if (!roll(100, value))
		return false;
	const byte count = (byte)value < 11 ? 3 : (byte)value < 46 ? 2 : (byte)value < 91 ? 1 : 0;
	for (byte slot = 0; slot < count; ++slot) {
		if (resident[Data::kLootItemTier])
			--resident[Data::kLootItemTier];
		if (resident[Data::kLootItemTier] > 2)
			resident[Data::kLootItemTier] = 2;
		if (!roll(100, value))
			return false;
		byte bucket = 0;
		while (bucket < 7 && resident[Data::kLootCategoryThresholds + bucket] < (byte)value)
			++bucket;
		if (bucket >= 7)
			return false;
		const uint table = Data::kLootCategoryRanges + bucket * 4;
		if (!roll(resident[table + 1 + resident[Data::kLootItemTier]], value))
			return false;
		const byte item = resident[table] + (byte)value;
		resident[Data::kPendingItems + slot] = item;
		const uint itemRecord = Data::itemRecordOffset(item);
		const byte charges = resident[itemRecord + Data::kItemUseEffect] ? resident[Data::kLootItemCharges + resident[Data::kLootItemTier]] : 0;
		byte bonus = 0;
		if (resident[itemRecord + Data::kItemAttributeBonus] != 0xf0 && resident[Data::kLootMonsterTier] > 1) {
			if (!roll(7, value))
				return false;
			bonus = (byte)value;
			if (resident[Data::kLootMonsterTier] < 13) {
				if (!roll(resident[Data::kLootMonsterTier], value))
					return false;
				bonus = (byte)value;
			}
			if (resident[Data::kLootMonsterTier] == 13) {
				if (!roll(21, value))
					return false;
				bonus = (byte)(value + 11);
			}
			if (bonus > 4) {
				if (!roll(100, value))
					return false;
				bonus |= (byte)value < 41 ? 0x80 : (byte)value < 71 ? 0x40 : 0xc0;
			}
		}
		resident[Data::kPendingItemAttributes + slot] = bonus;
		resident[Data::kPendingItemCharges + slot] = charges;
	}
	return true;
}

bool restoreCombatPartyState(byte *resident, uint residentSize) {
	if (!resident || residentSize < 0x10000)
		return false;
	const int16 count = READ_LE_INT16(resident + Data::kPartyCount);
	if (count > 8)
		return false;
	for (int i = 0; i < count; ++i) {
		const uint16 slot = READ_LE_UINT16(resident + Data::kPartyRosterIndices + 2 * i);
		if (slot >= 48)
			return false;
		byte *record = resident + Data::kRoster + slot * Data::kCharacterRecordSize;
		for (uint j = 0; j < ARRAYSIZE(kBaseCombatFields); ++j)
			record[kCurrentCombatFields[j]] = record[kBaseCombatFields[j]];
	}
	Common::copy(resident + Data::kPrecombatPartySlots, resident + Data::kPrecombatPartySlots + 8 * sizeof(uint16), resident + Data::kPartyRosterIndices);
	WRITE_LE_UINT16(resident + Data::kPartyCount, READ_LE_UINT16(resident + Data::kPrecombatPartyCount));
	return true;
}

bool beginVictory(byte *state) {
	state[Data::kEncounterSucceeded] = 1;
	state[Data::kPendingTreasure] = 0;
	return state[Data::kLootItemTier] || state[Data::kLootMonsterTier];
}

void advanceMeleeRank(byte *state) {
	if (state[Data::kMembersInMelee] < state[Data::kEncounterMonsterCount])
		++state[Data::kMembersInMelee];
}

BattleEnd finishCombat(byte *state, uint size) {
	if (!state[Data::kEncounterMonsterCount])
		return BattleEnd::victory;
	if ((state[Data::kPartyMemberEscaped] || state[Data::kTimeDistortionCounter]) &&
			!Game::applyPartyRetreat(state, size)) return BattleEnd::invalid;
	return BattleEnd::leave;
}

bool isWeaponImmune(const byte *state, const byte *character) {
	const byte restriction = state[Data::kMonsterSexRestriction];
	return (restriction && character[Data::kSex] == (byte)(restriction - 1)) || state[Data::kMonsterWeaponImmunity];
}

bool rollAttackVerb(byte *state, uint16 &verbIndex) {
	ResidentRandom verbRng(READ_LE_UINT16(&state[Data::kRandomSeed]));
	const bool validVerb = verbRng.range(1, 8, verbIndex);
	WRITE_LE_UINT16(&state[Data::kRandomSeed], verbRng.seed());
	return validVerb;
}

byte selectWeaponMode(byte *state, bool ranged) {
	state[Data::kRangedAttack] = ranged;
	return MIN<byte>(ranged ? state[Data::kEncounterMonsterCount] : state[Data::kMonstersInMelee], 10);
}

bool applyMonsterTouch(byte *state, uint size, uint16 record, TouchKind kind, bool &applied) {
	return kind == TouchKind::theft ?
		Game::resolveTheftTouch(state, size, record, applied) :
		kind == TouchKind::drain ? Game::resolveDrainTouch(state, size, record, applied) :
		kind == TouchKind::item ? Game::resolveItemTouch(state, size, record, applied) :
		Game::resolveStatusTouch(state, size, record, applied);
}

TouchKind monsterTouchKind(byte effect) {
	const bool theft = effect == Game::kTouchStealGold || effect == Game::kTouchStealGems || (effect >= Game::kTouchStealFood && effect <= Game::kTouchStealValuables);
	const bool drain = effect >= Game::kTouchAgeOneYear && effect <= Game::kTouchDrainExperience;
	const bool item = effect == Game::kTouchDestroyItem || effect == Game::kTouchDestroyBackpack || effect == Game::kTouchScrambleItems;
	return theft ? TouchKind::theft : drain ? TouchKind::drain : item ? TouchKind::item : TouchKind::status;
}

MonsterSpecialKind monsterSpecialKind(byte effect) {
	const bool area = effect < 2 || (effect >= 3 && effect <= 9) || effect == 14 || effect == 17 ||
		effect == 18 || effect == 22 || effect == 24 || effect == 26 || effect == 29 || effect == 31;
	if (area)
		return MonsterSpecialKind::area;
	if (effect == 2)
		return MonsterSpecialKind::curse;
	if (effect >= 11 && effect <= 13)
		return MonsterSpecialKind::party;
	if (effect == 15 || effect == 21 || effect == 23 || effect == 25 || effect == 27)
		return MonsterSpecialKind::damage;
	return effect < 32 ? MonsterSpecialKind::condition : MonsterSpecialKind::invalid;
}

bool finishAreaDamage(byte *state, uint16 record) {
	state[Data::kSuppressMonsterTouch] = 1;
	return state[record + Data::kCondition] >= Data::kUnconscious;
}

bool finishMonsterAction(byte *state) {
	state[Data::kRangedAttack] = 0;
	const bool highlighted = state[Data::kMonsterRemovalPending] != 0;
	state[Data::kMonsterRemovalPending] = 0;
	return highlighted;
}

void finishMonsterFlight(byte *state) {
	state[Data::kMonsterFled] = 0;
}

bool loadAdvancedMonster(byte *state, uint size, const byte *monsters, uint monsterSize, byte moved) {
	state[Data::kMonsterRemovalPending] = 1;
	const uint id = state[Data::kEncounterMonsterIds + moved];
	return (id + 1) * 26 <= monsterSize && Data::decodeEncounterMonster(monsters + id * 26, 26, state, size);
}

void resetBattleFlags(byte *state) {
	state[Data::kMonsterFled] = 0;
	state[Data::kMonsterRemovalPending] = 0;
}

bool applyMonsterAttack(byte *state, uint size, uint16 record, uint16 damage, bool rangedAttack) {
	state[Data::kSuppressMonsterTouch] = 0;
	if (state[Data::kPowerShieldCounter])
		damage >>= 1;
	if (!rangedAttack && state[Data::kShieldCounter])
		damage >>= 1;
	WRITE_LE_UINT16(&state[Data::kAttackDamage], damage);
	byte reduction = 0, magic = 0, resistance = 0xff;
	if (!Game::applyCharacterDamage(state, size,
			record, damage, reduction, magic, resistance)) return false;
	return true;
}

bool beginMonsterAttack(byte *state, uint size, bool rangedAttack, uint16 &record, uint16 &verb) {
	state[Data::kRangedAttack] = rangedAttack;
	if (rangedAttack && !Game::selectRandomPartyTarget(state, size))
		return false;
	state[Data::kSpellStatusMode] = 0;
	if ((!rangedAttack && !Game::selectCombatMeleeTarget(state, size)) ||
			!Game::rollMonsterWeaponAttack(state, size))
		return false;
	const uint target = state[Data::kTargetPartyMember];
	const uint16 slot = READ_LE_UINT16(&state[Data::kPartyRosterIndices + target * 2]);
	if (slot >= 48)
		return false;
	record = Data::kRoster + slot * Data::kCharacterRecordSize;
	verb = 0;
	uint length = 0;
	while (length < Data::kCharacterRecordSize && state[record + length])
		++length;
	if (length == Data::kCharacterRecordSize)
		return false;
	return rangedAttack || rollAttackVerb(state, verb);
}

bool loadLastVisibleMonster(byte *state, uint size, const byte *monsters, uint monsterSize) {
	const byte count = state[Data::kEncounterMonsterCount];
	if (!count)
		return true;
	const uint id = state[Data::kEncounterMonsterIds + MIN<byte>(count - 1, 10)];
	return (id + 1) * 26 <= monsterSize && Data::decodeEncounterMonster(monsters + id * 26, 26, state, size);
}

byte *actingPartyMember(byte *state) {
	const byte index = state[Data::kActingPartyMember];
	if (index >= 8 || index >= READ_LE_UINT16(&state[Data::kPartyCount]))
		return nullptr;
	const uint16 slot = READ_LE_UINT16(&state[Data::kPartyRosterIndices + index * 2]);
	return slot < 48 ? state + Data::kRoster + slot * Data::kCharacterRecordSize : nullptr;
}

} // namespace Game
} // namespace MM2
} // namespace MM
