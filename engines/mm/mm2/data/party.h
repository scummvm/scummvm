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

/**
 * Check the inn limits of six regular adventurers and eight members including hirelings.
 */
bool canAddInnMember(uint slot, uint regulars, uint total);

/**
 * Mark members as staying at the current inn and record the return map. An invalid slot can
 * stop the update after earlier members have checked in.
 */
bool checkPartyIntoInn(byte *state);

/**
 * Resources that can be shared, gathered or traded between party members.
 */
enum Supply {
	kGoldSupply, ///< Gold pieces held in a 32-bit balance.
	kGemSupply,  ///< Gems held in a 16-bit balance.
	kFoodSupply  ///< Food portions, up to 40 per member when trading.
};

/**
 * Result of transferring goods, including capacity and quantity checks.
 */
enum TradeOutcome {
	kTradeDone,    ///< Transfer completed.
	kTradeGift,    ///< Gold given to a hireling is deducted without crediting a character balance.
	kTradeTooMuch, ///< The amount exceeds the supply or the recipient's capacity.
	kTradeFull,    ///< The recipient has no empty backpack slot.
	kTradeInvalid  ///< The requested trade could not be processed.
};

/**
 * Gather supplies at a roster slot or share them across the party. Food is always shared, gold
 * excludes hirelings and gathered gems stop at 65535. Reject invalid slots or counts.
 */
bool poolPartySupplies(byte *state, uint count, uint slot, Supply supply, bool sharing);

/**
 * Move the item, charges and modifiers to the first free target slot and compact the source
 * pack. Distinguish an invalid source from a full pack.
 */
TradeOutcome tradePackItem(byte *member, byte *target, uint sourceItem);

/**
 * Transfer the requested amount between character records. Gold given to a hireling is spent
 * as a gift; reject excessive amounts or a food total above 40.
 */
TradeOutcome tradeSupplies(byte *member, byte *target, uint targetSlot, Supply supply, uint16 amount);

/**
 * Distinguishes a refused dismissal from a failure to update the party.
 */
enum DismissResult {
	kDismissed,     ///< Removed the hireling from the active party.
	kCannotDismiss, ///< The selected slot is not a hireling.
	kDismissFailed  ///< The party list could not be updated.
};

/**
 * Remove the party member at the given position only if the corresponding roster slot is a
 * hireling. Distinguish refusal from a removal error.
 */
DismissResult dismissHireling(byte *state, uint size, uint member);

/**
 * Resolve a party index into a signed roster slot and a resident byte offset. Check that the
 * record fits the 16-bit address space, not that the slot is occupied.
 */
bool getPartyRecordOffset(const byte *resident, uint16 index, uint16 &record, int16 &roster);

/**
 * Append a roster slot and increment the count, rejecting a negative count or a full party.
 */
bool appendPartySlot(byte *resident, uint16 slot);

/**
 * Mark all eight positions empty and reset the party count without deleting any characters.
 */
void clearPartySlots(byte *resident);

/**
 * Count selected hirelings or regular adventurers, excluding empty party slots.
 */
uint countPartyBank(const byte *resident, bool hirelings);

/**
 * Search all eight party positions for the given roster slot, regardless of the stored count.
 */
bool partyHasSlot(const byte *resident, uint16 slot);

/**
 * Read the signed party count directly, without recounting occupied slots.
 */
int16 partyMemberCount(const byte *resident);

/**
 * Read the roster ID at a party position, returning 0xffff for an empty position.
 */
uint16 partyRosterSlot(const byte *resident, uint16 index);

/**
 * Recompute the party count up to the first empty slot or the eight-member limit.
 */
void recountPartySlots(byte *resident);

/**
 * Remove the first matching roster ID, compact the list and decrement the count. A missing ID
 * is a successful no-op.
 */
bool removePartyRosterSlot(byte *resident, uint residentSize, uint16 slot);

/**
 * Read a party position as a signed roster ID so an empty slot compares equal to -1.
 */
int16 signedPartyRosterSlot(const byte *resident, uint16 index);

/**
 * Exchange two positions in party order without moving their character records.
 */
void swapPartySlots(byte *resident, uint16 first, uint16 second);

/**
 * Divide gems among the party, giving the remainder to the recipient index unless capacity
 * requires splitting it. Return false for invalid party data.
 */
bool sharePartyGems(byte *resident, uint residentSize, uint16 recipient);

/**
 * Divide food among the party, favoring the recipient index for any remainder that fits.
 * Return false for invalid party data.
 */
bool sharePartyFood(byte *resident, uint residentSize, uint16 recipient);

/**
 * Charge regular adventurers for gems and redistribute the balance including hireling
 * supplies. Failure to afford the cost clears paid but is not a processing error.
 */
bool deductPartyGems(byte *resident, uint residentSize, uint32 cost, bool &paid);

/**
 * Test the food cost against regular adventurers' rations. On payment, redistribute all
 * remaining food including hireling stocks. Check paid separately from processing success.
 */
bool deductPartyFood(byte *resident, uint residentSize, uint32 cost, bool &paid);

/**
 * Share gold among regular adventurers and award the remainder to the recipient index. A
 * hireling recipient clears eligible and leaves balances unchanged.
 */
bool sharePartyGold(byte *resident, uint residentSize, uint16 recipient, bool &eligible);

/**
 * Charge the pooled gold of regular adventurers and distribute the remainder among them. Set
 * paid and the script result separately from processing success.
 */
bool deductPartyGold(byte *resident, uint residentSize, uint32 cost, bool &paid);

/**
 * Count matches in both skill nibbles of members whose condition is at most
 * kTerminalCondition. Return false for an incomplete resident buffer.
 */
bool countPartySecondarySkill(const byte *resident, uint residentSize, byte skill, int16 &count);

/**
 * Report in active whether any member has all three high condition bits clear. Return false
 * for an incomplete resident buffer.
 */
bool hasActivePartyMember(const byte *resident, uint residentSize, bool &active);

} // namespace Data
} // namespace MM2
} // namespace MM

#endif
