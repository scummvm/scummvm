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

namespace MM {
namespace MM2 {
namespace Data {

bool getPartyRecordOffset(const byte *resident, uint16 index, uint16 &record, int16 &roster) {
	const uint16 partyOffset = uint16(0x416 + index * 2);
	if (partyOffset == 0xffff)
		return false;
	roster = int16(READ_LE_UINT16(resident + partyOffset));
	record = uint16(0x7e20 + int32(roster) * 0x82);
	return uint(record) + 0x81 < 0x10000;
}

bool removePartyRosterSlot(byte *resident, uint residentSize, uint16 slot) {
	if (!resident || residentSize < 0x428) return false;
	uint16 index = 0;
	while (index < 8 && READ_LE_UINT16(resident + 0x416 + index * 2) != slot) ++index;
	if (index == 8) return true;
	WRITE_LE_UINT16(resident + 0x416 + index * 2, 0xffff);
	while (index != 7) {
		WRITE_LE_UINT16(resident + 0x416 + index * 2, READ_LE_UINT16(resident + 0x416 + (index + 1) * 2));
		++index;
	}
	WRITE_LE_UINT16(resident + 0x424, 0xffff);
	WRITE_LE_UINT16(resident + 0x426, uint16(READ_LE_UINT16(resident + 0x426) - 1));
	return true;
}

static uint16 partyRosterSlot(const byte *resident, uint16 partyIndex) {
	return READ_LE_UINT16(resident + uint16(0x416 + partyIndex * 2));
}

static bool sharePartyResource(byte *resident, uint residentSize, uint16 recipient, bool food) {
	if (!resident || residentSize < 0x10000)
		return false;
	const int16 count = int16(READ_LE_UINT16(resident + 0x426));
	if (count <= 0 || count > 8)
		return false;
	uint16 members[8];
	for (int i = 0; i < count; ++i) {
		const uint16 slot = READ_LE_UINT16(resident + 0x416 + i * 2);
		if (slot >= 48)
			return false;
		members[i] = 0x7e20 + slot * 0x82 + (food ? 0x25 : 0x5c);
	}
	const uint16 recipientSlot = partyRosterSlot(resident, recipient);
	if (recipientSlot >= 48)
		return false;
	uint32 total = 0;
	for (int i = 0; i < count; ++i)
		total += food ? resident[members[i]] : READ_LE_UINT16(resident + members[i]);
	const uint16 share = total / count;
	for (int i = 0; i < count; ++i) {
		if (food) resident[members[i]] = byte(share);
		else WRITE_LE_UINT16(resident + members[i], share);
	}
	const uint16 address = 0x7e20 + recipientSlot * 0x82 + (food ? 0x25 : 0x5c);
	const uint16 remainder = total - share * count;
	if (food) resident[address] += byte(remainder);
	else WRITE_LE_UINT16(resident + address, READ_LE_UINT16(resident + address) + remainder);
	return true;
}

bool sharePartyGems(byte *resident, uint residentSize, uint16 recipient) {
	return sharePartyResource(resident, residentSize, recipient, false);
}

bool sharePartyFood(byte *resident, uint residentSize, uint16 recipient) {
	return sharePartyResource(resident, residentSize, recipient, true);
}

static bool deductPartyResource(byte *resident, uint residentSize, uint16 cost, bool food, bool &paid) {
	if (!resident || residentSize < 0x10000)
		return false;
	const int16 count = int16(READ_LE_UINT16(resident + 0x426));
	if (count > 8)
		return false;
	uint16 members[8];
	uint memberCount = 0;
	uint16 first = 0xffff;
	uint16 total = 0;
	for (int i = 0; i < count; ++i) {
		const uint16 slot = READ_LE_UINT16(resident + 0x416 + i * 2);
		if (slot >= 48)
			return false;
		if (slot < 24) {
			if (first == 0xffff) first = i;
			members[memberCount++] = 0x7e20 + slot * 0x82 + (food ? 0x25 : 0x5c);
			total += food ? resident[members[memberCount - 1]] : READ_LE_UINT16(resident + members[memberCount - 1]);
			if (food) total = byte(total);
		}
	}
	paid = total >= cost;
	resident[0x42f] = paid ? 1 : 0;
	if (!paid)
		return true;
	total -= cost;
	for (uint i = 0; i < memberCount; ++i) {
		if (food) resident[members[i]] = byte(total);
		else WRITE_LE_UINT16(resident + members[i], total);
		total = 0;
	}
	return sharePartyResource(resident, residentSize, first, food);
}

bool deductPartyGems(byte *resident, uint residentSize, uint16 cost, bool &paid) {
	return deductPartyResource(resident, residentSize, cost, false, paid);
}

bool deductPartyFood(byte *resident, uint residentSize, byte cost, bool &paid) {
	return deductPartyResource(resident, residentSize, cost, true, paid);
}

bool sharePartyGold(byte *resident, uint residentSize, uint16 recipient, bool &eligible) {
	if (!resident || residentSize < 0x10000)
		return false;
	const int16 count = int16(READ_LE_UINT16(resident + 0x426));
	if (count > 8)
		return false;
	const int16 recipientSlot = int16(partyRosterSlot(resident, recipient));
	eligible = recipientSlot < 24;
	if (!eligible)
		return true;
	if (recipientSlot < 0)
		return false;
	uint16 members[8];
	uint memberCount = 0;
	uint32 total = 0;
	for (int i = 0; i < count; ++i) {
		const uint16 slot = READ_LE_UINT16(resident + 0x416 + i * 2);
		if (slot >= 48)
			return false;
		if (slot < 24) {
			members[memberCount++] = 0x7e20 + slot * 0x82 + 0x66;
			total += READ_LE_UINT32(resident + members[memberCount - 1]);
		}
	}
	if (memberCount > 1) {
		const uint32 share = total / memberCount;
		const uint32 remainder = total - share * memberCount;
		for (uint i = 0; i < memberCount; ++i)
			WRITE_LE_UINT32(resident + members[i], share);
		const uint16 recipientAddress = 0x7e20 + recipientSlot * 0x82 + 0x66;
		WRITE_LE_UINT32(resident + recipientAddress, READ_LE_UINT32(resident + recipientAddress) + remainder);
	}
	return true;
}

bool deductPartyGold(byte *resident, uint residentSize, uint32 cost, bool &paid) {
	if (!resident || residentSize < 0x10000)
		return false;
	const int16 count = int16(READ_LE_UINT16(resident + 0x426));
	if (count > 8)
		return false;
	uint16 eligible[8];
	uint eligibleCount = 0;
	uint16 firstEligible = 0xffff;
	uint32 total = 0;
	for (int i = 0; i < count; ++i) {
		const uint16 slot = READ_LE_UINT16(resident + 0x416 + i * 2);
		if (slot >= 48)
			return false;
		if (slot < 24) {
			if (firstEligible == 0xffff)
				firstEligible = i;
			eligible[eligibleCount++] = 0x7e20 + slot * 0x82 + 0x66;
			total += READ_LE_UINT32(resident + eligible[eligibleCount - 1]);
		}
	}
	paid = total >= cost;
	resident[0x42f] = paid ? 1 : 0;
	if (!paid)
		return true;
	total -= cost;
	for (uint i = 0; i < eligibleCount; ++i) {
		WRITE_LE_UINT32(resident + eligible[i], total);
		total = 0;
	}
	bool recipientEligible;
	return sharePartyGold(resident, residentSize, firstEligible, recipientEligible);
}

bool countPartySecondarySkill(const byte *resident, uint residentSize, byte skill, int16 &count) {
	if (!resident || residentSize < 0x10000)
		return false;
	uint16 total = 0;
	const int16 partyCount = int16(READ_LE_UINT16(resident + 0x426));
	for (int16 index = 0; index < partyCount; ++index) {
		const uint16 slotAddress = uint16(0x416 + uint16(index * 2));
		const uint16 slot = resident[slotAddress] | (uint16(resident[uint16(slotAddress + 1)]) << 8);
		const uint16 record = uint16(0x7e20 + slot * 0x82);
		const byte packed = resident[uint16(record + 0x50)];
		if (resident[uint16(record + 0x26)] <= 0x80) {
			total += (packed & 15) == skill;
			total += (packed >> 4) == skill;
		}
	}
	count = int16(total);
	return true;
}

bool hasActivePartyMember(const byte *resident, uint residentSize, bool &active) {
	if (!resident || residentSize < 0x10000)
		return false;
	active = false;
	const int16 partyCount = int16(READ_LE_UINT16(resident + 0x426));
	for (int16 index = 0; index < partyCount; ++index) {
		const uint16 slotAddress = uint16(0x416 + uint16(index * 2));
		const uint16 slot = resident[slotAddress] | (uint16(resident[uint16(slotAddress + 1)]) << 8);
		const uint16 conditionAddress = uint16(0x7e20 + 0x82 * slot + 0x26);
		if ((resident[conditionAddress] & 0xe0) == 0) {
			active = true;
			break;
		}
	}
	return true;
}

} // namespace Data
} // namespace MM2
} // namespace MM
