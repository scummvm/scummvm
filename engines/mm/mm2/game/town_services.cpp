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

#include "common/algorithm.h"
#include "common/endian.h"
#include "mm/mm2/data/characters.h"
#include "mm/mm2/data/equipment.h"
#include "mm/mm2/data/resident.h"
#include "mm/mm2/game/spell_casting.h"
#include "mm/mm2/game/town_services.h"
#include "mm/mm2/game/treasure.h"
#include "mm/mm2/utils/random.h"

namespace MM {
namespace MM2 {
namespace Game {

static const byte kDrinkFields[] = {
	Data::kCurrentMight, Data::kCurrentAccuracy, Data::kCurrentPersonality, Data::kCurrentIntelligence,
	Data::kCurrentLevel, Data::kCurrentSpellLevel
};
static const byte kBaseDrinkFields[] = {
	Data::kBaseMight, Data::kBaseAccuracy, Data::kBasePersonality, Data::kBaseIntelligence, Data::kBaseLevel,
	Data::kBaseSpellLevel, Data::kBaseSpeed
};
static const byte kCurrentDrinkFields[] = {
	Data::kCurrentMight, Data::kCurrentAccuracy, Data::kCurrentPersonality, Data::kCurrentIntelligence,
	Data::kCurrentLevel, Data::kCurrentSpellLevel, Data::kCurrentSpeed
};

static const byte kShopStockData[] = {
	4, 6, 7, 10, 12, 13, 15, 19, 20, 17, 16, 10, 8, 18, 17, 22, 23, 24, 9, 18, 12, 14, 4, 13, 16, 15, 14, 19,
	21, 20, 0, 0, 0, 0, 0, 0, 3, 2, 2, 3, 3, 5, 1, 0, 0, 0, 0, 0, 1, 1, 2, 2, 4, 1, 0, 0, 0, 0, 0, 0, 115,
	127, 128, 129, 130, 155, 155, 117, 127, 131, 132, 134, 117, 131, 132, 133, 134, 155, 155, 116, 127, 129,
	130, 133, 116, 128, 129, 130, 131, 132, 0, 0, 0, 0, 0, 0, 4, 1, 3, 2, 1, 1, 0, 0, 0, 0, 0, 1, 2, 1, 1, 1,
	1, 1, 0, 0, 0, 0, 0, 0, 161, 162, 160, 163, 164, 208, 170, 167, 163, 187, 189, 211, 169, 176, 177, 178,
	181, 189, 171, 172, 195, 186, 184, 210, 168, 175, 162, 165, 166, 209, 1, 20, 3, 0, 1, 0, 2, 50, 0, 25, 20,
	0, 5, 8, 20, 8, 20, 10, 5, 2, 20, 35, 5, 0, 3, 1, 20, 250, 50, 0, 66, 67, 68, 92, 93, 95, 97, 77, 78, 75,
	73, 23, 96, 71, 74, 15, 19, 20, 24, 72, 76, 22, 17, 21, 94, 69, 70, 9, 10, 11, 5, 6, 7, 8, 9, 12, 0, 1, 0,
	1, 2, 0, 1, 0, 1, 2, 0, 1, 0, 1, 3, 0, 1, 0, 1, 4, 0, 1, 0, 2, 0, 3, 0, 4, 0, 0, 128, 64, 32, 16, 8, 4, 2,
	1
};

namespace {

enum ArenaField {
	kArenaPrizes = 0x4108,
	kAwardFlagOffsets = 0x4138,
	kAwardFlagMasks = 0x4144
};

} // namespace

static const byte kFirstArenaTicket = 0xd0;
static const byte kLastArenaTicket = 0xd3;

void leaveArenaCell(byte *resident) {
	resident[Data::kCurrentCellFlags] |= 0x80;
	resident[(uint16)(Data::kMapTileFlags + resident[Data::kPlayX] + resident[Data::kPlayY] * 16)] |= 0x80;
}

bool rollArenaEncounter(byte *resident) {
	const byte tier = resident[Data::kActionResult];
	const byte townTier = resident[Data::kArenaTownTiers + resident[Data::kCurrentMapId]];
	ResidentRandom rng(READ_LE_UINT16(resident + Data::kRandomSeed));
	uint16 roll;
	if (!rng.range(1, 16, roll))
		return false;
	WRITE_LE_UINT16(resident + Data::kRandomSeed, rng.seed());
	for (uint16 i = 0; i < 11; ++i)
		resident[Data::kEncounterMonsterIds + i] = 0;
	const int16 count = READ_LE_INT16(resident + Data::kPartyCount);
	if (count > 8)
		return false;
	for (int16 i = 0; i < count; ++i)
		resident[Data::kEncounterMonsterIds + i] = (byte)((tier * 3 + townTier) * 16 + (byte)roll);
	resident[Data::kEncounterMode] = Data::kFixedEncounter;
	return true;
}

bool settleArenaBattle(byte *resident, uint size, byte ticket, bool &won, uint32 &prize) {
	won = resident[Data::kEncounterSucceeded] != 0;
	prize = 0;
	if (!won)
		resident[Data::kPlayExitState] = 1;
	else {
		resident[Data::kEncounterSucceeded] = 0;
		if (!Game::clearPendingTreasure(resident, size))
			return false;
		const byte tier = (byte)(ticket - kFirstArenaTicket);
		byte town = resident[Data::kCurrentMapId];
		if (town > 2)
			town = 2;
		const uint16 rewardOffset = (uint16)(kArenaPrizes + tier * 12 + town * 4);
		uint32 reward = READ_LE_UINT32(resident + rewardOffset);
		const uint16 tableIndex = tier * 3 + town;
		for (uint16 i = 0; (int16)i < READ_LE_INT16(resident + Data::kPartyCount); ++i) {
			if (i >= 8)
				return false;
			const int16 roster = READ_LE_INT16(resident + Data::kPartyRosterIndices + i * 2);
			if (roster < 0 || roster >= 48)
				return false;
			const uint16 member = (uint16)(Data::kRoster + roster * Data::kCharacterRecordSize);
			if (roster < 24) {
				WRITE_LE_UINT32(resident + member + Data::kGold, READ_LE_UINT32(resident + member + Data::kGold) + reward);
				reward = 0;
			}
			resident[(uint16)(member + Data::kGuildAndProgressFlags + resident[kAwardFlagOffsets + tableIndex])] |= resident[kAwardFlagMasks + tableIndex];
		}
		prize = READ_LE_UINT32(resident + rewardOffset);
	}
	return true;
}

bool takeArenaTicket(byte *resident, bool &found, byte &ticket) {
	found = false;
	ticket = 0;
	uint16 record = 0, slot = 0;
	for (uint16 member = 0; (int16)member < READ_LE_INT16(resident + Data::kPartyCount); ++member) {
		if (member >= 8)
			return false;
		const uint16 roster = READ_LE_UINT16(resident + Data::kPartyRosterIndices + member * 2);
		if (roster >= 48)
			return false;
		record = (uint16)(Data::kRoster + roster * Data::kCharacterRecordSize);
		slot = 0;
		do {
			ticket = resident[record + Data::kBackpackItems + slot];
			if (ticket >= kFirstArenaTicket && ticket <= kLastArenaTicket)
				found = true;
		} while (!found && ++slot < 6);
		if (found)
			break;
	}
	if (found) {
		resident[Data::kActionResult] = (byte)(ticket - kFirstArenaTicket);
		if (!Data::removeBackpackSlot(resident + record, Data::kCharacterRecordSize, slot))
			return false;
	}
	return true;
}

enum TavernEffectField {
	kDrinkEffectLimits = 0x423c,
	kDrinkStatGains = 0x4248,
	kDrinkStatCaps = 0x424e,
	kDrinksConsumed = 0x5772
};

bool applyTavernItem(byte *state, byte *record, bool drinks, uint index, TavernEffect &effect) {
	if (drinks) {
		const uint16 amount = READ_LE_UINT16(state + kDrinksConsumed + index * 2);
		if ((int16)amount < READ_LE_INT16(state + kDrinkEffectLimits + index * 2)) {
			WRITE_LE_UINT16(state + kDrinksConsumed + index * 2, amount + 1);
		} else {
			const byte gain = state[kDrinkStatGains + index];
			byte &stat = record[kDrinkFields[index]];
			const byte candidate = (byte)(stat + gain);
			if (candidate < state[kDrinkStatCaps + index] && candidate >= gain)
				stat = candidate;
			if (record[Data::kCurrentSpeed] > 1)
				record[Data::kCurrentSpeed] -= 2;
		}
	}
	byte modifier;
	uint16 roll;
	if (!Data::getAttributeModifier(state, record[Data::kCurrentEndurance], modifier) ||
			!residentRandomRange(state, 1, (uint16)modifier + (drinks ? 10 : 5), roll))
		return false;
	if (roll == (drinks ? 2 : 1)) {
		if (drinks) {
			for (uint i = 0; i < ARRAYSIZE(kBaseDrinkFields); ++i)
				record[kCurrentDrinkFields[i]] = record[kBaseDrinkFields[i]];
			record[Data::kCondition] |= Data::kPoisoned;
			effect = kDrinkPoisoned;
		} else {
			record[Data::kCondition] |= Data::kDiseased;
			effect = kFoodDiseased;
		}
	} else {
		if (!drinks)
			WRITE_LE_UINT16(record + Data::kTavernSpecialtyFlags, READ_LE_UINT16(record + Data::kTavernSpecialtyFlags) |
				READ_LE_UINT16(state + Data::kTownSpecialtyFlags + state[Data::kCurrentMapId] * 6 + index * 2));
		effect = drinks ? kDrinkServed : kSpecialtyServed;
	}
	return true;
}

bool payTownCost(byte *record, uint32 cost, uint32 &remaining) {
	const uint32 gold = READ_LE_UINT32(record + Data::kGold);
	if (gold < cost)
		return false;
	WRITE_LE_UINT32(record + Data::kGold, gold - cost);
	remaining = gold - cost;
	return true;
}

bool servePartyMeal(byte *state) {
	for (int i = 0; i < READ_LE_INT16(state + Data::kPartyCount); ++i) {
		const uint16 slot = READ_LE_UINT16(state + Data::kPartyRosterIndices + i * 2);
		if (slot >= 48)
			return false;
		byte &food = state[Data::kRoster + slot * Data::kCharacterRecordSize + Data::kFood];
		if (food < 40)
			food = 40;
	}
	return true;
}

bool applyTempleService(byte *state, byte *member, uint index, byte spell, uint &message, bool &blessing) {
	const uint16 kTownDonationMasks = 0x470c;
	if (index == 0) {
		const uint16 hp = READ_LE_UINT16(member + Data::kBaseMaxHitPoints);
		if (READ_LE_UINT16(member + Data::kHitPoints) < hp) {
			WRITE_LE_UINT16(member + Data::kHitPoints, hp);
			WRITE_LE_UINT16(member + Data::kCurrentMaxHitPoints, hp);
		}
		member[Data::kCondition] = Data::kHealthy;
		message = 16;
	} else if (index == 1) {
		member[Data::kCurrentAlignment] = member[Data::kBaseAlignment];
		message = 20;
	} else if (index == 2) {
		state[Data::kTempleDonations] |= state[kTownDonationMasks + state[Data::kCurrentMapId]];
		ResidentRandom rng(READ_LE_UINT16(state + Data::kRandomSeed));
		uint16 roll;
		if (!rng.range(1, 100, roll))
			return false;
		WRITE_LE_UINT16(state + Data::kRandomSeed, rng.seed());
		if (state[Data::kTempleDonations] == 0x1f) {
			state[Data::kPendingTreasure] = 0xfe;
			state[Data::kPendingItems] = 0xd4;
			state[Data::kTempleDonations] = 0;
		}
		if ((int16)roll > 90) {
			message = 0;
			blessing = true;
		}
	} else
		learnTownSpell(member, spell);
	return true;
}

bool healTempleHireling(byte *member) {
	const bool changed = member[Data::kCondition] || member[Data::kCurrentAlignment] != member[Data::kBaseAlignment] || READ_LE_UINT16(member + Data::kHitPoints) < READ_LE_UINT16(member + Data::kBaseMaxHitPoints);
	member[Data::kCondition] = Data::kHealthy;
	member[Data::kCurrentAlignment] = member[Data::kBaseAlignment];
	if (READ_LE_UINT16(member + Data::kHitPoints) < READ_LE_UINT16(member + Data::kBaseMaxHitPoints)) {
		WRITE_LE_UINT16(member + Data::kHitPoints, READ_LE_UINT16(member + Data::kBaseMaxHitPoints));
		WRITE_LE_UINT16(member + Data::kCurrentMaxHitPoints, READ_LE_UINT16(member + Data::kBaseMaxHitPoints));
	}
	return changed;
}

void learnTownSpell(byte *member, byte spell) {
	member[Data::kKnownSpells + spell / 8] |= 1 << (spell % 8);
}

void templeServicePrices(const byte *member, uint16 factor, uint32 *price) {
	const uint32 level = member[Data::kCurrentLevel] ? member[Data::kCurrentLevel] : 1;
	price[0] = (member[Data::kCondition] == Data::kEradicated ? 1000 : member[Data::kCondition] >= Data::kTerminalCondition ? 100 :
		(member[Data::kCondition] || READ_LE_UINT16(member + Data::kBaseMaxHitPoints) != READ_LE_UINT16(member + Data::kHitPoints)) ? 10 : 0) * level * factor;
	price[1] = member[Data::kBaseAlignment] == member[Data::kCurrentAlignment] ? 0 : 100 * level * factor;
	price[2] = (uint16)(factor * 100);
}

uint32 townSpellPrice(const byte *member, bool guild, byte spell, uint level, byte code) {
	const byte cls = member[Data::kClass];
	const bool eligible = guild ? cls == Data::kArcher || cls == Data::kSorcerer :
		cls == Data::kPaladin || cls == Data::kCleric;
	if (!eligible || level + 1 > member[Data::kBaseSpellLevel] || spell >= 48 ||
			(member[Data::kKnownSpells + spell / 8] & (1 << (spell % 8))))
		return 0;
	uint32 price = code & 0x1f;
	if (code & 0x20)
		price *= 10;
	if (code & 0x40)
		price *= 100;
	if (code & 0x80)
		price *= 1000;
	return price;
}

GuildPurchase buyGuildSpell(byte *member, uint32 price, byte spell) {
	if (!price)
		return kSpellUnavailable;
	if (member[Data::kCondition])
		return kSpellBuyerUnfit;
	const uint32 gold = READ_LE_UINT32(member + Data::kGold);
	if (gold < price)
		return kSpellTooCostly;
	WRITE_LE_UINT32(member + Data::kGold, gold - price);
	learnTownSpell(member, spell);
	return kSpellPurchased;
}

bool askTavernNews(byte *state, byte *record, bool rumor, NewsResult &result, int16 &pair, uint32 &gold) {
	if (record[Data::kCondition]) {
		result = kListenerUnfit;
		return true;
	}
	if (!rumor) {
		if (!payTownCost(record, 1, gold)) {
			result = kTipTooCostly;
			return true;
		}
		byte modifier;
		uint16 roll;
		if (!Data::getAttributeModifier(state, record[Data::kCurrentEndurance], modifier) ||
				!residentRandomRange(state, 1, (uint16)modifier + 5, roll))
			return false;
		if (roll != 1) {
			result = kNoTip;
			return true;
		}
	}
	const int16 century = READ_LE_INT16(state + Data::kCalendarIndex);
	const uint16 address = (uint16)(Data::kCalendarDays + century * 2);
	const int16 day = READ_LE_INT16(state + address);
	pair = day == 180 ? 3 : day % 30 == 0 ? day / 30 : (((byte)day & 1) ^ 1);
	result = kNewsAvailable;
	return true;
}

CleanseResult cleanseSkills(byte *state, uint size, uint slot) {
	const uint16 record = Data::kRoster + slot * Data::kCharacterRecordSize;
	if (slot < 24 && READ_LE_UINT32(state + record + Data::kGold) < 100)
		return kInsufficientGold;
	const byte skills = state[record + Data::kSecondarySkillsPacked];
	if (!Data::removeBrainSkill(state, size, record, skills & 15) ||
			!Data::removeBrainSkill(state, size, record, skills >> 4))
		return kInvalidSkills;
	state[record + Data::kSecondarySkillsPacked] = 0;
	return kSkillsCleared;
}

bool finishShopSale(byte *state, uint slot) {
	return Data::removeBackpackSlot(state + READ_LE_UINT16(state + kCustomerRecord), Data::kCharacterRecordSize, slot);
}

bool prepareShopOffers(byte *state, const Data::ItemPrices &basePrices) {
	const byte *member = state + READ_LE_UINT16(state + kCustomerRecord);
	const uint mode = READ_LE_UINT16(state + kShopAction);
	byte ids[6], charges[6] = {}, attributes[6] = {};
	if (mode >= 5) {
		for (uint i = 0; i < 6; ++i) {
			ids[i] = member[Data::kBackpackItems + i];
			charges[i] = member[Data::kBackpackCharges + i];
			attributes[i] = member[Data::kBackpackAttributes + i];
		}
	} else {
		const uint16 stock = mode == 1 ? kWeaponStock : mode == 2 ? kSpecialStock : mode == 3 ? kArmorStock : kMiscStock;
		const uint16 metadata = mode == 1 ? kWeaponBonuses : mode == 2 ? kSpecialStock : mode == 3 ? kArmorBonuses : kMiscCharges;
		for (uint i = 0; i < 6; ++i) {
			ids[i] = state[stock + state[Data::kCurrentMapId] * 6 + i];
			attributes[i] = state[metadata + state[Data::kCurrentMapId] * 6 + i];
		}
		if (mode == 2) {
			const int16 century = READ_LE_INT16(state + Data::kCalendarIndex);
			const uint16 address = (uint16)(Data::kCalendarDays + century * 2);
			if (address == 0xffff)
				return false;
			const int16 day = READ_LE_INT16(state + address);
			const int16 within = day % 30;
			const byte bonus = state[(uint16)(within == 29 ? kMonthlyStockBonuses + day / 30 : kDailyStockBonuses + within)];
			for (uint i = 0; i < 6; ++i)
				attributes[i] = bonus;
		}
		if (mode == 4) {
			for (uint i = 0; i < 6; ++i) {
				charges[i] = attributes[i];
				attributes[i] = 0;
			}
			if (state[Data::kCurrentMapId] == 1) {
				attributes[2] = 5;
				attributes[4] = 2;
			}
		}
	}
	uint32 prices[6] = {};
	for (uint i = 0; i < 6; ++i) {
		const uint16 item = Data::itemRecordOffset(ids[i]);
		state[kStockItemIds + i] = ids[i];
		state[kStockCharges + i] = charges[i];
		state[kStockAttributes + i] = attributes[i];
		WRITE_LE_UINT16(state + kStockItemRecords + i * 2, item);
		state[kStockClassRestrictions + i] = state[item + Data::kItemClassRestrictions];
		if (ids[i]) {
			byte bonus = attributes[i] & 0x3f;
			if (mode == 6)
				prices[i] = bonus ? bonus * 100 : 10;
			else {
				prices[i] = basePrices[ids[i]];
				if (bonus) {
					prices[i] <<= 1;
					--bonus;
				}
				prices[i] += bonus * 1000;
				const byte skills = member[Data::kSecondarySkillsPacked];
				const bool merchant = (skills & 15) == Data::kSkillMerchant || (skills >> 4) == Data::kSkillMerchant;
				if (mode == 5) {
					prices[i] >>= 1;
					if (!merchant)
						prices[i] >>= 1;
				} else if (merchant)
					prices[i] >>= 1;
			}
		}
		WRITE_LE_UINT32(state + kStockPrices + i * 4, prices[i]);
		const byte classId = member[Data::kClass];
		if (classId >= 8)
			return false;
	}
	return true;
}

void resetShopStock(byte *state) {
	Common::copy(kShopStockData, kShopStockData + sizeof(kShopStockData), state + kWeaponStock);
}

ShopResult tradeShopItem(byte *state, uint itemIndex) {
	byte *member = state + READ_LE_UINT16(state + kCustomerRecord);
	const uint mode = READ_LE_UINT16(state + kShopAction);
	const byte item = state[kStockItemIds + itemIndex];
	const uint32 price = READ_LE_UINT32(state + kStockPrices + itemIndex * 4);
	if (member[Data::kCondition])
		return kCustomerUnfit;
	if (mode >= 5 && !item)
		return kEmptyOffer;
	const uint32 gold = READ_LE_UINT32(member + Data::kGold);
	if (mode == 5) {
		WRITE_LE_UINT32(member + Data::kGold, gold + price);
		return kItemSold;
	}
	uint freeSlot = 0;
	if (mode != 6) {
		while (freeSlot < 6 && member[Data::kBackpackItems + freeSlot])
			++freeSlot;
		if (freeSlot == 6)
			return kBackpackFull;
	}
	if (gold < price)
		return kCannotAfford;
	WRITE_LE_UINT32(member + Data::kGold, gold - price);
	if (mode == 6)
		return kItemIdentified;
	member[Data::kBackpackItems + freeSlot] = item;
	member[Data::kBackpackCharges + freeSlot] = state[kStockCharges + itemIndex];
	member[Data::kBackpackAttributes + freeSlot] = state[kStockAttributes + itemIndex];
	return kItemBought;
}

void grantTempleBlessing(byte *state) {
	state[Data::kLightRemaining] = 200;
	state[Data::kProtectionFromMagic] = state[Data::kProtectionFromElements] = 60;
	state[Data::kLevitation] = state[Data::kWalkOnWater] = state[Data::kGuardDog] = 1;
	state[Data::kPartyAttackCurse] = 0;
	state[Data::kWaterTransmutation] = state[Data::kAirTransmutation] = state[Data::kFireTransmutation] = state[Data::kEarthTransmutation] = 1;
	state[Data::kEagleEye] = state[Data::kWizardEye] = 200;
	WRITE_LE_UINT16(state + kBlessingsReceived, READ_LE_UINT16(state + kBlessingsReceived) + 1);
}

TemplePurchase buyTempleService(byte *state, byte *member, uint index, uint32 price, byte spell, uint &message, bool &blessing, uint32 &gold) {
	if (index < 3 && !price)
		return TemplePurchase::unavailable;
	message = 4;
	blessing = false;
	if (!price)
		message = 24;
	else if (index >= 3 && member[Data::kCondition])
		message = 8;
	else if (!payTownCost(member, price, gold))
		message = 12;
	else
		return applyTempleService(state, member, index, spell, message, blessing) ? TemplePurchase::paid : TemplePurchase::invalid;
	return TemplePurchase::refused;
}

bool prepareTempleVisit(byte *state, uint selected, bool guild, bool membership, TempleOffer &offer) {
	const uint16 slot = READ_LE_UINT16(state + Data::kPartyRosterIndices + selected * 2);
	if (slot >= 48)
		return false;
	byte *member = state + Data::kRoster + slot * Data::kCharacterRecordSize;
	if (!guild && slot >= 24) {
		offer.healed = healTempleHireling(member);
		return true;
	}
	if (guild && !membership)
		return true;
	const byte town = state[Data::kCurrentMapId];
	if (!guild)
		templeServicePrices(member, READ_LE_UINT16(state + kTownPriceFactors + town * 2), offer.price);
	for (uint i = 0; i < (guild ? 4u : 3u); ++i) {
		const uint index = town * 4 + i;
		const byte spell = guild ? state[kGuildSpells + index] : (byte)(state[kTempleSpells + index] - 48);
		byte level = 0;
		while (level < 8 && spell >= kFirstSpellByLevel[level + 1])
			++level;
		offer.spell[i] = spell;
		offer.level[i] = level;
		const byte code = state[(guild ? kGuildSpellPrices : kTempleSpellPrices) + index];
		offer.price[guild ? i : 3 + i] = townSpellPrice(member, guild, spell, level, code);
	}
	for (uint i = 0; i < (guild ? 4u : 6u); ++i)
		WRITE_LE_UINT32(state + kServicePrices + i * 4, offer.price[i]);
	return true;
}

void resetTavernDrinks(byte *state) {
	for (uint i = 0; i < 6; ++i)
		WRITE_LE_UINT16(state + kDrinksConsumed + i * 2, 0);
}

void selectShopAction(byte *state, uint mode) {
	WRITE_LE_UINT16(state + kShopAction, mode);
}

bool selectShopCustomer(byte *state, uint selected) {
	const uint16 slot = READ_LE_UINT16(state + Data::kPartyRosterIndices + selected * 2);
	if (slot >= 48)
		return false;
	WRITE_LE_UINT16(state + kCustomerRecord, Data::kRoster + slot * Data::kCharacterRecordSize);
	WRITE_LE_UINT16(state + kSelectedPartyIndex, selected);
	return true;
}

} // namespace Game
} // namespace MM2
} // namespace MM
