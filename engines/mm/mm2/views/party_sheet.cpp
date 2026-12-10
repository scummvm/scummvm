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
#include "mm/mm2/views/play.h"
#include "common/endian.h"
#include "common/util.h"
#include "mm/mm2/data/characters.h"
#include "mm/mm2/game/spell_casting.h"
#include "mm/mm2/game/party_spells.h"
#include "mm/mm2/gfx/text.h"
#include "mm/mm2/gfx/windows.h"
#include "mm/mm2/maps/navigation.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/views/menu/character_sheet.h"
#include "mm/mm2/utils/random.h"
#include "mm/mm2/views/party_sheet.h"
#include "mm/mm2/views/play/map_view.h"
#include "mm/mm2/views/play/panels.h"
#include "mm/mm2/views/play/runtime_services.h"
#include "mm/mm2/views/play/script_services.h"

namespace MM {
namespace MM2 {
namespace Views {

bool PartySheet::open(uint16 key) {
	_cursed = false;
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *state = residentState.data();
	_count = READ_LE_UINT16(&residentState[0x426]);
	if (!_count || _count > 8) return false;
	beginDialog();
	engine.copyDisplayPage(0, 1);
	_savedRoster = engine.roster()._data;
	_savedMap = state[0x392]; _savedX = state[0x393]; _savedY = state[0x394];
	state[0x39b] = 0;
	engine.setActiveDisplayPage(0);
	engine.roster()._data.resize(0x1860);
	return selectMember(key);
}

bool PartySheet::selectMember(uint16 key) {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *state = residentState.data();
	if (key == 0x1b) return leave();
	if (key == 'Q') {
		engine.panels().drawQuickReference();
		g_engine->updateScreen();
	}
	if (key < '1' || key >= '1' + _count) {
		_phase = kQuick;
		return waitKey();
	}
	_partyIndex = key - '1';
	_slot = READ_LE_UINT16(state + 0x416 + _partyIndex * 2);
	if (_slot >= 48) return false;
	state[0x395] = 0;
	state[0x397] = 1;
	return showMember();
}

bool PartySheet::leave() {
	MM2Engine &engine = *g_engine;
	RuntimeServices &services = *engine.play()._playServices;
	ScriptServices &scriptServices = scripts();
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *state = residentState.data();
	if (_savedMap != state[0x392]) {
		engine.copyDisplayPage(1, 0);
		const byte newMap = state[0x392], x = state[0x393], y = state[0x394]; state[0x392] = 0xff;
		if (!Maps::transitionPlayMap(newMap, x, y, state, residentState.size(), scriptServices)) return false;
		engine.copyDisplayPage(0, 1);
		WRITE_LE_UINT16(state + 0x6050, 1); state[0x509] = 0;
	} else if (_savedX != state[0x393] || _savedY != state[0x394]) {
		if (state[0x393] == 0xff) { state[0x393] = state[0x5994] & 15; state[0x394] = state[0x5994] >> 4; }
		services.refreshMapBoundary(); state[0x39b] = 1;
		WRITE_LE_UINT16(state + 0x6050, 1); state[0x509] = 0;
	}
	engine.setActiveDisplayPage(1);
	if (state[0x3ce] != 2) {
		const uint16 timer = state[0x39d] == 1 ? 0x3e0 : 0x3e1;
		if (state[timer] || state[0x3da] || state[0x3d8] || state[0x3d9] || state[0x3d5] || state[0x3d6] || state[0x3d7]) {
			state[0x3ce] = 0; engine.mapView().drawOutdoorPanel();
		}
		if (state[0x39b] && state[0x59c8] >= 0x80) state[0x42e] = 1;
	}
	engine.copyDisplayPage(1, 0); g_engine->updateScreen();
	engine.roster()._data.swap(_savedRoster);
	_savedRoster.clear();
	return endDialog();
}

bool PartySheet::showMember() {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *state = residentState.data();
	byte *member = state + 0x7e20 + _slot * 0x82;
	if (state[0x397]) {
		Common::copy(member, member + 0x82, engine.roster()._data.begin() + _slot * 0x82);
		engine.characterSheet().drawDetail('1' + _partyIndex, _slot); state[0x397] = 0;
	}
	Gfx::Windows &w = engine.windows();
	w.setTextColor(state[0x346]);
	if (state[0x3ce] == 2) {
		w.setTextCursor(10, 21);
		w.writeWrappedString("'V' View spell book");
	} else {
		w.setTextCursor(1, 20);
		w.writeWrappedString("'Q' Quick Ref  'C' Cast    'D' Drop   ");
		w.setTextCursor(1, 21);
		w.writeWrappedString("'E' Equip      'G' Gather  'R' Remove ");
		w.setTextCursor(1, 22);
		w.writeWrappedString("'S' Share      'T' Trade   'U' Use    ");
	}
	g_engine->updateScreen();
	_phase = kMember;
	return waitKey();
}

bool PartySheet::updateArmor() {
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *state = residentState.data();
	for (uint i = 0; i < _count; ++i) {
		const uint16 slot = READ_LE_UINT16(state + 0x416 + i * 2);
		if (slot >= 48) return false;
		byte *character = state + 0x7e20 + slot * 0x82;
		byte modifier = 0xfd; uint16 index = 0;
		do { if (state[uint16(0x4d84 + index)] >= character[0x13]) break; ++index; ++modifier; } while (index);
		if (!index && state[0x4d84] < character[0x13]) return false;
		if (modifier >= 0xf0) modifier = 0;
		character[0x24] = byte(MIN<uint>(uint(character[0x1f]) + modifier, 255));
	}
	return true;
}

bool PartySheet::equipmentEffect(byte *character, uint slot, bool add) {
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *state = residentState.data();
	const byte id = character[0x28 + slot], attributes = character[0x34 + slot];
	const uint16 item = uint16(0x6960 + id * 0x14);
	const byte amount = state[item + 0x10];
	auto adjust = [&](byte &value, byte delta) {
		if (add) value = byte(MIN<uint>(uint(value) + delta, 255));
		else value = value < delta ? 0 : byte(value - delta);
	};
	if (id >= 1 && id <= 0x5b) { character[0x4c] = add ? amount : 0; character[0x4d] = add ? attributes & 0x3f : 0; }
	if (id >= 0x5c && id <= 0x72) { character[0x4e] = add ? amount : 0; character[0x4f] = add ? attributes & 0x3f : 0; }
	if (id >= 0x73 && id <= 0x9f) { adjust(character[0x1f], attributes & 0x3f); adjust(character[0x1f], amount); }
	const byte bonus = state[item + 0x0e], kind = bonus >> 4;
	if (bonus & 15) {
		const byte delta = byte((attributes & 0x3f) + (bonus & 15));
		adjust(character[0x10 + kind], delta);
		if (kind < 6) adjust(character[0x6b + kind], delta);
	}
	return updateArmor();
}

bool PartySheet::message(const char *label, bool decorated) {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *state = residentState.data();
	engine.clearMenu2Cells(1, 20, 38, 22);
	const Common::String text = decorated ? Common::String("* ") + label + " *" : Common::String(label);
	engine.drawText((40 - text.size()) >> 1, 20, text, state[0x346], false);
	g_engine->updateScreen();
	_phase = kMessage;
	return waitKeyboard(50);
}

bool PartySheet::chooseAction(uint16 key) {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *state = residentState.data();
	byte *member = state + 0x7e20 + _slot * 0x82;
	if (key != 0x1b && (key < '1' || key > (state[0x3ce] == 2 ? 'v' : 'z'))) return waitKey();
	if (state[uint16(0x482b + key)] & 2) key -= 0x20;
	if (key == 0x1b || key == 'Q' || (key >= '1' && key < '1' + _count))
		return selectMember(key);
	if (state[0x3ce] == 2 && key == 'V') {
		engine.clearMenu2Cells(10, 21, 29, 21);
		engine.characterSheet().openSpellBook(member);
		_phase = kBook;
		return waitKey();
	}
	const byte condition = member[0x26];
	if (state[0x3ce] == 2 || (condition < 0x80 && (condition & 1) && key != 'C')) return showMember();
	_command = key;
	switch (key) {
	case 'T':
		engine.clearMenu2Cells(1, 20, 38, 22);
		return showTrade();
	case 'E':
	case 'R':
	case 'U':
		if (!g_engine->resources().loadItemRecords(state, residentState.size())) return false;
		engine.clearMenu2Cells(1, 20, 38, 22);
		if (key == 'U') engine.drawText(9, 20, "Use Which (A-F)/(1-6)?", state[0x346], false);
		else engine.drawText(11, 20, key == 'E' ? "Equip Which (A-F)?" : "Remove Which (1-6)?", state[0x346], false);
		break;
	case 'D':
		engine.clearMenu2Cells(1, 20, 38, 22);
		engine.drawText(12, 20, "Drop Which (A-F)?", state[0x346], false);
		break;
	case 'S':
	case 'G':
		engine.clearMenu2Cells(1, 20, 38, 22);
		engine.drawText(8, 20, key == 'S' ? " Share:  1) Gold  3) Food" : "Gather:  1) Gold", state[0x346], false);
		engine.drawText(17, 21, "2) Gems", state[0x346], false);
		g_engine->updateScreen();
		_phase = kPool;
		return waitKey();
	case 'C':
		if (!member[0x23] || condition >= 0x80 || (condition & 0x70)) return showMember();
		return beginCast(0xffff);
	default:
		return showMember();
	}
	g_engine->updateScreen();
	_phase = kItem;
	return waitKey();
}

bool PartySheet::changeItem(uint16 key) {
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *state = residentState.data();
	byte *member = state + 0x7e20 + _slot * 0x82;
	if (state[uint16(0x482b + key)] & 2) key -= 0x20;
	const bool backpack = key >= 'A' && key <= 'F' && member[0x3a + key - 'A'];
	const bool worn = key >= '1' && key <= '6' && member[0x28 + key - '1'];
	if (key != 0x1b && !((_command != 'R' && backpack) || ((_command == 'R' || _command == 'U') && worn)))
		return waitKey();
	state[0x397] = 1;
	if (key == 0x1b) return showMember();
	if (_command == 'D') return Data::removeBackpackSlot(member, 0x82, key - 'A') && showMember();
	if (_command == 'U') return useItem(key);
	const bool equip = _command == 'E';
	const uint source = key - (equip ? 'A' : '1');
	uint destination = 0;
	while (destination < 6 && member[(equip ? 0x28 : 0x3a) + destination]) ++destination;
	if (destination == 6) return message("Full", true);
	else if (!equip) {
		if (!equipmentEffect(member, source, false)) return false;
		member[0x3a + destination] = member[0x28 + source];
		member[0x46 + destination] = member[0x34 + source];
		member[0x40 + destination] = member[0x2e + source];
		for (uint i = source; i < 5; ++i) {
			member[0x28 + i] = member[0x29 + i]; member[0x2e + i] = member[0x2f + i]; member[0x34 + i] = member[0x35 + i];
		}
		member[0x2d] = member[0x33] = member[0x39] = 0;
	} else {
		const byte id = member[0x3a + source], attributes = member[0x46 + source];
		const uint16 item = uint16(0x6960 + id * 0x14);
		const char *message = nullptr;
		static const byte masks[] = {128,64,32,16,8,4,2,1};
		static const byte alignments[] = {0,2,0,1};
		if (attributes == 0xff) { member[0x26] |= 1; message = "CURSED"; }
		else {
			if (member[0x0f] >= ARRAYSIZE(masks)) return false;
			if (state[item + 0x0d] & masks[member[0x0f]]) message = "Wrong class";
			if ((attributes >> 6) && alignments[attributes >> 6] != member[0x6a]) message = "Wrong alignment";
			if (state[item + 0x0e] == 0xf0) message = "Not equippable";
			if (!message) {
				bool melee = false, twoHanded = false, missile = false, shield = false, armor = false, helm = false;
				for (uint i = 0; i < 6; ++i) {
					const byte equipped = member[0x28 + i];
					melee |= equipped >= 1 && equipped <= 0x5b; twoHanded |= equipped >= 0x42 && equipped <= 0x5b;
					missile |= equipped >= 0x5c && equipped <= 0x72; shield |= equipped >= 0x73 && equipped <= 0x7e;
					armor |= equipped >= 0x7f && equipped <= 0x9a; helm |= equipped >= 0x9b && equipped <= 0x9f;
				}
				if (id >= 1 && id <= 0x5b && melee) message = "Already have weapon";
				else if (id >= 0x42 && id <= 0x5b && shield) message = "Not with shield";
				else if (id >= 0x5c && id <= 0x72 && missile) message = "Already have missile weapon";
				else if (id >= 0x73 && id <= 0x7e && shield) message = "Already have shield";
				else if (id >= 0x73 && id <= 0x7e && twoHanded) message = "Not with 2 handed weapon";
				else if (id >= 0x7f && id <= 0x9a && armor) message = "Already wearing armor";
				else if (id >= 0x9b && id <= 0x9f && helm) message = "Already wearing helm";
			}
		}
		if (message) {
			_cursed = attributes == 0xff;
			return this->message(message, true);
		}
	member[0x28 + destination] = id; member[0x2e + destination] = member[0x40 + source]; member[0x34 + destination] = attributes;
	if (!equipmentEffect(member, destination, true) || !Data::removeBackpackSlot(member, 0x82, source) || !updateArmor()) return false;
	}
	return showMember();
}

bool PartySheet::useItem(uint16 key) {
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *state = residentState.data();
	byte *member = state + 0x7e20 + _slot * 0x82;
	const bool backpack = key >= 'A';
	const uint itemSlot = key - (backpack ? 'A' : '1');
	const byte itemId = member[(backpack ? 0x3a : 0x28) + itemSlot];
	const byte effect = state[uint16(0x696f + itemId * 0x14)];
	byte &charges = member[(backpack ? 0x40 : 0x2e) + itemSlot];
	if (!effect) return message("No special power", true);
	if (!charges) return message("No charges", true);
	if (backpack) {
		--charges;
		if (!charges) { member[0x3a + itemSlot] = 0xff; member[0x46 + itemSlot] = 0; }
	}
	if (effect > 0x7f) return beginCast(byte((effect & 0x7f) - 1));
	static const byte targetOffsets[] = {0x75,0x6b,0x6e,0x6f,0x6a,0x71,0x72,0x58};
	const byte instance = member[(backpack ? 0x46 : 0x34) + itemSlot];
	const byte amount = byte(instance + (effect & 15));
	byte &target = member[targetOffsets[(effect >> 4) & 7]];
	target = byte(MIN<uint>(uint(target) + amount, 255));
	return message(" Done ", true);
}

bool PartySheet::pool(uint16 key) {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *state = residentState.data();
	byte *member = state + 0x7e20 + _slot * 0x82;
	const bool sharing = _command == 'S';
	if (key == 0x1b) return showMember();
	if (key < '1' || key > (sharing ? '3' : '2') || (key == '1' && _slot >= 24))
		return waitKey();
	byte *members[8];
	int16 slots[8];
	for (uint i = 0; i < _count; ++i) {
		slots[i] = int16(READ_LE_UINT16(state + 0x416 + i * 2));
		if (slots[i] < 0 || slots[i] >= 48) return false;
		members[i] = state + 0x7e20 + slots[i] * 0x82;
	}
	if (key == '1') {
		uint32 total = 0; uint eligible = 0;
		for (uint i = 0; i < _count; ++i) if (slots[i] < 24) { total += READ_LE_UINT32(members[i] + 0x66); ++eligible; }
		if (sharing) {
			if (eligible > 1) {
				const uint32 share = total / eligible, remainder = total - share * eligible;
				for (uint i = 0; i < _count; ++i) if (slots[i] < 24) WRITE_LE_UINT32(members[i] + 0x66, share);
				WRITE_LE_UINT32(member + 0x66, READ_LE_UINT32(member + 0x66) + remainder);
			}
		} else {
			for (uint i = 0; i < _count; ++i) if (slots[i] < 24) WRITE_LE_UINT32(members[i] + 0x66, 0);
			WRITE_LE_UINT32(member + 0x66, total);
		}
	} else if (key == '2') {
		uint32 total = 0;
		for (uint i = 0; i < _count; ++i) total += READ_LE_UINT16(members[i] + 0x5c);
		if (sharing) {
			const uint16 share = uint16(total / _count); uint16 remaining = uint16(total);
			for (uint i = 0; i < _count; ++i) { WRITE_LE_UINT16(members[i] + 0x5c, share); remaining -= share; }
			WRITE_LE_UINT16(member + 0x5c, READ_LE_UINT16(member + 0x5c) + remaining);
		} else {
			for (uint i = 0; i < _count; ++i) WRITE_LE_UINT16(members[i] + 0x5c, 0);
			WRITE_LE_UINT16(member + 0x5c, uint16(total));
		}
	} else {
		uint16 remaining = 0;
		for (uint i = 0; i < _count; ++i) remaining += members[i][0x25];
		const byte share = byte(remaining / _count);
		for (uint i = 0; i < _count; ++i) { members[i][0x25] = share; remaining -= share; }
		member[0x25] += byte(remaining);
	}
	const byte row = key == '1' ? 6 : key == '2' ? 7 : 8;
	if (sharing) engine.clearMenu2Cells(29, row, 38, row);
	const uint32 value = key == '1' ? READ_LE_UINT32(member + 0x66) : key == '2' ? READ_LE_UINT16(member + 0x5c) : member[0x25];
	engine.drawText(29, row, Gfx::formatNativeDecimal(value), state[0x346], false);
	g_engine->updateScreen();
	return showMember();
}

bool PartySheet::showTrade() {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *state = residentState.data();
	engine.drawText(8, 20, " Trade:  1) Gold  3) Food", state[0x346], false);
	engine.drawText(17, 21, "2) Gems  4) Item", state[0x346], false);
	g_engine->updateScreen();
	_phase = kTradeType;
	return waitKey();
}

bool PartySheet::trade(uint16 key) {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *state = residentState.data();
	byte *target = state + 0x7e20 + _tradeSlot * 0x82;
	byte *member = state + 0x7e20 + _slot * 0x82;
	switch (_phase) {
	case kTradeType:
		if (key == 0x1b) { state[0x397] = 1; return showMember(); }
		if (key < '1' || key > '4' || (key == '1' && _slot >= 24)) return waitKey();
		_tradeType = key;
		engine.clearMenu2Cells(1, 20, 38, 21);
		engine.drawText(15, 20, Common::String::format("With (1-%u)?", _count), state[0x346], false);
		g_engine->updateScreen();
		_phase = kTradeMember;
		return waitKey();
	case kTradeMember:
		if (key != 0x1b && (key < '1' || key >= '1' + _count)) return waitKey();
		engine.clearMenu2Cells(15, 20, 25, 20);
		if (key == 0x1b) return showTrade();
		_tradeSlot = READ_LE_UINT16(state + 0x416 + (key - '1') * 2);
		if (_tradeSlot >= 48) return false;
		if (_tradeType == '4') {
			engine.drawText(15, 20, "Which (A-F)?", state[0x346], false);
			g_engine->updateScreen();
			_phase = kTradeItem;
			return waitKey();
		}
		engine.drawText(15, 20, "How Much? ", state[0x346], false);
		g_engine->updateScreen();
		_edit = Gfx::TextWindowState{0, 0, 39, 24, 25, 20, true};
		_phase = kTradeAmount;
		return waitNumber(_edit, _tradeType == '3' ? 2 : 4);
	case kTradeItem: {
		if (state[uint16(0x482b + key)] & 2) key -= 0x20;
		if (key == 0x1b) return showTrade();
		if (key < 'A' || key > 'F' || !member[0x3a + key - 'A']) return waitKey();
		state[0x397] = 1;
		uint targetItem = 0; while (targetItem < 6 && target[0x3a + targetItem]) ++targetItem;
		if (targetItem == 6) return message("Full", true);
		else {
			const uint sourceItem = key - 'A';
			target[0x3a + targetItem] = member[0x3a + sourceItem];
			target[0x40 + targetItem] = member[0x40 + sourceItem];
			target[0x46 + targetItem] = member[0x46 + sourceItem];
			member[0x3a + sourceItem] = member[0x40 + sourceItem] = member[0x46 + sourceItem] = 0;
			if (!Data::removeBackpackSlot(member, 0x82, sourceItem)) return false;
		}
		return showMember();
	}
	case kTradeAmount: {
		const uint16 amount = key;
		state[0x397] = 1;
		if (_tradeType == '1') {
			const uint32 gold = READ_LE_UINT32(member + 0x66);
			if (gold < amount) return message("Too much!", false);
			else if (amount) {
				WRITE_LE_UINT32(member + 0x66, gold - amount);
				if (_tradeSlot < 24) WRITE_LE_UINT32(target + 0x66, READ_LE_UINT32(target + 0x66) + amount);
				else return message("Hireling is happier!", false);
			}
		} else if (_tradeType == '2') {
			const uint16 gems = READ_LE_UINT16(member + 0x5c);
			if (gems < amount) return message("Too much!", false);
			else { WRITE_LE_UINT16(member + 0x5c, gems - amount); WRITE_LE_UINT16(target + 0x5c, READ_LE_UINT16(target + 0x5c) + amount); }
		} else {
			const byte portion = byte(amount), sum = byte(target[0x25] + portion);
			if (amount > 40 || member[0x25] < portion || sum < target[0x25] || sum > 40) return message("Too much!", false);
			else { member[0x25] -= portion; target[0x25] += portion; }
		}
		return showMember();
	}
	default: return false;
	}
}

bool PartySheet::handleInput(uint16 key) {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *state = residentState.data();
	byte *member = state + 0x7e20 + _slot * 0x82;
	switch (_phase) {
	case kQuick: return selectMember(key);
	case kMember: return chooseAction(key);
	case kBook:
		if (key != 0x1b) return waitKey();
		engine.characterSheet().closeSpellBook(true);
		return showMember();
	case kItem: return changeItem(key);
	case kPool: return pool(key);
	case kTradeType: case kTradeMember: case kTradeAmount: case kTradeItem: return trade(key);
	case kMessage:
		if (_cursed) {
			_cursed = false;
			engine.clearMenu2Cells(0x1c, 10, 0x26, 10);
			engine.windows().setTextColor(state[0x346]);
			engine.windows().setTextCursor(0x1c, 10);
			engine.panels().writeConditionName(member[0x26]);
		}
		return showMember();
	default: return castInput(key);
	}
}

bool PartySheet::beginCast(uint16 itemSpell) {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *state = residentState.data();
	byte *member = state + 0x7e20 + _slot * 0x82;
	_itemCast = itemSpell != 0xffff;
	_castMap = state[0x392]; _castX = state[0x393]; _castY = state[0x394];
	_accepted = false; _jump = false; _success = false; _blockedAgain = _clearTargetCosts = false;
	if (_itemCast) return prepareCast(itemSpell);
	engine.characterSheet().openSpellTextWindow(member);
	engine.clearMenu2Cells(1, 20, 38, 22);
	engine.drawText(2, 21, "Cast Spell Level: ", state[0x346], false);
	g_engine->updateScreen();
	state[0x428] = 0;
	_phase = kLevel;
	return waitCursor(20, 21);
}

bool PartySheet::prepareCast(uint16 spellId) {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *state = residentState.data();
	byte *member = state + 0x7e20 + _slot * 0x82;
	_spell = spellId;
	bool accepted = true;
	const bool castFromItem = _itemCast;
	if (spellId >= 96 && !castFromItem) return false;
	const byte *attributes = engine._mapData.attributesForMap(state[0x392]);
	if (!attributes || state[0x393] > 15 || state[0x394] > 15) return false;
	const bool ceiling = (attributes[0x20 + state[0x394] * 2 + (state[0x393] > 7)] & (1 << (state[0x393] & 7))) != 0;
	byte spellError = 0;
	if (castFromItem) {
		const byte *metadata = state + 0x7d60 + spellId * 2;
		const byte restriction = metadata[0] >> 6;
		if (restriction == 3) accepted = false;
		else if (restriction == 1 && state[0x3ce] != 2) { accepted = false; spellError = 3; }
		else if (restriction == 2 && state[0x3ce] == 2) { accepted = false; spellError = 2; }
		else if ((metadata[1] & 0x80) && state[0x39d] != 1 && ceiling) { accepted = false; spellError = 4; }
	} else accepted = Game::checkSpellRequirements(state, residentState.size(), member, 0x82,
			state + 0x7d60 + spellId * 2, spellId, ceiling, spellError);
	if (!accepted && spellError) {
		if (spellError >= 7) return false;
		engine.windows().setTextColor(state[0x346]);
		engine.panels().drawSpellCastError(spellError);
		_phase = kCastError;
		return waitKeyboard(50);
	}
	_accepted = accepted;
	if (!accepted) return finishCast();
	_statusSpell = spellId == 0 || spellId == 1 || spellId == 4 || spellId == 5 || spellId == 7 || spellId == 11 || spellId == 13 ||
		spellId == 19 || spellId == 23 || spellId == 29 || spellId == 49 || spellId == 52 || spellId == 59 ||
		spellId == 63 || spellId == 66 || spellId == 67 || spellId == 69 || spellId == 79 || spellId == 83 || spellId == 89;
	_targetSpell = spellId == 51 || spellId == 53 || spellId == 55 || spellId == 64 || spellId == 70 ||
		spellId == 71 || spellId == 78 || spellId == 80 || spellId == 81 || spellId == 87 || spellId == 94;
	_itemSpell = spellId == 34 || spellId == 37 || spellId == 47 || spellId == 95;
	_moveSpell = spellId == 10 || spellId == 12 || spellId == 15 || spellId == 30 ||
		spellId == 38 || spellId == 57 || spellId == 72 || spellId == 91;
	state[0x396] = 1; WRITE_LE_UINT16(state + 0x5dd6, uint16(member - state));
	if (castFromItem) state[0x694e] = 1;
	if (!_statusSpell && !_targetSpell && !_itemSpell && !_moveSpell) return finishCast();
	if (_itemSpell) {
		engine.characterSheet().restoreSpellTextWindow();
		engine.drawText(24, 21, "On which (A-F)?", state[0x346], false);
		g_engine->updateScreen();
		_phase = kSpellItem;
		return waitKey();
	}
	_healing = spellId == 51 ? 8 : 15;
	if (spellId == 53 && !Game::rollSpellHealing(state, residentState.size(), member[0x71], _healing)) return false;
	if (_targetSpell) state[0x428] = 0;
	if (_targetSpell && _count != 1) {
		engine.drawText(24, 21, Common::String::format("On whom (1-%u)?", _count), state[0x346], false);
		g_engine->updateScreen();
		_phase = kSpellMember;
		return waitKey();
	}
	_phase = kConfirm;
	if (state[0x694e]) return confirmSpell(13);
	engine.drawText(22, 21, "'Return' to cast", state[0x346], false);
	g_engine->updateScreen();
	return waitKey();
}

bool PartySheet::confirmSpell(uint16 key) {
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *state = residentState.data();
	const bool choose = _phase == kSpellMember;
	if (key != 0x1b && (choose ? key < '1' || key >= '1' + _count : key != 13)) return waitKey();
	if (!choose && !state[0x694e]) state[0x428] = key == 13;
	if (_targetSpell && key == 0x1b) {
		WRITE_LE_UINT16(state + 0x9e0c, 0); WRITE_LE_UINT16(state + 0x9e46, 0);
	}
	if (key == 0x1b) return paySpellCosts();
	if (!choose && (state[0x59c8] & 2)) {
		if (_targetSpell) {
			_clearTargetCosts = true;
			_blockedAgain = state[0x428] != 0;
		}
		return spellMessage(false);
	}
	if (_targetSpell) {
		_targetMember = choose ? key - '1' : 0;
		state[0x428] = 1;
		if (state[0x59c8] & 2) return spellMessage(false);
	}
	return applySpell();
}

bool PartySheet::spellMessage(bool success) {
	MM2Engine &engine = *g_engine;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *state = residentState.data();
	engine.clearMenu2Cells(1, 20, 38, 22);
	engine.drawText(success ? 17 : 12, 21, success ? "* Done *" : "* Spell Failed *", state[0x346], false);
	_success = success;
	_phase = kSpellResult;
	auto resume = [this]() { g_engine->updateScreen(); return waitKeyboard(50); };
	return success ? resume() : playSound(9, resume);
}

bool PartySheet::paySpellCosts() {
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *state = residentState.data();
	byte *member = state + 0x7e20 + _slot * 0x82;
	if (state[0x428] && !_itemCast) {
		if (!Game::applySpellCosts(state, residentState.size(), member, 0x82)) return false;
		state[0x428] = 0; state[0x396] = 0;
	}
	return finishCast();
}

bool PartySheet::finishCast() {
	MM2Engine &engine = *g_engine;
	RuntimeServices &services = *engine.play()._playServices;
	ScriptServices &scriptServices = scripts();
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *state = residentState.data();
	engine.characterSheet().restoreSpellTextWindow(); g_engine->updateScreen();
	state[0x396] = 0;
	if (_itemCast) state[0x694e] = 0; else state[0x428] = 0;
	if (_accepted && !_itemCast && (_castMap != state[0x392] || _castX != state[0x393] || _castY != state[0x394])) {
		if (_castMap == state[0x392]) {
			if (state[0x393] == 0xff) { state[0x393] = state[0x5994] & 15; state[0x394] = state[0x5994] >> 4; }
			services.refreshMapBoundary(); state[0x39b] = 1;
		} else {
			engine.copyDisplayPage(1, 0);
			const byte newMap = state[0x392], x = state[0x393], y = state[0x394]; state[0x392] = 0xff;
			if (!Maps::transitionPlayMap(newMap, x, y, state, residentState.size(), scriptServices)) return false;
			engine.copyDisplayPage(0, 1);
		}
		WRITE_LE_UINT16(state + 0x6050, 1); state[0x509] = 0;
	}
	return state[0x395] ? leave() : showMember();
}

bool PartySheet::castOnItem(uint16 itemKey) {
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *state = residentState.data();
	byte *member = state + 0x7e20 + _slot * 0x82;
	if (state[uint16(0x482b + itemKey)] & 2) itemKey -= 0x20;
	if (itemKey != 0x1b && (itemKey < 'A' || itemKey > 'F' || !member[0x3a + itemKey - 'A'])) return waitKey();
	if (itemKey == 0x1b) { WRITE_LE_UINT16(state + 0x9e0c, 0); WRITE_LE_UINT16(state + 0x9e46, 0); }
	else state[0x428] = 1;
	if (state[0x59c8] & 2) return spellMessage(false);
	else if (itemKey != 0x1b) {
		const uint item = itemKey - 'A'; bool success = false;
		if (_spell == 34) {
			if (member[0x40 + item]) {
				ResidentRandom rng(READ_LE_UINT16(state + 0x4a14)); uint16 charges;
				if (!rng.range(1, 6, charges)) return false;
				WRITE_LE_UINT16(state + 0x4a14, rng.seed()); member[0x40 + item] += byte(charges); success = true;
			}
		} else if (_spell == 95) {
			if (member[0x40 + item] != 0xff) { member[0x40 + item] = 1; success = true; }
		} else if (_spell == 37) {
			uint destination = 0; while (destination < 6 && member[0x3a + destination]) ++destination;
			if (destination < 6 && member[0x3a + item] < 0xd0) {
				member[0x3a + destination] = member[0x3a + item]; member[0x40 + destination] = member[0x40 + item];
				member[0x46 + destination] = member[0x46 + item]; state[0x397] = 1; success = true;
			}
		} else {
			const byte attribute = member[0x46 + item]; byte bonus = attribute & 0x3f;
			const uint16 cost = bonus * 50; WRITE_LE_UINT16(state + 0x9e0c, cost);
			if (READ_LE_UINT16(member + 0x58) >= cost) { if (bonus < 0x40) ++bonus; member[0x46 + item] = bonus | (attribute & 0xc0); success = true; }
		}
		return spellMessage(success);
	}
	return paySpellCosts();
}

bool PartySheet::applySpell() {
	MM2Engine &engine = *g_engine;
	RuntimeServices &services = *engine.play()._playServices;
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *state = residentState.data();
	byte *member = state + 0x7e20 + _slot * 0x82;
	const uint16 spellId = _spell;
	bool succeeded = false;
	if (_moveSpell && (spellId == 12 || spellId == 15 || spellId == 57 || spellId == 72 || spellId == 91)) {
		if (!(state[0x59a0] & 0x40)) {
			if (spellId == 72) {
				if (state[0x599c]) {
					state[0x393] = state[0x599c] & 15; state[0x394] = state[0x599c] >> 4;
					state[0x392] = state[0x599e]; state[0x39b] = 1; state[0x395] = 1; succeeded = true;
				}
			} else if (spellId == 57) {
				static const int16 days[] = {20,40,60,80,93,94,100,120,130,140,150,181,255};
				static const byte maps[] = {11,14,33,9,37,8,37,6,14,39,8,11,11,0};
				static const byte coordinates[] = {181,97,116,44,85,101,85,212,15,115,236,55,184,84};
				if (int16(READ_LE_UINT16(state + 0x3ca)) == 9) {
					const uint16 day = READ_LE_UINT16(state + 0x3b4); uint destination = 12;
					if (day & 1) { destination = 0; while (destination < 13 && int16(day) >= days[destination]) ++destination; }
					if (int16(day) > 149) { WRITE_LE_UINT16(state + 0x3ca, 8); destination = 11; }
					state[0x392] = maps[destination]; state[0x393] = coordinates[destination] & 15;
					state[0x394] = coordinates[destination] >> 4; state[0x430] = 1; state[0x395] = 1; succeeded = true;
				}
			} else if (spellId == 12) {
				engine.clearMenu2Cells(1, 20, 38, 22);
				engine.drawText(1, 21, "Beacon: 1) Set new 2) Teleport to last", state[0x346], false);
				g_engine->updateScreen();
				_phase = kBeacon;
				return waitKey();
			} else if (spellId == 91) {
				engine.clearMenu2Cells(1, 20, 38, 22); engine.drawText(10, 21, "Town (1-5)?", state[0x346], false);
				g_engine->updateScreen();
				_phase = kTown;
				return waitKey();
			} else {
				engine.clearMenu2Cells(1, 20, 38, 22); engine.drawText(4, 21, "Fly to (A-E)?", state[0x346], false); g_engine->updateScreen();
				_phase = kFlight;
				return waitKey();
			}
		}
	} else if (_moveSpell) {
		_dx = _dy = 0;
		switch (state[0x3cf]) {
		case 'N': _dy = 1; break; case 'S': _dy = -1; break;
		case 'E': _dx = 1; break; case 'W': _dx = -1; break;
		default: services.missing = "uninitialized spell direction"; return false;
		}
		if (spellId == 38) {
			if (!(state[0x59a0] & 0x20)) {
				state[0x393] = byte((state[0x393] + _dx) & 15); state[0x394] = byte((state[0x394] + _dy) & 15);
				state[0x395] = 1; state[0x39b] = 0; succeeded = true;
			}
		} else if (spellId == 10) {
			const uint cell = state[0x393] + state[0x394] * 16;
			if (cell >= 256) return false;
			if (state[0x39d] != 1 && !(state[0x59c6] & state[0x59d6 + cell]) &&
					!(state[0x59c8] & state[0x59c6] & 0x55)) {
				const byte middleX = byte((state[0x393] + _dx) & 15), middleY = byte((state[0x394] + _dy) & 15);
				const uint middle = middleX + middleY * 16;
				if (!(state[0x59c6] & state[0x59d6 + middle]) && !(state[0x5ad6 + middle] & state[0x59c6] & 0x55)) {
					_jumpX = byte((middleX + _dx) & 15); _jumpY = byte((middleY + _dy) & 15);
					state[0x39b] = 1; state[0x395] = 1; succeeded = _jump = true;
				}
			}
		} else if (!(state[0x59a0] & 0x10)) {
			engine.clearMenu2Cells(1, 20, 38, 22); engine.drawText(13, 21, "Squares: (1-9)?", state[0x346], false);
			g_engine->updateScreen();
			_phase = kDistance;
			return waitKey();
		}
	} else if (spellId == 5) {
		engine.characterSheet().restoreSpellTextWindow();
		_phase = kMap;
		waitChild();
		return services.performPlayCommandAction(Game::kPlayShowMap, 0);
	} else if (spellId == 1) {
		engine.characterSheet().restoreSpellTextWindow();
		engine.drawText(1, 20, "Charges:", state[0x346], false);
		static const byte columns[] = {10,17,24,10,17,24};
		for (uint i = 0; i < 6; ++i)
			engine.drawText(columns[i], 20 + i / 3, Common::String::format("%c-%u", 'A' + i, member[0x40 + i]), state[0x346], false);
		g_engine->updateScreen();
		_phase = kCharges;
		return waitKey();
	} else if (_statusSpell) {
		if (!Game::applyCast1Status(state, residentState.size(), member, 0x82, spellId, succeeded)) return false;
	} else {
		const byte targetIndex = _targetMember;
		const uint16 targetSlot = READ_LE_UINT16(state + 0x416 + targetIndex * 2);
		if (targetSlot >= 48) return false;
		byte *target = state + 0x7e20 + targetSlot * 0x82;
		if (spellId == 51 || spellId == 53 || spellId == 55) {
			if (!Game::healSpellTarget(state, residentState.size(), targetIndex, _healing, succeeded)) return false;
		} else if (spellId == 64 || spellId == 70 || spellId == 78 || spellId == 81) {
			if (!Game::cureSpellTarget(state, residentState.size(), targetIndex, spellId, succeeded)) return false;
		} else if (spellId == 87) {
			if (!Game::raiseSpellTarget(state, residentState.size(), targetIndex, succeeded)) return false;
		} else if (spellId == 71) {
			target[0x6a] = target[0x0d]; succeeded = true;
			if (target == member) state[0x397] = 1;
		} else if (spellId == 80) {
			ResidentRandom rng(READ_LE_UINT16(state + 0x4a14)); uint16 years, outcome;
			if (!rng.range(1, 10, years) || !rng.range(1, 100, outcome)) return false;
			WRITE_LE_UINT16(state + 0x4a14, rng.seed());
			if (int16(outcome) < 50 && target[0x21] > 17) { target[0x21] -= byte(years); succeeded = true; }
			else { target[0x21] = byte(target[0x21] + years); if (target[0x21] > 200) target[0x21] = 200; }
		} else {
			if (target[0x26] >= 0x80) {
				member[0x21] = byte(member[0x21] + 1); if (member[0x21] > 200) member[0x21] = 200;
				target[0x21] = byte(target[0x21] + 5); if (target[0x21] > 200) target[0x21] = 200;
				if (target[0x27]) { --target[0x27]; target[0x73] = target[0x27]; target[0x26] = 0; succeeded = true; }
			}
		}
	}
	return spellMessage(succeeded);
}

bool PartySheet::castInput(uint16 key) {
	MM2Engine &engine = *g_engine;
	ScriptServices &scriptServices = scripts();
	Common::Array<byte> &residentState = g_engine->playResidentState();
	byte *state = residentState.data();
	byte *member = state + 0x7e20 + _slot * 0x82;
	switch (_phase) {
	case kLevel:
	case kSpell: {
		const bool level = _phase == kLevel;
		if (key == 0x1b) return finishCast();
		if (key < '1' || key > (level ? member[0x72] + '0' : '7'))
			return waitCursor(20, level ? 21 : 22);
		uint16 spell = 0;
		if (!level && !Game::getKnownSpellId(member, 0x82, _level, key - '0', spell))
			return waitCursor(20, 22);
		uint16 flags = READ_LE_UINT16(state + 0x4964);
		Gfx::TextWindowState window{0, 0, 39, 24, 20, byte(level ? 21 : 22), true};
		ScriptServices::WindowInput input(scriptServices, flags, window, state[0x346], 0);
		if (!input.writeCharacter(key)) return false;
		if (!level) return prepareCast(spell);
		_level = key - '0';
		engine.drawText(12, 22, "Number: ", state[0x346], false);
		g_engine->updateScreen();
		_phase = kSpell;
		return waitCursor(20, 22);
	}
	case kConfirm:
	case kSpellMember:
		return confirmSpell(key);
	case kSpellItem:
		return castOnItem(key);
	case kCharges: return spellMessage(true);
	case kMap:
		state[0x395] = 1; state[0x39b] = 0;
		return paySpellCosts();
	case kSpellResult:
		if (_clearTargetCosts) {
			_clearTargetCosts = false;
			WRITE_LE_UINT16(state + 0x9e0c, 0); WRITE_LE_UINT16(state + 0x9e46, 0);
		}
		if (_blockedAgain) { _blockedAgain = false; return spellMessage(false); }
		if (_success) state[0x428] = 1;
		if (_jump) { state[0x393] = _jumpX; state[0x394] = _jumpY; }
		return paySpellCosts();
	case kCastError: return finishCast();
	case kBeacon:
		if (key != 0x1b && key != '1' && key != '2') return waitKey();
		if (key == '1') { state[0x3e8] = state[0x392]; state[0x3e9] = byte(state[0x394] * 16 + state[0x393]); }
		if (key == '2') {
			state[0x392] = state[0x3e8]; state[0x393] = state[0x3e9] & 15; state[0x394] = state[0x3e9] >> 4;
			state[0x39b] = state[0x395] = 1;
		}
		return spellMessage(key != 0x1b);
	case kTown:
		if (key == 0x1b) return spellMessage(false);
		if (key < '1' || key > '5') return waitKey();
		state[0x392] = key - '1'; state[0x393] = state[0x394] = 0xff;
		state[0x39b] = state[0x395] = 1;
		return spellMessage(true);
	case kFlight:
		if (key == 0x1b) return spellMessage(false);
		if (state[uint16(0x482b + key)] & 2) key -= 0x20;
		if (key < 'A' || key > 'E') return waitKey();
		_letter = key;
		engine.drawText(17, 21, Common::String::format("%c", key), state[0x346], false);
		engine.drawText(11, 22, "(1-4)", state[0x346], false);
		g_engine->updateScreen();
		_phase = kFlightRow;
		return waitKey();
	case kFlightRow: {
		if (key == 0x1b) return spellMessage(false);
		if (key < '1' || key > '4') return waitKey();
		static const byte maps[] = {5,9,12,15,6,10,13,16,7,11,14,38,8,34,36,39,33,35,37,40};
		uint16 flags = READ_LE_UINT16(state + 0x4964);
		Gfx::TextWindowState window{0, 0, 39, 24, 16, 22, true};
		ScriptServices::WindowInput input(scriptServices, flags, window, state[0x346], 0);
		if (!input.writeCharacter(key)) return false;
		state[0x392] = maps[(_letter - 'A') * 4 + key - '1']; state[0x393] = state[0x394] = 0xff;
		state[0x39b] = state[0x395] = 1;
		return spellMessage(true);
	}
	case kDistance:
		if (key == 0x1b) return spellMessage(false);
		if (key < '1' || key > '9') return waitKey();
		for (uint i = 0; i < uint(key - '0'); ++i) {
			state[0x393] = byte((state[0x393] + _dx) & 15); state[0x394] = byte((state[0x394] + _dy) & 15);
		}
		state[0x39b] = state[0x395] = 1;
		return spellMessage(true);
	default: return false;
	}
}

} // namespace Views
} // namespace MM2
} // namespace MM
