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

#include "mm/mm2/utils/random.h"
#include "mm/mm2/data/monsters.h"
#include "common/util.h"
#include "common/algorithm.h"
#include "common/endian.h"
#include "mm/mm2/data/party.h"
#include "mm/mm2/game/encounter_rules.h"
#include "mm/mm2/game/treasure.h"

namespace MM {
namespace MM2 {
namespace Game {

bool applyPartyRetreat(byte *resident, uint residentSize) {
	if (!resident || residentSize < 0x10000)
		return false;
	const int16 partyCount = int16(READ_LE_UINT16(resident + 0x426));
	if (!resident[0x9fc8]) {
		if (partyCount > 8)
			return false;
		for (int i = 0; i < partyCount; ++i)
			if (READ_LE_UINT16(resident + 0x416 + i * 2) >= 48)
				return false;
	}
	resident[0x393] = resident[0x5994] & 0x0f;
	resident[0x394] = resident[0x5994] >> 4;
	if (!clearPendingTreasure(resident, residentSize))
		return false;
	WRITE_LE_UINT16(resident + 0x412, READ_LE_UINT16(resident + 0x412) + 1);
	WRITE_LE_UINT16(resident + 0x6050, 1);
	if (!resident[0x9fc8]) {
		for (int i = 0; i < partyCount; ++i) {
			const uint16 slot = READ_LE_UINT16(resident + 0x416 + i * 2);
			byte &condition = resident[0x7e20 + slot * 0x82 + 0x26];
			if (condition >= 0x10)
				condition = 0x81;
		}
	}
	return true;
}

bool resolveBribe(byte *resident, uint residentSize, uint16 amount,
		byte threshold, byte roll, uint16 &choice) {
	if (!resident || residentSize < 0x10000 || choice < '1' || choice > '3')
		return false;
	if (!amount)
		return true;
	if (choice != '2' && byte(amount) < resident[0x9680]) {
		choice = 'A';
		return true;
	}
	const uint16 preference = choice == '1' ? 0x9e1e : choice == '2' ? 0x9e1f : 0x9e20;
	bool paid = false;
	if (resident[preference] && threshold <= roll) {
		const bool valid = choice == '1' ? Data::deductPartyFood(resident, residentSize, byte(amount), paid) :
			choice == '2' ? Data::deductPartyGold(resident, residentSize, amount, paid) :
			Data::deductPartyGems(resident, residentSize, amount, paid);
		if (!valid)
			return false;
	}
	choice = paid ? 'S' : 'A';
	if (paid)
		resident[0x509] = 1;
	return true;
}

bool finishLostParty(byte *resident, uint residentSize, PlayEncounterServices &services) {
	if (!resident || residentSize <= 0x5994) return false;
	resident[0x393] = resident[0x5994] & 15;
	resident[0x394] = resident[0x5994] >> 4;
	return services.refreshBoundary() && services.redrawScreen();
}

bool processRandomEncounter(byte *resident, uint residentSize, PlayEncounterServices &services) {
	if (!resident || residentSize <= 0x968a)
		return false;
	if (resident[0x59c8] >= 0x80)
		return true;
	uint16 roll;
	if (!residentRandomRange(resident, 1, resident[0x598f], roll))
		return false;
	byte encounter = byte(roll);
	if (READ_LE_UINT16(resident + 0x6050) || resident[0x509])
		encounter = 0;
	byte encounterType = 0;
	const bool outdoor = resident[0x39d] == 1;
	const byte terrainMode = resident[0x16da];
	if (encounter == 1 && outdoor && terrainMode == 10) {
		const uint16 tileOffset = uint16(0x59d6 + resident[0x393] + uint16(resident[0x394]) * 16);
		if (tileOffset >= residentSize)
			return false;
		const byte sprite = resident[0x52b2 + (resident[tileOffset] & 0x1f)];
		if (sprite == 4) {
			if (!residentRandomRange(resident, 1, 5, roll))
				return false;
			encounterType = byte(roll);
			encounter = 2;
		} else {
			encounter = 0;
		}
	} else if (encounter != 1) {
		encounter = 0;
	}
	if (encounter) {
		for (uint i = 0; i < 11; ++i)
			resident[0x9680 + i] = 0;
		resident[0x508] = resident[0x415] = 0;
		if (encounter == 2) {
			for (uint i = 0; i < uint(6 - encounterType); ++i)
				resident[0x9680 + i] = byte(encounterType - 0x1f);
		}
		return services.startEncounter();
	}
	if (outdoor && terrainMode != 10) {
		const uint16 tileOffset = uint16(0x59d6 + resident[0x393] + uint16(resident[0x394]) * 16);
		int16 skillCount;
		if (tileOffset >= residentSize)
			return false;
		const byte sprite = resident[0x52b2 + (resident[tileOffset] & 0x1f)];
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
	static const uint16 clearBytes[] = {0x9fcd, 0x509, 0x5497, 0x5494, 0x547e,
		0x549d, 0x9fc5, 0x5498, 0x9fcb, 0x9fca, 0x9fc9, 0x9fc4, 0x9fc8, 0x9fc1, 0x9fc0};
	for (uint i = 0; i < ARRAYSIZE(clearBytes); ++i)
		resident[clearBytes[i]] = 0;
	WRITE_LE_UINT16(resident + 0xfc0, 0);
	WRITE_LE_UINT16(resident + 0xfbe, 0);
	savedDisplayMode = resident[0x3ce];
	return true;
}

bool countSeededMonsters(byte *resident, uint residentSize) {
	if (!resident || residentSize < 0x968b)
		return false;
	byte count = 0;
	while (count < 10 && resident[0x9680 + count])
		++count;
	if (resident[0x968a])
		count += resident[0x508];
	resident[0x508] = count;
	return true;
}

bool getAveragePartyThievery(const byte *resident, uint residentSize, byte &average) {
	if (!resident || residentSize < 0x10000)
		return false;
	const int16 count = int16(READ_LE_UINT16(resident + 0x426));
	if (count <= 0 || count > 8)
		return false;
	uint16 sum = 0;
	for (int i = 0; i < count; ++i) {
		const uint16 slot = READ_LE_UINT16(resident + 0x416 + i * 2);
		if (slot >= 48)
			return false;
		sum += resident[0x7e20 + slot * 0x82 + 0x1e];
	}
	average = MIN<uint16>(sum / uint16(count), 255);
	return true;
}

bool calculateCombatSurprise(byte *resident, uint residentSize) {
	if (!resident || residentSize < 0x549f)
		return false;
	if (resident[0x415])
		return true;
	ResidentRandom rng(READ_LE_UINT16(resident + 0x4a14));
	uint16 roll;
	const bool ok = rng.range(1, 100, roll);
	WRITE_LE_UINT16(resident + 0x4a14, rng.seed());
	if (!ok)
		return false;
	if (byte(roll) < 41 && byte(roll) <= resident[0x549e])
		resident[0x415] = 2;
	else if (!resident[0x3da] && byte(roll) > 89)
		resident[0x415] = 3;
	return true;
}

bool calculateEncounterBudget(byte *resident, uint residentSize) {
	if (!resident || residentSize < 0x10000)
		return false;
	const int16 partyCount = int16(READ_LE_UINT16(resident + 0x426));
	if (partyCount > 8)
		return false;
	uint32 budget = 0;
	byte maximumHalfLevel = 0;
	for (int i = 0; i < partyCount; ++i) {
		const uint16 slot = READ_LE_UINT16(resident + 0x416 + i * 2);
		if (slot >= 48)
			return false;
		const byte *character = resident + 0x7e20 + slot * 0x82;
		budget += READ_LE_UINT16(character + 0x74);
		maximumHalfLevel = MAX<byte>(maximumHalfLevel, character[0x71] >> 1);
	}
	budget >>= 3;
	if (resident[0x3d2] == 0) budget >>= 2;
	if (resident[0x3d2] == 1) budget >>= 1;
	if (resident[0x3d2] == 3) budget <<= 1;
	WRITE_LE_UINT32(resident + 0xfba, budget);
	resident[0xfc2] = maximumHalfLevel;
	return true;
}

bool checkEncounterBudget(byte *resident, uint residentSize) {
	if (!resident || residentSize < 0x968b)
		return false;
	const byte count = resident[0x508];
	const uint visible = MIN<uint>(count, 10);
	uint32 total = 0;
	for (uint i = 0; i < visible; ++i)
		total += (resident[0x9680 + i] >> 4) + 1;
	if (count > 10)
		total += (count - 10) * ((resident[0x968a] >> 4) + 1);
	resident[0xfc3] = total >= READ_LE_UINT32(resident + 0xfba) ||
		count >= resident[0x5990] || count >= 250;
	return true;
}

bool appendRandomMonsterGroup(byte *resident, uint residentSize,
		const byte *monsters, uint monsterSize) {
	if (!resident || residentSize < 0x10000 || !monsters || monsterSize < 256 * 26)
		return false;
	ResidentRandom rng(READ_LE_UINT16(resident + 0x4a14));
	auto roll = [&](uint16 max, uint16 &value) {
		const bool ok = rng.range(1, max, value);
		WRITE_LE_UINT16(resident + 0x4a14, rng.seed());
		return ok;
	};
	byte tierLimit = resident[uint16(0xfc4 + resident[0x3d2])] + resident[0xfc2] + 1;
	uint16 value;
	if (!roll(100, value)) return false;
	const byte bucket = value < 61 ? 0 : value < 81 ? 1 : value < 96 ? 2 : 3;
	tierLimit += bucket;
	if (tierLimit > 13) tierLimit = 14;
	if (!roll(tierLimit, value)) return false;
	byte tier = MIN<byte>(byte(value), resident[0x5991]);
	tier = MAX<byte>(tier, resident[0x5992]);
	if (!roll(16, value)) return false;
	const byte monsterId = byte((tier - 1) * 16 + value - 1);
	if (!Data::decodeEncounterMonster(monsters + monsterId * 26, 26, resident, residentSize))
		return false;
	if (!roll(resident[0x9e29], value)) return false;
	byte remaining = byte(value);
	if (resident[0x508] < 11) {
		do {
			const byte index = resident[0x508];
			WRITE_LE_UINT16(resident + 0x508, READ_LE_UINT16(resident + 0x508) + 1);
			resident[0x9680 + index] = monsterId;
			if (resident[0x508] >= 11) break;
			--remaining;
		} while (remaining);
	}
	remaining = MIN<byte>(remaining, 0xf0);
	resident[0x508] += remaining;
	if (resident[0x508] < remaining) resident[0x508] = 0xfa;
	return true;
}

bool prepareCombatEncounter(byte *resident, uint residentSize, const byte *monsters,
		uint monsterSize, byte &savedDisplayMode) {
	if (!monsters || monsterSize < 256 * 26 ||
			!setupEncounterState(resident, residentSize, savedDisplayMode) ||
			!countSeededMonsters(resident, residentSize) ||
			!calculateEncounterBudget(resident, residentSize))
		return false;
	if (resident[0x415] < 0x80) {
		for (;;) {
			if (!checkEncounterBudget(resident, residentSize)) return false;
			if (resident[0xfc3]) break;
			if (!appendRandomMonsterGroup(resident, residentSize, monsters, monsterSize)) return false;
		}
	} else {
		resident[0x415] -= 0x80;
	}
	if (!resident[0x508]) {
		++resident[0x508];
		ResidentRandom rng(READ_LE_UINT16(resident + 0x4a14));
		uint16 value;
		const bool ok = rng.range(1, 16, value);
		WRITE_LE_UINT16(resident + 0x4a14, rng.seed());
		if (!ok) return false;
		resident[0x9680] = byte(value - 1);
	}
	return true;
}

} // namespace Game
} // namespace MM2
} // namespace MM
