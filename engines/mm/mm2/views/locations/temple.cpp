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

#include "mm/mm2/views/play/script_services.h"
#include "common/algorithm.h"
#include "common/endian.h"
#include "common/str.h"
#include "common/util.h"
#include "mm/mm2/data/string_bank.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/utils/random.h"
#include "mm/mm2/views/locations/temple.h"
#include "mm/mm2/views/play/modal.h"
#include "mm/mm2/views/play/redraw.h"
#include "mm/mm2/views/rest.h"

namespace MM {
namespace MM2 {
namespace Views {

bool Temple::visit(ScriptServices &services, bool guild) {
	static const byte templeData[] = {
		1,0,5,0,2,0,3,0,2,0,48,49,53,128,90,94,95,128,62,66,71,128,73,78,85,128,56,59,61,128,
		10,10,129,0,148,165,170,0,68,65,69,0,130,131,138,0,57,67,66,0,0,2,6,9,41,42,44,45,
		21,22,26,28,31,33,35,37,13,14,17,20,10,129,37,65,165,165,170,170,70,130,131,131,
		133,133,133,153,68,66,129,69,7,14,20,26,31,36,40,44,0,0,1,2,4,8,16,32,64,128
	};
	byte *state = services.engine.playResidentState().data();
	if (state[0x392] >= 5 || !Data::loadStringBank(state, services.engine.playResidentState().size(), 4)) return false;
	Common::copy(templeData, templeData + sizeof(templeData), state + 0x46a8);
	static const uint16 targets[] = {0x5956,0x58fa,0x58ca,0x58d2,0x5918,0x591e};
	static const byte counts[] = {15,15,4,7,3,28};
	uint16 cursor = 0;
	for (uint group = 0; group < ARRAYSIZE(targets); ++group) {
		for (uint i = 0; i < counts[group]; ++i) {
			if (cursor >= 0x960) return false;
			WRITE_LE_UINT16(state + targets[group] + i * 2, 0xa06e + cursor);
			while (cursor < 0x960 && state[0xa06e + cursor++]) {}
		}
	}
	WRITE_LE_UINT16(state + 0x52f2, cursor);
	_guild = guild;
	_selected = 0;
	_blessing = _refreshName = _membership = false;
	_phase = kGreeting;
	beginDialog();
	if (_guild) {
		static const byte townMask[] = {2,4,8,16,32};
		const int16 count = int16(READ_LE_UINT16(state + 0x426));
		if (count < 0 || count > 8 || state[0x392] >= ARRAYSIZE(townMask)) return false;
		for (int i = 0; i < count && !_membership; ++i) {
			const uint16 slot = READ_LE_UINT16(state + 0x416 + i * 2);
			if (slot >= 48) return false;
			_membership = (state[0x7e20 + slot * 0x82 + 0x79] & townMask[state[0x392]]) != 0;
		}
	}
	for (uint i = 0; i < 3; ++i) {
		const uint16 address = READ_LE_UINT16(state + 0x58d8 + i * 2);
		state[address] = (_guild ? 'A' : 'D') + i;
		state[uint16(address + 9)] = _guild ? 'S' : 'C';
	}
	WRITE_LE_UINT16(state + 0x58c8, 0xffff);
	state[0x50ff] = 0xfd;
	state[0x430] |= 6;
	if (!_guild)
		WRITE_LE_UINT16(state + 0x58e0, 0);
	services.clearTrainingRegion(0);
	const uint16 greeting = _guild ? 0x5956 : 0x58fa;
	for (uint i = 0; i < 3; ++i) {
		services.setTrainingCursor(1, 19 + i);
		services.writeTrainingString(READ_LE_UINT16(state + greeting + state[0x392] * 6 + i * 2));
	}
	g_engine->updateScreen();
	state[0x42f] = 0;
	waitMonster();
	return tick();
}

bool Temple::showMessage(uint index) {
	ScriptServices &services = scripts();
	byte *state = g_engine->playResidentState().data();
	services.clearTrainingRegion(7);
	for (uint line = 0; line < 4; ++line) {
		services.setTrainingCursor(16, 18 + line);
		services.writeTrainingString(READ_LE_UINT16(state + 0x591e + (index + line) * 2));
	}
	g_engine->updateScreen();
	_phase = kResult;
	return waitMonster();
}

bool Temple::payGold(byte *member, uint32 price) {
	ScriptServices &services = scripts();
	const uint32 gold = READ_LE_UINT32(member + 0x66);
	if (gold < price) return false;
	WRITE_LE_UINT32(member + 0x66, gold - price);
	services.clearTrainingCells(7, 0x13, 0x10, 0x13);
	services.setTrainingCursor(7, 0x13);
	services.writeTrainingGold(READ_LE_UINT32(member + 0x66));
	return true;
}

bool Temple::drawMember() {
	ScriptServices &services = scripts();
	byte *state = g_engine->playResidentState().data();
	static const byte bases[] = {0,7,14,20,26,31,36,40,44};
	const uint16 slot = READ_LE_UINT16(state + 0x416 + _selected * 2);
	if (slot >= 48) return false;
	byte *member = state + 0x7e20 + slot * 0x82;
	if (slot >= 24) {
		WRITE_LE_UINT16(state + 0x58c8, _selected);
		services.clearTrainingRegion(2);
		const bool changed = member[0x26] || member[0x6a] != member[0x0d] || READ_LE_UINT16(member + 0x5e) < READ_LE_UINT16(member + 0x60);
		member[0x26] = 0;
		member[0x6a] = member[0x0d];
		if (READ_LE_UINT16(member + 0x5e) < READ_LE_UINT16(member + 0x60)) {
			WRITE_LE_UINT16(member + 0x5e, READ_LE_UINT16(member + 0x60));
			WRITE_LE_UINT16(member + 0x74, READ_LE_UINT16(member + 0x60));
		}
		services.setTrainingCursor(13, 18); services.writeTrainingCharacter('1' + _selected); services.writeTrainingCharacter(')');
		services.writeTrainingCharacter(' '); services.writeTrainingString(uint16(0x7e20 + slot * 0x82));
		services.engine.drawText(5, 19, changed ? "has been healed.  Select another" : "  is healthy.  Select another", services.textColor, false);
		services.engine.drawText(17, 20, "character.", services.textColor, false);
		g_engine->updateScreen();
		return waitMonster();
	}
	const int16 previous = int16(READ_LE_UINT16(state + 0x58c8));
	if (int16(_selected) != previous &&
			(previous == -1 || int16(READ_LE_UINT16(state + uint16(0x416 + previous * 2))) > 0x17)) {
		services.clearTrainingRegion(2);
		services.engine.drawText(2, 17, "  Temple  ", 0, services.textColor, false);
		for (uint i = 0; i < 4; ++i) { services.setTrainingCursor(2, 19 + i); services.writeTrainingString(READ_LE_UINT16(state + 0x58ca + i * 2)); }
	}
	services.clearTrainingRegion(7);
	for (uint i = 0; i < 6; ++i) { services.setTrainingCursor(19, 17 + i); services.writeTrainingString(READ_LE_UINT16(state + 0x58d2 + i * 2)); }
	WRITE_LE_UINT16(state + 0x58c8, _selected);
	services.setTrainingCursor(2, 18); services.writeTrainingCharacter('1' + _selected); services.writeTrainingCharacter(')');
	services.writeTrainingString(uint16(0x7e20 + slot * 0x82));
	payGold(member, 0);
	const uint16 factor = READ_LE_UINT16(state + 0x46a8 + state[0x392] * 2);
	const uint32 level = member[0x71] ? member[0x71] : 1;
	uint32 price[6];
	price[0] = (member[0x26] == 0xff ? 1000 : member[0x26] >= 0x80 ? 100 :
		(member[0x26] || READ_LE_UINT16(member + 0x60) != READ_LE_UINT16(member + 0x5e)) ? 10 : 0) * level * factor;
	price[1] = member[0x0d] == member[0x6a] ? 0 : 100 * level * factor;
	price[2] = uint16(factor * 100);
	for (uint i = 0; i < 3; ++i) {
		const uint index = state[0x392] * 4 + i;
		_offered[i] = byte(state[0x46b2 + index] - 48);
		uint spellLevel = 0;
		while (spellLevel < 8 && _offered[i] >= bases[spellLevel + 1]) ++spellLevel;
		services.engine.drawText(31, 20 + i, Common::String::format("%u-%u", spellLevel + 1, _offered[i] - bases[spellLevel] + 1), services.textColor, false);
		const byte code = state[0x46c6 + index];
		price[3 + i] = 0;
		if ((member[0x0f] == 1 || member[0x0f] == 3) && spellLevel + 1 <= member[0x23] && _offered[i] < 48 &&
				!(member[0x51 + _offered[i] / 8] & (1 << (_offered[i] % 8)))) {
			uint32 value = code & 0x1f;
			if (code & 0x20) value *= 10;
			if (code & 0x40) value *= 100;
			if (code & 0x80) value *= 1000;
			price[3 + i] = value;
		}
	}
	for (uint i = 0; i < 6; ++i) {
		WRITE_LE_UINT32(state + 0x58e2 + i * 4, price[i]);
		const Common::String amount = !price[i] ? "---" : price[i] < 1000 ? Common::String::format("%u", price[i]) : Common::String::format("%uK", price[i] / 1000);
		services.engine.drawText(35, 17 + i, amount, services.textColor, false);
	}
	g_engine->updateScreen();
	return waitMonster();
}

bool Temple::drawGuild(bool redraw) {
	ScriptServices &services = scripts();
	byte *state = g_engine->playResidentState().data();
	static const byte bases[] = {0,7,14,20,26,31,36,40,44};
	const uint16 slot = READ_LE_UINT16(state + 0x416 + _selected * 2);
	if (slot >= 48) return false;
	byte *member = state + 0x7e20 + slot * 0x82;
	if (redraw) {
		uint32 prices[4] = {};
		services.clearTrainingRegion(7);
		if (!_membership) {
			for (uint line = 0; line < 3; ++line) {
				services.setTrainingCursor(17, 18 + line);
				services.writeTrainingString(READ_LE_UINT16(state + 0x5918 + line * 2));
			}
		} else {
			for (uint i = 0; i < 4; ++i) {
				services.setTrainingCursor(20, 18 + i);
				services.writeTrainingString(READ_LE_UINT16(state + 0x58d2 + (i + 3) * 2));
				const uint table = state[0x392] * 4 + i;
				_offered[i] = state[0x46da + table];
				uint level = 0;
				while (level < 8 && _offered[i] >= bases[level + 1]) ++level;
				services.engine.drawText(31, 18 + i, Common::String::format("%u-%u", level + 1, _offered[i] - bases[level] + 1), services.textColor, false);
				const byte code = state[0x46ee + table];
				prices[i] = 0;
				if ((member[0x0f] == 2 || member[0x0f] == 4) && level + 1 <= member[0x23] && _offered[i] < 48 &&
						!(member[0x51 + _offered[i] / 8] & (1 << (_offered[i] % 8)))) {
					prices[i] = code & 0x1f;
					if (code & 0x20) prices[i] *= 10;
					if (code & 0x40) prices[i] *= 100;
					if (code & 0x80) prices[i] *= 1000;
				}
				WRITE_LE_UINT32(state + 0x58e2 + i * 4, prices[i]);
				const Common::String amount = !prices[i] ? "---" : prices[i] < 1000 ?
					Common::String::format("%u", prices[i]) : Common::String::format("%uK", prices[i] / 1000);
				services.engine.drawText(35, 18 + i, amount, services.textColor, false);
			}
		}
	}
	if (_selected != READ_LE_UINT16(state + 0x58c8)) {
		WRITE_LE_UINT16(state + 0x58c8, _selected);
		services.setTrainingCursor(2, 18); services.writeTrainingCharacter('1' + _selected); services.writeTrainingCharacter(')');
		services.writeTrainingString(uint16(0x7e20 + slot * 0x82));
		services.engine.clearMenu2Cells(7, 19, 16, 19);
		services.setTrainingCursor(7, 19); services.writeTrainingGold(READ_LE_UINT32(member + 0x66));
	}
	g_engine->updateScreen();
	return waitMonster();
}

bool Temple::leave() {
	ScriptServices &services = scripts();
	byte *state = g_engine->playResidentState().data();
	if (_phase != kGreeting)
		services.drawPlayStatusSeparator();
	if (!Views::handleDirtyRegions(state, services.engine.playResidentState().size(), services)) return false;
	if (!_guild && int16(READ_LE_UINT16(state + 0x58e0)) != 0) {
		services.selectDisplayPage(0); state[0x3ce] = 0;
		services.drawOutdoor();
	}
	return endDialog();
}

bool Temple::handleInput(uint16 key) {
	ScriptServices &services = scripts();
	byte *state = g_engine->playResidentState().data();
	const int16 count = int16(READ_LE_UINT16(state + 0x426));
	if (_phase == kResult) {
		if (_blessing) {
			state[0x3d5] = 200; state[0x3d6] = state[0x3d7] = 60;
			state[0x3d8] = state[0x3d9] = state[0x3da] = 1; state[0x3db] = 0;
			state[0x3dc] = state[0x3dd] = state[0x3de] = state[0x3df] = 1;
			state[0x3e0] = state[0x3e1] = 200;
			WRITE_LE_UINT16(state + 0x58e0, READ_LE_UINT16(state + 0x58e0) + 1);
			_blessing = false;
		}
		if (_refreshName) {
			WRITE_LE_UINT16(state + 0x58c8, 0xffff);
			_refreshName = false;
		}
		_phase = kMember;
		return _guild ? drawGuild(true) : drawMember();
	}
	if (state[uint16(0x482b + key)] & 2)
		key -= 0x20;
	if (_phase == kGreeting) {
		if (key != 'Y' && key != 'N')
			return waitMonster();
		if (key == 'N')
			return leave();
		state[0x42f] = 1;
		state[0x430] |= 1;
		if (count < 0 || count > 8 || (!_guild && !count)) return false;
		while (_selected < uint(count) && int16(READ_LE_UINT16(state + 0x416 + _selected * 2)) >= 24) ++_selected;
		services.drawServiceJunctions();
		services.drawTrainingEscape();
		_phase = kMember;
		if (_selected >= uint(count))
			return !_guild && leave();
		if (!_guild)
			return drawMember();
		services.clearTrainingRegion(2);
		services.engine.drawText(2, 17, " Mage Guild ", 0, services.textColor, false);
		for (uint line = 0; line < 3; ++line) {
			services.setTrainingCursor(2, 19 + line);
			services.writeTrainingString(READ_LE_UINT16(state + 0x58ca + line * 2));
		}
		if (_membership) services.engine.drawText(2, 22, "Learn (A-D)", services.textColor, false);
		return drawGuild(true);
	}
	if (key == 0x1b)
		return leave();
	const uint16 slot = READ_LE_UINT16(state + 0x416 + _selected * 2);
	if (slot >= 48) return false;
	byte *member = state + 0x7e20 + slot * 0x82;
	if (key >= '1' && key < '1' + count) {
		const uint next = key - '1';
		if (_guild && (next == _selected || int16(READ_LE_UINT16(state + 0x416 + next * 2)) >= 24))
			return drawGuild(false);
		if (!_guild && slot < 24 && next == _selected)
			return waitMonster();
		_selected = next;
		return _guild ? drawGuild(true) : drawMember();
	}
	if (!_guild && slot >= 24)
		return waitMonster();
	if (key == 'G') {
		if (!services.gatherTrainingGold(_selected))
			return false;
		if (!_guild)
			payGold(member, 0);
		else {
			services.engine.clearMenu2Cells(7, 19, 16, 19);
			services.setTrainingCursor(7, 19);
			services.writeTrainingGold(READ_LE_UINT32(member + 0x66));
		}
		g_engine->updateScreen();
		return waitMonster();
	}
	if (_guild) {
		if (key < 'A' || key > 'D' || !_membership)
			return drawGuild(false);
		const uint index = key - 'A';
		const uint32 price = READ_LE_UINT32(state + 0x58e2 + index * 4);
		uint message = 4;
		if (!price) message = 24;
		else if (member[0x26]) message = 8;
		else if (READ_LE_UINT32(member + 0x66) < price) message = 12;
		else {
			WRITE_LE_UINT32(member + 0x66, READ_LE_UINT32(member + 0x66) - price);
			services.engine.clearMenu2Cells(7, 19, 16, 19);
			services.setTrainingCursor(7, 19); services.writeTrainingGold(READ_LE_UINT32(member + 0x66));
			member[0x51 + _offered[index] / 8] |= 1 << (_offered[index] % 8);
		}
		_refreshName = key != 'D';
		return showMessage(message);
	}
	if (key < 'A' || key > 'F')
		return waitMonster();
	const uint index = key - 'A';
	const uint32 price = READ_LE_UINT32(state + 0x58e2 + index * 4);
	if (index < 3 && !price) return waitMonster();
	uint message = 4;
	_blessing = false;
	if (index >= 3 && !price) message = 24;
	else if (index >= 3 && member[0x26]) message = 8;
	else if (!payGold(member, price)) message = 12;
	else if (index == 0) {
		const uint16 hp = READ_LE_UINT16(member + 0x60);
		if (READ_LE_UINT16(member + 0x5e) < hp) { WRITE_LE_UINT16(member + 0x5e, hp); WRITE_LE_UINT16(member + 0x74, hp); }
		member[0x26] = 0; message = 16;
	} else if (index == 1) { member[0x6a] = member[0x0d]; message = 20; }
	else if (index == 2) {
		state[0x3e2] |= state[0x470c + state[0x392]];
		ResidentRandom rng(READ_LE_UINT16(state + 0x4a14)); uint16 roll;
		if (!rng.range(1, 100, roll)) return false;
		WRITE_LE_UINT16(state + 0x4a14, rng.seed());
		if (state[0x3e2] == 0x1f) { state[0x434] = 0xfe; state[0x6950] = 0xd4; state[0x3e2] = 0; }
		if (int16(roll) > 90) { message = 0; _blessing = true; }
	} else member[0x51 + _offered[index - 3] / 8] |= 1 << (_offered[index - 3] % 8);
	return showMessage(message);
}

} // namespace Views
} // namespace MM2
} // namespace MM
