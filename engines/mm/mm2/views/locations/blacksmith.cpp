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
#include "common/str.h"
#include "common/util.h"
#include "mm/mm2/data/characters.h"
#include "mm/mm2/data/equipment.h"
#include "mm/mm2/data/party.h"
#include "mm/mm2/data/resident.h"
#include "mm/mm2/game/spell_casting.h"
#include "mm/mm2/game/town_services.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/views/locations/blacksmith.h"
#include "mm/mm2/views/play/modal.h"
#include "mm/mm2/views/play/panels.h"
#include "mm/mm2/views/play/script_services.h"
#include "mm/mm2/views/rest.h"

namespace MM {
namespace MM2 {
namespace Views {

namespace {

using namespace Game;

static const uint16 kMessageTables[] = {kTransactionMessages, kTownGreetings, kShopMenuLines};
static const byte kMessageCounts[] = {10, 20, 6};
static const char *const kIdentifyLabels[] = {
	"Identify -", "Class rating(s) -", "Equipable -", "Use item -", "Charges ="
};
static const char *const kAlignmentLabels[] = {"", "evil only", "good only", "neutral only"};
static const char *const kAttributeNames[] = {
	"Might", "Intellect", "Personality", "Speed", "Accuracy", "Luck", "Magic", "Fire", "Electric", "Cold",
	"Energy", "Sleep", "Poison", "Acid", "Thievery", "Armor class"
};
static const char *const kItemEffectNames[] = {
	"Max HP", "Might", "Speed", "Accuracy", "Align", "Level", "Sp Level", "Sp Pts"
};
static const byte kClassInitials[] = {'K', 'P', 'A', 'C', 'S', 'R', 'N', 'B'};

} // namespace

bool Blacksmith::drawMember() {
	ScriptServices &services = scripts();
	byte *state = g_engine->playResidentState().data();
	const uint16 slot = Data::partyRosterSlot(state, _selected);
	if (slot >= 48)
		return false;
	byte *member = state + Data::kRoster + slot * Data::kCharacterRecordSize;
	services.setTrainingCursor(2, 18);
	services.writeTrainingCharacter('1' + _selected);
	services.writeTrainingCharacter(')');
	services.writeResidentText((uint16)(member - state));
	services.engine.getScreen()->clearMenu2Cells(7, 19, 14, 19);
	services.setTrainingCursor(7, 19);
	services.writeTrainingGold(READ_LE_UINT32(member + Data::kGold));
	return true;
}

void Blacksmith::drawPanel() {
	ScriptServices &services = scripts();
	services.clearTrainingRegion(2);
	services.drawEscapePrompt();
	services.engine.getScreen()->drawText(2, 17, " Blacksmith ", 0, services.textColor, false);
	services.engine.getScreen()->drawText(2, 19, "Gold=", services.textColor, false);
	services.engine.getScreen()->drawText(2, 20, "G-Gather Gold", services.textColor, false);
	services.engine.getScreen()->drawText(2, 21, "#-Other Char", services.textColor, false);
}

bool Blacksmith::startDialog() {
	ScriptServices &services = scripts();
	byte *state = services.engine.playResidentState().data();
	if (state[Data::kCurrentMapId] >= 5 || !Resources::loadStringBank(state, services.engine.playResidentState().size(), Resources::kBlacksmithStrings) ||
			!g_engine->resources().loadItemRecords(state, services.engine.playResidentState().size())) return false;
	Game::resetShopStock(state);
	uint16 cursor = 0;
	for (uint group = 0; group < ARRAYSIZE(kMessageTables); ++group) {
		for (uint i = 0; i < kMessageCounts[group]; ++i) {
			if (cursor >= Data::kStringBankSize)
				return false;
			WRITE_LE_UINT16(state + kMessageTables[group] + i * 2, Data::kDecodedStringBank + cursor);
			while (cursor < Data::kStringBankSize && state[Data::kDecodedStringBank + cursor++]) {}
		}
	}
	WRITE_LE_UINT16(state + Data::kDecodedStringCursor, cursor);
	state[Data::kAnimationFrameCommand] = Data::kLoopAnimation;
	state[Data::kDirtyRegions] |= (Data::kRedrawParty | Data::kRedrawMap);
	const int16 count = Data::partyMemberCount(state);
	if (count > 8)
		return false;
	_selected = 0;
	while ((int16)_selected < count && Data::signedPartyRosterSlot(state, _selected) >= 24)
		++_selected;
	_saleSlot = -1;
	_phase = kGreeting;
	present();
	state[Data::kActionResult] = 0;
	waitMonster();
	return tick();
}

void Blacksmith::draw() {
	ScriptServices &services = scripts();
	const byte *state = g_engine->playResidentState().data();
	if (_phase == kGreeting) {
		services.clearTrainingRegion(0);
		for (uint line = 0; line < 4; ++line) {
			services.setTrainingCursor(1, 19 + line);
			services.writeResidentText(READ_LE_UINT16(state + kTownGreetings + state[Data::kCurrentMapId] * 8 + line * 2));
		}
	} else if (_phase == kResult) {
		services.clearTrainingRegion(7);
		for (uint i = 0; i < 2; ++i) {
			services.setTrainingCursor(18, 19 + i);
			services.writeResidentText(READ_LE_UINT16(state + kTransactionMessages + (_message + i) * 2));
		}
	} else {
		if (_phase == kMenu)
			drawMenu();
		else if (_phase == kStock)
			drawStock();
		else if (!drawIdentity(_identified))
			error("MM2: Invalid shop item");
	}
	g_engine->updateScreen();
}

bool Blacksmith::drawIdentity(uint itemIndex) {
	ScriptServices &services = scripts();
	const byte *state = g_engine->playResidentState().data();
	const uint16 item = READ_LE_UINT16(state + kStockItemRecords + itemIndex * 2);
	const byte attributesValue = state[kStockAttributes + itemIndex];
	services.clearTrainingRegion(2);
	for (uint i = 0; i < 5; ++i)
		services.engine.getScreen()->drawText(2, 17 + i, kIdentifyLabels[i], services.textColor, false);
	services.setTrainingCursor(13, 17);
	services.writeResidentText(item);
	if (attributesValue & 0x3f) {
		services.writeTrainingCharacter('+');
		services.writeTrainingNumber(attributesValue & 0x3f);
	}
	if (attributesValue >> 6)
		services.engine.getScreen()->drawText(20, 20, kAlignmentLabels[attributesValue >> 6], services.textColor, false);
	const byte forbidden = state[kStockClassRestrictions + itemIndex];
	services.setTrainingCursor(20, 18);
	if (!forbidden) {
		for (const char *ch = "( classless )"; *ch; ++ch)
			services.writeTrainingCharacter(*ch);
	} else {
		bool written = false;
		for (uint i = 0; i < 8; ++i) if (!(forbidden & state[kClassMasks + i])) {
				if (written)
					services.writeTrainingCharacter(',');
				services.writeTrainingCharacter(kClassInitials[i]);
				written = true;
		}
	}
	const byte equipment = state[item + Data::kItemAttributeBonus];
	services.engine.getScreen()->drawText(14, 19, equipment == 0xf0 ? "No" : "Yes", services.textColor, false);
	if (equipment != 0xf0 && (equipment & 15)) {
		services.engine.getScreen()->drawText(20, 19, Common::String::format("%s+%u", kAttributeNames[equipment >> 4],
			(attributesValue & 0x3f) + (equipment & 15)), services.textColor, false);
	}
	byte effect = state[item + Data::kItemUseEffect];
	services.engine.getScreen()->drawText(13, 20, effect ? "Yes" : "No", services.textColor, false);
	if (effect && effect < 0x80 && ((attributesValue & 0x3f) || (effect & 15))) {
		services.engine.getScreen()->drawText(20, 21, Common::String::format("%s+%u", kItemEffectNames[(effect & 0x70) >> 4],
			(effect & 15) + (attributesValue & 0x3f)), services.textColor, false);
	} else if (effect >= 0x80) {
		effect &= 0x7f;
		byte school = 'S';
		if (effect > 0x30) {
			school = 'C';
			effect -= 0x30;
		}
		if (!effect)
			return false;
		const byte spell = effect - 1;
		uint level = 0;
		while (level < 8 && spell >= Game::kFirstSpellByLevel[level + 1])
			++level;
		services.engine.getScreen()->drawText(20, 21, Common::String::format("Spell Number %c %u-%u", school, level + 1, spell - Game::kFirstSpellByLevel[level] + 1), services.textColor, false);
	}
	services.setTrainingCursor(12, 21);
	services.writeTrainingNumber(state[kStockCharges + itemIndex]);
	const byte itemId = state[kStockItemIds + itemIndex], bonus = attributesValue & 0x3f;
	if (itemId < 0x6f) {
		services.setTrainingCursor(2, 22);
		const char *label = "Damage = 1-";
		while (*label)
			services.writeTrainingCharacter(*label++);
		services.writeTrainingNumber(state[item + Data::kItemDamageOrArmor]);
		if (bonus) {
			services.writeTrainingCharacter('+');
			services.writeTrainingNumber(bonus);
		}
	} else if (itemId >= 0x73 && itemId <= 0x9f) {
		services.setTrainingCursor(2, 22);
		const char *label = "Armor bonus = ";
		while (*label)
			services.writeTrainingCharacter(*label++);
		services.writeTrainingNumber((byte)(bonus + state[item + Data::kItemDamageOrArmor]));
	}
	return true;
}

void Blacksmith::drawMenu() {
	ScriptServices &services = scripts();
	const byte *state = g_engine->playResidentState().data();
	services.engine.getScreen()->drawText(2, 22, "Select (A-F) ", services.textColor, false);
	services.clearTrainingRegion(7);
	for (uint i = 0; i < 6; ++i) {
		services.setTrainingCursor(16, 17 + i);
		services.writeResidentText(READ_LE_UINT16(state + kShopMenuLines + i * 2));
	}
}

void Blacksmith::drawStock() {
	ScriptServices &services = scripts();
	byte *state = g_engine->playResidentState().data();
	byte *member = state + READ_LE_UINT16(state + kCustomerRecord);
	const uint mode = READ_LE_UINT16(state + kShopAction);
	services.engine.getScreen()->drawText(2, 22, mode == 6 ? "Identify(A-F)" : mode == 5 ? "Sell (A-F)   " : "Buy (A-F)    ", services.textColor, false);
	services.clearTrainingRegion(7);
	for (uint i = 0; i < 6; ++i) {
		const uint16 item = READ_LE_UINT16(state + kStockItemRecords + i * 2);
		const byte classId = member[Data::kClass];
		services.setTrainingCursor(15, 17 + i);
		services.writeTrainingCharacter(state[kStockClassRestrictions + i] & state[kClassMasks + classId] ? '-' : ' ');
		services.writeTrainingCharacter('A' + i);
		services.writeTrainingCharacter(')');
		services.writeTrainingCharacter(' ');
		if (state[kStockItemIds + i]) {
			services.writeResidentText(item);
			if (state[kStockAttributes + i] & 0x3f) {
				services.setTrainingCursor(31, 17 + i);
				services.writeTrainingCharacter('+');
				services.writeTrainingNumber(state[kStockAttributes + i] & 0x3f);
			}
			services.setTrainingCursor(34, 17 + i);
			services.writeTrainingCharacter('-');
			const uint32 price = READ_LE_UINT32(state + kStockPrices + i * 4);
			if (price >= 1000) {
				services.writeTrainingGold(price / 1000);
				services.writeTrainingCharacter('K');
			} else
				services.writeTrainingGold(price);
		}
	}
}

bool Blacksmith::leave() {
	Common::Array<byte> &state = g_engine->playResidentState();
	if (_phase != kGreeting)
		scripts().drawPlayStatusSeparator();
	return scripts().redrawRegions(state.data(), state.size()) && endDialog();
}

bool Blacksmith::show(Phase phase) {
	_phase = phase;
	present();
	return waitMonster();
}

bool Blacksmith::showResult(uint index) {
	_message = index;
	return show(kResult);
}

bool Blacksmith::trade(uint itemIndex) {
	switch (Game::tradeShopItem(g_engine->playResidentState().data(), itemIndex)) {
	case Game::kCustomerUnfit:
		return showResult(8);
	case Game::kEmptyOffer:
		return showResult(6);
	case Game::kBackpackFull:
		return showResult(2);
	case Game::kCannotAfford:
		return showResult(4);
	case Game::kItemSold:
		_saleSlot = itemIndex;
		return drawMember() && showResult(0);
	case Game::kItemBought:
		return drawMember() && showResult(0);
	case Game::kItemIdentified:
		_identified = itemIndex;
		return drawMember() && show(kIdentify);
	}
	return false;
}

bool Blacksmith::handleInput(uint16 key) {
	const Data::ItemPrices &prices = g_engine->resources().itemPrices();
	ScriptServices &services = scripts();
	byte *state = g_engine->playResidentState().data();
	const int16 count = Data::partyMemberCount(state);
	if (_phase == kResult) {
		if (_saleSlot >= 0) {
			if (!Game::finishShopSale(state, _saleSlot))
				return false;
			_saleSlot = -1;
		}
		return Game::prepareShopOffers(state, prices) && show(kStock);
	}
	if (_phase == kIdentify) {
		if (key != 0x1b)
			return waitMonster();
		drawPanel();
		return drawMember() && Game::prepareShopOffers(state, prices) && show(kStock);
	}
	if (state[(uint16)(Data::kCharacterClassification + key)] & 2)
		key -= 0x20;
	if (_phase == kGreeting) {
		if (key != 'Y' && key != 'N')
			return waitMonster();
		if (key == 'N' || count <= 0 || _selected >= (uint)count)
			return leave();
		state[Data::kActionResult] = 1;
		state[Data::kDirtyRegions] |= Data::kRedrawStatus;
		services.drawServiceJunctions();
		drawPanel();
		return Game::selectShopCustomer(state, _selected) && drawMember() && show(kMenu);
	}
	if (key == 0x1b)
		return _phase == kMenu ? leave() : show(kMenu);
	if (key == 'G') {
		if (!services.gatherTrainingGold(_selected) || !drawMember())
			return false;
	} else if (key >= '1' && key < '1' + count && (uint)(key - '1') != _selected &&
			Data::signedPartyRosterSlot(state, key - '1') < 24) {
		_selected = key - '1';
		if (!Game::selectShopCustomer(state, _selected) || !drawMember())
			return false;
	} else if (key >= 'A' && key <= 'F') {
		if (_phase == kStock)
			return trade(key - 'A');
		Game::selectShopAction(state, key - 'A' + 1);
		return Game::prepareShopOffers(state, prices) && show(kStock);
	}
	return _phase == kMenu ? show(kMenu) : Game::prepareShopOffers(state, prices) && show(kStock);
}

} // namespace Views
} // namespace MM2
} // namespace MM
