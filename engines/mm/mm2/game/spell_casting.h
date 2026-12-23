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

enum SpellId : byte {
	kSorcererAwaken, kDetectMagic, kEnergyBlast, kFlameArrow,
	kSorcererLight, kLocation, kSleep,
	kEagleEye, kElectricArrow, kIdentifyMonster, kJump,
	kLevitate, kLloydsBeacon, kProtectionFromMagic,
	kAcidStream, kFly, kInvisibility, kLightningBolt,
	kWeb, kWizardEye,
	kColdBeam, kFeebleMind, kFireBall, kGuardDog,
	kShield, kTimeDistortion,
	kDisrupt, kFingersOfDeath, kSandStorm, kShelter,
	kTeleport,
	kDisintegration, kEntrapment, kFantasticFreeze, kRechargeItem,
	kSuperShock,
	kDancingSword, kDuplication, kEtherealize, kPrismaticLight,
	kIncinerate, kMegaVolts, kMeteorShower, kPowerShield,
	kImplosion, kInferno, kStarBurst, kEnchantItem,

	kApparition = 48, kClericAwaken, kBless, kFirstAid,
	kClericLight, kPowerCure, kTurnUndead,
	kCureWounds, kHeroism, kNaturesGate, kPain,
	kProtectionFromElements, kSilence, kWeaken,
	kColdRay, kCreateFood, kCurePoison, kImmobilize,
	kLastingLight, kWalkOnWater,
	kAcidSpray, kAirTransmutation, kCureDisease, kRestoreAlignment,
	kSurface, kHolyBonus,
	kAirEncasement, kDeadlySwarm, kFrenzy, kParalyze,
	kRemoveCondition,
	kEarthTransmutation, kRejuvenate, kStoneToFlesh, kWaterEncasement,
	kWaterTransmutation,
	kEarthEncasement, kFieryFlail, kMoonRay, kRaiseDead,
	kFireEncasement, kFireTransmutation, kMassDistortion, kTownPortal,
	kDivineIntervention, kHolyWord, kResurrection, kUncurseItem,
	kSpellCount,
	kNoSpell = 0x80
};

static const byte kSpellsPerSchool = kSpellCount / 2;

extern const byte kFirstSpellByLevel[9];

bool getKnownSpellId(const byte *character, uint size, byte level, byte number, uint16 &spellId);

uint16 computeSpellPointCost(byte encoding, byte currentLevel, byte effectiveLevel, uint16 spellId);

bool checkSpellRequirements(byte *resident, uint residentSize, const byte *character, uint characterSize,
		const byte *metadata, uint16 spellId, bool ceiling, byte &error);

bool allowsSpellHere(const byte *metadata, bool combat, bool indoorsWithCeiling, byte &error);

bool applySpellCosts(byte *resident, uint residentSize, byte *character, uint characterSize);

void clearSpellCosts(byte *resident);

bool settlePartySpell(byte *resident, uint size, byte *caster, bool fromItem);

} // namespace Game
} // namespace MM2
} // namespace MM

#endif
