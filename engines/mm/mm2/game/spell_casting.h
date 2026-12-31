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

#ifndef MM_MM2_GAME_SPELL_CASTING_H
#define MM_MM2_GAME_SPELL_CASTING_H

#include "common/scummsys.h"

namespace MM {
namespace MM2 {
namespace Game {

/**
 * Spell table indices shared by items, spell books and combat. The two schools occupy
 * consecutive ranges.
 * The no-spell marker is not a valid table index.
 */
enum SpellId : byte {
	kSorcererAwaken,      ///< Sorcerer level 1, choice 1; bit 0 of known-spells byte 0.
	kDetectMagic,         ///< Sorcerer level 1, choice 2; bit 1 of known-spells byte 0.
	kEnergyBlast,         ///< Sorcerer level 1, choice 3; bit 2 of known-spells byte 0.
	kFlameArrow,          ///< Sorcerer level 1, choice 4; bit 3 of known-spells byte 0.
	kSorcererLight,       ///< Sorcerer level 1, choice 5; bit 4 of known-spells byte 0.
	kLocation,            ///< Sorcerer level 1, choice 6; bit 5 of known-spells byte 0.
	kSleep,               ///< Sorcerer level 1, choice 7; bit 6 of known-spells byte 0.
	kEagleEye,            ///< Sorcerer level 2, choice 1; bit 7 of known-spells byte 0.
	kElectricArrow,       ///< Sorcerer level 2, choice 2; bit 0 of known-spells byte 1.
	kIdentifyMonster,     ///< Sorcerer level 2, choice 3; bit 1 of known-spells byte 1.
	kJump,                ///< Sorcerer level 2, choice 4; bit 2 of known-spells byte 1.
	kLevitate,            ///< Sorcerer level 2, choice 5; bit 3 of known-spells byte 1.
	kLloydsBeacon,        ///< Sorcerer level 2, choice 6; bit 4 of known-spells byte 1.
	kProtectionFromMagic, ///< Sorcerer level 2, choice 7; bit 5 of known-spells byte 1.
	kAcidStream,          ///< Sorcerer level 3, choice 1; bit 6 of known-spells byte 1.
	kFly,                 ///< Sorcerer level 3, choice 2; bit 7 of known-spells byte 1.
	kInvisibility,        ///< Sorcerer level 3, choice 3; bit 0 of known-spells byte 2.
	kLightningBolt,       ///< Sorcerer level 3, choice 4; bit 1 of known-spells byte 2.
	kWeb,                 ///< Sorcerer level 3, choice 5; bit 2 of known-spells byte 2.
	kWizardEye,           ///< Sorcerer level 3, choice 6; bit 3 of known-spells byte 2.
	kColdBeam,            ///< Sorcerer level 4, choice 1; bit 4 of known-spells byte 2.
	kFeebleMind,          ///< Sorcerer level 4, choice 2; bit 5 of known-spells byte 2.
	kFireBall,            ///< Sorcerer level 4, choice 3; bit 6 of known-spells byte 2.
	kGuardDog,            ///< Sorcerer level 4, choice 4; bit 7 of known-spells byte 2.
	kShield,              ///< Sorcerer level 4, choice 5; bit 0 of known-spells byte 3.
	kTimeDistortion,      ///< Sorcerer level 4, choice 6; bit 1 of known-spells byte 3.
	kDisrupt,             ///< Sorcerer level 5, choice 1; bit 2 of known-spells byte 3.
	kFingersOfDeath,      ///< Sorcerer level 5, choice 2; bit 3 of known-spells byte 3.
	kSandStorm,           ///< Sorcerer level 5, choice 3; bit 4 of known-spells byte 3.
	kShelter,             ///< Sorcerer level 5, choice 4; bit 5 of known-spells byte 3.
	kTeleport,            ///< Sorcerer level 5, choice 5; bit 6 of known-spells byte 3.
	kDisintegration,      ///< Sorcerer level 6, choice 1; bit 7 of known-spells byte 3.
	kEntrapment,          ///< Sorcerer level 6, choice 2; bit 0 of known-spells byte 4.
	kFantasticFreeze,     ///< Sorcerer level 6, choice 3; bit 1 of known-spells byte 4.
	kRechargeItem,        ///< Sorcerer level 6, choice 4; bit 2 of known-spells byte 4.
	kSuperShock,          ///< Sorcerer level 6, choice 5; bit 3 of known-spells byte 4.
	kDancingSword,        ///< Sorcerer level 7, choice 1; bit 4 of known-spells byte 4.
	kDuplication,         ///< Sorcerer level 7, choice 2; bit 5 of known-spells byte 4.
	kEtherealize,         ///< Sorcerer level 7, choice 3; bit 6 of known-spells byte 4.
	kPrismaticLight,      ///< Sorcerer level 7, choice 4; bit 7 of known-spells byte 4.
	kIncinerate,          ///< Sorcerer level 8, choice 1; bit 0 of known-spells byte 5.
	kMegaVolts,           ///< Sorcerer level 8, choice 2; bit 1 of known-spells byte 5.
	kMeteorShower,        ///< Sorcerer level 8, choice 3; bit 2 of known-spells byte 5.
	kPowerShield,         ///< Sorcerer level 8, choice 4; bit 3 of known-spells byte 5.
	kImplosion,           ///< Sorcerer level 9, choice 1; bit 4 of known-spells byte 5.
	kInferno,             ///< Sorcerer level 9, choice 2; bit 5 of known-spells byte 5.
	kStarBurst,           ///< Sorcerer level 9, choice 3; bit 6 of known-spells byte 5.
	kEnchantItem,         ///< Sorcerer level 9, choice 4; bit 7 of known-spells byte 5.

	kApparition = 48,        ///< Cleric level 1, choice 1; bit 0 of known-spells byte 0.
	kClericAwaken,           ///< Cleric level 1, choice 2; bit 1 of known-spells byte 0.
	kBless,                  ///< Cleric level 1, choice 3; bit 2 of known-spells byte 0.
	kFirstAid,               ///< Cleric level 1, choice 4; bit 3 of known-spells byte 0.
	kClericLight,            ///< Cleric level 1, choice 5; bit 4 of known-spells byte 0.
	kPowerCure,              ///< Cleric level 1, choice 6; bit 5 of known-spells byte 0.
	kTurnUndead,             ///< Cleric level 1, choice 7; bit 6 of known-spells byte 0.
	kCureWounds,             ///< Cleric level 2, choice 1; bit 7 of known-spells byte 0.
	kHeroism,                ///< Cleric level 2, choice 2; bit 0 of known-spells byte 1.
	kNaturesGate,            ///< Cleric level 2, choice 3; bit 1 of known-spells byte 1.
	kPain,                   ///< Cleric level 2, choice 4; bit 2 of known-spells byte 1.
	kProtectionFromElements, ///< Cleric level 2, choice 5; bit 3 of known-spells byte 1.
	kSilence,                ///< Cleric level 2, choice 6; bit 4 of known-spells byte 1.
	kWeaken,                 ///< Cleric level 2, choice 7; bit 5 of known-spells byte 1.
	kColdRay,                ///< Cleric level 3, choice 1; bit 6 of known-spells byte 1.
	kCreateFood,             ///< Cleric level 3, choice 2; bit 7 of known-spells byte 1.
	kCurePoison,             ///< Cleric level 3, choice 3; bit 0 of known-spells byte 2.
	kImmobilize,             ///< Cleric level 3, choice 4; bit 1 of known-spells byte 2.
	kLastingLight,           ///< Cleric level 3, choice 5; bit 2 of known-spells byte 2.
	kWalkOnWater,            ///< Cleric level 3, choice 6; bit 3 of known-spells byte 2.
	kAcidSpray,              ///< Cleric level 4, choice 1; bit 4 of known-spells byte 2.
	kAirTransmutation,       ///< Cleric level 4, choice 2; bit 5 of known-spells byte 2.
	kCureDisease,            ///< Cleric level 4, choice 3; bit 6 of known-spells byte 2.
	kRestoreAlignment,       ///< Cleric level 4, choice 4; bit 7 of known-spells byte 2.
	kSurface,                ///< Cleric level 4, choice 5; bit 0 of known-spells byte 3.
	kHolyBonus,              ///< Cleric level 4, choice 6; bit 1 of known-spells byte 3.
	kAirEncasement,          ///< Cleric level 5, choice 1; bit 2 of known-spells byte 3.
	kDeadlySwarm,            ///< Cleric level 5, choice 2; bit 3 of known-spells byte 3.
	kFrenzy,                 ///< Cleric level 5, choice 3; bit 4 of known-spells byte 3.
	kParalyze,               ///< Cleric level 5, choice 4; bit 5 of known-spells byte 3.
	kRemoveCondition,        ///< Cleric level 5, choice 5; bit 6 of known-spells byte 3.
	kEarthTransmutation,     ///< Cleric level 6, choice 1; bit 7 of known-spells byte 3.
	kRejuvenate,             ///< Cleric level 6, choice 2; bit 0 of known-spells byte 4.
	kStoneToFlesh,           ///< Cleric level 6, choice 3; bit 1 of known-spells byte 4.
	kWaterEncasement,        ///< Cleric level 6, choice 4; bit 2 of known-spells byte 4.
	kWaterTransmutation,     ///< Cleric level 6, choice 5; bit 3 of known-spells byte 4.
	kEarthEncasement,        ///< Cleric level 7, choice 1; bit 4 of known-spells byte 4.
	kFieryFlail,             ///< Cleric level 7, choice 2; bit 5 of known-spells byte 4.
	kMoonRay,                ///< Cleric level 7, choice 3; bit 6 of known-spells byte 4.
	kRaiseDead,              ///< Cleric level 7, choice 4; bit 7 of known-spells byte 4.
	kFireEncasement,         ///< Cleric level 8, choice 1; bit 0 of known-spells byte 5.
	kFireTransmutation,      ///< Cleric level 8, choice 2; bit 1 of known-spells byte 5.
	kMassDistortion,         ///< Cleric level 8, choice 3; bit 2 of known-spells byte 5.
	kTownPortal,             ///< Cleric level 8, choice 4; bit 3 of known-spells byte 5.
	kDivineIntervention,     ///< Cleric level 9, choice 1; bit 4 of known-spells byte 5.
	kHolyWord,               ///< Cleric level 9, choice 2; bit 5 of known-spells byte 5.
	kResurrection,           ///< Cleric level 9, choice 3; bit 6 of known-spells byte 5.
	kUncurseItem,            ///< Cleric level 9, choice 4; bit 7 of known-spells byte 5.
	kSpellCount,             ///< Total entries in both spell lists.
	kNoSpell = 0x80          ///< Empty slot in a spell selection table.
};

static const byte kSpellsPerSchool = kSpellCount / 2; ///< Number of spell IDs in each school.

extern const byte kFirstSpellByLevel[9]; ///< Zero-based offset of each level's first spell within its school.

/**
 * Resolve one-based level and spell choices against the character's known-spell bits. Return a
 * global spell ID only for a valid learned spell.
 */
bool getKnownSpellId(const byte *character, uint size, byte level, byte number, uint16 &spellId);

/**
 * Decode a fixed, level-scaled or target-count cost. Cap the variable contribution at ten
 * except for Meteor Shower and Star Burst.
 */
uint16 computeSpellPointCost(byte encoding, byte currentLevel, byte effectiveLevel, uint16 spellId);

/**
 * Stage point and gem costs in resident memory and check location and funds without debiting
 * the caster. Set the rejection code for failed gameplay checks.
 */
bool checkSpellRequirements(byte *resident, uint residentSize, const byte *character, uint characterSize,
		const byte *metadata, uint16 spellId, bool ceiling, byte &error);

/**
 * Check combat and ceiling restrictions from the two metadata bytes. A reserved restriction
 * can reject the spell with error still zero.
 */
bool allowsSpellHere(const byte *metadata, bool combat, bool indoorsWithCeiling, byte &error);

/**
 * Deduct staged gems and affordable spell points, clear both costs and request a sheet refresh
 * unless leaving play. Reject invalid buffers.
 */
bool applySpellCosts(byte *resident, uint residentSize, byte *character, uint characterSize);

/**
 * Clear both pending spell costs without changing the caster's balance.
 */
void clearSpellCosts(byte *resident);

/**
 * Charge an effective non-item cast and clear its casting flags. Leave item casts and spells
 * that did not act untouched.
 */
bool settlePartySpell(byte *resident, uint size, byte *caster, bool fromItem);

} // namespace Game
} // namespace MM2
} // namespace MM

#endif
