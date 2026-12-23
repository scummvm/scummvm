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

#ifndef MM_MM2_DATA_PARTY_H
#define MM_MM2_DATA_PARTY_H

#include "common/scummsys.h"

namespace MM {
namespace MM2 {
namespace Data {

bool canAddInnMember(uint slot, uint regulars, uint total);

bool checkPartyIntoInn(byte *state);

enum Supply { kGoldSupply, kGemSupply, kFoodSupply };
enum TradeOutcome { kTradeDone, kTradeGift, kTradeTooMuch, kTradeFull, kTradeInvalid };

bool poolPartySupplies(byte *state, uint count, uint slot, Supply supply, bool sharing);

TradeOutcome tradePackItem(byte *member, byte *target, uint sourceItem);

TradeOutcome tradeSupplies(byte *member, byte *target, uint targetSlot, Supply supply, uint16 amount);

enum DismissResult { kDismissed, kCannotDismiss, kDismissFailed };

DismissResult dismissHireling(byte *state, uint size, uint member);

bool getPartyRecordOffset(const byte *resident, uint16 index, uint16 &record, int16 &roster);

bool appendPartySlot(byte *resident, uint16 slot);

void clearPartySlots(byte *resident);

uint countPartyBank(const byte *resident, bool hirelings);

bool partyHasSlot(const byte *resident, uint16 slot);

int16 partyMemberCount(const byte *resident);

uint16 partyRosterSlot(const byte *resident, uint16 index);

void recountPartySlots(byte *resident);

bool removePartyRosterSlot(byte *resident, uint residentSize, uint16 slot);

int16 signedPartyRosterSlot(const byte *resident, uint16 index);

void swapPartySlots(byte *resident, uint16 first, uint16 second);

bool sharePartyGems(byte *resident, uint residentSize, uint16 recipient);

bool sharePartyFood(byte *resident, uint residentSize, uint16 recipient);

bool deductPartyGems(byte *resident, uint residentSize, uint32 cost, bool &paid);

bool deductPartyFood(byte *resident, uint residentSize, uint32 cost, bool &paid);

bool sharePartyGold(byte *resident, uint residentSize, uint16 recipient, bool &eligible);

bool deductPartyGold(byte *resident, uint residentSize, uint32 cost, bool &paid);

bool countPartySecondarySkill(const byte *resident, uint residentSize, byte skill, int16 &count);

bool hasActivePartyMember(const byte *resident, uint residentSize, bool &active);

} // namespace Data
} // namespace MM2
} // namespace MM

#endif
