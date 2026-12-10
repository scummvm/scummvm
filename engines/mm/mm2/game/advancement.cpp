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

#include "common/endian.h"
#include "common/util.h"
#include "mm/mm2/data/characters.h"
#include "mm/mm2/data/party.h"
#include "mm/mm2/data/resident.h"
#include "mm/mm2/data/roster.h"
#include "mm/mm2/game/advancement.h"
#include "mm/mm2/game/spell_casting.h"

namespace MM {
namespace MM2 {
namespace Game {

struct TrainingRate {
	uint16 multiplier;
	uint16 divisor;
};

static const TrainingRate kTownRates[] = {
	{ 1, 2 }, { 5, 5 }, { 2, 3 }, { 3, 4 }, { 2, 3 }
};

static const uint16 kClassHitDice[Data::kClassCount] = { 12, 10, 10, 8, 6, 8, 8, 15 };
static const uint32 kZeroLevelStandardXp = 773271028;
static const uint32 kStandardLevelXp[] = {
	kZeroLevelStandardXp, 1500, 3000, 6000, 12000, 24000, 48000, 96000, 192000, 384000
};
static const uint32 kHigherLevelXp[] = { 384000, 2000, 4000, 8000, 16000, 32000, 64000, 128000, 256000, 512000 };

static const SpellId kSorcererSpells[][4] = {
	{ kDetectMagic, kFlameArrow, kSorcererLight, kLocation },
	{ kElectricArrow, kJump, kLevitate, kNoSpell },
	{ kFly, kInvisibility, kWeb, kNoSpell },
	{ kGuardDog, kShield, kTimeDistortion, kNoSpell },
	{ kShelter, kTeleport, kNoSpell, kNoSpell },
	{ kEntrapment, kRechargeItem, kNoSpell, kNoSpell },
	{ kEtherealize, kPrismaticLight, kNoSpell, kNoSpell },
	{ kIncinerate, kPowerShield, kNoSpell, kNoSpell },
};
static const SpellId kClericSpells[][4] = {
	{ kBless, kFirstAid, kClericLight, kTurnUndead },
	{ kCureWounds, kPain, kSilence, kNoSpell },
	{ kCreateFood, kCurePoison, kImmobilize, kNoSpell },
	{ kAcidSpray, kCureDisease, kSurface, kNoSpell },
	{ kDeadlySwarm, kParalyze, kNoSpell, kNoSpell },
	{ kRejuvenate, kStoneToFlesh, kNoSpell, kNoSpell },
	{ kMoonRay, kRaiseDead, kNoSpell, kNoSpell },
	{ kTownPortal, kNoSpell, kNoSpell, kNoSpell },
};

static const struct { byte afterLevel; uint32 perLevel; } kExperienceBands[] = {
	{10, 192000}, {13, 384000}, {15, 768000}, {20, 1536000},
	{30, 3072000}, {50, 1638400}, {75, 6144000}
};

bool calculateTrainingCost(const byte *resident, uint residentSize, uint16 record,
		int16 partyIndex, uint32 &cost) {
	if (!resident || residentSize < 0x10000 || uint(record) + Roster::kRecordSize > residentSize)
		return false;
	if (int16(Data::partyRosterSlot(resident, partyIndex)) >= int(Roster::kSlotCount)) {
		cost = 0;
		return true;
	}
	uint16 level = resident[record + Data::kBaseLevel];
	if (level != 255)
		++level;
	const byte town = resident[Data::kCurrentMapId];
	if (town >= ARRAYSIZE(kTownRates))
		return false;
	cost = uint16(kTownRates[town].multiplier * level * 50);
	return true;
}

bool getTrainingExperience(const byte *resident, uint residentSize, uint16 record,
		uint32 &experience) {
	if (!resident || residentSize < 0x10000 || uint(record) + Roster::kRecordSize > residentSize)
		return false;
	byte level = resident[record + Data::kBaseLevel];
	if (level != 255)
		++level;
	const byte classId = resident[record + Data::kClass];
	const bool higherCost = classId == Data::kPaladin || classId == Data::kArcher || classId == Data::kSorcerer || classId == Data::kNinja;
	const uint index = MIN<uint>(level, ARRAYSIZE(kStandardLevelXp)) - 1;
	experience = higherCost ? kHigherLevelXp[index] : kStandardLevelXp[index];
	for (uint i = 0; i < ARRAYSIZE(kExperienceBands) && level > kExperienceBands[i].afterLevel; ++i) {
		const uint end = i + 1 < ARRAYSIZE(kExperienceBands) ? MIN<uint>(level, kExperienceBands[i + 1].afterLevel) : level;
		experience += (end - kExperienceBands[i].afterLevel) * kExperienceBands[i].perLevel;
	}
	return true;
}

bool applyTrainingSpellGain(byte *resident, uint residentSize, uint16 record,
		uint16 &gained) {
	if (!resident || residentSize < 0x10000 || uint(record) + Roster::kRecordSize > residentSize)
		return false;
	const byte classId = resident[record + Data::kClass];
	const byte oldSpellLevel = resident[record + Data::kBaseSpellLevel];
	byte adjustedLevel = resident[record + Data::kBaseLevel];
	const bool halfCaster = classId == Data::kPaladin || classId == Data::kArcher;
	gained = 1;
	if (halfCaster) {
		adjustedLevel = byte(adjustedLevel - 6);
		if (adjustedLevel > 0xef) adjustedLevel = 0;
		if (resident[record + Data::kBaseLevel] < 6) gained = 0;
	}
	byte factor = oldSpellLevel;
	if (gained) {
		factor = byte((uint16(adjustedLevel) + 1) >> 1);
		if (factor <= oldSpellLevel || factor > 9) { --gained; factor = oldSpellLevel; }
		if (gained && halfCaster && factor > 7) --gained;
	}
	if (!gained) {
		if ((halfCaster ? 8 : 9) <= resident[record + Data::kBaseSpellLevel]) factor = resident[record + Data::kBaseLevel];
	} else {
		resident[record + Data::kBaseSpellLevel] = factor;
		resident[record + Data::kCurrentSpellLevel] = factor;
		if (factor < 9) {
			const auto &spells = (classId == Data::kCleric || classId == Data::kPaladin) ? kClericSpells : kSorcererSpells;
			for (byte spell : spells[factor - 1]) {
				if (spell == kNoSpell) continue;
				if (spell >= kSpellsPerSchool) spell -= kSpellsPerSchool;
				resident[uint16(record + Data::kKnownSpells + (spell >> 3))] |= byte(1 << (spell & 7));
			}
		}
	}
	const byte attribute = resident[record + (halfCaster ? Data::kBaseIntelligence : Data::kBasePersonality)];
	byte modifier;
	if (!Data::getAttributeModifier(resident, attribute, modifier)) return false;
	if (modifier > 0xf1) modifier = 0;
	const uint16 points = uint16(factor * (uint16(modifier) + 3));
	WRITE_LE_UINT16(resident + record + Data::kMaxSpellPoints, points);
	WRITE_LE_UINT16(resident + record + Data::kSpellPoints, points);
	return true;
}

bool trainCharacter(byte *resident, uint residentSize, uint16 record, uint32 cost,
		TrainingServices &services) {
	if (!resident || residentSize < 0x10000 || uint(record) + Roster::kRecordSize > residentSize)
		return false;
	services.clearTrainingRegion(7);
	const uint32 oldGold = READ_LE_UINT32(resident + record + Data::kGold);
	const bool canAfford = cost <= oldGold;
	uint16 gainedSpellLevel = 0;
	if (!resident[record + Data::kCondition]) {
		if (!cost) {
			uint32 gold = oldGold + (oldGold >> 1);
			if (gold > 50000) gold = 50000;
			WRITE_LE_UINT32(resident + record + Data::kGold, gold);
		} else if (!canAfford) {
			services.setTrainingCursor(18, 19); services.writeText("Sorry - you need");
			services.setTrainingCursor(18, 20); services.writeText("   more gold.");
		}
		if (canAfford) {
			if (cost) WRITE_LE_UINT32(resident + record + Data::kGold, oldGold - cost);
			if (resident[record + Data::kBaseLevel] != 0xff) ++resident[record + Data::kBaseLevel];
			if (resident[record + Data::kCurrentLevel] != 0xff) ++resident[record + Data::kCurrentLevel];
			const byte classId = resident[record + Data::kClass];
			if ((classId == Data::kNinja || classId == Data::kRobber) && resident[record + Data::kThievery] && resident[record + Data::kThievery] != 0xff)
				++resident[record + Data::kThievery];
			const byte town = resident[Data::kCurrentMapId];
			if (town >= ARRAYSIZE(kTownRates) || classId >= Data::kClassCount) return false;
			const uint16 numerator = kClassHitDice[classId] * kTownRates[town].multiplier;
			const uint16 divisor = kTownRates[town].divisor;
			uint16 remainder = numerator % divisor;
			uint16 hitPoints = numerator / divisor;
			if (classId == Data::kCleric || classId == Data::kNinja || classId == Data::kRobber) remainder = 0;
			if (remainder) ++hitPoints;
			byte modifier;
			if (!Data::getAttributeModifier(resident, resident[record + Data::kBaseEndurance], modifier)) return false;
			if (modifier > 0xef) modifier = 0;
			hitPoints = uint16(hitPoints + modifier);
			WRITE_LE_UINT16(resident + record + Data::kBaseMaxHitPoints, uint16(READ_LE_UINT16(resident + record + Data::kBaseMaxHitPoints) + hitPoints));
			WRITE_LE_UINT16(resident + record + Data::kCurrentMaxHitPoints, uint16(READ_LE_UINT16(resident + record + Data::kCurrentMaxHitPoints) + hitPoints));
			WRITE_LE_UINT16(resident + record + Data::kHitPoints, uint16(READ_LE_UINT16(resident + record + Data::kHitPoints) + hitPoints));
			if ((classId == Data::kPaladin || classId == Data::kArcher || classId == Data::kCleric || classId == Data::kSorcerer) &&
				!applyTrainingSpellGain(resident, residentSize, record, gainedSpellLevel)) return false;
			services.setTrainingCursor(20, 19); services.writeText("You gained "); services.writeTrainingNumber(hitPoints);
			services.setTrainingCursor(20, 20); services.writeText(" hit points");
			if (gainedSpellLevel) { services.setTrainingCursor(20, 21); services.writeText("and new spells"); }
			services.clearTrainingCells(7, 19, 15, 19); services.setTrainingCursor(7, 19);
			services.writeTrainingGold(READ_LE_UINT32(resident + record + Data::kGold));
		}
	} else {
		services.setTrainingCursor(18, 19); services.writeText("You have to be well");
		services.setTrainingCursor(18, 20); services.writeText("   to train here.");
	}
	return true;
}

} // namespace Game
} // namespace MM2
} // namespace MM
