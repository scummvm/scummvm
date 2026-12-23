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
#include "mm/mm2/data/characters.h"
#include "mm/mm2/data/party.h"
#include "mm/mm2/data/resident.h"
#include "mm/mm2/game/damage.h"
#include "mm/mm2/game/treasure.h"
#include "mm/mm2/utils/random.h"

namespace MM {
namespace MM2 {
namespace Game {

static const uint16 kBaseTrapDamage[] = {3, 4, 4, 5, 6};

AreaHit hitPartyTarget(byte *state, uint size, byte target, bool area, uint16 damage, uint16 &record) {
	state[Data::kTargetPartyMember] = target;
	if (target >= 8)
		return kHitInvalid;
	if (area && target >= state[Data::kPartyCount])
		return kHitSkipped;
	const uint16 slot = READ_LE_UINT16(&state[Data::kPartyRosterIndices + state[Data::kTargetPartyMember] * 2]);
	if (slot >= 48)
		return kHitInvalid;
	record = Data::kRoster + slot * Data::kCharacterRecordSize;
	if (area && state[record + Data::kCondition] >= Data::kTerminalCondition)
		return kHitSkipped;
	if (state[Data::kPowerShieldCounter])
		damage >>= 1;
	if (!state[Data::kRangedAttack] && state[Data::kShieldCounter])
		damage >>= 1;
	WRITE_LE_UINT16(&state[Data::kAttackDamage], damage);
	if (!Game::applyCharacterDamage(state, size,
			record, damage, state[Data::kCheckDamageReduction], state[Data::kCheckMagicResistance], state[Data::kDamageResistance])) return kHitInvalid;
	return kHitApplied;
}

bool applyCharacterDamage(byte *resident, uint residentSize, uint16 record, uint16 damage,
		byte &reductionFlag, byte &magicFlag, byte &resistanceKind) {
	if (!resident || residentSize < 0x10000)
		return false;
	if (resident[(uint16)(record + Data::kCondition)] >= Data::kTerminalCondition)
		return true;
	uint16 roll;
	if (magicFlag) {
		if (!residentRandomRange(resident, 1, 100, roll))
			return false;
		if ((byte)(resident[(uint16)(record + Data::kMagicResistance)] + resident[Data::kProtectionFromMagic]) >= (byte)roll)
			return true;
	}
	magicFlag = 0;
	if (reductionFlag) {
		if (!residentRandomRange(resident, 1, 100, roll))
			return false;
		bool reduce = (byte)roll >= 95;
		if ((byte)roll > 5 && (byte)roll < 95) {
			const byte level = resident[(uint16)(record + Data::kBaseLevel)];
			if (!residentRandomRange(resident, 1, (uint16)(level + 20), roll))
				return false;
			const byte luck = resident[(uint16)(record + Data::kBaseLuck)];
			uint16 offset = Data::kAttributeModifierThresholds;
			byte modifier = 0xfd;
			uint count = 0;
			while (resident[offset] < luck) {
				++offset;
				++modifier;
				if (++count == 0x10000)
					return false;
			}
			byte adjusted = (byte)(level + modifier);
			if (adjusted < level)
				adjusted = 2;
			reduce = (byte)roll <= adjusted;
		}
		if (reduce)
			damage >>= 1;
	}
	const byte kind = resistanceKind;
	if (kind != 3 && kind != 0xff) {
		uint16 resistanceOffset = kind + 0x11;
		if (kind == 0)
			resistanceOffset = Data::kElectricResistance;
		else if (kind == 1)
			resistanceOffset = Data::kFireResistance;
		else if (kind == 2)
			resistanceOffset = Data::kPoisonResistance;
		const byte resistance = (byte)(resident[Data::kProtectionFromElements] + resident[(uint16)(record + resistanceOffset)]);
		if (!residentRandomRange(resident, 1, 100, roll))
			return false;
		if (resistance >= (byte)roll)
			damage >>= 2;
		else
			resistanceKind = 0;
	}
	const uint16 condition = (uint16)(record + Data::kCondition);
	const uint16 health = (uint16)(record + Data::kHitPoints);
	const uint16 hp = resident[health] | ((uint16)resident[(uint16)(health + 1)] << 8);
	if (damage) {
		resident[condition] &= ~Data::kAsleep;
		if (resident[condition] & Data::kUnconscious) {
			resident[condition] = Data::kDead;
			resident[health] = resident[(uint16)(health + 1)] = 0;
		} else if (hp <= damage) {
			resident[condition] |= Data::kUnconscious;
			resident[health] = resident[(uint16)(health + 1)] = 0;
		} else {
			const uint16 remaining = hp - damage;
			resident[health] = (byte)remaining;
			resident[(uint16)(health + 1)] = (byte)(remaining >> 8);
		}
	}
	WRITE_LE_UINT16(resident + Data::kAttackDamage, damage);
	return true;
}

static bool applyTrapDamage(byte *resident, uint residentSize, uint16 member, byte resistance) {
	if (!resident || residentSize < 0x10000)
		return false;
	uint16 damage = kBaseTrapDamage[getMapRewardIndex(resident)];
	byte shifts = resident[Data::kTrapDamageShift];
	while (shifts--)
		damage = (uint16)(damage << 1);
	uint16 record;
	int16 roster;
	if (!Data::getPartyRecordOffset(resident, member, record, roster))
		return false;
	byte reduction = 1, magicResistance = 1;
	return applyCharacterDamage(resident, residentSize, record, damage, reduction, magicResistance, resistance);
}

bool applyPartyTrapDamage(byte *resident, uint residentSize, byte variant, uint16 triggeringMember) {
	uint16 record;
	int16 roster;
	if (!Data::getPartyRecordOffset(resident, triggeringMember, record, roster))
		return false;
	if ((resident[record + Data::kClass] == Data::kNinja || resident[record + Data::kClass] == Data::kRobber) &&
			!applyTrapDamage(resident, residentSize, triggeringMember, (byte)(variant - 1))) return false;
	for (int16 i = 0; i < Data::partyMemberCount(resident); ++i) {
		if (!applyTrapDamage(resident, residentSize, i, (byte)(variant - 1)))
			return false;
	}
	return true;
}

} // namespace Game
} // namespace MM2
} // namespace MM
