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

#include "mm/mm2/data/resident.h"
#include "mm/mm2/data/characters.h"
#include "common/endian.h"
#include "common/util.h"
#include "mm/mm2/data/party.h"

namespace MM {
namespace MM2 {
namespace Data {

bool canAddInnMember(uint slot, uint regulars, uint total) {
	return total < 8 && (slot >= 24 || regulars < 6);
}

bool checkPartyIntoInn(byte *state) {
	state[Data::kActionResult] = 1;
	const int16 count = int16(READ_LE_UINT16(state + Data::kPartyCount));
	if (count > 8) return false;
	for (int i = 0; i < count; ++i) {
		const uint16 slot = READ_LE_UINT16(state + Data::kPartyRosterIndices + i * 2);
		if (slot >= 48) return false;
		state[Data::kRoster + Data::kInnTownAndFlags + slot * Data::kCharacterRecordSize] = state[Data::kCurrentMapId] + 1;
	}
	state[Data::kReturnMapId] = state[Data::kCurrentMapId];
	return true;
}

static void distributeSupplies(byte **members, uint count, byte *recipient, bool food, uint32 total) {
	const uint32 share = total / count;
	const uint32 remainder = total % count;
	const uint32 capacity = food ? 0xff : 0xffff;
	const bool splitRemainder = share + remainder > capacity;
	for (uint i = 0; i < count; ++i) {
		const uint32 extra = splitRemainder ? uint32(i < remainder) : (members[i] == recipient ? remainder : 0);
		if (food)
			members[i][kFood] = byte(share + extra);
		else
			WRITE_LE_UINT16(members[i] + kGems, share + extra);
	}
}

bool poolPartySupplies(byte *state, uint count, uint slot, Supply supply, bool sharing) {
	if (!count || count > 8 || slot >= 48 || (supply == kGoldSupply && slot >= 24)) return false;
	byte *member = state + kRoster + slot * kCharacterRecordSize;
	byte *members[8];
	int16 slots[8];
	for (uint i = 0; i < count; ++i) {
		slots[i] = int16(READ_LE_UINT16(state + Data::kPartyRosterIndices + i * 2));
		if (slots[i] < 0 || slots[i] >= 48) return false;
		members[i] = state + Data::kRoster + slots[i] * Data::kCharacterRecordSize;
	}
	if (supply == kGoldSupply) {
		uint32 total = 0; uint eligible = 0;
		for (uint i = 0; i < count; ++i) if (slots[i] < 24) { total += READ_LE_UINT32(members[i] + Data::kGold); ++eligible; }
		if (sharing) {
			if (eligible > 1) {
				const uint32 share = total / eligible, remainder = total - share * eligible;
				for (uint i = 0; i < count; ++i) if (slots[i] < 24) WRITE_LE_UINT32(members[i] + Data::kGold, share);
				WRITE_LE_UINT32(member + Data::kGold, READ_LE_UINT32(member + Data::kGold) + remainder);
			}
		} else {
			for (uint i = 0; i < count; ++i) if (slots[i] < 24) WRITE_LE_UINT32(members[i] + Data::kGold, 0);
			WRITE_LE_UINT32(member + Data::kGold, total);
		}
	} else {
		const bool food = supply == kFoodSupply;
		uint32 total = 0;
		for (uint i = 0; i < count; ++i)
			total += food ? members[i][kFood] : READ_LE_UINT16(members[i] + kGems);
		if (food || sharing) {
			distributeSupplies(members, count, member, food, total);
		} else {
			uint32 gathered = READ_LE_UINT16(member + kGems);
			for (uint i = 0; i < count && gathered < 0xffff; ++i) {
				if (members[i] == member)
					continue;
				byte *source = members[i] + kGems;
				const uint32 gems = READ_LE_UINT16(source);
				const uint32 moved = MIN<uint32>(gems, 0xffff - gathered);
				WRITE_LE_UINT16(source, gems - moved);
				gathered += moved;
			}
			WRITE_LE_UINT16(member + kGems, gathered);
		}
	}
	return true;
}

TradeOutcome tradeSupplies(byte *member, byte *target, uint targetSlot, Supply supply, uint16 amount) {
	if (supply == kGoldSupply) {
		const uint32 gold = READ_LE_UINT32(member + Data::kGold);
		if (gold < amount) return kTradeTooMuch;
		else if (amount) {
			WRITE_LE_UINT32(member + Data::kGold, gold - amount);
			if (targetSlot < 24) WRITE_LE_UINT32(target + Data::kGold, READ_LE_UINT32(target + Data::kGold) + amount);
			else return kTradeGift;
		}
	} else if (supply == kGemSupply) {
		const uint32 gems = READ_LE_UINT16(member + kGems);
		const uint32 received = uint32(READ_LE_UINT16(target + kGems)) + amount;
		if (gems < amount || (target != member && received > 0xffff))
			return kTradeTooMuch;
		if (target != member) {
			WRITE_LE_UINT16(member + kGems, gems - amount);
			WRITE_LE_UINT16(target + kGems, received);
		}
	} else {
		const byte portion = byte(amount), sum = byte(target[Data::kFood] + portion);
		if (amount > 40 || member[Data::kFood] < portion || sum < target[Data::kFood] || sum > 40) return kTradeTooMuch;
		else { member[Data::kFood] -= portion; target[Data::kFood] += portion; }
	}
	return kTradeDone;
}

TradeOutcome tradePackItem(byte *member, byte *target, uint sourceItem) {
	if (sourceItem >= 6 || !member[kBackpackItems + sourceItem]) return kTradeInvalid;
	uint targetItem = 0; while (targetItem < 6 && target[Data::kBackpackItems + targetItem]) ++targetItem;
	if (targetItem == 6) return kTradeFull;
	else {
		target[Data::kBackpackItems + targetItem] = member[Data::kBackpackItems + sourceItem];
		target[Data::kBackpackCharges + targetItem] = member[Data::kBackpackCharges + sourceItem];
		target[Data::kBackpackAttributes + targetItem] = member[Data::kBackpackAttributes + sourceItem];
		member[Data::kBackpackItems + sourceItem] = member[Data::kBackpackCharges + sourceItem] = member[Data::kBackpackAttributes + sourceItem] = 0;
		if (!Data::removeBackpackSlot(member, Data::kCharacterRecordSize, sourceItem)) return kTradeInvalid;
	}
	return kTradeDone;
}

DismissResult dismissHireling(byte *state, uint size, uint member) {
	const int16 slot = int16(partyRosterSlot(state, member));
	if (slot < 24) return kCannotDismiss;
	return removePartyRosterSlot(state, size, slot) ? kDismissed : kDismissFailed;
}

bool getPartyRecordOffset(const byte *resident, uint16 index, uint16 &record, int16 &roster) {
	const uint16 partyOffset = uint16(Data::kPartyRosterIndices + index * 2);
	if (partyOffset == 0xffff)
		return false;
	roster = int16(READ_LE_UINT16(resident + partyOffset));
	record = uint16(Data::kRoster + int32(roster) * Data::kCharacterRecordSize);
	return uint(record) + 0x81 < 0x10000;
}

int16 partyMemberCount(const byte *resident) {
	return int16(READ_LE_UINT16(resident + Data::kPartyCount));
}

uint16 partyRosterSlot(const byte *resident, uint16 index) {
	return READ_LE_UINT16(resident + uint16(Data::kPartyRosterIndices + index * 2));
}

static void setPartySlot(byte *resident, uint16 index, uint16 slot) {
	WRITE_LE_UINT16(resident + Data::kPartyRosterIndices + index * 2, slot);
}

bool partyHasSlot(const byte *resident, uint16 slot) {
	for (uint i = 0; i < 8; ++i)
		if (partyRosterSlot(resident, i) == slot)
			return true;
	return false;
}

uint countPartyBank(const byte *resident, bool hirelings) {
	uint count = 0;
	const int16 members = partyMemberCount(resident);
	for (int i = 0; i < members && i < 8; ++i) {
		const uint16 slot = partyRosterSlot(resident, i);
		if (slot != 0xffff && (slot >= 24) == hirelings)
			++count;
	}
	return count;
}

bool appendPartySlot(byte *resident, uint16 slot) {
	const int16 count = partyMemberCount(resident);
	if (count < 0 || count >= 8)
		return false;
	setPartySlot(resident, count, slot);
	WRITE_LE_UINT16(resident + Data::kPartyCount, count + 1);
	return true;
}

void clearPartySlots(byte *resident) {
	for (uint i = 0; i < 8; ++i)
		setPartySlot(resident, i, 0xffff);
	WRITE_LE_UINT16(resident + Data::kPartyCount, 0);
}

void recountPartySlots(byte *resident) {
	uint count = 0;
	while (count < 8 && partyRosterSlot(resident, count) != 0xffff)
		++count;
	WRITE_LE_UINT16(resident + Data::kPartyCount, count);
}

void swapPartySlots(byte *resident, uint16 first, uint16 second) {
	const uint16 slot = partyRosterSlot(resident, first);
	setPartySlot(resident, first, partyRosterSlot(resident, second));
	setPartySlot(resident, second, slot);
}

bool removePartyRosterSlot(byte *resident, uint residentSize, uint16 slot) {
	if (!resident || residentSize < Data::kPartyCount + sizeof(uint16)) return false;
	uint16 index = 0;
	while (index < 8 && partyRosterSlot(resident, index) != slot) ++index;
	if (index == 8) return true;
	while (index != 7) {
		setPartySlot(resident, index, partyRosterSlot(resident, index + 1));
		++index;
	}
	setPartySlot(resident, 7, 0xffff);
	WRITE_LE_UINT16(resident + Data::kPartyCount, uint16(READ_LE_UINT16(resident + Data::kPartyCount) - 1));
	return true;
}

static bool sharePartyResource(byte *resident, uint residentSize, uint16 recipient, Supply supply) {
	if (!resident || residentSize < 0x10000)
		return false;
	const uint count = partyMemberCount(resident);
	if (recipient >= count || count > 8)
		return false;
	return poolPartySupplies(resident, count, partyRosterSlot(resident, recipient), supply, true);
}

bool sharePartyGems(byte *resident, uint residentSize, uint16 recipient) {
	return sharePartyResource(resident, residentSize, recipient, kGemSupply);
}

bool sharePartyFood(byte *resident, uint residentSize, uint16 recipient) {
	return sharePartyResource(resident, residentSize, recipient, kFoodSupply);
}

static bool deductPartyResource(byte *resident, uint residentSize, uint32 cost, bool food, bool &paid) {
	if (!resident || residentSize < 0x10000)
		return false;
	const uint count = partyMemberCount(resident);
	if (count > 8)
		return false;
	byte *members[8];
	byte *first = nullptr;
	uint32 available = 0;
	uint32 hirelingSupplies = 0;
	for (uint i = 0; i < count; ++i) {
		const uint slot = partyRosterSlot(resident, i);
		if (slot >= 48)
			return false;
		members[i] = resident + kRoster + slot * kCharacterRecordSize;
		const uint32 amount = food ? members[i][kFood] : READ_LE_UINT16(members[i] + kGems);
		if (slot < 24) {
			if (!first)
				first = members[i];
			available += amount;
		} else {
			hirelingSupplies += amount;
		}
	}
	paid = first && available >= cost;
	resident[kActionResult] = paid ? 1 : 0;
	if (paid)
		distributeSupplies(members, count, first, food, available - cost + hirelingSupplies);
	return true;
}

bool deductPartyGems(byte *resident, uint residentSize, uint32 cost, bool &paid) {
	return deductPartyResource(resident, residentSize, cost, false, paid);
}

bool deductPartyFood(byte *resident, uint residentSize, uint32 cost, bool &paid) {
	return deductPartyResource(resident, residentSize, cost, true, paid);
}

bool sharePartyGold(byte *resident, uint residentSize, uint16 recipient, bool &eligible) {
	if (!resident || residentSize < 0x10000)
		return false;
	const int16 count = int16(READ_LE_UINT16(resident + Data::kPartyCount));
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
		const uint16 slot = READ_LE_UINT16(resident + Data::kPartyRosterIndices + i * 2);
		if (slot >= 48)
			return false;
		if (slot < 24) {
			members[memberCount++] = Data::kRoster + slot * Data::kCharacterRecordSize + Data::kGold;
			total += READ_LE_UINT32(resident + members[memberCount - 1]);
		}
	}
	if (memberCount > 1) {
		const uint32 share = total / memberCount;
		const uint32 remainder = total - share * memberCount;
		for (uint i = 0; i < memberCount; ++i)
			WRITE_LE_UINT32(resident + members[i], share);
		const uint16 recipientAddress = Data::kRoster + recipientSlot * Data::kCharacterRecordSize + Data::kGold;
		WRITE_LE_UINT32(resident + recipientAddress, READ_LE_UINT32(resident + recipientAddress) + remainder);
	}
	return true;
}

bool deductPartyGold(byte *resident, uint residentSize, uint32 cost, bool &paid) {
	if (!resident || residentSize < 0x10000)
		return false;
	const int16 count = int16(READ_LE_UINT16(resident + Data::kPartyCount));
	if (count > 8)
		return false;
	uint16 eligible[8];
	uint eligibleCount = 0;
	uint16 firstEligible = 0xffff;
	uint32 total = 0;
	for (int i = 0; i < count; ++i) {
		const uint16 slot = READ_LE_UINT16(resident + Data::kPartyRosterIndices + i * 2);
		if (slot >= 48)
			return false;
		if (slot < 24) {
			if (firstEligible == 0xffff)
				firstEligible = i;
			eligible[eligibleCount++] = Data::kRoster + slot * Data::kCharacterRecordSize + Data::kGold;
			total += READ_LE_UINT32(resident + eligible[eligibleCount - 1]);
		}
	}
	paid = total >= cost;
	resident[Data::kActionResult] = paid ? 1 : 0;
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
	const int16 partyCount = int16(READ_LE_UINT16(resident + Data::kPartyCount));
	for (int16 index = 0; index < partyCount; ++index) {
		const uint16 slotAddress = uint16(Data::kPartyRosterIndices + uint16(index * 2));
		const uint16 slot = resident[slotAddress] | (uint16(resident[uint16(slotAddress + 1)]) << 8);
		const uint16 record = uint16(Data::kRoster + slot * Data::kCharacterRecordSize);
		const byte packed = resident[uint16(record + Data::kSecondarySkillsPacked)];
		if (resident[uint16(record + Data::kCondition)] <= Data::kTerminalCondition) {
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
	const int16 partyCount = int16(READ_LE_UINT16(resident + Data::kPartyCount));
	for (int16 index = 0; index < partyCount; ++index) {
		const uint16 slotAddress = uint16(Data::kPartyRosterIndices + uint16(index * 2));
		const uint16 slot = resident[slotAddress] | (uint16(resident[uint16(slotAddress + 1)]) << 8);
		const uint16 conditionAddress = uint16(Data::kRoster + Data::kCharacterRecordSize * slot + Data::kCondition);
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
