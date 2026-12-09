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

#include "mm/mm2/views/locations/tavern.h"
#include "common/algorithm.h"
#include "common/endian.h"
#include "common/system.h"
#include "mm/mm2/data/characters.h"
#include "mm/mm2/data/string_bank.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/utils/random.h"
#include "mm/mm2/views/play/redraw.h"
#include "mm/mm2/views/play/script_services.h"
#include "mm/mm2/views/tile_prompt.h"

namespace MM {
namespace MM2 {
namespace Views {

bool Tavern::initialize() {
	static const byte tables[] = {
		10,0,50,0,100,0,232,3,208,7,184,11,200,0,100,0,232,3,136,19,244,1,232,3,
		20,0,50,0,250,0,20,0,250,0,40,0,120,0,40,0,5,0,5,0,20,0,20,0,50,0,100,0,
		2,0,3,0,3,0,3,0,3,0,5,0,5,20,10,10,3,1,100,100,100,100,50,9
	};
	static const uint16 specialties[] = {1,2,4,0x1000,0x2000,0x4000,0x40,0x80,0x100,0x200,0x400,0x800,8,16,32};
	static const uint16 destinations[] = {0x573e,0x5766,0x5722,0x56d2,0x5676,0x56c6,0x577e};
	static const byte counts[] = {20,6,14,40,40,6,30};
	ScriptServices &service = scripts();
	Common::Array<byte> &resident = g_engine->playResidentState();
	byte *state = resident.data();
	if (state[0x392] >= 5 || !Data::loadStringBank(state, resident.size(), 1))
		return false;
	Common::copy(tables, tables + sizeof(tables), state + 0x4208);
	for (uint i = 0; i < ARRAYSIZE(specialties); ++i)
		WRITE_LE_UINT16(state + 0x4a4 + i * 2, specialties[i]);
	uint16 cursor = 0;
	for (uint group = 0; group < ARRAYSIZE(destinations); ++group) {
		for (uint i = 0; i < counts[group]; ++i) {
			if (cursor >= 0x960)
				return false;
			WRITE_LE_UINT16(state + destinations[group] + i * 2, 0xa06e + cursor);
			while (cursor < 0x960 && state[0xa06e + cursor++]) {}
		}
	}
	WRITE_LE_UINT16(state + 0x52f2, cursor);
	clearDrinks();
	state[0x50ff] = 0xfd;
	service.selectDisplayPage(0);
	service.clearTrainingRegion(0);
	const int16 count = int16(READ_LE_UINT16(state + 0x426));
	if (count > 8)
		return false;
	_selected = 0;
	while (int(_selected) < count && int16(READ_LE_UINT16(state + 0x416 + _selected * 2)) >= 24)
		++_selected;
	for (uint line = 0; line < 3; ++line) {
		service.setTrainingCursor(1, 19 + line);
		service.writeTrainingString(READ_LE_UINT16(state + 0x573e + state[0x392] * 8 + line * 2));
	}
	if (state[0x392] != 1) {
		service.setTrainingCursor(1, 22);
		service.writeTrainingString(READ_LE_UINT16(state + 0x5744 + state[0x392] * 8));
	}
	state[0x42f] = 0;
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
	byte *state = g_engine->playResidentState().data();
	for (uint i = 0; i < 6; ++i)
		WRITE_LE_UINT16(state + 0x5772 + i * 2, 0);
}

byte *Tavern::member() const {
	byte *state = g_engine->playResidentState().data();
	const uint16 slot = READ_LE_UINT16(state + uint16(0x416 + _selected * 2));
	return state + uint16(0x7e20 + slot * 0x82);
}

void Tavern::drawCharacter() {
	ScriptServices &service = scripts();
	const byte *record = member();
	service.setTrainingCursor(2, 18);
	service.writeTrainingCharacter('1' + _selected);
	service.writeTrainingCharacter(')');
	service.writeTrainingString(uint16(record - g_engine->playResidentState().data()));
	g_engine->drawText(2, 19, "Gold=         ", service.textColor, false);
	service.setTrainingCursor(7, 19);
	service.writeTrainingGold(READ_LE_UINT32(record + 0x66));
}

void Tavern::selectMember(uint16 key) {
	const byte *state = g_engine->playResidentState().data();
	const int16 next = int16(key - '1');
	if (next < 0 || next >= int16(READ_LE_UINT16(state + 0x426)) || uint(next) == _selected ||
			int16(READ_LE_UINT16(state + 0x416 + next * 2)) >= 24)
		return;
	if (_phase != kSpecialties)
		clearDrinks();
	_selected = next;
	drawCharacter();
}

bool Tavern::spendGold(uint32 cost) {
	ScriptServices &service = scripts();
	byte *record = member();
	const uint32 gold = READ_LE_UINT32(record + 0x66);
	if (gold < cost)
		return false;
	WRITE_LE_UINT32(record + 0x66, gold - cost);
	g_engine->clearMenu2Cells(7, 19, 15, 19);
	service.setTrainingCursor(7, 19);
	service.writeTrainingGold(gold - cost);
	return true;
}

void Tavern::drawChoices() {
	ScriptServices &service = scripts();
	const byte *state = g_engine->playResidentState().data();
	const byte town = state[0x392];
	if (_phase == kMenu)
		g_engine->drawText(2, 22, "Select (A-E)", service.textColor, false);
	service.clearTrainingRegion(7);
	if (_phase == kSpecialties) {
		for (uint i = 0; i < 6; ++i) {
			service.setTrainingCursor(16, 17 + i);
			service.writeTrainingString(READ_LE_UINT16(state + 0x577e + town * 12 + i * 2));
		}
		for (uint i = 0; i < 3; ++i) {
			service.setTrainingCursor(34, 18 + i * 2);
			service.writeTrainingNumber(READ_LE_UINT16(state + 0x4208 + town * 6 + i * 2));
		}
	} else {
		const uint16 labels = _phase == kDrinks ? 0x56c6 : 0x5766;
		for (uint i = 0; i < 6; ++i) {
			service.setTrainingCursor(16, 17 + i);
			service.writeTrainingString(READ_LE_UINT16(state + labels + i * 2));
			if (_phase == kDrinks)
				service.writeTrainingNumber(READ_LE_UINT16(state + 0x4230 + i * 2));
		}
		if (_phase == kMenu) {
			service.setTrainingCursor(33, 18);
			service.writeTrainingNumber(READ_LE_UINT16(state + 0x4226 + town * 2));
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
		service.writeTrainingString(READ_LE_UINT16(state + uint16(address + line * 2)));
	}
	_returnMenu = _phase;
	_phase = kMessage;
}

void Tavern::showResult(uint index) {
	showPair(0x5722 + index * 2, 18);
}

bool Tavern::feedParty() {
	byte *state = g_engine->playResidentState().data();
	const uint32 price = uint32(int32(int16(READ_LE_UINT16(state + 0x4226 + state[0x392] * 2))));
	if (!spendGold(price)) {
		showResult(2);
		return true;
	}
	for (int i = 0; i < int16(READ_LE_UINT16(state + 0x426)); ++i) {
		const uint16 slot = READ_LE_UINT16(state + 0x416 + i * 2);
		if (slot >= 48)
			return false;
		byte &food = state[0x7e45 + slot * 0x82];
		if (food < 40)
			food = 40;
	}
	showResult(0);
	return true;
}

bool Tavern::buyItem(uint index) {
	static const byte drinkFields[] = {0x6b,0x6f,0x6d,0x6c,0x71,0x72};
	byte *state = g_engine->playResidentState().data();
	byte *record = member();
	const bool drinks = _phase == kDrinks;
	if (record[0x26]) {
		showResult(4);
		return true;
	}
	const uint16 offset = drinks ? 0x4230 + index * 2 : 0x4208 + state[0x392] * 6 + index * 2;
	const uint32 price = uint32(int32(int16(READ_LE_UINT16(state + offset))));
	if (!spendGold(price)) {
		showResult(2);
		return true;
	}
	if (drinks) {
		const uint16 amount = READ_LE_UINT16(state + 0x5772 + index * 2);
		if (int16(amount) < int16(READ_LE_UINT16(state + 0x423c + index * 2))) {
			WRITE_LE_UINT16(state + 0x5772 + index * 2, amount + 1);
		} else {
			const byte gain = state[0x4248 + index];
			byte &stat = record[drinkFields[index]];
			const byte candidate = byte(stat + gain);
			if (candidate < state[0x424e + index] && candidate >= gain)
				stat = candidate;
			if (record[0x6e] > 1)
				record[0x6e] -= 2;
		}
	}
	byte modifier;
	uint16 roll;
	if (!Data::getAttributeModifier(state, record[0x73], modifier) ||
			!residentRandomRange(state, 1, uint16(modifier) + (drinks ? 10 : 5), roll))
		return false;
	if (roll == (drinks ? 2 : 1)) {
		if (drinks) {
			static const byte src[] = {0x10,0x14,0x12,0x11,0x20,0x23,0x13};
			static const byte dst[] = {0x6b,0x6f,0x6d,0x6c,0x71,0x72,0x6e};
			for (uint i = 0; i < ARRAYSIZE(src); ++i)
				record[dst[i]] = record[src[i]];
			record[0x26] |= 8;
			showResult(8);
		} else {
			record[0x26] |= 4;
			showResult(10);
		}
	} else {
		if (!drinks)
			WRITE_LE_UINT16(record + 0x76, READ_LE_UINT16(record + 0x76) |
				READ_LE_UINT16(state + 0x4a4 + state[0x392] * 6 + index * 2));
		showResult(drinks ? 6 : 12);
	}
	return true;
}

bool Tavern::showNews(bool rumor) {
	byte *state = g_engine->playResidentState().data();
	const byte *record = member();
	if (record[0x26]) {
		showResult(4);
		return true;
	}
	if (!rumor) {
		if (!spendGold(1)) {
			showResult(2);
			return true;
		}
		byte modifier;
		uint16 roll;
		if (!Data::getAttributeModifier(state, record[0x73], modifier) ||
				!residentRandomRange(state, 1, uint16(modifier) + 5, roll))
			return false;
		if (roll != 1) {
			showResult(0);
			return true;
		}
	}
	const int16 century = int16(READ_LE_UINT16(state + 0x3ca));
	const uint16 address = uint16(0x3a2 + century * 2);
	const int16 day = int16(READ_LE_UINT16(state + address));
	const int16 pair = day == 180 ? 3 : day % 30 == 0 ? day / 30 : ((byte(day) & 1) ^ 1);
	showPair(uint16((rumor ? 0x56d2 : 0x5676) + state[0x392] * 16 + pair * 4), rumor ? 17 : 18);
	return true;
}

bool Tavern::leave() {
	if (_phase == kMenu)
		scripts().drawPlayStatusSeparator();
	Common::Array<byte> &resident = g_engine->playResidentState();
	if (!handleDirtyRegions(resident.data(), resident.size(), scripts()))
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
	if (state[uint16(0x482b + key)] & 2)
		key -= 0x20;
	if (_phase == kGreeting) {
		if (key != 'Y' && key != 'N')
			return true;
		state[0x430] |= 6;
		if (key == 'N')
			return leave();
		state[0x42f] = 1;
		state[0x430] |= 1;
		service.drawServiceJunctions();
		service.drawTrainingEscape();
		service.clearTrainingRegion(2);
		g_engine->drawText(2, 17, "   Tavern   ", 0, service.textColor, false);
		g_engine->drawText(2, 20, "G-Gather Gold", service.textColor, false);
		g_engine->drawText(2, 21, "#-Other Char", service.textColor, false);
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
				g_engine->drawText(2, 22, key == 'B' ? "Buy (A-F)   " : "Buy (A-C)   ", service.textColor, false);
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
		if (!pollSceneKey(_sceneKey, true, key, now, true))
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
