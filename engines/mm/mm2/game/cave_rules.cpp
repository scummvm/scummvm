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

#include "common/endian.h"
#include "common/util.h"
#include "mm/mm2/data/characters.h"
#include "mm/mm2/data/equipment.h"
#include "mm/mm2/data/monsters.h"
#include "mm/mm2/data/resident.h"
#include "mm/mm2/game/cave_rules.h"
#include "mm/mm2/utils/random.h"

#include "mm/mm2/maps/event_script.h"

namespace MM {
namespace MM2 {
namespace Game {

static const byte kEraExitX[] = {0, 0, 15, 15, 7, 5, 8, 14};
static const byte kEraExitY[] = {0, 15, 15, 0, 6, 5, 3, 4};
static const byte kEraExitMaps[] = {15, 5, 33, 40, 11, 37, 6, 38};
static const byte kSlideEntryX[] = {1, 1, 4, 4, 7, 7, 5, 10, 13, 13};
static const byte kSlideEntryY[] = {13, 2, 5, 10, 2, 13, 10, 10, 2, 13};
static const byte kSlideExitX[] = {1, 1, 4, 4, 7, 7, 10, 10, 13, 13};
static const byte kSlideExitY[] = {14, 1, 4, 11, 1, 14, 4, 11, 1, 14};

static const byte kBoothAttributes[] = {
	Data::kBaseMight, Data::kBasePersonality, Data::kBaseAccuracy, Data::kBaseEndurance, Data::kBaseSpeed,
	Data::kBaseLuck, Data::kBaseIntelligence
};
static const byte kRackItemRanges[] = {13, 6, 7};
static const byte kRackItemBases[] = {66, 92, 127};
static const byte kTradeClassBonuses[] = {12, 10, 10, 8, 6, 8, 8, 15};

bool prepareCaveEncounter(byte *state) {
	for (uint i = 0; i < 11; ++i)
		state[Data::kEncounterMonsterIds + i] = 0;
	state[Data::kEncounterMonsterCount] = 0;
	ResidentRandom rng(READ_LE_UINT16(state + Data::kRandomSeed));
	uint16 roll;
	if (!rng.range(1, 16, roll))
		return false;
	WRITE_LE_UINT16(state + Data::kRandomSeed, rng.seed());
	const int16 count = READ_LE_INT16(state + Data::kPartyCount);
	if (count > 8)
		return false;
	for (int i = 0; i < count; ++i)
		state[Data::kEncounterMonsterIds + i] = (byte)(roll - 1 + state[Data::kPlayY] * 16);
	return true;
}

enum CavesField {
	kQuestItemWeights = 0x3e1e,
	kMonsterQuestRanges = 0x3e36,
	kMonsterQuestBases = 0x3e3a,
	kMonsterRewardThresholds = 0x3e3e,
	kMonsterQuestRewards = 0x3e48,
	kQuestExperience = 0x3e70,
	kQuestMonsterId = 0x55c2,
	kQuestItemId = 0x55c3,

};

bool acceptCaveQuest(byte *state, byte lord, uint choice, byte &target, bool &changed) {
	const int16 count = READ_LE_INT16(state + Data::kPartyCount);
	if (count < 0 || count > 8 || choice > 3 || lord > 1)
		return false;
	byte *members[8];
	for (int i = 0; i < count; ++i) {
		const uint16 slot = READ_LE_UINT16(state + Data::kPartyRosterIndices + i * 2);
		if (slot >= 48)
			return false;
		members[i] = state + Data::kRoster + slot * Data::kCharacterRecordSize;
	}
	if (choice < 3) {
		ResidentRandom rng(READ_LE_UINT16(state + Data::kRandomSeed));
		uint16 roll;
		if (lord) {
			if (!rng.range(1, state[kMonsterQuestRanges + choice], roll))
				return false;
			target = (byte)(roll + state[kMonsterQuestBases + choice]);
			state[kQuestMonsterId] = target;
		} else {
			const uint row = choice * 8;
			if (!rng.range(1, state[kQuestItemWeights + row], roll))
				return false;
			byte remaining = (byte)(roll - 1);
			uint bucket = 1;
			while (bucket < 7) {
				if (remaining < state[kQuestItemWeights + bucket + row])
					break;
				remaining -= state[kQuestItemWeights + bucket + 1 + row];
				++bucket;
			}
			target = (byte)(remaining + state[Data::kQuestItemBases + (bucket - 1) + choice * 6]);
			state[kQuestItemId] = target;
		}
		WRITE_LE_UINT16(state + Data::kRandomSeed, rng.seed());
		for (int i = 0; i < count; ++i) {
			members[i][Data::kQuestTargetId] = target;
			members[i][Data::kQuestFlags] = (members[i][Data::kQuestFlags] & 0xfe) | lord;
		}
		return true;
	}
	changed = false;
	const byte completeMask = lord ? 0x10 : 8;
	for (int i = 0; i < count; ++i) if (!(members[i][Data::kQuestFlags] & completeMask)) {
			changed = true;
			members[i][Data::kQuestFlags] = (members[i][Data::kQuestFlags] & 0xfe) | 4 | lord;
	}
	return true;
}

bool visitQuestLord(byte *state, byte lord, const Data::ItemPrices &basePrices, QuestVisit &visit) {
	visit = QuestVisit();
	const int16 count = READ_LE_INT16(state + Data::kPartyCount);
	if (count < 0 || count > 8 || lord > 1)
		return false;
	byte *members[8];
	for (int i = 0; i < count; ++i) {
		const uint16 slot = READ_LE_UINT16(state + Data::kPartyRosterIndices + i * 2);
		if (slot >= 48)
			return false;
		members[i] = state + Data::kRoster + slot * Data::kCharacterRecordSize;
	}
	auto findItem = [&](byte item, uint &member, uint &slot) {
		for (member = 0; member < (uint)count; ++member) {
			for (slot = 0; slot < 6; ++slot) {
				if (members[member][Data::kBackpackItems + slot] == item)
					return true;
			}
		}
		return false;
	};
	auto removeItem = [&](byte item) {
		uint member, slot;
		return findItem(item, member, slot) && Data::removeBackpackSlot(members[member], Data::kCharacterRecordSize, slot);
	};
	auto grant = [&](byte *character) {
		const byte target = character[Data::kQuestTargetId];
		if (lord == 1) {
			if (!(character[Data::kQuestFlags] & 2))
				return false;
			if (!state[kQuestMonsterId])
				state[kQuestMonsterId] = target;
			if (target != state[kQuestMonsterId] || character[Data::kCondition] >= Data::kTerminalCondition)
				return false;
			uint tier = 0;
			while (tier < 10 && target >= state[kMonsterRewardThresholds + tier])
				++tier;
			const uint32 reward = READ_LE_UINT32(state + kMonsterQuestRewards + tier * 4);
			WRITE_LE_UINT32(state + kQuestExperience, reward);
			WRITE_LE_UINT32(character + Data::kExperience, READ_LE_UINT32(character + Data::kExperience) + reward);
			character[Data::kQuestTargetId] = 0;
			character[Data::kQuestFlags] &= 0xfd;
			return true;
		}
		if (!target || (state[kQuestItemId] && target != state[kQuestItemId]))
			return false;
		bool hasItem = state[kQuestItemId] != 0;
		uint memberIndex, itemSlot;
		if (!hasItem && findItem(target, memberIndex, itemSlot)) {
			hasItem = true;
			state[kQuestItemId] = target;
			if (!Data::removeBackpackSlot(members[memberIndex], Data::kCharacterRecordSize, itemSlot))
				return false;
		}
		if (!hasItem || character[Data::kCondition] >= Data::kTerminalCondition)
			return false;
		character[Data::kQuestTargetId] = 0;
		const uint32 reward = basePrices[target] << 3;
		WRITE_LE_UINT32(state + kQuestExperience, reward);
		WRITE_LE_UINT32(character + Data::kExperience, READ_LE_UINT32(character + Data::kExperience) + reward);
		return true;
	};
	state[kQuestLord] = lord;
	uint activity = 0, eligibleLatch = 0;
	uint32 completionReward = 0;
	for (int i = 0; i < count; ++i) {
		byte *character = members[i];
		const byte flags = character[Data::kQuestFlags];
		if ((flags & 4) && (flags & 1) == lord) {
			if (lord == 1) {
				if ((flags & 0xe0) == 0xe0) {
					character[Data::kQuestFlags] &= 0x1f;
					if (!(flags & 0x10))
						++eligibleLatch;
				}
			} else if (!(flags & 8)) {
				if (!activity) {
					uint memberIndex, itemSlot;
					if (findItem(0xe2, memberIndex, itemSlot) && findItem(0xe3, memberIndex, itemSlot) && findItem(0xe4, memberIndex, itemSlot)) {
						if (!removeItem(0xe2) || !removeItem(0xe3) || !removeItem(0xe4))
							return false;
						activity = 1;
					}
				}
				if (activity)
					++eligibleLatch;
			}
			if (eligibleLatch) {
				++activity;
				character[Data::kQuestFlags] = (character[Data::kQuestFlags] & 0xfb) | (lord ? 0x10 : 8);
				completionReward = lord ? 1000000 : 100000;
				WRITE_LE_UINT32(character + Data::kExperience, READ_LE_UINT32(character + Data::kExperience) + completionReward);
			}
		}
	}
	visit.completion = completionReward;
	for (int i = 0; i < count; ++i) {
		state[kQuestItemId] = state[kQuestMonsterId] = 0;
		if (grant(members[i])) {
			for (int j = 0; j < count; ++j)
				grant(members[j]);
			visit.rewards[visit.count++] = {state[lord ? kQuestMonsterId : kQuestItemId], READ_LE_UINT32(state + kQuestExperience)};
			++activity;
		}
	}
	if (!activity) {
		for (int i = 0; i < count; ++i) {
			const byte flags = members[i][Data::kQuestFlags];
			if (!(flags & 4)) {
				const byte target = members[i][Data::kQuestTargetId];
				if (!target)
					continue;
				if (!(flags & 1)) {
					state[kQuestItemId] = target;
				} else {
					state[kQuestMonsterId] = target;
				}
			}
			visit.reminder = true;
			visit.flags = flags;
			visit.target = members[i][Data::kQuestTargetId];
			break;
		}
	}
	return true;
}

bool checkCircusBooth(const byte *state, bool &eligible) {
	const int16 count = READ_LE_INT16(state + Data::kPartyCount);
	if (count > 8)
		return false;
	eligible = false;
	for (int i = 0; i < count && !eligible; ++i) {
		const uint16 slot = READ_LE_UINT16(state + Data::kPartyRosterIndices + i * 2);
		if (slot >= 48)
			return false;
		eligible = (state[Data::kRoster + slot * Data::kCharacterRecordSize + Data::kCircusAndProgressFlags] & 2) != 0;
	}
	return true;
}

bool checkEraTravel(const byte *state, bool &permitted) {
	const int16 count = READ_LE_INT16(state + Data::kPartyCount);
	if (count > 8)
		return false;
	permitted = false;
	for (int i = 0; i < count && !permitted; ++i) {
		const uint16 slot = READ_LE_UINT16(state + Data::kPartyRosterIndices + i * 2);
		if (slot >= 48)
			return false;
		permitted = (state[Data::kRoster + slot * Data::kCharacterRecordSize + Data::kTimeTravelAndProgressFlags] & 2) != 0;
	}
	return true;
}

void clearCaveEvent(byte *state) {
	state[(uint16)(Data::kMapTileFlags + state[Data::kPlayX] + state[Data::kPlayY] * 16)] &= 0x7f;
	state[Data::kCurrentCellFlags] &= 0x7f;
}

bool enterCaveSlide(byte *state) {
	uint index = 0;
	while (index < ARRAYSIZE(kSlideEntryX) &&
			(kSlideEntryX[index] != state[Data::kPlayX] || kSlideEntryY[index] != state[Data::kPlayY])) ++index;
	if (index == ARRAYSIZE(kSlideEntryX))
		return false;
	state[(uint16)(Data::kMapTileFlags + state[Data::kPlayX] + state[Data::kPlayY] * 16)] &= 0x7f;
	state[Data::kCurrentCellFlags] &= 0x7f;
	state[Data::kPlayX] = kSlideExitX[index];
	state[Data::kPlayY] = kSlideExitY[index];
	return true;
}

bool exchangePartyGold(byte *resident) {
	const int16 count = READ_LE_INT16(resident + Data::kPartyCount);
	if (count < 0 || count > 8)
		return false;
	for (int i = 0; i < count; ++i) {
		const int16 slot = READ_LE_INT16(resident + Data::kPartyRosterIndices + i * 2);
		if (slot < 0)
			return false;
		if (slot < 24) {
			byte *member = resident + Data::kRoster + slot * Data::kCharacterRecordSize;
			const uint32 gold = READ_LE_UINT32(member + Data::kGold);
			WRITE_LE_UINT32(member + Data::kGold, 0);
			WRITE_LE_UINT32(member + Data::kExperience, READ_LE_UINT32(member + Data::kExperience) + gold * 3);
		}
	}
	return true;
}

void leaveQuestLord(byte *state) {
	const byte lord = state[kQuestLord];
	state[Data::kPlayX] = lord ? 3 : 9;
	state[Data::kPlayY] = lord ? 5 : 10;
}

byte selectCaveEra(byte *state, byte index) {
	assert(index < ARRAYSIZE(kEraExitMaps));
	if (index >= 4)
		WRITE_LE_UINT16(state + Data::kCalendarIndex, index + 1);
	state[Data::kPlayX] = kEraExitX[index];
	state[Data::kPlayY] = kEraExitY[index];
	return kEraExitMaps[index];
}

void setCavePosition(byte *state, byte x, byte y) {
	state[Data::kPlayX] = x;
	state[Data::kPlayY] = y;
}

bool applySlidePenalty(byte *state) {
	const int16 count = READ_LE_INT16(state + Data::kPartyCount);
	if (count > 8)
		return false;
	for (int i = 0; i < count; ++i) {
		const uint16 slot = READ_LE_UINT16(state + Data::kPartyRosterIndices + i * 2);
		if (slot >= 48)
			return false;
		byte *member = state + Data::kRoster + slot * Data::kCharacterRecordSize;
		for (uint offset = 0x6a; offset <= 0x73; ++offset)
			member[offset] >>= 1;
		WRITE_LE_UINT16(member + Data::kSpellPoints, READ_LE_UINT16(member + Data::kSpellPoints) >> 1);
	}
	return true;
}

bool playCircusBooth(byte *state, byte booth, bool eligible, uint &message) {
	const int16 count = READ_LE_INT16(state + Data::kPartyCount);
	if (count > 8)
		return false;
	message = booth;
	if (eligible) {
		for (int i = 0; i < count; ++i) {
			const uint16 slot = READ_LE_UINT16(state + Data::kPartyRosterIndices + i * 2);
			if (slot >= 48)
				return false;
			byte *member = state + Data::kRoster + slot * Data::kCharacterRecordSize;
			if (member[Data::kCircusAndProgressFlags] & 2) {
				member[Data::kCircusAndProgressFlags] &= 0xfd;
				byte &stat = member[kBoothAttributes[booth]];
				stat = stat < 91 ? stat + 10 : 100;
			}
		}
	} else {
		message = booth + 7;
		ResidentRandom rng(READ_LE_UINT16(state + Data::kRandomSeed));
		uint16 roll;
		if (!rng.range(1, 254, roll))
			return false;
		WRITE_LE_UINT16(state + Data::kRandomSeed, rng.seed());
		if ((int16)roll < 128) {
			bool found = false;
			for (int i = 0; i < count && !found; ++i) {
				const uint16 slot = READ_LE_UINT16(state + Data::kPartyRosterIndices + i * 2);
				if (slot >= 48)
					return false;
				byte *member = state + Data::kRoster + slot * Data::kCharacterRecordSize;
				for (uint item = 0; item < 6; ++item) {
					if (!member[Data::kBackpackItems + item]) {
						member[Data::kBackpackItems + item] = 0xda;
						member[Data::kBackpackCharges + item] = member[Data::kBackpackAttributes + item] = 0;
						found = true;
						message = 14;
						break;
					}
				}
			}
		}
	}
	return true;
}

bool takeRackItem(byte *state, byte rack, byte &item, bool &found) {
	if (rack >= ARRAYSIZE(kRackItemRanges))
		return false;
	ResidentRandom rng(READ_LE_UINT16(state + Data::kRandomSeed));
	uint16 roll;
	if (!rng.range(1, kRackItemRanges[rack], roll))
		return false;
	WRITE_LE_UINT16(state + Data::kRandomSeed, rng.seed());
	item = (byte)(roll + kRackItemBases[rack] - 1);
	const int16 count = READ_LE_INT16(state + Data::kPartyCount);
	if (count > 8)
		return false;
	found = false;
	for (int i = 0; i < count && !found; ++i) {
		const uint16 slot = READ_LE_UINT16(state + Data::kPartyRosterIndices + i * 2);
		if (slot >= 48)
			return false;
		byte *member = state + Data::kRoster + slot * Data::kCharacterRecordSize;
		for (uint position = 0; position < 6; ++position) {
			if (!member[Data::kBackpackItems + position]) {
				member[Data::kBackpackItems + position] = item;
				found = true;
				break;
			}
		}
	}
	return true;
}

bool tradeCaveMember(byte *resident, byte trade, uint index, uint &message) {
	message = trade == Maps::kServiceDonateGems ? 8 : 0;
	const int16 slot = READ_LE_INT16(resident + Data::kPartyRosterIndices + index * 2);
	if (slot < 0 || slot >= 48)
		return false;
	byte *member = resident + Data::kRoster + slot * Data::kCharacterRecordSize;
	if (trade == Maps::kServiceRaiseMaxHp) {
		if (slot < 24) {
			if (member[Data::kClass] >= ARRAYSIZE(kTradeClassBonuses))
				return false;
			byte modifier = 0xfd;
			uint16 levelIndex = 0;
			do {
				if (resident[(uint16)(Data::kAttributeModifierThresholds + levelIndex)] >= member[Data::kBaseEndurance])
					break;
				++levelIndex;
				++modifier;
			} while (levelIndex);
			if (!levelIndex && resident[Data::kAttributeModifierThresholds] < member[Data::kBaseEndurance])
				return false;
			const uint16 candidate = (uint16)(member[Data::kBaseLevel] * (byte)(modifier + kTradeClassBonuses[member[Data::kClass]]));
			if (READ_LE_UINT16(member + Data::kBaseMaxHitPoints) < candidate && READ_LE_UINT16(member + 0x68) >= 15) {
				WRITE_LE_UINT16(member + Data::kCurrentMaxHitPoints, candidate);
				WRITE_LE_UINT16(member + Data::kBaseMaxHitPoints, candidate);
			}
		}
		return true;
	} else if (trade == Maps::kServiceTradeGold) {
		const uint32 gold = READ_LE_UINT32(member + Data::kGold);
		if (slot >= 24)
			message = 2;
		else if (!gold)
			message = 4;
		else {
			WRITE_LE_UINT32(member + Data::kExperience, READ_LE_UINT32(member + Data::kExperience) + gold);
			WRITE_LE_UINT32(member + Data::kGold, 0);
		}
	} else {
		const uint16 gems = READ_LE_UINT16(member + Data::kGems);
		if (!gems)
			message = 10;
		else {
			WRITE_LE_UINT32(member + Data::kExperience, READ_LE_UINT32(member + Data::kExperience) + (uint32)gems * 10);
			WRITE_LE_UINT16(member + Data::kGems, 0);
		}
	}
	return true;
}

bool finishCaveArrival(byte *state, CaveArrivalServices &services, bool redraw) {
	services.refreshBoundary();
	if (redraw && !services.redrawCaveArrival())
		return false;
	state[Data::kCheckTileEvent] = 1;
	return true;
}

bool loadQuestMonster(byte *state, uint size, const byte *monsters, uint monsterSize, byte id) {
	state[Data::kEncounterMonsterIds] = id;
	return (uint)(id + 1) * 26 <= monsterSize && Data::decodeEncounterMonster(monsters + id * 26, 26, state, size);
}

bool prepareQuestTargets(byte *state, uint size, const byte *monsters, uint monsterSize, byte lord, const QuestVisit &visit) {
	if (lord) {
		for (uint i = 0; i < visit.count; ++i) {
			if (!loadQuestMonster(state, size, monsters, monsterSize, visit.rewards[i].target))
				return false;
		}
	}
	return !visit.reminder || (visit.flags & 5) != 1 || loadQuestMonster(state, size, monsters, monsterSize, visit.target);
}

} // namespace Game
} // namespace MM2
} // namespace MM
