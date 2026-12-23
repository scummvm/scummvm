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
#include "mm/mm2/data/party.h"
#include "mm/mm2/data/resident.h"
#include "mm/mm2/game/spell_casting.h"
#include "mm/mm2/game/town_services.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/utils/random.h"
#include "mm/mm2/views/locations/temple.h"
#include "mm/mm2/views/play/modal.h"
#include "mm/mm2/views/play/panels.h"
#include "mm/mm2/views/play/script_services.h"
#include "mm/mm2/views/rest.h"

namespace MM {
namespace MM2 {
namespace Views {

namespace {

enum TempleField {
	kTownDonationMasks = 0x470c,
	kLastSelectedMember = 0x58c8,
	kTemplePanelLines = 0x58ca,
	kServiceMenuLines = 0x58d2,
	kTempleGreetings = 0x58fa,
	kGuildMembershipLines = 0x5918,
	kServiceResultLines = 0x591e,
	kGuildGreetings = 0x5956
};

static const byte kTempleData[] = {
	1, 0, 5, 0, 2, 0, 3, 0, 2, 0, 48, 49, 53, 128, 90, 94, 95, 128, 62, 66, 71, 128, 73, 78, 85, 128, 56, 59, 61, 128,
	10, 10, 129, 0, 148, 165, 170, 0, 68, 65, 69, 0, 130, 131, 138, 0, 57, 67, 66, 0, 0, 2, 6, 9, 41, 42, 44, 45,
	21, 22, 26, 28, 31, 33, 35, 37, 13, 14, 17, 20, 10, 129, 37, 65, 165, 165, 170, 170, 70, 130, 131, 131,
	133, 133, 133, 153, 68, 66, 129, 69, 7, 14, 20, 26, 31, 36, 40, 44, 0, 0, 1, 2, 4, 8, 16, 32, 64, 128
};

static const uint16 kMessageTables[] = {
	kGuildGreetings, kTempleGreetings, kTemplePanelLines, kServiceMenuLines, kGuildMembershipLines,
	kServiceResultLines
};
static const byte kMessageCounts[] = {15, 15, 4, 7, 3, 28};
static const byte kGuildTownMasks[] = {2, 4, 8, 16, 32};

} // namespace

bool Temple::visit(bool guild) {
	_guild = guild;
	return beginDialog();
}

bool Temple::startDialog() {
	ScriptServices &services = scripts();
	byte *state = services.engine.playResidentState().data();
	if (state[Data::kCurrentMapId] >= 5 || !Resources::loadStringBank(state, services.engine.playResidentState().size(), Resources::kTempleStrings))
		return false;
	Common::copy(kTempleData, kTempleData + sizeof(kTempleData), state + Game::kTownPriceFactors);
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
	_selected = 0;
	_blessing = _refreshName = _membership = false;
	_phase = kGreeting;
	if (_guild) {
		const int16 count = Data::partyMemberCount(state);
		if (count < 0 || count > 8 || state[Data::kCurrentMapId] >= ARRAYSIZE(kGuildTownMasks))
			return false;
		for (int i = 0; i < count && !_membership; ++i) {
			const uint16 slot = Data::partyRosterSlot(state, i);
			if (slot >= 48)
				return false;
			_membership = (state[Data::kRoster + slot * Data::kCharacterRecordSize + Data::kGuildAndProgressFlags] & kGuildTownMasks[state[Data::kCurrentMapId]]) != 0;
		}
	}
	for (uint i = 0; i < 3; ++i) {
		const uint16 address = READ_LE_UINT16(state + kServiceMenuLines + (3 + i) * 2);
		state[address] = (_guild ? 'A' : 'D') + i;
		state[(uint16)(address + 9)] = _guild ? 'S' : 'C';
	}
	WRITE_LE_UINT16(state + kLastSelectedMember, 0xffff);
	state[Data::kAnimationFrameCommand] = Data::kLoopAnimation;
	state[Data::kDirtyRegions] |= (Data::kRedrawParty | Data::kRedrawMap);
	if (!_guild)
		WRITE_LE_UINT16(state + Game::kBlessingsReceived, 0);
	present();
	state[Data::kActionResult] = 0;
	waitMonster();
	return tick();
}

void Temple::draw() {
	ScriptServices &services = scripts();
	const byte *state = g_engine->playResidentState().data();
	if (_phase == kGreeting) {
		services.clearTrainingRegion(0);
		const uint16 greeting = _guild ? kGuildGreetings : kTempleGreetings;
		for (uint i = 0; i < 3; ++i) {
			services.setTrainingCursor(1, 19 + i);
			services.writeResidentText(READ_LE_UINT16(state + greeting + state[Data::kCurrentMapId] * 6 + i * 2));
		}
	} else if (_phase == kResult) {
		services.clearTrainingRegion(7);
		for (uint line = 0; line < 4; ++line) {
			services.setTrainingCursor(16, 18 + line);
			services.writeResidentText(READ_LE_UINT16(state + kServiceResultLines + (_message + line) * 2));
		}
	} else if (!(_guild ? drawGuild() : drawMember())) {
		error("MM2: Invalid temple customer");
	}
	g_engine->updateScreen();
}

void Temple::drawGold(uint32 gold) {
	ScriptServices &services = scripts();
	services.clearTrainingCells(7, 0x13, 0x10, 0x13);
	services.setTrainingCursor(7, 0x13);
	services.writeTrainingGold(gold);
}

bool Temple::showMessage(uint index) {
	_message = index;
	_phase = kResult;
	present();
	return waitMonster();
}

bool Temple::drawGuild() {
	ScriptServices &services = scripts();
	byte *state = g_engine->playResidentState().data();
	const uint16 slot = Data::partyRosterSlot(state, _selected);
	if (slot >= 48)
		return false;
	byte *member = state + Data::kRoster + slot * Data::kCharacterRecordSize;
	const uint32 *prices = _offer.price;
	services.clearTrainingRegion(7);
	if (!_membership) {
		for (uint line = 0; line < 3; ++line) {
			services.setTrainingCursor(17, 18 + line);
			services.writeResidentText(READ_LE_UINT16(state + kGuildMembershipLines + line * 2));
		}
	} else {
		for (uint i = 0; i < 4; ++i) {
			services.setTrainingCursor(20, 18 + i);
			services.writeResidentText(READ_LE_UINT16(state + kServiceMenuLines + (i + 3) * 2));
			const uint level = _offer.level[i];
			services.engine.getScreen()->drawText(31, 18 + i, Common::String::format("%u-%u", level + 1, _offer.spell[i] - Game::kFirstSpellByLevel[level] + 1), services.textColor, false);
			const Common::String amount = !prices[i] ? "---" : prices[i] < 1000 ?
				Common::String::format("%u", prices[i]) : Common::String::format("%uK", prices[i] / 1000);
			services.engine.getScreen()->drawText(35, 18 + i, amount, services.textColor, false);
		}
	}
	if (_selected != READ_LE_UINT16(state + kLastSelectedMember)) {
		services.setTrainingCursor(2, 18);
		services.writeTrainingCharacter('1' + _selected);
		services.writeTrainingCharacter(')');
		services.writeResidentText((uint16)(Data::kRoster + slot * Data::kCharacterRecordSize));
		services.engine.getScreen()->clearMenu2Cells(7, 19, 16, 19);
		services.setTrainingCursor(7, 19);
		services.writeTrainingGold(READ_LE_UINT32(member + Data::kGold));
	}
	return true;
}

bool Temple::drawMember() {
	ScriptServices &services = scripts();
	byte *state = g_engine->playResidentState().data();
	const uint16 slot = Data::partyRosterSlot(state, _selected);
	if (slot >= 48)
		return false;
	byte *member = state + Data::kRoster + slot * Data::kCharacterRecordSize;
	if (slot >= 24) {
		services.clearTrainingRegion(2);
		const bool changed = _offer.healed;
		services.setTrainingCursor(13, 18);
		services.writeTrainingCharacter('1' + _selected);
		services.writeTrainingCharacter(')');
		services.writeTrainingCharacter(' ');
		services.writeResidentText((uint16)(Data::kRoster + slot * Data::kCharacterRecordSize));
		services.engine.getScreen()->drawText(5, 19, changed ? "has been healed.  Select another" : "  is healthy.  Select another", services.textColor, false);
		services.engine.getScreen()->drawText(17, 20, "character.", services.textColor, false);
		return true;
	}
	const int16 previous = READ_LE_INT16(state + kLastSelectedMember);
	if ((int16)_selected != previous &&
			(previous == -1 || Data::signedPartyRosterSlot(state, previous) > 0x17)) {
		services.clearTrainingRegion(2);
		services.engine.getScreen()->drawText(2, 17, "  Temple  ", 0, services.textColor, false);
		for (uint i = 0; i < 4; ++i) {
			services.setTrainingCursor(2, 19 + i);
			services.writeResidentText(READ_LE_UINT16(state + kTemplePanelLines + i * 2));
		}
	}
	services.clearTrainingRegion(7);
	for (uint i = 0; i < 6; ++i) {
		services.setTrainingCursor(19, 17 + i);
		services.writeResidentText(READ_LE_UINT16(state + kServiceMenuLines + i * 2));
	}
	services.setTrainingCursor(2, 18);
	services.writeTrainingCharacter('1' + _selected);
	services.writeTrainingCharacter(')');
	services.writeResidentText((uint16)(Data::kRoster + slot * Data::kCharacterRecordSize));
	drawGold(READ_LE_UINT32(member + Data::kGold));
	const uint32 *price = _offer.price;
	for (uint i = 0; i < 3; ++i) {
		const uint spellLevel = _offer.level[i];
		services.engine.getScreen()->drawText(31, 20 + i, Common::String::format("%u-%u", spellLevel + 1, _offer.spell[i] - Game::kFirstSpellByLevel[spellLevel] + 1), services.textColor, false);
	}
	for (uint i = 0; i < 6; ++i) {
		const Common::String amount = !price[i] ? "---" : price[i] < 1000 ? Common::String::format("%u", price[i]) : Common::String::format("%uK", price[i] / 1000);
		services.engine.getScreen()->drawText(35, 17 + i, amount, services.textColor, false);
	}
	return true;
}

bool Temple::selectCustomer() {
	if (!Game::prepareTempleVisit(g_engine->playResidentState().data(), _selected, _guild, _membership, _offer))
		return false;
	present();
	WRITE_LE_UINT16(g_engine->playResidentState().data() + kLastSelectedMember, _selected);
	return waitMonster();
}

bool Temple::leave() {
	ScriptServices &services = scripts();
	byte *state = g_engine->playResidentState().data();
	if (_phase != kGreeting)
		services.drawPlayStatusSeparator();
	if (!services.redrawRegions(state, services.engine.playResidentState().size()))
		return false;
	if (!_guild && READ_LE_INT16(state + Game::kBlessingsReceived) != 0) {
		g_engine->getScreen()->selectPage(0);
		g_engine->panelsView().selectPanel(Data::kProtectionPanel, true);
	}
	return endDialog();
}

bool Temple::handleInput(uint16 key) {
	ScriptServices &services = scripts();
	byte *state = g_engine->playResidentState().data();
	const int16 count = Data::partyMemberCount(state);
	if (_phase == kResult) {
		if (_blessing) {
			Game::grantTempleBlessing(state);
			_blessing = false;
		}
		if (_refreshName) {
			WRITE_LE_UINT16(state + kLastSelectedMember, 0xffff);
			_refreshName = false;
		}
		_phase = kMember;
		return selectCustomer();
	}
	if (state[(uint16)(Data::kCharacterClassification + key)] & 2)
		key -= 0x20;
	if (_phase == kGreeting) {
		if (key != 'Y' && key != 'N')
			return waitMonster();
		if (key == 'N')
			return leave();
		state[Data::kActionResult] = 1;
		state[Data::kDirtyRegions] |= Data::kRedrawStatus;
		if (count < 0 || count > 8 || (!_guild && !count))
			return false;
		while (_selected < (uint)count && Data::signedPartyRosterSlot(state, _selected) >= 24)
			++_selected;
		services.drawServiceJunctions();
		services.drawEscapePrompt();
		_phase = kMember;
		if (_selected >= (uint)count)
			return !_guild && leave();
		if (!_guild)
			return selectCustomer();
		services.clearTrainingRegion(2);
		services.engine.getScreen()->drawText(2, 17, " Mage Guild ", 0, services.textColor, false);
		for (uint line = 0; line < 3; ++line) {
			services.setTrainingCursor(2, 19 + line);
			services.writeResidentText(READ_LE_UINT16(state + kTemplePanelLines + line * 2));
		}
		if (_membership)
			services.engine.getScreen()->drawText(2, 22, "Learn (A-D)", services.textColor, false);
		return selectCustomer();
	}
	if (key == 0x1b)
		return leave();
	const uint16 slot = Data::partyRosterSlot(state, _selected);
	if (slot >= 48)
		return false;
	byte *member = state + Data::kRoster + slot * Data::kCharacterRecordSize;
	if (key >= '1' && key < '1' + count) {
		const uint next = key - '1';
		if (_guild && (next == _selected || Data::signedPartyRosterSlot(state, next) >= 24))
			return waitMonster();
		if (!_guild && slot < 24 && next == _selected)
			return waitMonster();
		_selected = next;
		return selectCustomer();
	}
	if (!_guild && slot >= 24)
		return waitMonster();
	if (key == 'G') {
		if (!services.gatherTrainingGold(_selected))
			return false;
		if (!_guild)
			drawGold(READ_LE_UINT32(member + Data::kGold));
		else {
			services.engine.getScreen()->clearMenu2Cells(7, 19, 16, 19);
			services.setTrainingCursor(7, 19);
			services.writeTrainingGold(READ_LE_UINT32(member + Data::kGold));
		}
		g_engine->updateScreen();
		return waitMonster();
	}
	if (_guild) {
		if (key < 'A' || key > 'D' || !_membership)
			return waitMonster();
		const uint index = key - 'A';
		const uint32 price = READ_LE_UINT32(state + Game::kServicePrices + index * 4);
		const Game::GuildPurchase result = Game::buyGuildSpell(member, price, _offer.spell[index]);
		uint message;
		switch (result) {
		case Game::kSpellUnavailable:
			message = 24;
			break;
		case Game::kSpellBuyerUnfit:
			message = 8;
			break;
		case Game::kSpellTooCostly:
			message = 12;
			break;
		case Game::kSpellPurchased:
			message = 4;
			services.engine.getScreen()->clearMenu2Cells(7, 19, 16, 19);
			services.setTrainingCursor(7, 19);
			services.writeTrainingGold(READ_LE_UINT32(member + Data::kGold));
			break;
		default:
			return false;
		}
		_refreshName = key != 'D';
		return showMessage(message);
	}
	if (key < 'A' || key > 'F')
		return waitMonster();
	const uint index = key - 'A';
	const uint32 price = READ_LE_UINT32(state + Game::kServicePrices + index * 4);
	uint message;
	uint32 gold;
	const Game::TemplePurchase result = Game::buyTempleService(state, member, index, price,
			index >= 3 ? _offer.spell[index - 3] : 0, message, _blessing, gold);
	if (result == Game::TemplePurchase::unavailable)
		return waitMonster();
	if (result == Game::TemplePurchase::invalid)
		return false;
	if (result == Game::TemplePurchase::paid)
		drawGold(gold);
	return showMessage(message);
}

} // namespace Views
} // namespace MM2
} // namespace MM
