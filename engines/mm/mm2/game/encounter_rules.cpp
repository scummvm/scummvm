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
#include "common/algorithm.h"
#include "common/endian.h"
#include "common/util.h"
#include "mm/mm2/data/characters.h"
#include "mm/mm2/data/monsters.h"
#include "mm/mm2/data/party.h"
#include "mm/mm2/data/resident.h"
#include "mm/mm2/game/encounter_rules.h"
#include "mm/mm2/game/treasure.h"
#include "mm/mm2/game/treasure.h"
#include "mm/mm2/utils/random.h"

namespace MM {
namespace MM2 {
namespace Game {

static const uint16 kEncounterResetFields[] = {
	Data::kDivineInterventionUsed, Data::kEncounterSucceeded, Data::kLootMonsterTier, Data::kLootItemTier,
	Data::kPartyMemberEscaped, Data::kMembersInMelee, Data::kMonstersInMelee, Data::kMonstersMultiplied,
	Data::kTurnUndeadUsed, Data::kSpellIncludesReserves, Data::kSpellEncasementKind, Data::kEntrapmentCounter,
	Data::kTimeDistortionCounter, Data::kFrenzyUsed, Data::kFrenzyBypassesResistance
};

void cycleDisposition(byte *resident) {
	if (++resident[Data::kDisposition] >= kDispositionCount)
		resident[Data::kDisposition] = 0;
}

bool prepareEncounterReaction(byte *resident, uint size) {
	byte thievery;
	if (!getAveragePartyThievery(resident, size, thievery))
		return false;
	resident[Data::kEncounterThievery] = thievery;
	return true;
}

bool rollEncounterReaction(byte *resident, uint16 &roll) {
	return residentRandomRange(resident, 1, 100, roll);
}

bool resolveEncounterAction(byte *state, uint size, uint16 &key, uint16 &roll) {
	if (key == 'H') {
		if ((byte)roll < state[Data::kEncounterThievery]) {
			state[Data::kEncounterSucceeded] = 1;
			key = 'S';
		} else {
			key = 'A';
		}
	}
	if (key == 'R') {
		if (state[Data::kEncounterMode] != Data::kPartySurprises) {
			if (!residentRandomRange(state, 1, 100, roll))
				return false;
			if ((byte)roll >= state[Data::kEscapeChance])
				key = 'A';
		}
		if (key == 'R') {
			if (!Game::applyPartyRetreat(state, size))
				return false;
			key = 'S';
		}
	}
	return true;
}

bool saveEncounterParty(byte *state, uint size) {
	Common::copy(state + Data::kPartyRosterIndices, state + Data::kPartyCount, state + Data::kPrecombatPartySlots);
	WRITE_LE_UINT16(state + Data::kPrecombatPartyCount, READ_LE_UINT16(state + Data::kPartyCount));
	return clearPendingTreasure(state, size);
}

bool applyPartyRetreat(byte *resident, uint residentSize) {
	if (!resident || residentSize < 0x10000)
		return false;
	const int16 partyCount = Data::partyMemberCount(resident);
	if (!resident[Data::kTimeDistortionCounter]) {
		if (partyCount > 8)
			return false;
		for (int i = 0; i < partyCount; ++i) {
			if (READ_LE_UINT16(resident + Data::kPartyRosterIndices + i * 2) >= 48)
				return false;
		}
	}
	resident[Data::kPlayX] = resident[Data::kMapEntryPosition] & 0x0f;
	resident[Data::kPlayY] = resident[Data::kMapEntryPosition] >> 4;
	if (!clearPendingTreasure(resident, residentSize))
		return false;
	WRITE_LE_UINT16(resident + Data::kBattleRetreatCount, READ_LE_UINT16(resident + Data::kBattleRetreatCount) + 1);
	WRITE_LE_UINT16(resident + 0x6050, 1);
	if (!resident[Data::kTimeDistortionCounter]) {
		for (int i = 0; i < partyCount; ++i) {
			const uint16 slot = READ_LE_UINT16(resident + Data::kPartyRosterIndices + i * 2);
			byte &condition = resident[Data::kRoster + slot * Data::kCharacterRecordSize + Data::kCondition];
			if (condition >= Data::kAsleep)
				condition = Data::kDead;
		}
	}
	return true;
}

bool resolveBribe(byte *resident, uint residentSize, uint32 amount,
		byte threshold, byte roll, uint16 &choice) {
	if (!resident || residentSize < 0x10000 || choice < '1' || choice > '3')
		return false;
	if (!amount)
		return true;
	if (choice != '2' && amount < resident[Data::kEncounterMonsterIds]) {
		choice = 'A';
		return true;
	}
	const uint16 preference = choice == '1' ? Data::kMonsterAcceptsFood : choice == '2' ? Data::kMonsterAcceptsGold : Data::kMonsterAcceptsGems;
	bool paid = false;
	if (resident[preference] && threshold <= roll) {
		const bool valid = choice == '1' ? Data::deductPartyFood(resident, residentSize, amount, paid) :
			choice == '2' ? Data::deductPartyGold(resident, residentSize, amount, paid) :
			Data::deductPartyGems(resident, residentSize, amount, paid);
		if (!valid)
			return false;
	}
	choice = paid ? 'S' : 'A';
	if (paid)
		resident[Data::kEncounterSucceeded] = 1;
	return true;
}

bool finishLostParty(byte *resident, uint residentSize, PlayEncounterServices &services) {
	if (!resident || residentSize <= Data::kMapEntryPosition)
		return false;
	resident[Data::kPlayX] = resident[Data::kMapEntryPosition] & 15;
	resident[Data::kPlayY] = resident[Data::kMapEntryPosition] >> 4;
	return services.refreshBoundary() && services.redrawScreen();
}

bool processRandomEncounter(byte *resident, uint residentSize, PlayEncounterServices &services) {
	if (!resident || residentSize <= Data::kReserveMonsterId)
		return false;
	if (resident[Data::kCurrentCellFlags] >= 0x80)
		return true;
	uint16 roll;
	if (!residentRandomRange(resident, 1, resident[Data::kEncounterRollRange], roll))
		return false;
	byte encounter = (byte)roll;
	if (READ_LE_UINT16(resident + 0x6050) || resident[Data::kEncounterSucceeded])
		encounter = 0;
	byte encounterType = 0;
	const bool outdoor = resident[Data::kOutdoors] == 1;
	const byte terrainMode = resident[Data::kLoadedTerrainId];
	if (encounter == 1 && outdoor && terrainMode == 10) {
		const uint16 tileOffset = (uint16)(Data::kMapWalls + resident[Data::kPlayX] + (uint16)resident[Data::kPlayY] * 16);
		if (tileOffset >= residentSize)
			return false;
		const byte sprite = resident[Data::kTerrainSpriteClasses + (resident[tileOffset] & 0x1f)];
		if (sprite == 4) {
			if (!residentRandomRange(resident, 1, 5, roll))
				return false;
			encounterType = (byte)roll;
			encounter = 2;
		} else {
			encounter = 0;
		}
	} else if (encounter != 1) {
		encounter = 0;
	}
	if (encounter) {
		for (uint i = 0; i < 11; ++i)
			resident[Data::kEncounterMonsterIds + i] = 0;
		resident[Data::kEncounterMonsterCount] = resident[Data::kEncounterMode] = 0;
		if (encounter == 2) {
			for (uint i = 0; i < (uint)(6 - encounterType); ++i)
				resident[Data::kEncounterMonsterIds + i] = (byte)(encounterType - 0x1f);
		}
		return services.startEncounter();
	}
	if (outdoor && terrainMode != 10) {
		const uint16 tileOffset = (uint16)(Data::kMapWalls + resident[Data::kPlayX] + (uint16)resident[Data::kPlayY] * 16);
		int16 skillCount;
		if (tileOffset >= residentSize)
			return false;
		const byte sprite = resident[Data::kTerrainSpriteClasses + (resident[tileOffset] & 0x1f)];
		if (sprite == 4) {
			if (!Data::countPartySecondarySkill(resident, residentSize, 12, skillCount))
				return false;
			if (!skillCount) {
				if (!residentRandomRange(resident, 1, 60, roll))
					return false;
				if (roll < 10) {
					if (!services.showLostMessageAndWait())
						return false;
					return services.isTurnSuspended() || finishLostParty(resident, residentSize, services);
				}
			}
		}
	}
	return true;
}

bool setupEncounterState(byte *resident, uint residentSize, byte &savedDisplayMode) {
	if (!resident || residentSize < 0x10000)
		return false;
	for (uint i = 0; i < ARRAYSIZE(kEncounterResetFields); ++i)
		resident[kEncounterResetFields[i]] = 0;
	WRITE_LE_UINT16(resident + 0xfc0, 0);
	WRITE_LE_UINT16(resident + Data::kBattleExperience, 0);
	savedDisplayMode = resident[Data::kPanelMode];
	return true;
}

bool countSeededMonsters(byte *resident, uint residentSize) {
	if (!resident || residentSize <= Data::kReserveMonsterId)
		return false;
	byte count = 0;
	while (count < 10 && resident[Data::kEncounterMonsterIds + count])
		++count;
	if (resident[Data::kReserveMonsterId])
		count += resident[Data::kEncounterMonsterCount];
	resident[Data::kEncounterMonsterCount] = count;
	return true;
}

bool getAveragePartyThievery(const byte *resident, uint residentSize, byte &average) {
	if (!resident || residentSize < 0x10000)
		return false;
	const int16 count = Data::partyMemberCount(resident);
	if (count <= 0 || count > 8)
		return false;
	uint16 sum = 0;
	for (int i = 0; i < count; ++i) {
		const uint16 slot = READ_LE_UINT16(resident + Data::kPartyRosterIndices + i * 2);
		if (slot >= 48)
			return false;
		sum += resident[Data::kRoster + slot * Data::kCharacterRecordSize + Data::kThievery];
	}
	average = MIN<uint16>(sum / (uint16)count, 255);
	return true;
}

bool calculateCombatSurprise(byte *resident, uint residentSize) {
	if (!resident || residentSize <= Data::kEncounterThievery)
		return false;
	if (resident[Data::kEncounterMode])
		return true;
	ResidentRandom rng(READ_LE_UINT16(resident + Data::kRandomSeed));
	uint16 roll;
	const bool ok = rng.range(1, 100, roll);
	WRITE_LE_UINT16(resident + Data::kRandomSeed, rng.seed());
	if (!ok)
		return false;
	if ((byte)roll < 41 && (byte)roll <= resident[Data::kEncounterThievery])
		resident[Data::kEncounterMode] = Data::kPartySurprises;
	else if (!resident[Data::kGuardDog] && (byte)roll > 89)
		resident[Data::kEncounterMode] = Data::kMonstersSurprise;
	return true;
}

bool calculateEncounterBudget(byte *resident, uint residentSize) {
	if (!resident || residentSize < 0x10000)
		return false;
	const int16 partyCount = Data::partyMemberCount(resident);
	if (partyCount > 8)
		return false;
	uint32 budget = 0;
	byte maximumHalfLevel = 0;
	for (int i = 0; i < partyCount; ++i) {
		const uint16 slot = READ_LE_UINT16(resident + Data::kPartyRosterIndices + i * 2);
		if (slot >= 48)
			return false;
		const byte *character = resident + Data::kRoster + slot * Data::kCharacterRecordSize;
		budget += READ_LE_UINT16(character + Data::kCurrentMaxHitPoints);
		maximumHalfLevel = MAX<byte>(maximumHalfLevel, character[Data::kCurrentLevel] >> 1);
	}
	budget >>= 3;
	if (resident[Data::kDisposition] == 0)
		budget >>= 2;
	if (resident[Data::kDisposition] == 1)
		budget >>= 1;
	if (resident[Data::kDisposition] == 3)
		budget <<= 1;
	WRITE_LE_UINT32(resident + Data::kEncounterBudget, budget);
	resident[Data::kHighestHalfLevel] = maximumHalfLevel;
	return true;
}

bool encounterLimitReached(byte *resident) {
	const byte count = resident[Data::kEncounterMonsterCount];
	const uint visible = MIN<uint>(count, 10);
	uint32 total = 0;
	for (uint i = 0; i < visible; ++i)
		total += (resident[Data::kEncounterMonsterIds + i] >> 4) + 1;
	if (count > 10)
		total += (count - 10) * ((resident[Data::kReserveMonsterId] >> 4) + 1);
	resident[Data::kEncounterLimitReached] = total >= READ_LE_UINT32(resident + Data::kEncounterBudget) ||
		count >= resident[Data::kMapMonsterLimit] || count >= 250;
	return resident[Data::kEncounterLimitReached] != 0;
}

bool appendRandomMonsterGroup(byte *resident, uint residentSize,
		const byte *monsters, uint monsterSize) {
	if (!resident || residentSize < 0x10000 || !monsters || monsterSize < 256 * 26)
		return false;
	ResidentRandom rng(READ_LE_UINT16(resident + Data::kRandomSeed));
	auto roll = [&](uint16 max, uint16 &value) {
		const bool ok = rng.range(1, max, value);
		WRITE_LE_UINT16(resident + Data::kRandomSeed, rng.seed());
		return ok;
	};
	byte tierLimit = resident[(uint16)(Data::kDispositionTierBonuses + resident[Data::kDisposition])] + resident[Data::kHighestHalfLevel] + 1;
	uint16 value;
	if (!roll(100, value))
		return false;
	const byte bucket = value < 61 ? 0 : value < 81 ? 1 : value < 96 ? 2 : 3;
	tierLimit += bucket;
	if (tierLimit > 13)
		tierLimit = 14;
	if (!roll(tierLimit, value))
		return false;
	byte tier = MIN<byte>((byte)value, resident[Data::kMaximumMonsterTier]);
	tier = MAX<byte>(tier, resident[Data::kMinimumMonsterTier]);
	if (!roll(16, value))
		return false;
	const byte monsterId = (byte)((tier - 1) * 16 + value - 1);
	if (!Data::decodeEncounterMonster(monsters + monsterId * 26, 26, resident, residentSize))
		return false;
	if (!roll(resident[Data::kMonsterGroupSize], value))
		return false;
	byte remaining = (byte)value;
	if (resident[Data::kEncounterMonsterCount] < 11) {
		do {
			const byte index = resident[Data::kEncounterMonsterCount];
			WRITE_LE_UINT16(resident + Data::kEncounterMonsterCount, READ_LE_UINT16(resident + Data::kEncounterMonsterCount) + 1);
			resident[Data::kEncounterMonsterIds + index] = monsterId;
			if (resident[Data::kEncounterMonsterCount] >= 11)
				break;
			--remaining;
		} while (remaining);
	}
	remaining = MIN<byte>(remaining, 0xf0);
	resident[Data::kEncounterMonsterCount] += remaining;
	if (resident[Data::kEncounterMonsterCount] < remaining)
		resident[Data::kEncounterMonsterCount] = 0xfa;
	return true;
}

bool prepareCombatEncounter(byte *resident, uint residentSize, const byte *monsters,
		uint monsterSize, byte &savedDisplayMode) {
	if (!monsters || monsterSize < 256 * 26 ||
			!setupEncounterState(resident, residentSize, savedDisplayMode) ||
			!countSeededMonsters(resident, residentSize) ||
			!calculateEncounterBudget(resident, residentSize))
		return false;
	if (resident[Data::kEncounterMode] < Data::kFixedEncounter) {
		while (!encounterLimitReached(resident)) {
			if (!appendRandomMonsterGroup(resident, residentSize, monsters, monsterSize))
				return false;
		}
	} else {
		resident[Data::kEncounterMode] -= Data::kFixedEncounter;
	}
	if (!resident[Data::kEncounterMonsterCount]) {
		++resident[Data::kEncounterMonsterCount];
		ResidentRandom rng(READ_LE_UINT16(resident + Data::kRandomSeed));
		uint16 value;
		const bool ok = rng.range(1, 16, value);
		WRITE_LE_UINT16(resident + Data::kRandomSeed, rng.seed());
		if (!ok)
			return false;
		resident[Data::kEncounterMonsterIds] = (byte)(value - 1);
	}
	return true;
}

} // namespace Game
} // namespace MM2
} // namespace MM
