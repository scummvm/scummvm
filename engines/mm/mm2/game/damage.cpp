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
#include "mm/mm2/data/party.h"
#include "mm/mm2/game/damage.h"
#include "mm/mm2/game/treasure.h"
#include "mm/mm2/utils/random.h"

namespace MM {
namespace MM2 {
namespace Game {

bool applyCharacterDamage(byte *resident, uint residentSize, uint16 record, uint16 damage,
		byte &reductionFlag, byte &magicFlag, byte &resistanceKind) {
	if (!resident || residentSize < 0x10000)
		return false;
	if (resident[uint16(record + 0x26)] >= 0x80)
		return true;
	uint16 roll;
	if (magicFlag) {
		if (!residentRandomRange(resident, 1, 100, roll)) return false;
		if (byte(resident[uint16(record + 0x16)] + resident[0x3d6]) >= byte(roll)) return true;
	}
	magicFlag = 0;
	if (reductionFlag) {
		if (!residentRandomRange(resident, 1, 100, roll)) return false;
		bool reduce = byte(roll) >= 95;
		if (byte(roll) > 5 && byte(roll) < 95) {
			const byte level = resident[uint16(record + 0x20)];
			if (!residentRandomRange(resident, 1, uint16(level + 20), roll)) return false;
			const byte luck = resident[uint16(record + 0x15)];
			uint16 offset = 0x4d84;
			byte modifier = 0xfd;
			uint count = 0;
			while (resident[offset] < luck) {
				++offset; ++modifier;
				if (++count == 0x10000) return false;
			}
			byte adjusted = byte(level + modifier);
			if (adjusted < level) adjusted = 2;
			reduce = byte(roll) <= adjusted;
		}
		if (reduce) damage >>= 1;
	}
	const byte kind = resistanceKind;
	if (kind != 3 && kind != 0xff) {
		const uint16 resistanceOffset = kind == 1 ? 0x17 : kind == 2 ? 0x1c : kind == 0 ? 0x18 : uint16(kind + 0x11);
		const byte resistance = byte(resident[0x3d7] + resident[uint16(record + resistanceOffset)]);
		if (!residentRandomRange(resident, 1, 100, roll)) return false;
		if (resistance >= byte(roll)) damage >>= 2;
		else resistanceKind = 0;
	}
	const uint16 condition = uint16(record + 0x26);
	const uint16 health = uint16(record + 0x5e);
	const uint16 hp = resident[health] | (uint16(resident[uint16(health + 1)]) << 8);
	if (damage) {
		resident[condition] &= 0xef;
		if (resident[condition] & 0x40) {
			resident[condition] = 0x81;
			resident[health] = resident[uint16(health + 1)] = 0;
		} else if (hp <= damage) {
			resident[condition] |= 0x40;
			resident[health] = resident[uint16(health + 1)] = 0;
		} else {
			const uint16 remaining = hp - damage;
			resident[health] = byte(remaining);
			resident[uint16(health + 1)] = byte(remaining >> 8);
		}
	}
	WRITE_LE_UINT16(resident + 0x9fd4, damage);
	return true;
}

static bool applyTrapDamage(byte *resident, uint residentSize, uint16 member, byte resistance) {
	if (!resident || residentSize < 0x10000) return false;
	uint16 damage = READ_LE_UINT16(resident + 0x2946 + getMapRewardIndex(resident) * 2);
	byte shifts = resident[0x599a];
	while (shifts--) damage = uint16(damage << 1);
	uint16 record; int16 roster;
	if (!Data::getPartyRecordOffset(resident, member, record, roster)) return false;
	byte reduction = 1, magicResistance = 1;
	return applyCharacterDamage(resident, residentSize, record, damage, reduction, magicResistance, resistance);
}

bool applyPartyTrapDamage(byte *resident, uint residentSize, byte variant, uint16 triggeringMember) {
	uint16 record; int16 roster;
	if (!Data::getPartyRecordOffset(resident, triggeringMember, record, roster)) return false;
	if ((resident[record + 0x0f] == 6 || resident[record + 0x0f] == 5) &&
			!applyTrapDamage(resident, residentSize, triggeringMember, byte(variant - 1))) return false;
	for (uint16 i = 0; int16(i) < int16(READ_LE_UINT16(resident + 0x426)); ++i)
		if (!applyTrapDamage(resident, residentSize, i, byte(variant - 1))) return false;
	return true;
}

} // namespace Game
} // namespace MM2
} // namespace MM
