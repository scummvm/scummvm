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

#ifndef MM_MM2_GAME_TOWN_SERVICES_H
#define MM_MM2_GAME_TOWN_SERVICES_H

#include "common/scummsys.h"
#include "mm/mm2/data/equipment.h"

namespace MM {
namespace MM2 {
namespace Game {

/**
 * Resident offsets of the town price factors, spell lists and prices quoted to the current customer.
 */
enum TempleFields {
	kTownPriceFactors = 0x46a8,  ///< Town multipliers for service fees.
	kTempleSpells = 0x46b2,      ///< Temple spell selections by town.
	kTempleSpellPrices = 0x46c6, ///< Price codes for the temple offers.
	kGuildSpells = 0x46da,       ///< Guild spell selections by town.
	kGuildSpellPrices = 0x46ee,  ///< Price codes for the guild offers.
	kServicePrices = 0x58e2      ///< Computed prices for the current customer.
};

/**
 * Services quoted for the selected character at a temple or guild.
 */
struct TempleOffer {
	byte spell[4] = {};   ///< Spell IDs in the order offered by this location.
	byte level[4] = {};   ///< Spell level paired with each offered spell.
	uint32 price[6] = {}; ///< Gold per service. Temple spells start at index 3, guild spells at 0.
	bool healed = false;  ///< A hireling was healed while preparing the offer.
};

/**
 * Prepare prices for a selected party member. A temple heals hirelings directly; a guild
 * offers nothing without membership. Return false for an invalid roster slot.
 */
bool prepareTempleVisit(byte *state, uint selected, bool guild, bool membership, TempleOffer &offer);

/**
 * Clear all six drink counters for a fresh tavern visit.
 */
void resetTavernDrinks(byte *state);

/**
 * Store the shop mode used to construct offers and settle the next trade.
 */
void selectShopAction(byte *state, uint mode);

/**
 * Resolve the party position to a valid roster record and remember both the position and
 * record offset for the shop.
 */
bool selectShopCustomer(byte *state, uint selected);

/**
 * Resident offsets for stock generation, customer selection and the displayed shop offers.
 */
enum BlacksmithField {
	kWeaponStock = 0x43c8,            ///< Weapon IDs by town.
	kWeaponBonuses = 0x43e6,          ///< Modifiers for the weapon offers.
	kArmorStock = 0x4404,             ///< Armor IDs by town.
	kArmorBonuses = 0x4422,           ///< Modifiers for the armor offers.
	kMiscStock = 0x4440,              ///< Miscellaneous item IDs by town.
	kMiscCharges = 0x445e,            ///< Charges on miscellaneous stock.
	kSpecialStock = 0x447c,           ///< Special offers by town.
	kMonthlyStockBonuses = 0x449a,    ///< Monthly modifiers for generating stock.
	kDailyStockBonuses = 0x44a0,      ///< Daily modifiers for generating stock.
	kClassMasks = 0x44be,             ///< Class bits for equipment restrictions.
	kStockItemIds = 0x57ba,           ///< Item IDs on the current stock page.
	kStockPrices = 0x57c0,            ///< Prices for the current offers.
	kSelectedPartyIndex = 0x57d8,     ///< Party position of the shop customer.
	kTownGreetings = 0x57da,          ///< Greeting text references by town.
	kStockItemRecords = 0x5802,       ///< Resident item record references for the offers.
	kStockAttributes = 0x580e,        ///< Attributes of the items for sale.
	kTransactionMessages = 0x5814,    ///< Text references for transaction outcomes.
	kShopAction = 0x582a,             ///< Shop operation selected by the player.
	kShopMenuLines = 0x582c,          ///< Text references for the shop menu.
	kStockClassRestrictions = 0x5838, ///< Class limitations for the current offers.
	kCustomerRecord = 0x583e,         ///< Resident offset of the customer's character.
	kStockCharges = 0x5840            ///< Remaining charges on each offered item.
};

/**
 * Transaction to confirm or reason the shopkeeper refused it.
 */
enum ShopResult {
	kItemBought,     ///< The purchase succeeded.
	kItemSold,       ///< The sale was accepted.
	kItemIdentified, ///< Show the item's properties.
	kCustomerUnfit,  ///< The selected member cannot trade.
	kEmptyOffer,     ///< The chosen slot has no offer.
	kBackpackFull,   ///< No space in the customer's backpack.
	kCannotAfford    ///< The customer lacks the asking price.
};

/**
 * Outcome of paying to clear a character's secondary skills.
 */
enum CleanseResult {
	kSkillsCleared,    ///< The selected secondary skills were removed.
	kInsufficientGold, ///< The member cannot pay the fee.
	kInvalidSkills     ///< The current skill combination is not eligible.
};

/**
 * Re-enable the arena tile event in both the current cell flags and the map layer.
 */
void leaveArenaCell(byte *resident);

/**
 * Use the ticket tier, town and one random roll to seed a fixed encounter with one identical
 * opponent per party member.
 */
bool rollArenaEncounter(byte *resident);

/**
 * Report victory and prize separately from processing success. On victory replace ordinary
 * loot with the arena award, credit the first regular adventurer and mark all participants.
 */
bool settleArenaBattle(byte *resident, uint size, byte ticket, bool &won, uint32 &prize);

/**
 * Remove the first arena ticket in party and backpack order and store its tier. Only use
 * ticket when found is true; absence is not an error.
 */
bool takeArenaTicket(byte *resident, bool &found, byte &ticket);

/**
 * Result of a drink or local specialty, including adverse effects on the customer.
 */
enum TavernEffect {
	kDrinkServed,    ///< The customer received a drink.
	kDrinkPoisoned,  ///< The drink caused poisoning.
	kFoodDiseased,   ///< The food caused disease.
	kSpecialtyServed ///< The local specialty was served.
};

/**
 * Apply the indexed drink or specialty, including the endurance roll for poisoning or disease.
 * Report the resulting tavern effect separately from roll failure.
 */
bool applyTavernItem(byte *state, byte *record, bool drinks, uint index, TavernEffect &effect);

/**
 * Deduct the cost from a single character and report the remaining gold. Leave the balance
 * unchanged if insufficient.
 */
bool payTownCost(byte *record, uint32 cost, uint32 &remaining);

/**
 * Raise each member's food supply to at least 40, stopping on an invalid roster slot.
 */
bool servePartyMeal(byte *state);

/**
 * Apply a paid healing, alignment, donation or spell service. Select the response message and
 * flag a successful blessing roll for the caller.
 */
bool applyTempleService(byte *state, byte *member, uint index, byte spell, uint &message, bool &blessing);

/**
 * Clear ailments, restore alignment and replenish missing hit points up to the base maximum.
 * Return whether the hireling needed treatment.
 */
bool healTempleHireling(byte *member);

/**
 * Mark the zero-based spell within the character's school as known.
 */
void learnTownSpell(byte *member, byte spell);

/**
 * Fill three quotes in order: healing, alignment restoration and donation. Scale by the town
 * factor and, for treatment, the member's level.
 */
void templeServicePrices(const byte *member, uint16 factor, uint32 *price);

/**
 * Decode a town spell price. Return zero for the wrong school, a known or invalid spell or a
 * zero-based level beyond the member's training.
 */
uint32 townSpellPrice(const byte *member, bool guild, byte spell, uint level, byte code);

/**
 * Result of trying to teach the selected guild spell to a character.
 */
enum GuildPurchase {
	kSpellPurchased,   ///< The character learned the selected spell.
	kSpellUnavailable, ///< The selected spell is not available.
	kSpellBuyerUnfit,  ///< The selected character cannot learn it.
	kSpellTooCostly    ///< The character cannot pay the price.
};

/**
 * Check the quote, condition and funds before charging the buyer and setting the spell bit.
 * Return the purchase or refusal reason.
 */
GuildPurchase buyGuildSpell(byte *member, uint32 price, byte spell);

/**
 * Whether the tavern supplies news to this listener for the offered tip.
 */
enum NewsResult {
	kNewsAvailable, ///< Show the tavern news.
	kListenerUnfit, ///< The selected member cannot receive news.
	kTipTooCostly,  ///< The listener cannot afford the tip.
	kNoTip          ///< No tip was offered.
};

/**
 * Select a news pair from the current day. Unlike rumors, tips cost one gold and require a
 * successful roll. A refused request is reported in result.
 */
bool askTavernNews(byte *state, byte *record, bool rumor, NewsResult &result, int16 &pair, uint32 &gold);

/**
 * Remove both secondary skills and their bonuses. Check regular adventurers for 100 gold
 * without debiting it here.
 */
CleanseResult cleanseSkills(byte *state, uint size, uint slot);

/**
 * Remove the sold backpack slot from the current customer after the price has been credited.
 */
bool finishShopSale(byte *state, uint slot);

/**
 * Build offers for the selected shop mode and customer using town stock or backpack entries,
 * base prices and merchant adjustments.
 */
bool prepareShopOffers(byte *state, const Data::ItemPrices &basePrices);

/**
 * Restore the resident shop stock and associated lookup data from the initial table.
 */
void resetShopStock(byte *state);

/**
 * Settle the selected offer and return the transaction outcome. A sale credits gold
 * immediately but leaves item removal to finishShopSale().
 */
ShopResult tradeShopItem(byte *state, uint itemIndex);

const uint16 kBlessingsReceived = 0x58e0; ///< Resident offset of the blessing count for this temple visit.

/**
 * Apply the party protections, remove the attack curse and increment the temple visit's
 * blessing count.
 */
void grantTempleBlessing(byte *state);

/**
 * Whether a service was offered, accepted and paid for.
 */
enum class TemplePurchase {
	unavailable, ///< The service is not available.
	refused,     ///< The request was declined.
	paid,        ///< The service fee was paid.
	invalid      ///< The request could not be processed.
};

/**
 * Check availability and charge the selected member before applying the temple service. Report
 * the purchase status, response message and any pending blessing.
 */
TemplePurchase buyTempleService(byte *state, byte *member, uint index, uint32 price, byte spell, uint &message, bool &blessing, uint32 &gold);

} // namespace Game
} // namespace MM2
} // namespace MM

#endif
