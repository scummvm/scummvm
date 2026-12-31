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

/**
 * Indices used by the roster, class restrictions and attribute eligibility tables.
 */
enum CharacterClass {
	kKnight,    ///< Requires Might 15.
	kPaladin,   ///< Requires Might, Personality and Endurance 13.
	kArcher,    ///< Requires Intellect and Accuracy 13.
	kCleric,    ///< Requires Personality 13.
	kSorcerer,  ///< Requires Intellect 13.
	kRobber,    ///< Requires Luck 13.
	kNinja,     ///< Requires Speed and Accuracy 13.
	kBarbarian, ///< Requires Endurance 15.
	kClassCount ///< Number of playable classes, not a roster class.
};

/**
 * Position in a character roll. The exchange prompt labels these positions A through G.
 */
enum RolledAttribute {
	kRollMight,       ///< Exchange choice A, Might.
	kRollIntellect,   ///< Exchange choice B, Intellect.
	kRollPersonality, ///< Exchange choice C, Personality.
	kRollEndurance,   ///< Exchange choice D, Endurance.
	kRollSpeed,       ///< Exchange choice E, Speed.
	kRollAccuracy,    ///< Exchange choice F, Accuracy.
	kRollLuck,        ///< Exchange choice G, Luck.
	kRollCount        ///< Length of the roll and exchange arrays.
};

/**
 * Byte offsets from the start of one packed character, not from the start of resident memory.
 */
enum CharacterField {
	kInnTownAndFlags = 0xb,             ///< Inn town in the low seven bits; zero denotes a free slot.
	kSex = 0xc,                         ///< Sex used for character and encounter checks.
	kBaseAlignment = 0xd,               ///< Original alignment before changes during play.
	kRace = 0xe,                        ///< Race selected at creation.
	kClass = 0xf,                       ///< Class governing training and spell access.
	kBaseMight = 0x10,                  ///< Unmodified Might.
	kBaseIntelligence = 0x11,           ///< Unmodified Intelligence.
	kBasePersonality = 0x12,            ///< Unmodified Personality.
	kBaseSpeed = 0x13,                  ///< Unmodified Speed.
	kBaseAccuracy = 0x14,               ///< Unmodified Accuracy.
	kBaseLuck = 0x15,                   ///< Unmodified Luck.
	kMagicResistance = 0x16,            ///< Resistance to magic.
	kFireResistance = 0x17,             ///< Resistance to fire.
	kElectricResistance = 0x18,         ///< Resistance to electricity.
	kColdResistance = 0x19,             ///< Resistance to cold.
	kEnergyResistance = 0x1a,           ///< Resistance to energy.
	kSleepResistance = 0x1b,            ///< Resistance to sleep.
	kPoisonResistance = 0x1c,           ///< Resistance to poison.
	kAcidResistance = 0x1d,             ///< Resistance to acid.
	kThievery = 0x1e,                   ///< Skill tested when picking locks and avoiding traps.
	kEquipmentArmorClass = 0x1f,        ///< Armor class contributed by worn items.
	kBaseLevel = 0x20,                  ///< Trained level before temporary changes.
	kAgeYears = 0x21,                   ///< Age in whole years.
	kAgeDays = 0x22,                    ///< Days accumulated toward the next birthday.
	kBaseSpellLevel = 0x23,             ///< Learned spell level before modifiers.
	kArmorClass = 0x24,                 ///< Effective armor class.
	kFood = 0x25,                       ///< Food rations carried.
	kCondition = 0x26,                  ///< Current ailments and incapacitation state.
	kBaseEndurance = 0x27,              ///< Unmodified Endurance.
	kEquippedItemIds = 0x28,            ///< Six equipped item IDs.
	kEquippedCharges = 0x2e,            ///< Remaining charges by equipment slot.
	kEquippedAttributes = 0x34,         ///< Item modifiers by equipment slot.
	kBackpackItems = 0x3a,              ///< Six carried item IDs.
	kBackpackCharges = 0x40,            ///< Remaining charges by backpack slot.
	kBackpackAttributes = 0x46,         ///< Item modifiers by backpack slot.
	kMeleeDamageDieSides = 0x4c,        ///< Number of sides on the melee damage die.
	kMeleeWeaponBonus = 0x4d,           ///< Bonus from the equipped melee weapon.
	kMissileDamageDieSides = 0x4e,      ///< Number of sides on the missile damage die.
	kMissileWeaponBonus = 0x4f,         ///< Bonus from the equipped missile weapon.
	kSecondarySkillsPacked = 0x50,      ///< Two skill IDs, one per nibble.
	kKnownSpells = 0x51,                ///< Six bytes of learned spells for the character's school.
	kSpellPoints = 0x58,                ///< Available spell points (16 bits).
	kMaxSpellPoints = 0x5a,             ///< Spell point capacity (16 bits).
	kGems = 0x5c,                       ///< Gems carried (16 bits).
	kHitPoints = 0x5e,                  ///< Remaining hit points (16 bits).
	kBaseMaxHitPoints = 0x60,           ///< Unmodified hit point maximum (16 bits).
	kExperience = 0x62,                 ///< Accumulated experience (32 bits).
	kGold = 0x66,                       ///< Gold carried (32 bits).
	kCurrentAlignment = 0x6a,           ///< Alignment used for current checks.
	kCurrentMight = 0x6b,               ///< Effective Might.
	kCurrentIntelligence = 0x6c,        ///< Effective Intelligence.
	kCurrentPersonality = 0x6d,         ///< Effective Personality.
	kCurrentSpeed = 0x6e,               ///< Effective Speed.
	kCurrentAccuracy = 0x6f,            ///< Effective Accuracy.
	kCurrentLuck = 0x70,                ///< Effective Luck.
	kCurrentLevel = 0x71,               ///< Effective character level.
	kCurrentSpellLevel = 0x72,          ///< Effective spell level.
	kCurrentEndurance = 0x73,           ///< Effective Endurance.
	kCurrentMaxHitPoints = 0x74,        ///< Hit point limit after modifiers (16 bits).
	kTavernSpecialtyFlags = 0x76,       ///< Tavern specialties sampled by this character.
	kQuestTargetId = 0x78,              ///< Target of the assigned quest.
	kGuildAndProgressFlags = 0x79,      ///< Guild membership and script progress bits.
	kQuestFlags = 0x7c,                 ///< Quest completion and assignment bits.
	kCircusAndProgressFlags = 0x7d,     ///< Circus and other event flags.
	kTimeTravelAndProgressFlags = 0x80, ///< Time travel and other event flags.
	kProgressFlags = 0x81               ///< Additional character-specific script flags.
};

/**
 * Skill codes packed into the character's secondary skill byte. Zero denotes an empty slot.
 */
enum SecondarySkill {
	kSkillNone,         ///< Empty skill slot.
	kSkillArmsMaster,   ///< Contributes five points of accuracy.
	kSkillAthlete,      ///< Contributes five points of speed.
	kSkillCartographer, ///< Counted when refreshing the automap.
	kSkillCrusader,     ///< Crusader skill code in a roster slot.
	kSkillDiplomat,     ///< Contributes five points of personality.
	kSkillGambler,      ///< Contributes five points of luck.
	kSkillGladiator,    ///< Contributes five points of might.
	kSkillHero,         ///< Contributes one point to each hero skill attribute.
	kSkillLinguist,     ///< Contributes five points of intelligence.
	kSkillMerchant,     ///< Checked when calculating shop terms.
	kSkillMountaineer,  ///< Party skill counted for mountain travel.
	kSkillNavigator,    ///< Navigator skill code in a roster slot.
	kSkillPathfinder,   ///< Party skill counted for pathfinding.
	kSkillPickpocket,   ///< Contributes fifteen points of thievery.
	kSkillSoldier       ///< Contributes five points of endurance.
};

constexpr uint kInventorySlots = 6;         ///< Number of slots in each of the equipment and backpack arrays.
constexpr uint kCharacterRecordSize = 0x82; ///< Byte stride between consecutive characters in the roster.

/**
 * The low bits can be combined for ordinary conditions. Terminal values are complete
 * codes, not independent ailments.
 */
enum CharacterCondition {
	kHealthy = 0,              ///< No condition bits set.
	kCursed = 1,               ///< Curse flag.
	kSilenced = 2,             ///< Silence flag.
	kDiseased = 4,             ///< Disease flag.
	kPoisoned = 8,             ///< Poison flag.
	kAsleep = 0x10,            ///< Sleep flag.
	kParalyzed = 0x20,         ///< Paralysis flag.
	kUnconscious = 0x40,       ///< Unconsciousness flag.
	kTerminalCondition = 0x80, ///< Boundary between ordinary flags and terminal codes.
	kDead = 0x81,              ///< Dead, not a combination of curse and another flag.
	kStone = 0x82,             ///< Turned to stone.
	kEradicated = 0xff         ///< Eradicated, not every ordinary condition at once.
};

extern const char *const kClassNames[kClassCount]; ///< Display names indexed by character class.
extern const char *const kRaceNames[5];            ///< Display names indexed by race.
extern const char *const kAlignmentNames[3];       ///< Display names indexed by alignment.

/**
 * Reverse the skill's attribute bonuses without clearing the packed skill ID. Clamp each
 * affected value at zero and return false for an invalid record buffer.
 */
bool removeBrainSkill(byte *resident, uint residentSize, uint16 record, byte skill);

/**
 * Find the first threshold covering the attribute and write its byte-encoded modifier,
 * starting at -3. Return false if the table index wraps.
 */
bool getAttributeModifier(const byte *resident, byte attribute, byte &modifier);

/**
 * Compact the item, charge and attribute arrays after removing a backpack slot. Reject an
 * invalid slot or a short record.
 */
bool removeBackpackSlot(byte *record, uint recordSize, uint slot);

/**
 * Read-only access to one packed character. The caller owns the record bytes.
 */
class CharacterRecord {
public:
	/**
	 * Borrow a packed character record without copying its contents.
	 */
	explicit CharacterRecord(const byte *record) : _record(record) {}

	/**
	 * Return the raw condition byte, which can hold combined ailments or a terminal code.
	 */
	byte condition() const;

	/**
	 * Read the character's individual 32-bit gold balance.
	 */
	uint32 gold() const;

	/**
	 * Read remaining hit points rather than the modified or base maximum.
	 */
	uint16 hitPoints() const;

	/**
	 * Return the name at the start of the borrowed record without trimming its padding.
	 */
	const char *name() const;

private:
	const byte *_record; ///< Borrowed start of a packed roster entry.
};

/**
 * Keeps the rolled attributes separate from race adjustments during creation.
 */
class CharacterRoll {
public:
	byte stats[kRollCount] = {};     ///< Current roll after exchanges and race adjustments.
	byte eligible[kClassCount] = {}; ///< Class eligibility indexed by class ID.

	/**
	 * Swap two valid rolled attributes and recompute class eligibility. Ignore out-of-range indices.
	 */
	void exchange(uint first, uint second);

	/**
	 * Restore the attribute values saved just before the last race selection.
	 */
	void resetRace();

	/**
	 * Replace the attributes and eligible classes with a fresh roll and return the advanced random seed.
	 */
	uint16 roll(uint16 seed);

	/**
	 * Save the current roll for cancellation, then apply the chosen race's modifiers in place.
	 */
	void selectRace(byte race);

private:
	byte _original[kRollCount] = {}; ///< Attributes saved before applying racial modifiers.
};

/**
 * Add the indexed race's adjustment to each rolled attribute.
 */
void applyRaceAdjustments(byte *stats, byte race);

/**
 * Fill one eligibility flag per class from its minimum attribute requirements.
 */
void checkClassEligibility(const byte *stats, byte *eligible);

/**
 * Accumulate three passes of attribute rolls, fill the class eligibility flags and return the
 * updated seed.
 */
uint16 rollAttributes(uint16 seed, byte *stats, byte *eligible);

} // namespace Data
} // namespace MM2
} // namespace MM

#endif
