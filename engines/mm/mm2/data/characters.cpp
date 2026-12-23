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
#include "mm/mm2/data/characters.h"
#include "mm/mm2/data/resident.h"
#include "mm/mm2/utils/random.h"

namespace MM {
namespace MM2 {
namespace Data {

static const int8 kRaceAdjustments[5][Data::kRollCount] = {
	{ 0, 0, 0, 0, 0, 0, 0 },
	{ -1, 1, 0, -1, 0, 1, 0 },
	{ 0, -1, 0, 1, -1, 0, 1 },
	{ 0, 0, 0, 0, -1, -1, 2 },
	{ 1, -1, -1, 1, 0, 0, -1 }
};

const char *const kClassNames[] = {
	"Knight", "Paladin", "Archer", "Cleric", "Sorcerer", "Robber", "Ninja", "Barbarian"
};

const char *const kRaceNames[] = {
	"Human", "Elf", "Dwarf", "Gnome", "H-Orc"
};

const char *const kAlignmentNames[] = {
	"Good", "Neutral", "Evil"
};

static const byte kHeroSkillFields[] = {
	Data::kBaseMight, Data::kBaseIntelligence, Data::kBasePersonality, Data::kBaseSpeed, Data::kBaseAccuracy,
	Data::kBaseLuck, Data::kThievery, Data::kBaseEndurance, Data::kCurrentMight, Data::kCurrentSpeed,
	Data::kCurrentAccuracy, Data::kCurrentEndurance, Data::kCurrentIntelligence, Data::kCurrentPersonality,
	Data::kCurrentLuck
};

bool removeBrainSkill(byte *resident, uint residentSize, uint16 record, byte skill) {
	if (!resident || residentSize < 0x10000 || (uint)record + kCharacterRecordSize > residentSize)
		return false;
	auto subtract = [&](byte offset, byte amount) {
		byte &value = resident[record + offset];
		value = value < amount ? 0 : (byte)(value - amount);
	};
	switch (skill) {
	case kSkillArmsMaster:
		subtract(Data::kBaseAccuracy, 5);
		subtract(Data::kCurrentAccuracy, 5);
		break;
	case kSkillAthlete:
		subtract(Data::kBaseSpeed, 5);
		subtract(Data::kCurrentSpeed, 5);
		break;
	case kSkillDiplomat:
		subtract(Data::kBasePersonality, 5);
		subtract(Data::kCurrentPersonality, 5);
		break;
	case kSkillGambler:
		subtract(Data::kBaseLuck, 5);
		subtract(Data::kCurrentLuck, 5);
		break;
	case kSkillGladiator:
		subtract(Data::kBaseMight, 5);
		subtract(Data::kCurrentMight, 5);
		break;
	case kSkillHero:
		for (byte offset : kHeroSkillFields)
			subtract(offset, 1);
		break;
	case kSkillLinguist:
		subtract(Data::kBaseIntelligence, 5);
		subtract(Data::kCurrentIntelligence, 5);
		break;
	case kSkillPickpocket:
		subtract(Data::kThievery, 15);
		break;
	case kSkillSoldier:
		subtract(Data::kBaseEndurance, 5);
		subtract(Data::kCurrentEndurance, 5);
		break;
	}
	return true;
}

bool getAttributeModifier(const byte *resident, byte attribute, byte &modifier) {
	modifier = 0xfd;
	uint16 index = 0;
	do {
		if (resident[(uint16)(Data::kAttributeModifierThresholds + index)] >= attribute)
			return true;
		++index;
		++modifier;
	} while (index);
	return false;
}

bool removeBackpackSlot(byte *record, uint recordSize, uint slot) {
	if (!record || recordSize < kBackpackAttributes + kInventorySlots || slot >= kInventorySlots)
		return false;
	for (uint i = slot; i + 1 < kInventorySlots; ++i) {
		record[Data::kBackpackItems + i] = record[kBackpackItems + i + 1];
		record[Data::kBackpackCharges + i] = record[kBackpackCharges + i + 1];
		record[Data::kBackpackAttributes + i] = record[kBackpackAttributes + i + 1];
	}
	record[kBackpackItems + kInventorySlots - 1] = 0;
	record[kBackpackCharges + kInventorySlots - 1] = 0;
	record[kBackpackAttributes + kInventorySlots - 1] = 0;
	return true;
}

void applyRaceAdjustments(byte *stats, byte race) {
	for (uint i = 0; i < kRollCount; ++i)
		stats[i] += kRaceAdjustments[race][i];
}

void checkClassEligibility(const byte stats[Data::kRollCount], byte eligible[Data::kClassCount]) {
	eligible[Data::kKnight] = stats[Data::kRollMight] >= 15;
	eligible[Data::kPaladin] = stats[Data::kRollMight] >= 13 && stats[Data::kRollPersonality] >= 13 && stats[Data::kRollEndurance] >= 13;
	eligible[Data::kArcher] = stats[Data::kRollIntellect] >= 13 && stats[Data::kRollAccuracy] >= 13;
	eligible[Data::kCleric] = stats[Data::kRollPersonality] >= 13;
	eligible[Data::kSorcerer] = stats[Data::kRollIntellect] >= 13;
	eligible[Data::kRobber] = stats[Data::kRollLuck] >= 13;
	eligible[Data::kNinja] = stats[Data::kRollSpeed] >= 13 && stats[Data::kRollAccuracy] >= 13;
	eligible[Data::kBarbarian] = stats[Data::kRollEndurance] >= 15;
}

uint16 rollAttributes(uint16 seed, byte *stats, byte *eligible) {
	ResidentRandom rng(seed);
	Common::fill(stats, stats + Data::kRollCount, 0);
	for (uint pass = 0; pass < 3; ++pass) {
		for (uint stat = 0; stat < Data::kRollCount; ++stat) {
			uint16 value = 0;
			rng.range(10, 79, value);
			stats[stat] += (value & 0xff) / 10;
		}
	}
	checkClassEligibility(stats, eligible);
	return rng.seed();
}

byte CharacterRecord::condition() const {
	return _record[kCondition];
}

uint32 CharacterRecord::gold() const {
	return READ_LE_UINT32(_record + kGold);
}

uint16 CharacterRecord::hitPoints() const {
	return READ_LE_UINT16(_record + kHitPoints);
}

const char *CharacterRecord::name() const {
	return reinterpret_cast<const char *>(_record);
}

void CharacterRoll::exchange(uint first, uint second) {
	if (first >= kRollCount || second >= kRollCount)
		return;
	SWAP(stats[first], stats[second]);
	checkClassEligibility(stats, eligible);
}

void CharacterRoll::resetRace() {
	Common::copy(_original, _original + kRollCount, stats);
}

uint16 CharacterRoll::roll(uint16 seed) {
	return rollAttributes(seed, stats, eligible);
}

void CharacterRoll::selectRace(byte race) {
	Common::copy(stats, stats + kRollCount, _original);
	applyRaceAdjustments(stats, race);
}

} // namespace Data
} // namespace MM2
} // namespace MM
