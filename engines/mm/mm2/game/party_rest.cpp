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
#include "mm/mm2/data/characters.h"
#include "mm/mm2/data/party.h"
#include "mm/mm2/game/party_rest.h"
#include "mm/mm2/utils/random.h"

namespace MM {
namespace MM2 {
namespace Game {

static bool payRestHirelings(byte *resident, uint residentSize, bool &paid) {
	uint32 hirelingGold = 0;
	for (uint16 i = 0; int16(i) < int16(READ_LE_UINT16(resident + 0x426)); ++i) {
		uint16 record; int16 roster;
		if (!Data::getPartyRecordOffset(resident, i, record, roster)) return false;
		if (roster >= 24) hirelingGold += READ_LE_UINT32(resident + record + 0x66);
	}
	return Data::deductPartyGold(resident, residentSize, hirelingGold, paid);
}

bool completeRest(byte *resident, uint residentSize, RestServices &services) {
	bool paid;
	if (!payRestHirelings(resident, residentSize, paid)) return false;
	if (!paid) { services.drawRestMessage(0x2a7c); return true; }
	const byte oldLatch = resident[0x414];
	resident[0x414] = 0;
	if (resident[0x59c8] < 0x80 && !resident[0x3da] && !oldLatch) {
		uint16 roll;
		if (!residentRandomRange(resident, 1, 50, roll)) return false;
		if (roll == 2) {
			for (uint16 i = 0; int16(i) < int16(READ_LE_UINT16(resident + 0x426)); ++i) {
				uint16 record; int16 roster;
				if (!Data::getPartyRecordOffset(resident, i, record, roster)) return false;
				if (resident[record + 0x26] < 0x80) resident[record + 0x26] |= 0x10;
			}
			resident[0x415] = 3; resident[0x508] = 0;
			for (uint16 i = 0; i < 11; ++i) resident[0x9680 + i] = 0;
			return services.startRestEncounter();
		}
	}
	resident[0x3da] = resident[0x3d9] = resident[0x3d8] = 0;
	resident[0x3d7] = resident[0x3d6] = resident[0x3d5] = 0;
	resident[0x3e1] = resident[0x3e0] = resident[0x3db] = 0;
	resident[0x3df] = resident[0x3de] = resident[0x3dd] = resident[0x3dc] = 0;
	for (uint16 i = 0; int16(i) < int16(READ_LE_UINT16(resident + 0x426)); ++i) {
		uint16 record; int16 roster;
		if (!Data::getPartyRecordOffset(resident, i, record, roster)) return false;
		if (resident[record + 0x26] >= 0x80) continue;
		resident[record + 0x26] &= 0x0d;
		if (resident[record + 0x21] > 79) {
			uint16 roll;
			if (!residentRandomRange(resident, 1, 100, roll)) return false;
			if (int16(roll) < 50) resident[record + 0x26] = 0x81;
		}
		if (!READ_LE_UINT16(resident + record + 0x5e)) WRITE_LE_UINT16(resident + record + 0x5e, 1);
		const uint16 maximum = (resident[record + 0x26] & 8) ?
			READ_LE_UINT16(resident + record + 0x74) >> 1 : READ_LE_UINT16(resident + record + 0x60);
		WRITE_LE_UINT16(resident + record + 0x74, maximum);
		if (resident[record + 0x25]) {
			--resident[record + 0x25];
			if (!(resident[record + 0x26] & 4)) WRITE_LE_UINT16(resident + record + 0x5e, maximum);
			if (resident[record + 0x23]) {
				const byte classId = resident[record + 0x0f];
				const byte attribute = resident[record + ((classId == 4 || classId == 2) ? 0x11 : 0x12)];
				byte modifier;
				if (!Data::getAttributeModifier(resident, attribute, modifier)) return false;
				if (modifier > 0xf1) modifier = 0;
				WRITE_LE_UINT16(resident + record + 0x5a, uint16(resident[record + 0x20] * (uint16(modifier) + 3)));
			}
			resident[record + 0x6b] = resident[record + 0x10]; resident[record + 0x6f] = resident[record + 0x14];
			resident[record + 0x6d] = resident[record + 0x12]; resident[record + 0x6c] = resident[record + 0x11];
			resident[record + 0x71] = resident[record + 0x20]; resident[record + 0x72] = resident[record + 0x23];
			resident[record + 0x6e] = resident[record + 0x13]; resident[record + 0x73] = resident[record + 0x27];
			resident[record + 0x70] = resident[record + 0x15];
			WRITE_LE_UINT16(resident + record + 0x58, READ_LE_UINT16(resident + record + 0x5a));
		}
	}
	for (uint16 i = 0; int16(i) < int16(READ_LE_UINT16(resident + 0x426)); ++i) {
		uint16 record; int16 roster; byte bonus;
		if (!Data::getPartyRecordOffset(resident, i, record, roster) || !Data::getAttributeModifier(resident, resident[record + 0x13], bonus)) return false;
		if (bonus >= 0xf0) bonus = 0;
		const uint16 armor = uint16(resident[record + 0x1f]) + bonus;
		resident[record + 0x24] = armor >= 0x100 ? 0xff : byte(armor);
	}
	if (!services.advanceRestTime(85)) return false;
	if (int16(READ_LE_UINT16(resident + 0x3ca)) != 9) {
		uint16 roll;
		if (!residentRandomRange(resident, 1, 60, roll)) return false;
		if (int16(roll) < 10) {
			WRITE_LE_UINT16(resident + 0x3ca, 9);
			if (!services.restMapTransition(0, 0xff, 0xff)) return false;
			resident[0x42e] = 1; resident[0x39b] = 1;
		}
	}
	services.redrawRestParty(); services.drawRestMessage(0x2a3e);
	return true;
}

} // namespace Game
} // namespace MM2
} // namespace MM
