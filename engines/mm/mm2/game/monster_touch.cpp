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
#include "common/util.h"
#include "mm/mm2/data/characters.h"
#include "mm/mm2/data/resident.h"
#include "mm/mm2/game/monster_touch.h"
#include "mm/mm2/utils/random.h"

namespace MM {
namespace MM2 {
namespace Game {

static const Data::CharacterCondition kTouchConditions[] = {
	Data::kPoisoned, Data::kDiseased, Data::kAsleep, Data::kCursed, Data::kSilenced, Data::kParalyzed,
	Data::kUnconscious
};
static const Data::CharacterField kTouchResistanceFields[] = {
	Data::kPoisonResistance, Data::kPoisonResistance, Data::kSleepResistance, Data::kMagicResistance,
	Data::kMagicResistance, Data::kPoisonResistance, Data::kPoisonResistance
};
static const byte kDrainAttributeOffsets[] = {0, 3, 4, 8, 1, 2, 6};
static const byte kBackpackFields[] = {Data::kBackpackItems, Data::kBackpackCharges, Data::kBackpackAttributes};

bool checkCombatMonsterTouch(byte *resident, uint residentSize, uint16 character, bool &touch) {
	if (!resident || residentSize < 0x10000 || resident[Data::kActingMonster] >= 10)
		return false;
	touch = false;
	if (resident[Data::kSuppressMonsterTouch] || !resident[Data::kMonsterTouchEffect] || resident[Data::kRangedAttack] || resident[(uint16)(character + Data::kCondition)] >= Data::kTerminalCondition)
		return true;
	const byte tier = resident[Data::kEncounterMonsterIds + resident[Data::kActingMonster]] >> 4;
	ResidentRandom rng(READ_LE_UINT16(resident + Data::kRandomSeed));
	auto roll = [&](uint16 high, uint16 &value) {
		const bool ok = rng.range(1, high, value);
		WRITE_LE_UINT16(resident + Data::kRandomSeed, rng.seed());
		return ok;
	};
	uint16 value;
	if (!roll(100, value))
		return false;
	if ((byte)value > (byte)(tier + resident[Data::kMonsterTouchChances + tier]) || resident[Data::kMonsterTouchDisabled])
		return true;
	if (!roll(100, value))
		return false;
	bool reduction = (byte)value >= 95;
	if ((byte)value > 5 && (byte)value < 95) {
		const byte level = resident[(uint16)(character + Data::kBaseLevel)];
		if (!roll((uint16)(level + 20), value))
			return false;
		const byte luck = resident[(uint16)(character + Data::kBaseLuck)];
		uint16 offset = Data::kAttributeModifierThresholds;
		byte modifier = 0xfd;
		uint visited = 0;
		while (resident[offset] < luck) {
			++offset;
			++modifier;
			if (++visited == 0x10000)
				return false;
		}
		byte adjusted = level + modifier;
		if (adjusted < level)
			adjusted = 2;
		reduction = (byte)value <= adjusted;
	}
	if (reduction || resident[Data::kMonsterTouchEffect] > kTouchRandom)
		return true;
	if (resident[Data::kMonsterTouchEffect] == kTouchRandom) {
		if (!roll(kTouchAssassinate, value))
			return false;
		resident[Data::kMonsterTouchEffect] = (byte)value;
	}
	touch = true;
	return true;
}

bool resolveStatusTouch(byte *resident, uint residentSize, uint16 character, bool &applied) {
	if (!resident || residentSize < 0x10000 ||
			!((resident[Data::kMonsterTouchEffect] >= kTouchPoison && resident[Data::kMonsterTouchEffect] <= kTouchEradicate) ||
			resident[Data::kMonsterTouchEffect] == kTouchDrainSpellPoints || resident[Data::kMonsterTouchEffect] == kTouchAssassinate))
		return false;
	const byte effect = resident[Data::kMonsterTouchEffect];
	WRITE_LE_UINT16(resident + Data::kCombatTouchTargetOffset, character);
	WRITE_LE_UINT16(resident + Data::kCombatTouchResult, 0);
	applied = false;
	if (effect >= kTouchKill && effect <= kTouchEradicate) {
		resident[(uint16)(character + Data::kCondition)] = effect == kTouchKill ? Data::kDead : effect == kTouchPetrify ? Data::kStone : Data::kEradicated;
		return true;
	}
	ResidentRandom rng(READ_LE_UINT16(resident + Data::kRandomSeed));
	uint16 roll;
	if (!rng.range(1, 100, roll))
		return false;
	WRITE_LE_UINT16(resident + Data::kRandomSeed, rng.seed());
	const byte resistance = effect == kTouchDrainSpellPoints ? Data::kEnergyResistance : effect == kTouchAssassinate ? Data::kThievery : kTouchResistanceFields[effect - kTouchPoison];
	applied = resident[(uint16)(character + resistance)] <= (byte)roll;
	WRITE_LE_UINT16(resident + Data::kCombatTouchResult, applied ? 1 : 0);
	if (applied) {
		if (effect == kTouchDrainSpellPoints)
			WRITE_LE_UINT16(resident + (uint16)(character + Data::kSpellPoints), 0);
		else if (effect == kTouchAssassinate)
			WRITE_LE_UINT16(resident + (uint16)(character + Data::kHitPoints), 0);
		if (effect != kTouchDrainSpellPoints && resident[(uint16)(character + Data::kCondition)] < Data::kTerminalCondition)
			resident[(uint16)(character + Data::kCondition)] |= effect == kTouchAssassinate ? Data::kUnconscious : kTouchConditions[effect - kTouchPoison];
	}
	return true;
}

bool resolveTheftTouch(byte *resident, uint residentSize, uint16 character, bool &applied) {
	if (!resident || residentSize < 0x10000)
		return false;
	const byte effect = resident[Data::kMonsterTouchEffect];
	if (effect != kTouchStealGold && effect != kTouchStealGems && (effect < kTouchStealFood || effect > kTouchStealValuables))
		return false;
	WRITE_LE_UINT16(resident + Data::kCombatTouchTargetOffset, character);
	WRITE_LE_UINT16(resident + Data::kCombatTouchResult, 0);
	ResidentRandom rng(READ_LE_UINT16(resident + Data::kRandomSeed));
	bool result = false;
	auto resistance = [&]() {
		uint16 roll;
		if (!rng.range(1, 100, roll))
			return false;
		WRITE_LE_UINT16(resident + Data::kRandomSeed, rng.seed());
		result = resident[(uint16)(character + Data::kThievery)] <= (byte)roll;
		WRITE_LE_UINT16(resident + Data::kCombatTouchResult, result ? 1 : 0);
		return true;
	};
	auto steal = [&](byte resource, bool takeAll) {
		const uint16 rosterAddress = (uint16)(Data::kPartyRosterIndices + (uint16)(resident[Data::kTargetPartyMember] * 2));
		if (resource == 0 && READ_LE_INT16(resident + rosterAddress) >= 24)
			return true;
		if (!resistance())
			return false;
		if (!result)
			return true;
		if (resource == 0) {
			const uint16 offset = (uint16)(character + Data::kGold);
			uint32 gold = READ_LE_UINT32(resident + offset);
			if (takeAll)
				gold = 0;
			else if (gold >= 0x10000)
				gold -= 0x10000;
			else if (gold >= 0x100)
				gold -= 0x100;
			else if (gold)
				--gold;
			WRITE_LE_UINT32(resident + offset, gold);
		} else if (resource == 1) {
			const uint16 offset = (uint16)(character + Data::kGems);
			uint16 gems = READ_LE_UINT16(resident + offset);
			if (takeAll)
				gems = 0;
			else if (gems >= 0x100)
				gems -= 0x100;
			else if (gems)
				--gems;
			WRITE_LE_UINT16(resident + offset, gems);
		} else {
			byte &food = resident[(uint16)(character + Data::kFood)];
			food = takeAll ? 0 : food >> 1;
		}
		return true;
	};
	if (effect == kTouchStealValuables) {
		if (!steal(2, true))
			return false;
		const bool foodResult = result;
		if (!steal(1, true))
			return false;
		const bool gemResult = result;
		if (!steal(0, true))
			return false;
		result = result || foodResult || gemResult;
		WRITE_LE_UINT16(resident + Data::kCombatTouchResult, result ? 1 : 0);
	} else {
		const byte resource = effect == kTouchStealGold || effect == kTouchStealAllGold ? 0 : effect == kTouchStealGems || effect == kTouchStealAllGems ? 1 : 2;
		if (!steal(resource, effect >= kTouchStealAllFood))
			return false;
	}
	applied = result;
	return true;
}

bool resolveDrainTouch(byte *resident, uint residentSize, uint16 character, bool &applied) {
	if (!resident || residentSize < 0x10000 || resident[Data::kMonsterTouchEffect] < kTouchAgeOneYear || resident[Data::kMonsterTouchEffect] > kTouchDrainExperience)
		return false;
	const byte effect = resident[Data::kMonsterTouchEffect];
	WRITE_LE_UINT16(resident + Data::kCombatTouchTargetOffset, character);
	WRITE_LE_UINT16(resident + Data::kCombatTouchResult, 0);
	auto subtract = [&](uint16 offset, byte amount) {
		byte &value = resident[(uint16)(character + offset)];
		if (value < amount) {
			value = 0;
			if (resident[(uint16)(character + Data::kCondition)] < Data::kTerminalCondition)
				resident[(uint16)(character + Data::kCondition)] = Data::kDead;
		} else {
			value -= amount;
		}
		WRITE_LE_UINT16(resident + Data::kCombatTouchResult, 1);
	};
	if (effect <= kTouchAgeFiveYears) {
		byte &age = resident[(uint16)(character + Data::kAgeYears)];
		age = (byte)(age + (effect == kTouchAgeOneYear ? 1 : 5));
		if (age > 200)
			age = 200;
		WRITE_LE_UINT16(resident + Data::kCombatTouchResult, 1);
	} else if (effect <= kTouchDrainRandomStat) {
		if (effect == kTouchDrainRandomStat) {
			ResidentRandom rng(READ_LE_UINT16(resident + Data::kRandomSeed));
			uint16 roll;
			if (!rng.range(1, 6, roll))
				return false;
			WRITE_LE_UINT16(resident + Data::kRandomSeed, rng.seed());
			subtract(0x0f + roll, 1);
		} else {
			for (byte offset : kDrainAttributeOffsets) {
				const byte value = resident[(uint16)(character + Data::kCurrentMight + offset)];
				const byte amount = effect == kTouchDrainTwoStatPoints ? 2 : value > 1 ? value >> 1 : value;
				subtract(Data::kCurrentMight + offset, amount);
			}
		}
	} else if (effect <= kTouchHalveLevel) {
		const byte level = resident[(uint16)(character + Data::kCurrentLevel)];
		const byte amount = effect == kTouchDrainTwoLevels ? 2 : level >> 1 ? level >> 1 : 1;
		subtract(Data::kCurrentLevel, amount);
	} else {
		ResidentRandom rng(READ_LE_UINT16(resident + Data::kRandomSeed));
		uint16 roll;
		if (!rng.range(1, 80, roll))
			return false;
		WRITE_LE_UINT16(resident + Data::kRandomSeed, rng.seed());
		const uint16 offset = (uint16)(character + Data::kExperience);
		const uint32 experience = READ_LE_UINT32(resident + offset);
		const uint32 loss = roll + 20;
		WRITE_LE_UINT32(resident + offset, experience > loss ? experience - loss : 0);
		WRITE_LE_UINT16(resident + Data::kCombatTouchResult, 1);
	}
	applied = READ_LE_UINT16(resident + Data::kCombatTouchResult) != 0;
	return true;
}

bool resolveItemTouch(byte *resident, uint residentSize, uint16 character, bool &applied) {
	if (!resident || residentSize < 0x10000)
		return false;
	const byte effect = resident[Data::kMonsterTouchEffect];
	if (effect != kTouchDestroyItem && effect != kTouchDestroyBackpack && effect != kTouchScrambleItems)
		return false;
	WRITE_LE_UINT16(resident + Data::kCombatTouchTargetOffset, character);
	WRITE_LE_UINT16(resident + Data::kCombatTouchResult, 0);
	ResidentRandom rng(READ_LE_UINT16(resident + Data::kRandomSeed));
	uint16 roll;
	if (!rng.range(1, 100, roll))
		return false;
	WRITE_LE_UINT16(resident + Data::kRandomSeed, rng.seed());
	applied = resident[(uint16)(character + Data::kThievery)] <= (byte)roll;
	WRITE_LE_UINT16(resident + Data::kCombatTouchResult, applied ? 1 : 0);
	if (!applied)
		return true;
	if (effect == kTouchDestroyItem) {
		uint slot = 0;
		while (slot < 6 && !resident[(uint16)(character + Data::kBackpackItems + slot)])
			++slot;
		if (slot < 6) {
			for (; slot < 5; ++slot) {
				for (byte offset : kBackpackFields)
					resident[(uint16)(character + offset + slot)] = resident[(uint16)(character + offset + slot + 1)];
			}
			for (byte offset : kBackpackFields)
				resident[(uint16)(character + offset + 5)] = 0;
		}
	} else if (effect == kTouchDestroyBackpack) {
		for (uint slot = 0; slot < 6; ++slot) {
			for (byte offset : kBackpackFields)
				resident[(uint16)(character + offset + slot)] = 0;
		}
	} else {
		for (uint slot = 0; slot < 6; ++slot) {
			byte &item = resident[(uint16)(character + Data::kBackpackItems + slot)];
			if (item && item < 0xd0) {
				if (!rng.range(1, 0xcf, roll))
					return false;
				WRITE_LE_UINT16(resident + Data::kRandomSeed, rng.seed());
				item = (byte)roll;
			}
		}
	}
	return true;
}

} // namespace Game
} // namespace MM2
} // namespace MM
