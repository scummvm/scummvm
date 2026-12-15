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

#include "mm/mm2/data/party.h"
#include "mm/mm2/data/resident.h"
#include "mm/mm2/views/locations/tavern.h"
#include "common/algorithm.h"
#include "common/endian.h"
#include "common/system.h"
#include "mm/mm2/data/characters.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/utils/random.h"
#include "mm/mm2/views/play/panels.h"
#include "mm/mm2/views/play/script_services.h"
#include "mm/mm2/views/tile_prompt.h"
#include "mm/mm2/game/town_services.h"

namespace MM {
namespace MM2 {
namespace Views {

namespace {

enum TavernField {
	kSpecialtyPrices = 0x4208,
	kMealPrices = 0x4226,
	kDrinkPrices = 0x4230,
	kTownTips = 0x5676,
	kDrinkNames = 0x56c6,
	kTownRumors = 0x56d2,
	kTavernResultLines = 0x5722,
	kTownGreetings = 0x573e,
	kTavernMenuLines = 0x5766,
	kTownSpecialtyNames = 0x577e
};

static const byte kTavernData[] = {
	10, 0, 50, 0, 100, 0, 232, 3, 208, 7, 184, 11, 200, 0, 100, 0, 232, 3, 136, 19, 244, 1, 232, 3,
	20, 0, 50, 0, 250, 0, 20, 0, 250, 0, 40, 0, 120, 0, 40, 0, 5, 0, 5, 0, 20, 0, 20, 0, 50, 0, 100, 0,
	2, 0, 3, 0, 3, 0, 3, 0, 3, 0, 5, 0, 5, 20, 10, 10, 3, 1, 100, 100, 100, 100, 50, 9
};

static const uint16 kSpecialtyFlags[] = {
	1, 2, 4, 0x1000, 0x2000, 0x4000, 0x40, 0x80, 0x100, 0x200, 0x400, 0x800, 8, 16, 32
};
static const uint16 kMessageTables[] = {
	kTownGreetings, kTavernMenuLines, kTavernResultLines, kTownRumors, kTownTips, kDrinkNames,
	kTownSpecialtyNames
};
static const byte kMessageCounts[] = {20, 6, 14, 40, 40, 6, 30};

} // namespace

bool Tavern::initialize() {
	ScriptServices &service = scripts();
	Common::Array<byte> &resident = g_engine->playResidentState();
	byte *state = resident.data();
	if (state[Data::kCurrentMapId] >= 5 || !Resources::loadStringBank(state, resident.size(), Resources::kTavernStrings))
		return false;
	Common::copy(kTavernData, kTavernData + sizeof(kTavernData), state + kSpecialtyPrices);
	for (uint i = 0; i < ARRAYSIZE(kSpecialtyFlags); ++i)
		WRITE_LE_UINT16(state + Data::kTownSpecialtyFlags + i * 2, kSpecialtyFlags[i]);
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
	clearDrinks();
	state[Data::kAnimationFrameCommand] = Data::kLoopAnimation;
	g_engine->getScreen()->selectPage(0);
	service.clearTrainingRegion(0);
	const int16 count = int16(READ_LE_UINT16(state + Data::kPartyCount));
	if (count > 8)
		return false;
	_selected = 0;
	while (int(_selected) < count && int16(Data::partyRosterSlot(state, _selected)) >= 24)
		++_selected;
	for (uint line = 0; line < 3; ++line) {
		service.setTrainingCursor(1, 19 + line);
		service.writeResidentText(READ_LE_UINT16(state + kTownGreetings + state[Data::kCurrentMapId] * 8 + line * 2));
	}
	if (state[Data::kCurrentMapId] != 1) {
		service.setTrainingCursor(1, 22);
		service.writeResidentText(READ_LE_UINT16(state + kTownGreetings + state[Data::kCurrentMapId] * 8 + 3 * sizeof(uint16)));
	}
	state[Data::kActionResult] = 0;
	g_engine->updateScreen();
	return true;
}

bool Tavern::open(TilePrompt &caller) {
	assert(_phase == kClosed);
	addView();
	if (!initialize()) {
		close();
		return false;
	}
	_caller = &caller;
	_phase = kGreeting;
	_sceneKey.start(g_system->getMillis());
	tick();
	return true;
}

void Tavern::clearDrinks() {
	Game::resetTavernDrinks(g_engine->playResidentState().data());
}

byte *Tavern::member() const {
	byte *state = g_engine->playResidentState().data();
	const uint16 slot = Data::partyRosterSlot(state, _selected);
	return state + uint16(Data::kRoster + slot * Data::kCharacterRecordSize);
}

void Tavern::drawCharacter() {
	ScriptServices &service = scripts();
	const byte *record = member();
	service.setTrainingCursor(2, 18);
	service.writeTrainingCharacter('1' + _selected);
	service.writeTrainingCharacter(')');
	service.writeResidentText(uint16(record - g_engine->playResidentState().data()));
	g_engine->getScreen()->drawText(2, 19, "Gold=         ", service.textColor, false);
	service.setTrainingCursor(7, 19);
	service.writeTrainingGold(READ_LE_UINT32(record + Data::kGold));
}

void Tavern::selectMember(uint16 key) {
	const byte *state = g_engine->playResidentState().data();
	const int16 next = int16(key - '1');
	if (next < 0 || next >= int16(READ_LE_UINT16(state + Data::kPartyCount)) || uint(next) == _selected ||
			int16(Data::partyRosterSlot(state, next)) >= 24)
		return;
	if (_phase != kSpecialties)
		clearDrinks();
	_selected = next;
	drawCharacter();
}

bool Tavern::spendGold(uint32 cost) {
	ScriptServices &service = scripts();
	byte *record = member();
	uint32 remaining;
	if (!Game::payTownCost(record, cost, remaining)) return false;
	g_engine->getScreen()->clearMenu2Cells(7, 19, 15, 19);
	service.setTrainingCursor(7, 19);
	service.writeTrainingGold(remaining);
	return true;
}

void Tavern::drawChoices() {
	ScriptServices &service = scripts();
	const byte *state = g_engine->playResidentState().data();
	const byte town = state[Data::kCurrentMapId];
	if (_phase == kMenu)
		g_engine->getScreen()->drawText(2, 22, "Select (A-E)", service.textColor, false);
	service.clearTrainingRegion(7);
	if (_phase == kSpecialties) {
		for (uint i = 0; i < 6; ++i) {
			service.setTrainingCursor(16, 17 + i);
			service.writeResidentText(READ_LE_UINT16(state + kTownSpecialtyNames + town * 12 + i * 2));
		}
		for (uint i = 0; i < 3; ++i) {
			service.setTrainingCursor(34, 18 + i * 2);
			service.writeTrainingNumber(READ_LE_UINT16(state + kSpecialtyPrices + town * 6 + i * 2));
		}
	} else {
		const uint16 labels = _phase == kDrinks ? kDrinkNames : kTavernMenuLines;
		for (uint i = 0; i < 6; ++i) {
			service.setTrainingCursor(16, 17 + i);
			service.writeResidentText(READ_LE_UINT16(state + labels + i * 2));
			if (_phase == kDrinks)
				service.writeTrainingNumber(READ_LE_UINT16(state + kDrinkPrices + i * 2));
		}
		if (_phase == kMenu) {
			service.setTrainingCursor(33, 18);
			service.writeTrainingNumber(READ_LE_UINT16(state + kMealPrices + town * 2));
			service.writeTrainingCharacter(')');
		}
	}
}

void Tavern::showPair(uint16 address, byte column) {
	ScriptServices &service = scripts();
	const byte *state = g_engine->playResidentState().data();
	service.clearTrainingRegion(7);
	for (uint line = 0; line < 2; ++line) {
		service.setTrainingCursor(column, 19 + line);
		service.writeResidentText(READ_LE_UINT16(state + uint16(address + line * 2)));
	}
	_returnMenu = _phase;
	_phase = kMessage;
}

void Tavern::showResult(uint index) {
	showPair(kTavernResultLines + index * 2, 18);
}

bool Tavern::feedParty() {
	byte *state = g_engine->playResidentState().data();
	const uint32 price = uint32(int32(int16(READ_LE_UINT16(state + kMealPrices + state[Data::kCurrentMapId] * 2))));
	if (!spendGold(price)) {
		showResult(2);
		return true;
	}
	if (!Game::servePartyMeal(state)) return false;
	showResult(0);
	return true;
}

bool Tavern::buyItem(uint index) {
	byte *state = g_engine->playResidentState().data();
	byte *record = member();
	const bool drinks = _phase == kDrinks;
	if (record[Data::kCondition]) {
		showResult(4);
		return true;
	}
	const uint16 offset = drinks ? kDrinkPrices + index * 2 : kSpecialtyPrices + state[Data::kCurrentMapId] * 6 + index * 2;
	const uint32 price = uint32(int32(int16(READ_LE_UINT16(state + offset))));
	if (!spendGold(price)) {
		showResult(2);
		return true;
	}
	Game::TavernEffect effect;
	if (!Game::applyTavernItem(state, record, drinks, index, effect)) return false;
	switch (effect) {
	case Game::kDrinkServed: showResult(6); break;
	case Game::kDrinkPoisoned: showResult(8); break;
	case Game::kFoodDiseased: showResult(10); break;
	case Game::kSpecialtyServed: showResult(12); break;
	}
	return true;
}

bool Tavern::showNews(bool rumor) {
	byte *state = g_engine->playResidentState().data();
	byte *record = member();
	Game::NewsResult result;
	int16 pair = 0;
	uint32 gold;
	if (!Game::askTavernNews(state, record, rumor, result, pair, gold)) return false;
	if (result == Game::kListenerUnfit) showResult(4);
	else if (result == Game::kTipTooCostly) showResult(2);
	else {
		if (!rumor) {
			g_engine->getScreen()->clearMenu2Cells(7, 19, 15, 19);
			scripts().setTrainingCursor(7, 19);
			scripts().writeTrainingGold(gold);
		}
		if (result == Game::kNoTip) showResult(0);
		else showPair(uint16((rumor ? kTownRumors : kTownTips) + state[Data::kCurrentMapId] * 16 + pair * 4), rumor ? 17 : 18);
	}
	return true;
}

bool Tavern::leave() {
	if (_phase == kMenu)
		scripts().drawPlayStatusSeparator();
	Common::Array<byte> &resident = g_engine->playResidentState();
	if (!scripts().redrawRegions(resident.data(), resident.size()))
		return false;
	_phase = kClosed;
	return true;
}

bool Tavern::handleKey(uint16 key) {
	ScriptServices &service = scripts();
	byte *state = g_engine->playResidentState().data();
	if (_phase == kMessage) {
		_phase = _returnMenu;
		drawChoices();
		return true;
	}
	if (state[uint16(Data::kCharacterClassification + key)] & 2)
		key -= 0x20;
	if (_phase == kGreeting) {
		if (key != 'Y' && key != 'N')
			return true;
		state[Data::kDirtyRegions] |= (Data::kRedrawParty | Data::kRedrawMap);
		if (key == 'N')
			return leave();
		state[Data::kActionResult] = 1;
		state[Data::kDirtyRegions] |= Data::kRedrawStatus;
		service.drawServiceJunctions();
		service.drawEscapePrompt();
		service.clearTrainingRegion(2);
		g_engine->getScreen()->drawText(2, 17, "   Tavern   ", 0, service.textColor, false);
		g_engine->getScreen()->drawText(2, 20, "G-Gather Gold", service.textColor, false);
		g_engine->getScreen()->drawText(2, 21, "#-Other Char", service.textColor, false);
		_phase = kMenu;
		drawCharacter();
		drawChoices();
		return true;
	}
	if (key == 0x1b) {
		if (_phase == kMenu)
			return leave();
		_phase = kMenu;
		drawChoices();
	} else if (key == 'G') {
		return service.gatherTrainingGold(_selected) && spendGold(0);
	} else if (key >= 'A' && key <= 'F') {
		if (_phase == kMenu) {
			switch (key) {
			case 'A': return feedParty();
			case 'B':
			case 'C':
				_phase = key == 'B' ? kDrinks : kSpecialties;
				g_engine->getScreen()->drawText(2, 22, key == 'B' ? "Buy (A-F)   " : "Buy (A-C)   ", service.textColor, false);
				drawChoices();
				break;
			case 'D': return showNews(false);
			case 'E': return showNews(true);
			}
		} else if (_phase == kDrinks || key <= 'C') {
			return buyItem(key - 'A');
		}
	} else {
		selectMember(key);
	}
	return true;
}

bool Tavern::tick() {
	return advance(g_system->getMillis());
}

void Tavern::queueInput(const Common::Event &event) {
	advance(g_system->getMillis() - 1);
	PlayInput::queueInput(event);
}

bool Tavern::advance(uint32 now) {
	while (_phase != kClosed && !g_engine->shouldQuit()) {
		uint16 key;
		if (!_sceneKey.poll(true, key, now, true))
			error("MM2: Unable to advance tavern animation");
		if (!key)
			return true;
		if (!handleKey(key))
			error("MM2: Unable to complete tavern action");
		if (_phase == kClosed) {
			TilePrompt *caller = _caller;
			_caller = nullptr;
			close();
			caller->tick();
			return true;
		}
		if (_phase != kGreeting)
			g_engine->updateScreen();
		_sceneKey.start(_sceneKey.nextPoll);
	}
	return true;
}

} // namespace Views
} // namespace MM2
} // namespace MM
