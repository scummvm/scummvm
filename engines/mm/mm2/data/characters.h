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

#ifndef MM_MM2_DATA_CHARACTERS_H
#define MM_MM2_DATA_CHARACTERS_H

#include "common/scummsys.h"

namespace MM {
namespace MM2 {
namespace Data {

enum CharacterClass {
	kKnight, kPaladin, kArcher, kCleric, kSorcerer, kRobber, kNinja, kBarbarian, kClassCount
};

enum RolledAttribute {
	kRollMight, kRollIntellect, kRollPersonality, kRollEndurance, kRollSpeed, kRollAccuracy, kRollLuck, kRollCount
};

enum CharacterField {
	kInnTownAndFlags = 0xb,
	kSex = 0xc,
	kBaseAlignment = 0xd,
	kRace = 0xe,
	kClass = 0xf,
	kBaseMight = 0x10,
	kBaseIntelligence = 0x11,
	kBasePersonality = 0x12,
	kBaseSpeed = 0x13,
	kBaseAccuracy = 0x14,
	kBaseLuck = 0x15,
	kMagicResistance = 0x16,
	kFireResistance = 0x17,
	kElectricResistance = 0x18,
	kColdResistance = 0x19,
	kEnergyResistance = 0x1a,
	kSleepResistance = 0x1b,
	kPoisonResistance = 0x1c,
	kAcidResistance = 0x1d,
	kThievery = 0x1e,
	kEquipmentArmorClass = 0x1f,
	kBaseLevel = 0x20,
	kAgeYears = 0x21,
	kAgeDays = 0x22,
	kBaseSpellLevel = 0x23,
	kArmorClass = 0x24,
	kFood = 0x25,
	kCondition = 0x26,
	kBaseEndurance = 0x27,
	kEquippedItemIds = 0x28,
	kEquippedCharges = 0x2e,
	kEquippedAttributes = 0x34,
	kBackpackItems = 0x3a,
	kBackpackCharges = 0x40,
	kBackpackAttributes = 0x46,
	kMeleeDamageDieSides = 0x4c,
	kMeleeWeaponBonus = 0x4d,
	kMissileDamageDieSides = 0x4e,
	kMissileWeaponBonus = 0x4f,
	kSecondarySkillsPacked = 0x50,
	kKnownSpells = 0x51,
	kSpellPoints = 0x58,
	kMaxSpellPoints = 0x5a,
	kGems = 0x5c,
	kHitPoints = 0x5e,
	kBaseMaxHitPoints = 0x60,
	kExperience = 0x62,
	kGold = 0x66,
	kCurrentAlignment = 0x6a,
	kCurrentMight = 0x6b,
	kCurrentIntelligence = 0x6c,
	kCurrentPersonality = 0x6d,
	kCurrentSpeed = 0x6e,
	kCurrentAccuracy = 0x6f,
	kCurrentLuck = 0x70,
	kCurrentLevel = 0x71,
	kCurrentSpellLevel = 0x72,
	kCurrentEndurance = 0x73,
	kCurrentMaxHitPoints = 0x74,
	kTavernSpecialtyFlags = 0x76,
	kQuestTargetId = 0x78,
	kGuildAndProgressFlags = 0x79,
	kQuestFlags = 0x7c,
	kCircusAndProgressFlags = 0x7d,
	kTimeTravelAndProgressFlags = 0x80,
	kProgressFlags = 0x81
};

enum SecondarySkill {
	kSkillNone, kSkillArmsMaster, kSkillAthlete, kSkillCartographer, kSkillCrusader, kSkillDiplomat,
	kSkillGambler, kSkillGladiator, kSkillHero, kSkillLinguist, kSkillMerchant,
	kSkillMountaineer, kSkillNavigator, kSkillPathfinder, kSkillPickpocket, kSkillSoldier
};

constexpr uint kInventorySlots = 6;
constexpr uint kCharacterRecordSize = 0x82;

enum CharacterCondition {
	kHealthy = 0, kCursed = 1, kSilenced = 2, kDiseased = 4, kPoisoned = 8,
	kAsleep = 0x10, kParalyzed = 0x20, kUnconscious = 0x40,
	kTerminalCondition = 0x80, kDead = 0x81, kStone = 0x82, kEradicated = 0xff
};

extern const char *const kClassNames[kClassCount];
extern const char *const kRaceNames[5];
extern const char *const kAlignmentNames[3];

bool removeBrainSkill(byte *resident, uint residentSize, uint16 record, byte skill);

bool getAttributeModifier(const byte *resident, byte attribute, byte &modifier);

bool removeBackpackSlot(byte *record, uint recordSize, uint slot);

class CharacterRecord {
public:
	explicit CharacterRecord(const byte *record) : _record(record) {}

	byte condition() const;

	uint32 gold() const;

	uint16 hitPoints() const;

	const char *name() const;

private:
	const byte *_record;
};

class CharacterRoll {
public:
	byte stats[kRollCount] = {};
	byte eligible[kClassCount] = {};

	void exchange(uint first, uint second);

	void resetRace();

	uint16 roll(uint16 seed);

	void selectRace(byte race);

private:
	byte _original[kRollCount] = {};
};

void applyRaceAdjustments(byte *stats, byte race);

void checkClassEligibility(const byte *stats, byte *eligible);

uint16 rollAttributes(uint16 seed, byte *stats, byte *eligible);

} // namespace Data
} // namespace MM2
} // namespace MM

#endif
