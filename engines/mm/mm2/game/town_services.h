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

enum TempleFields {
	kTownPriceFactors = 0x46a8,
	kTempleSpells = 0x46b2,
	kTempleSpellPrices = 0x46c6,
	kGuildSpells = 0x46da,
	kGuildSpellPrices = 0x46ee,
	kServicePrices = 0x58e2
};
struct TempleOffer {
	byte spell[4] = {}, level[4] = {};
	uint32 price[6] = {};
	bool healed = false;
};

bool prepareTempleVisit(byte *state, uint selected, bool guild, bool membership, TempleOffer &offer);

void resetTavernDrinks(byte *state);

void selectShopAction(byte *state, uint mode);

bool selectShopCustomer(byte *state, uint selected);

enum BlacksmithField {
	kWeaponStock = 0x43c8,
	kWeaponBonuses = 0x43e6,
	kArmorStock = 0x4404,
	kArmorBonuses = 0x4422,
	kMiscStock = 0x4440,
	kMiscCharges = 0x445e,
	kSpecialStock = 0x447c,
	kMonthlyStockBonuses = 0x449a,
	kDailyStockBonuses = 0x44a0,
	kClassMasks = 0x44be,
	kStockItemIds = 0x57ba,
	kStockPrices = 0x57c0,
	kSelectedPartyIndex = 0x57d8,
	kTownGreetings = 0x57da,
	kStockItemRecords = 0x5802,
	kStockAttributes = 0x580e,
	kTransactionMessages = 0x5814,
	kShopAction = 0x582a,
	kShopMenuLines = 0x582c,
	kStockClassRestrictions = 0x5838,
	kCustomerRecord = 0x583e,
	kStockCharges = 0x5840
};

enum ShopResult { kItemBought, kItemSold, kItemIdentified, kCustomerUnfit, kEmptyOffer, kBackpackFull, kCannotAfford };
enum CleanseResult { kSkillsCleared, kInsufficientGold, kInvalidSkills };

void leaveArenaCell(byte *resident);

bool rollArenaEncounter(byte *resident);

bool settleArenaBattle(byte *resident, uint size, byte ticket, bool &won, uint32 &prize);

bool takeArenaTicket(byte *resident, bool &found, byte &ticket);

enum TavernEffect { kDrinkServed, kDrinkPoisoned, kFoodDiseased, kSpecialtyServed };

bool applyTavernItem(byte *state, byte *record, bool drinks, uint index, TavernEffect &effect);

bool payTownCost(byte *record, uint32 cost, uint32 &remaining);

bool servePartyMeal(byte *state);

bool applyTempleService(byte *state, byte *member, uint index, byte spell, uint &message, bool &blessing);

bool healTempleHireling(byte *member);

void learnTownSpell(byte *member, byte spell);

void templeServicePrices(const byte *member, uint16 factor, uint32 *price);

uint32 townSpellPrice(const byte *member, bool guild, byte spell, uint level, byte code);

enum GuildPurchase { kSpellPurchased, kSpellUnavailable, kSpellBuyerUnfit, kSpellTooCostly };

GuildPurchase buyGuildSpell(byte *member, uint32 price, byte spell);
enum NewsResult { kNewsAvailable, kListenerUnfit, kTipTooCostly, kNoTip };

bool askTavernNews(byte *state, byte *record, bool rumor, NewsResult &result, int16 &pair, uint32 &gold);

CleanseResult cleanseSkills(byte *state, uint size, uint slot);

bool finishShopSale(byte *state, uint slot);

bool prepareShopOffers(byte *state, const Data::ItemPrices &basePrices);

void resetShopStock(byte *state);

ShopResult tradeShopItem(byte *state, uint itemIndex);

const uint16 kBlessingsReceived = 0x58e0;

void grantTempleBlessing(byte *state);
enum class TemplePurchase { unavailable, refused, paid, invalid };

TemplePurchase buyTempleService(byte *state, byte *member, uint index, uint32 price, byte spell, uint &message, bool &blessing, uint32 &gold);

} // namespace Game
} // namespace MM2
} // namespace MM

#endif
