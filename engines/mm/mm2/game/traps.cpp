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
#include "mm/mm2/game/traps.h"

namespace MM {
namespace MM2 {
namespace Game {

bool applyTrapDamage(byte *resident, uint residentSize, uint16 member, byte resistance) {
	if (!resident || residentSize < 0x10000) return false;
	uint16 damage = READ_LE_UINT16(resident + 0x2946 + getMapRewardIndex(resident) * 2);
	byte shifts = resident[0x599a];
	while (shifts--) damage = uint16(damage << 1);
	uint16 record; int16 roster;
	if (!Data::getPartyRecordOffset(resident, member, record, roster)) return false;
	byte reduction = 1, magicResistance = 1;
	return applyCharacterDamage(resident, residentSize, record, damage, reduction, magicResistance, resistance);
}

bool applyPartyTrap(byte *resident, uint residentSize, byte variant, uint16 triggeringMember,
		TrapServices &services) {
	if (!resident || residentSize < 0x10000) return false;
	services.playRewardSound(0); services.playRewardSound(1); services.playRewardSound(0);
	return services.waitTrapKey(100) && applyPartyTrapDamage(resident, residentSize, variant, triggeringMember);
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
