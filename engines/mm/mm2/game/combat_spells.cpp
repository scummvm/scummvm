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
#include "mm/mm2/data/monsters.h"
#include "mm/mm2/data/resident.h"
#include "mm/mm2/game/combat_rules.h"
#include "mm/mm2/game/combat_spells.h"
#include "mm/mm2/game/damage.h"
#include "mm/mm2/game/party_spells.h"
#include "mm/mm2/game/spell_casting.h"
#include "mm/mm2/maps/map_data.h"
#include "mm/mm2/utils/random.h"

namespace MM {
namespace MM2 {
namespace Game {

static const uint16 kEncaseDamage[] = {10, 20, 40, 80};
static const byte kEncaseDamageKinds[] = {6, 5, 4, 5};

static const byte kSpellConditionMasks[] = {2, 4, 8, 16, 32, 64, 128};

void cancelCombatItem(const CombatCast &cast, byte *state) {
	discardBlockedCosts(cast, state);
	state[Data::kCastingFromItem] = 0;
	state[Data::kCastingSpell] = 0;
}

bool completeCombatCast(const CombatCast &cast, byte *state) {
	if (cast.item)
		return cast.kind != CombatSpellKind::banish && consumeItemTurn(state);
	state[Data::kCastingSpell] = 0;
	return state[Data::kSpellActed] != 0;
}

bool consumeItemTurn(byte *state) {
	if (!state[Data::kCastingFromItem])
		return false;
	state[Data::kCastingFromItem] = 0;
	return true;
}

CastPreparation prepareCombatCast(CombatCast &cast, byte *state, uint size, byte *caster, uint16 spellId, bool item) {
	cast = CombatCast();
	cast.id = spellId;
	cast.item = item;
	const bool healing = spellId == Game::kFirstAid || spellId == Game::kPowerCure || spellId == Game::kCureWounds ||
		spellId == Game::kCurePoison ||
		spellId == Game::kCureDisease || spellId == Game::kRemoveCondition || spellId == Game::kStoneToFlesh ||
			spellId == Game::kRaiseDead;
	cast.firstOverlay = healing || spellId == Game::kSorcererAwaken || spellId == Game::kProtectionFromMagic ||
		spellId == Game::kClericAwaken || spellId == Game::kProtectionFromElements;
	const bool secondOverlay = spellId == Game::kInvisibility || spellId == Game::kShield ||
		spellId == Game::kTimeDistortion || spellId == Game::kEntrapment ||
		spellId == Game::kPowerShield || spellId == Game::kBless || spellId == Game::kHolyBonus ||
			spellId == Game::kDivineIntervention;
	if (item)
		state[Data::kCastingFromItem] = 1;
	WRITE_LE_UINT16(&state[Data::kSpellDamage], 0);
	state[Data::kSpellStatusMode] = 0;
	WRITE_LE_UINT16(&state[Data::kCurrentSpellCasterOffset], (uint16)(caster - state));
	state[Data::kCastingSpell] = 1;
	if (spellId == Game::kTurnUndead || spellId == Game::kHolyWord) {
		cast.kind = Game::CombatSpellKind::banish;
		if (spellId == Game::kHolyWord)
			state[Data::kSpellIncludesReserves] = 1;
	} else if (Game::getCombatSpellEffect(spellId, cast.effect)) {
		cast.kind = Game::CombatSpellKind::offense;
		cast.available = MIN<byte>(state[Data::kEncounterMonsterCount], 10);
	} else if (healing || spellId == Game::kHeroism || spellId == Game::kFrenzy) {
		cast.kind = Game::CombatSpellKind::partyTarget;
		const uint16 count = READ_LE_UINT16(&state[Data::kPartyCount]);
		if (!count || count > 8)
			return CastPreparation::invalid;
		cast.available = count;
		cast.healing = spellId == Game::kFirstAid ? 8 : 15;
		if (spellId == Game::kPowerCure && !Game::rollSpellHealing(state, size, caster[Data::kCurrentLevel], cast.healing))
			return CastPreparation::invalid;
	} else if (!cast.firstOverlay && !secondOverlay) {
		state[Data::kCastingSpell] = 0;
		if (item)
			state[Data::kCastingFromItem] = state[Data::kSpellActed];
		return CastPreparation::unsupported;
	}
	if (!item && cast.kind != Game::CombatSpellKind::partyWide)
		state[Data::kSpellActed] = 0;
	cast.single = cast.kind == Game::CombatSpellKind::offense ? !cast.effect.selectMonster || cast.available == 1 :
		cast.kind != Game::CombatSpellKind::partyTarget || cast.available == 1;
	return CastPreparation::ready;
}

CastOutcome resolveCombatCast(const CombatCast &cast, byte *state, bool cancelled, byte target) {
	const bool item = cast.item;
	const bool blocked = !cancelled && (state[Data::kCurrentCellFlags] & 2);
	if (cast.kind == Game::CombatSpellKind::banish) {
		if (!item)
			state[Data::kSpellActed] = !cancelled;
		if (cancelled)
			return CastOutcome::finish;
		if (blocked || state[Data::kTurnUndeadUsed])
			return CastOutcome::failed;
		return CastOutcome::banish;
	}
	if (cast.kind == Game::CombatSpellKind::offense) {
		if (!cancelled && (!item || (cast.effect.selectMonster && (!cast.single || !blocked))))
			state[Data::kSpellActed] = 1;
		if (!item && cast.single && blocked)
			return cast.effect.selectMonster ? CastOutcome::secondFailure : CastOutcome::failed;
		if (cancelled)
			return CastOutcome::finish;
		if (blocked)
			return CastOutcome::failed;
		if (!cast.available && !(item && cast.id == Game::kIdentifyMonster)) {
			state[Data::kSpellActed] = 0;
			return CastOutcome::finish;
		}
		if (cast.effect.rearOnly && target < state[Data::kMonstersInMelee]) {
			state[Data::kSpellActed] = 1;
			return CastOutcome::failed;
		}
		return CastOutcome::offense;
	}
	if (cast.kind == Game::CombatSpellKind::partyTarget) {
		if (item && cast.single && blocked)
			return CastOutcome::itemFailed;
		if (!item && !cancelled)
			state[Data::kSpellActed] = 1;
		if (!item && cast.single && blocked)
			return CastOutcome::secondFailure;
		if (item && cancelled)
			return CastOutcome::cancelItem;
		if (cancelled) {
			if (cast.firstOverlay) {
				Game::clearSpellCosts(state);
			}
			return CastOutcome::finish;
		}
		state[Data::kSpellActed] = 1;
		if (blocked)
			return CastOutcome::failed;
		return CastOutcome::partyTarget;
	}
	if (!item)
		state[Data::kSpellActed] = !cancelled;
	if (cancelled)
		return CastOutcome::finish;
	return CastOutcome::partyWide;
}

bool settleCombatCast(const CombatCast &cast, byte *state, uint size, byte *caster, bool &refreshParty) {
	if (cast.kind == CombatSpellKind::banish)
		state[Data::kSpellIncludesReserves] = 0;
	refreshParty = cast.item || state[Data::kSpellActed];
	if (cast.item) {
		state[Data::kCastingFromItem] = state[Data::kSpellActed];
		state[Data::kCastingSpell] = 0;
		return true;
	}
	return !state[Data::kSpellActed] || applySpellCosts(state, size, caster, Data::kCharacterRecordSize);
}

PartyBoost castCombatBoost(byte *state, byte target, uint16 spellId) {
	const uint16 targetSlot = READ_LE_UINT16(&state[Data::kPartyRosterIndices + target * 2]);
	if (targetSlot >= 48)
		return kInvalidBoost;
	byte *member = state + Data::kRoster + targetSlot * Data::kCharacterRecordSize;
	if (spellId == Game::kHeroism) {
		member[Data::kCurrentLevel] += 6;
		return kHeroismApplied;
	}
	if (!state[Data::kFrenzyUsed]) {
		++state[Data::kFrenzyUsed];
		if (!member[Data::kCondition]) {
			member[Data::kCondition] = Data::kUnconscious;
			if (member[Data::kCurrentEndurance]) {
				--member[Data::kCurrentEndurance];
				WRITE_LE_UINT16(member + Data::kHitPoints, 0);
				WRITE_LE_UINT16(&state[Data::kSpellDamage], ((uint16)member[Data::kMeleeDamageDieSides] + member[Data::kMeleeWeaponBonus] + 10) * 2);
				++state[Data::kFrenzyBypassesResistance];
				return kFrenzyAttack;
			}
		}
	}
	return kBoostFailed;
}

bool healMoonRayParty(byte *state) {
	const int16 count = READ_LE_INT16(&state[Data::kPartyCount]);
	if (count > 8)
		return false;
	ResidentRandom healingRng(READ_LE_UINT16(&state[Data::kRandomSeed]));
	for (int i = 0; i < count; ++i) {
		const uint16 memberSlot = READ_LE_UINT16(&state[Data::kPartyRosterIndices + i * 2]);
		if (memberSlot >= 48)
			return false;
		byte *member = state + Data::kRoster + memberSlot * Data::kCharacterRecordSize;
		uint16 healing;
		if (!healingRng.range(1, 91, healing))
			return false;
		healing += 9;
		WRITE_LE_UINT16(&state[Data::kSpellDamage], healing);
		if (member[Data::kCondition] < Data::kTerminalCondition) {
			member[Data::kCondition] &= 0x2f;
			const uint16 hp = (uint16)(READ_LE_UINT16(member + Data::kHitPoints) + healing);
			WRITE_LE_UINT16(member + Data::kHitPoints, MIN<uint16>(hp, READ_LE_UINT16(member + Data::kCurrentMaxHitPoints)));
		}
	}
	WRITE_LE_UINT16(&state[Data::kRandomSeed], healingRng.seed());
	return true;
}

bool prepareEncasement(byte *state, byte &kind) {
	byte effect = state[Data::kSpellEncasementKind];
	if (effect)
		--effect;
	if (effect >= ARRAYSIZE(kEncaseDamage))
		return false;
	state[Data::kSpellStatusMode] = 2;
	WRITE_LE_UINT16(&state[Data::kSpellDamage], kEncaseDamage[effect]);
	kind = kEncaseDamageKinds[effect];
	return true;
}

bool rollOffensiveSpell(byte *state, const byte *character, uint16 spellId, byte target, byte available,
		const CombatSpellEffect &effect, byte &spellCount) {
	spellCount = effect.count;
	byte sides = effect.sides, bonus = effect.bonus, status = effect.status;
	const uint16 fixedDamage = effect.fixedDamage, randomLow = effect.randomLow, randomHigh = effect.randomHigh, randomBonus = effect.randomBonus;
	ResidentRandom rng(READ_LE_UINT16(&state[Data::kRandomSeed]));
	uint16 rolled = fixedDamage;
	if (sides || bonus) {
		rolled = 0;
		for (uint levelIndex = 0; levelIndex < character[Data::kCurrentLevel]; ++levelIndex) {
			uint16 die = 0;
			if (sides && !rng.range(1, sides, die))
				return false;
			rolled = (uint16)(rolled + die + bonus);
		}
	} else if (randomHigh) {
		if (!rng.range(randomLow, randomHigh, rolled))
			return false;
		rolled = (uint16)(rolled + randomBonus);
	}
	if (spellId == Game::kMassDistortion)
		rolled = READ_LE_UINT16(&state[Data::kMonsterHitPoints + target * 2]) >> 1;
	if (status == 0xff) {
		uint16 statusRoll;
		if (!rng.range(1, 9, statusRoll))
			return false;
		status = (byte)statusRoll;
		if (status == 7) {
			if (!rng.range(1, 4, statusRoll))
				return false;
			state[Data::kSpellEncasementKind] = (byte)statusRoll;
		}
	}
	WRITE_LE_UINT16(&state[Data::kRandomSeed], rng.seed());
	if (status) {
		state[Data::kSpellStatusCode] = status;
		state[Data::kSpellStatusMode] = 1;
		if (spellId == Game::kAirEncasement || spellId == Game::kWaterEncasement || spellId == Game::kEarthEncasement ||
			spellId == Game::kFireEncasement)
			state[Data::kSpellEncasementKind] = spellId == Game::kAirEncasement ? 1 : spellId == Game::kWaterEncasement ? 2 : spellId == Game::kEarthEncasement ? 3 : 4;
	}
	if (!spellCount) {
		const byte levelValue = character[Data::kCurrentLevel];
		spellCount = levelValue < 7 ? levelValue + 4 : levelValue >= available ? 11 : 10;
	}
	if (effect.areaReserve) {
		++state[Data::kSpellIncludesReserves];
		spellCount = state[Data::kEncounterMonsterCount];
	}
	WRITE_LE_UINT16(&state[Data::kSpellDamage], rolled);
	return true;
}

bool useDivineIntervention(byte *state, byte *character, bool &succeeded) {
	succeeded = true;
	if (state[Data::kDivineInterventionUsed])
		succeeded = false;
	else {
		++state[Data::kDivineInterventionUsed];
		character[Data::kAgeYears] = (byte)(character[Data::kAgeYears] + 5);
		if (character[Data::kAgeYears] > 200)
			character[Data::kAgeYears] = 200;
		const int16 count = READ_LE_INT16(&state[Data::kPartyCount]);
		if (count > 8)
			return false;
		for (int i = 0; i < count; ++i) {
			const uint16 memberSlot = READ_LE_UINT16(&state[Data::kPartyRosterIndices + i * 2]);
			if (memberSlot >= 48)
				return false;
			byte *member = state + Data::kRoster + memberSlot * Data::kCharacterRecordSize;
			if (member[Data::kCondition] != Data::kEradicated)
				member[Data::kCondition] = Data::kHealthy;
			WRITE_LE_UINT16(member + Data::kHitPoints, READ_LE_UINT16(member + Data::kCurrentMaxHitPoints));
		}
	}
	return true;
}

bool resolveSpellHit(byte *state, uint size, byte first, byte kind, SpellHit &hit) {
	hit = SpellHit();
	bool resisted = false;
	ResidentRandom rng(READ_LE_UINT16(state + Data::kRandomSeed));
	auto roll = [&](uint16 low, uint16 high, uint16 &value) {
		const bool valid = rng.range(low, high, value);
		WRITE_LE_UINT16(state + Data::kRandomSeed, rng.seed());
		return valid;
	};
	uint16 value;
	const uint16 caster = READ_LE_UINT16(state + Data::kCurrentSpellCasterOffset);
	if (caster > 0xff8e)
		return false;
	if (!state[Data::kFrenzyBypassesResistance]) {
		if (state[Data::kMonsterMagicResistance]) {
			if (!roll(state[caster + Data::kCurrentLevel], 90, value))
				return false;
			resisted = (byte)value < state[Data::kMonsterMagicResistance];
		}
		if (!resisted && kind)
			resisted = state[Data::kMonsterElementResistances + (kind - 1)] != 0;
		if (!resisted) {
			if (!roll(1, 191, value))
				return false;
			if ((byte)value <= state[Data::kEncounterMonsterIds + first]) {
				if (!state[Data::kSpellStatusMode])
					WRITE_LE_UINT16(state + Data::kSpellDamage, READ_LE_UINT16(state + Data::kSpellDamage) >> 1);
				else if (state[Data::kSpellStatusMode] == 1) {
					if (state[Data::kSpellStatusCode] < 9)
						resisted = true;
					else {
						WRITE_LE_UINT16(state + Data::kSpellDamage, 50);
						state[Data::kSpellStatusMode] = 0;
					}
				}
			}
		}
	}
	if (!resisted && !state[Data::kSpellStatusMode] && !READ_LE_UINT16(state + Data::kSpellDamage))
		resisted = true;
	hit.resisted = resisted;
	if (resisted)
		return true;
	if (!state[Data::kSpellStatusMode]) {
		hit.points = READ_LE_UINT16(state + Data::kSpellDamage);
		WRITE_LE_UINT16(state + Data::kAttackDamage, hit.points);
		return applyCombatMonsterDamage(state, size, hit.lethal);
	}
	hit.status = true;
	hit.effect = --state[Data::kSpellStatusCode];
	if (hit.effect >= 9)
		return false;
	if (hit.effect < 7)
		state[Data::kMonsterConditions + first] |= kSpellConditionMasks[hit.effect];
	else {
		state[Data::kMonsterRemovalPending] = 1;
		hit.lethal = true;
	}
	++state[Data::kSpellStatusCode];
	return true;
}

bool getCombatSpellEffect(uint16 spellId, CombatSpellEffect &effect) {
	effect = CombatSpellEffect();
	switch (spellId) {
	case kEnergyBlast:
		effect.sides = 5;
		effect.bonus = 1;
		break;
	case kFlameArrow:
		effect.randomLow = 1;
		effect.randomHigh = 5;
		effect.randomBonus = 3;
		effect.kind = 1;
		break;
	case kSleep:
		effect.status = 4;
		effect.kind = 5;
		effect.count = 0;
		break;
	case kElectricArrow:
		effect.randomLow = 1;
		effect.randomHigh = 9;
		effect.randomBonus = 7;
		effect.kind = 2;
		break;
	case kIdentifyMonster:
		break;
	case kAcidStream:
		effect.sides = 5;
		effect.bonus = 3;
		effect.kind = 4;
		break;
	case kLightningBolt:
		effect.sides = 5;
		effect.bonus = 1;
		effect.kind = 2;
		effect.count = 4;
		break;
	case kWeb:
		effect.status = 5;
		effect.kind = 6;
		effect.count = 0;
		effect.rearOnly = true;
		break;
	case kColdBeam:
		effect.bonus = 6;
		effect.kind = 3;
		break;
	case kFeebleMind:
		effect.status = 6;
		effect.count = 5;
		break;
	case kFireBall:
		effect.sides = 5;
		effect.bonus = 1;
		effect.kind = 1;
		effect.count = 6;
		effect.rearOnly = true;
		break;
	case kDisrupt:
		effect.fixedDamage = 100;
		effect.rearOnly = true;
		break;
	case kFingersOfDeath:
		effect.status = 8;
		effect.count = 3;
		effect.kind = 6;
		break;
	case kSandStorm:
		effect.sides = 7;
		effect.bonus = 1;
		effect.count = 10;
		break;
	case kDisintegration:
		effect.status = 9;
		effect.count = 3;
		break;
	case kFantasticFreeze:
		effect.bonus = 10;
		effect.kind = 3;
		effect.count = 3;
		effect.rearOnly = true;
		break;
	case kSuperShock:
		effect.bonus = 20;
		effect.kind = 2;
		break;
	case kDancingSword:
		effect.sides = 11;
		effect.bonus = 1;
		effect.count = 10;
		effect.selectMonster = false;
		break;
	case kPrismaticLight:
		effect.status = 0xff;
		effect.count = 10;
		effect.selectMonster = false;
		break;
	case kIncinerate:
		effect.sides = 21;
		effect.bonus = 19;
		effect.kind = 1;
		break;
	case kMegaVolts:
		effect.sides = 9;
		effect.bonus = 7;
		effect.count = 10;
		effect.kind = 2;
		effect.selectMonster = false;
		break;
	case kMeteorShower:
		effect.randomLow = 1;
		effect.randomHigh = 21;
		effect.randomBonus = 24;
		effect.selectMonster = false;
		effect.areaReserve = true;
		break;
	case kImplosion:
		effect.fixedDamage = 1000;
		break;
	case kInferno:
		effect.sides = 16;
		effect.bonus = 4;
		effect.count = 10;
		effect.kind = 1;
		effect.selectMonster = false;
		break;
	case kStarBurst:
		effect.randomLow = 1;
		effect.randomHigh = 161;
		effect.randomBonus = 39;
		effect.selectMonster = false;
		effect.areaReserve = true;
		break;
	case kApparition:
		effect.status = 3;
		effect.kind = 6;
		effect.count = 10;
		effect.selectMonster = false;
		break;
	case kPain:
		effect.randomLow = 1;
		effect.randomHigh = 12;
		effect.randomBonus = 3;
		break;
	case kSilence:
		effect.status = 1;
		effect.kind = 6;
		effect.count = 0;
		break;
	case kWeaken:
		effect.status = 2;
		effect.count = 10;
		effect.selectMonster = false;
		break;
	case kColdRay:
		effect.fixedDamage = 25;
		effect.count = 5;
		effect.kind = 3;
		effect.rearOnly = true;
		break;
	case kImmobilize:
		effect.status = 5;
		effect.count = 5;
		effect.kind = 6;
		break;
	case kAcidSpray:
		effect.randomLow = 1;
		effect.randomHigh = 49;
		effect.randomBonus = 11;
		effect.count = 3;
		effect.kind = 4;
		effect.rearOnly = true;
		break;
	case kAirEncasement:
		effect.status = 7;
		break;
	case kDeadlySwarm:
		effect.randomLow = 1;
		effect.randomHigh = 33;
		effect.randomBonus = 7;
		effect.count = 10;
		effect.selectMonster = false;
		break;
	case kParalyze:
		effect.status = 5;
		effect.count = 10;
		effect.kind = 6;
		effect.selectMonster = false;
		break;
	case kWaterEncasement:
		effect.status = 7;
		effect.kind = 3;
		break;
	case kEarthEncasement:
		effect.status = 7;
		effect.kind = 4;
		break;
	case kFieryFlail:
		effect.randomLow = 255;
		effect.randomHigh = 400;
		effect.kind = 1;
		break;
	case kMoonRay:
		effect.randomLow = 1;
		effect.randomHigh = 91;
		effect.randomBonus = 9;
		effect.count = 10;
		effect.selectMonster = false;
		break;
	case kFireEncasement:
		effect.status = 7;
		effect.kind = 1;
		break;
	case kMassDistortion:
		effect.count = 2;
		break;
	default:
		return false;
	}
	return true;
}

bool applyCombatSpell(byte *resident, uint size, const byte *character, uint characterSize,
		uint16 spellId, bool &succeeded) {
	if (!resident || size < 0x10000 || !character || characterSize < 0x72)
		return false;
	succeeded = true;
	uint16 counter = 0;
	switch (spellId) {
	case kInvisibility:
		counter = Data::kInvisibilityCounter;
		break;
	case kShield:
		counter = Data::kShieldCounter;
		break;
	case kPowerShield:
		counter = Data::kPowerShieldCounter;
		break;
	case kBless:
		counter = Data::kBlessCounter;
		break;
	case kTimeDistortion:
		if (resident[Data::kMapSpellRestrictions] & 8)
			succeeded = false;
		else
			++resident[Data::kTimeDistortionCounter];
		return true;
	case kEntrapment:
		if (resident[Data::kMapSpellRestrictions] & 1)
			succeeded = false;
		else
			++resident[Data::kEntrapmentCounter];
		return true;
	case kHolyBonus:
		resident[Data::kHolyBonusCounter] = (byte)(resident[Data::kHolyBonusCounter] + (character[Data::kCurrentLevel] >> 1));
		return true;
	default:
		return false;
	}
	if (resident[counter] != 0xff)
		++resident[counter];
	return true;
}

void advanceSpellHit(SpellHits &hits, byte *state) {
	WRITE_LE_UINT16(state + Data::kSpellDamage, hits.damage);
	state[Data::kSpellStatusMode] = hits.mode;
	--hits.count;
	++hits.first;
}

bool beginBanish(UndeadTargets &undead, byte *state, const byte *character, uint16 spell) {
	if (!state[Data::kEncounterMonsterCount]) {
		state[Data::kSpellActed] = 0;
		return false;
	}
	++state[Data::kTurnUndeadUsed];
	undead = Game::UndeadTargets();
	undead.strength = spell == Game::kHolyWord ? 0 : character[Data::kCurrentLevel];
	if (spell == Game::kTurnUndead && undead.strength < 16)
		undead.strength <<= 4;
	undead.remaining = state[Data::kEncounterMonsterCount];
	if (undead.strength && undead.remaining > 10)
		undead.remaining = 10;
	return true;
}

bool beginSpellHits(SpellHits &hits, byte *state, byte count, byte first, byte kind, bool monster) {
	const bool announce = state[Data::kSpellStatusMode] != 2;
	if (!announce)
		state[Data::kSpellStatusMode] = 0;
	hits.count = MIN<byte>(count, state[Data::kEncounterMonsterCount]);
	hits.first = first;
	hits.kind = kind;
	hits.end = state[Data::kSpellIncludesReserves] ? 11 : 10;
	hits.monster = monster;
	hits.damage = READ_LE_UINT16(state + Data::kSpellDamage);
	hits.mode = state[Data::kSpellStatusMode];
	return announce;
}

bool hasNextSpellHit(const SpellHits &hits, byte *state) {
	if (hits.count && hits.first != hits.end && hits.first < state[Data::kEncounterMonsterCount])
		return true;
	state[Data::kSpellIncludesReserves] = 0;
	state[Data::kTargetMonster] = 0;
	return false;
}

BanishStep nextBanish(UndeadTargets &undead, byte *state, uint size, const byte *monsters, uint monsterSize) {
	while (undead.remaining) {
		const byte target = undead.target;
		--undead.remaining;
		if (target > 10)
			return BanishStep::invalid;
		const uint id = state[Data::kEncounterMonsterIds + target];
		if ((id + 1) * 26 > monsterSize ||
				!Data::decodeEncounterMonster(monsters + id * 26, 26,
						state, size)) return BanishStep::invalid;
		if (state[Data::kMonsterIsUndead]) {
			uint16 threshold = 0xff;
			if (undead.strength) {
				ResidentRandom rng(READ_LE_UINT16(&state[Data::kRandomSeed]));
				if (!rng.range(1, undead.strength, threshold))
					return BanishStep::invalid;
				WRITE_LE_UINT16(&state[Data::kRandomSeed], rng.seed());
			}
			if (id <= (byte)threshold) {
				++undead.removed;
				return BanishStep::removed;
			}
		}
		if (++undead.target == 11)
			break;
	}
	return undead.removed ? BanishStep::done : BanishStep::failed;
}

bool prepareAreaHits(PartyTargets &targets, byte *state, uint size, byte effect, byte index, bool area) {
	byte juggleCount;
	if (!Game::rollMonsterSpecial(state, size, effect, index, area, juggleCount))
		return false;
	targets = Game::PartyTargets();
	targets.effect = effect;
	targets.area = area;
	targets.juggle = juggleCount;
	targets.damage = READ_LE_UINT16(&state[Data::kAttackDamage]);
	targets.savedTarget = state[Data::kTargetPartyMember];
	targets.reduction = state[Data::kCheckDamageReduction];
	targets.magic = state[Data::kCheckMagicResistance];
	targets.resistance = state[Data::kDamageResistance];
	targets.count = 1;
	if (area) {
		if (!Game::selectSpecialArea(state, size, targets.members, targets.count))
			return false;
	} else {
		if (!Game::selectRandomPartyTarget(state, size))
			return false;
		targets.members[0] = state[Data::kTargetPartyMember];
	}
	return true;
}

bool prepareConditionHits(PartyTargets &targets, byte *state, uint size, byte effect) {
	if (!Game::prepareMonsterSpecial(state, size, effect))
		return false;
	targets = Game::PartyTargets();
	targets.effect = effect;
	targets.resistance = state[Data::kDamageResistance];
	targets.mask = effect == 10 ? 0x82 : effect == 16 ? 0x10 : effect == 19 ? 0x81 :
		effect == 20 ? 0xff : effect == 28 ? 2 : 0x20;
	targets.savedTarget = state[Data::kTargetPartyMember];
	if (state[Data::kPartyCount] > 8)
		return false;
	targets.area = effect != 19 && effect != 20;
	targets.count = targets.area ? state[Data::kPartyCount] : 1;
	if (!targets.area && !Game::selectSpecialTarget(state, size))
		return false;
	for (byte i = 0; i < targets.count; ++i)
		targets.members[i] = targets.area ? i : state[Data::kTargetPartyMember];
	return true;
}

void restoreAreaHit(PartyTargets &targets, byte *state) {
	if (targets.restore) {
		WRITE_LE_UINT16(&state[Data::kAttackDamage], targets.damage);
		if (targets.area) {
			state[Data::kCheckDamageReduction] = targets.reduction;
			state[Data::kCheckMagicResistance] = targets.magic;
			state[Data::kDamageResistance] = targets.resistance;
		}
		targets.restore = false;
	}
}

bool castCombatHealing(const CombatCast &cast, byte *state, uint size, byte target, bool &applied) {
	const uint16 spellId = cast.id;
	if (spellId == Game::kFirstAid || spellId == Game::kPowerCure || spellId == Game::kCureWounds) {
		if (!Game::healSpellTarget(state, size,
				target, cast.healing, applied)) return false;
	} else if (spellId == Game::kRaiseDead) {
		if (!Game::raiseSpellTarget(state, size, target, applied))
			return false;
	} else if (!Game::cureSpellTarget(state, size,
			target, spellId, applied)) return false;
	return true;
}

PartyCastResult castCombatParty(const CombatCast &cast, byte *state, uint size, byte *character) {
	if (state[Data::kCurrentCellFlags] & 2)
		return PartyCastResult::blocked;
	const uint16 spellId = cast.id;
	bool succeeded = true;
	if (spellId == Game::kDivineIntervention) {
		if (!Game::useDivineIntervention(state, character, succeeded))
			return PartyCastResult::invalid;
	} else if (!cast.firstOverlay) {
		if (!Game::applyCombatSpell(state, size,
				character, Data::kCharacterRecordSize, spellId, succeeded)) return PartyCastResult::invalid;
	} else if (spellId == Game::kSorcererAwaken || spellId == Game::kClericAwaken) {
		if (!Game::awakenSpellParty(state, size))
			return PartyCastResult::invalid;
	} else if (!Game::setSpellProtection(state, size,
			character, Data::kCharacterRecordSize, spellId)) return PartyCastResult::invalid;
	if (cast.item)
		state[Data::kSpellActed] = 1;
	if (!succeeded)
		return PartyCastResult::failed;
	return spellId == Game::kDivineIntervention ? PartyCastResult::silent : PartyCastResult::applied;
}

bool finishOffensiveSpell(const CombatCast &cast, byte *state) {
	if (cast.id == Game::kMoonRay && !Game::healMoonRayParty(state))
		return false;
	if (cast.item)
		state[Data::kSpellActed] = 1;
	return true;
}

static void restoreConditionHit(const PartyTargets &targets, byte *state) {
	if (targets.next && targets.area) {
		state[Data::kCheckDamageReduction] = state[Data::kCheckMagicResistance] = 1;
		state[Data::kDamageResistance] = targets.resistance;
	}
}

void endConditionTargets(const PartyTargets &targets, byte *state) {
	restoreConditionHit(targets, state);
	state[Data::kTargetPartyMember] = targets.savedTarget;
}

bool nextConditionTarget(PartyTargets &targets, byte *state, uint size, uint16 &record, SpecialConditionResult &result) {
	restoreConditionHit(targets, state);
	const byte member = targets.members[targets.next++];
	const uint16 slot = READ_LE_UINT16(&state[Data::kPartyRosterIndices + member * 2]);
	if (slot >= 48)
		return false;
	record = Data::kRoster + slot * Data::kCharacterRecordSize;
	state[Data::kTargetPartyMember] = member;
	if (!Game::applySpecialCondition(state, size, record, targets.mask, result))
		return false;
	return true;
}

AreaEnd endAreaHits(const PartyTargets &targets, byte *state, uint size, const byte *monsters, uint monsterSize) {
	state[Data::kTargetPartyMember] = targets.savedTarget;
	if (targets.effect == 14)
		return juggleCombatParty(state, size, targets.juggle) ? AreaEnd::juggled : AreaEnd::invalid;
	if (targets.effect != 9 && targets.effect != 29)
		return AreaEnd::done;
	state[Data::kTargetMonster] = state[Data::kActingMonster];
	state[Data::kMonsterRemovalPending] = 0;
	if (!addCombatMonsterRewards(state, size))
		return AreaEnd::invalid;
	const uint id = state[Data::kEncounterMonsterIds + state[Data::kTargetMonster]];
	if ((id + 1) * 26 > monsterSize || !Data::decodeEncounterMonster(monsters + id * 26, 26, state, size))
		return AreaEnd::invalid;
	return AreaEnd::removeAttacker;
}

void beginCastSelection(byte *state, bool item) {
	if (item)
		state[Data::kCastingFromItem] = 0;
	state[Data::kSpellActed] = 0;
}

bool finishSpellRemoval(byte *state, uint size, SpellHits *hits) {
	if (!finishCombatReserveDeath(state, size, hits && !state[Data::kSpellStatusMode]))
		return false;
	state[Data::kMonsterRemovalPending] = 0;
	if (hits)
		--hits->first;
	return true;
}

bool loadSpellTarget(byte *state, uint size, byte first, const byte *monsters, uint monsterSize) {
	state[Data::kTargetMonster] = first;
	const uint id = state[Data::kEncounterMonsterIds + first];
	if ((id + 1) * 26 > monsterSize ||
			!Data::decodeEncounterMonster(monsters + id * 26, 26, state, size)) return false;
	return true;
}

bool removeBanishedMonster(byte *state, uint size, byte target) {
	state[Data::kMonsterRemovalPending] = 1;
	state[Data::kTargetMonster] = target;
	return addCombatMonsterRewards(state, size) && removeCombatMonsterSlot(state, size);
}

ItemSpellCheck checkCombatItemSpell(const byte *state, byte itemSpell, const Maps::MapData &map, byte &spellError) {
	const byte *metadata = state + Data::kSpellMetadata + itemSpell * 2;
	bool ceiling = false;
	if (Game::allowsSpellHere(metadata, true, false, spellError)) {
		if ((metadata[1] & 0x80) && state[Data::kOutdoors] != 1 &&
				!map.getCellCeiling(state[Data::kCurrentMapId], state[Data::kPlayX], state[Data::kPlayY], ceiling))
			return ItemSpellCheck::invalid;
		Game::allowsSpellHere(metadata, true, ceiling, spellError);
	} else if (!spellError) {
		return ItemSpellCheck::unavailable;
	}
	return ItemSpellCheck::checked;
}

void discardBlockedCosts(const CombatCast &cast, byte *state) {
	if (cast.firstOverlay) {
		Game::clearSpellCosts(state);
	}
}

AreaHit nextAreaTarget(PartyTargets &targets, byte *state, uint size, uint16 &record) {
	const byte target = targets.members[targets.next++];
	return hitPartyTarget(state, size, target, targets.area, targets.damage, record);
}

bool completeSpellTarget(SpellHits &hits, byte *state, uint size, const byte *monsters, uint monsterSize, const SpellHit &hit) {
	if (hit.lethal && !finishSpellRemoval(state, size, &hits))
		return false;
	if (!hit.resisted && !loadLastVisibleMonster(state, size, monsters, monsterSize))
		return false;
	advanceSpellHit(hits, state);
	return true;
}

bool strikeSpellTarget(SpellHits &hits, byte *state, uint size, const byte *monsters, uint monsterSize, MonsterSpellResult &result) {
	if (hits.first > 10 || !loadSpellTarget(state, size, hits.first, monsters, monsterSize))
		return false;
	const Common::String name = Data::monsterName(state);
	Common::strlcpy(result.name, name.c_str(), sizeof(result.name));
	if (!resolveSpellHit(state, size, hits.first, hits.kind, result.hit))
		return false;
	if (!result.hit.lethal)
		return true;
	if (!addCombatMonsterRewards(state, size))
		return false;
	result.showRemoval = !state[Data::kMonsterRemovalPending];
	result.fled = state[Data::kMonsterFled];
	return removeCombatMonsterSlot(state, size) && loadLastVisibleMonster(state, size, monsters, monsterSize);
}

} // namespace Game
} // namespace MM2
} // namespace MM
