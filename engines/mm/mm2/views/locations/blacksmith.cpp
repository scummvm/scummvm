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
#include "mm/mm2/data/characters.h"
#include "mm/mm2/data/items.h"
#include "mm/mm2/data/string_bank.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/views/locations/blacksmith.h"
#include "mm/mm2/views/play/modal.h"
#include "mm/mm2/views/play/redraw.h"
#include "mm/mm2/views/rest.h"

namespace MM {
namespace MM2 {
namespace Views {

bool Blacksmith::visit(ScriptServices &services) {
	Focus focus(*this);
	static const byte data[] = {
		4,6,7,10,12,13,15,19,20,17,16,10,8,18,17,22,23,24,9,18,12,14,4,13,16,15,14,19,21,20,
		0,0,0,0,0,0,3,2,2,3,3,5,1,0,0,0,0,0,1,1,2,2,4,1,0,0,0,0,0,0,
		115,127,128,129,130,155,155,117,127,131,132,134,117,131,132,133,134,155,155,116,127,129,130,133,116,128,129,130,131,132,
		0,0,0,0,0,0,4,1,3,2,1,1,0,0,0,0,0,1,2,1,1,1,1,1,0,0,0,0,0,0,
		161,162,160,163,164,208,170,167,163,187,189,211,169,176,177,178,181,189,171,172,195,186,184,210,168,175,162,165,166,209,
		1,20,3,0,1,0,2,50,0,25,20,0,5,8,20,8,20,10,5,2,20,35,5,0,3,1,20,250,50,0,
		66,67,68,92,93,95,97,77,78,75,73,23,96,71,74,15,19,20,24,72,76,22,17,21,94,69,70,9,10,11,
		5,6,7,8,9,12,0,1,0,1,2,0,1,0,1,2,0,1,0,1,3,0,1,0,1,4,0,1,0,2,0,3,0,4,0,0,128,64,32,16,8,4,2,1
	};
	byte *state = services.engine.playResidentState().data();
	if (state[0x392] >= 5 || !Data::loadStringBank(state, services.engine.playResidentState().size(), 2) ||
			!Data::loadResidentItemRecords(state, services.engine.playResidentState().size())) return false;
	Common::copy(data, data + sizeof(data), state + 0x43c8);
	static const uint16 destinations[] = {0x5814,0x57da,0x582c};
	static const byte counts[] = {10,20,6};
	uint16 cursor = 0;
	for (uint group = 0; group < ARRAYSIZE(destinations); ++group)
		for (uint i = 0; i < counts[group]; ++i) {
			if (cursor >= 0x960) return false;
			WRITE_LE_UINT16(state + destinations[group] + i * 2, 0xa06e + cursor);
			while (cursor < 0x960 && state[0xa06e + cursor++]) {}
		}
	WRITE_LE_UINT16(state + 0x52f2, cursor);
	state[0x50ff] = 0xfd; state[0x430] |= 6;
	const int16 count = int16(READ_LE_UINT16(state + 0x426));
	if (count > 8) return false;
	uint selected = 0;
	while (int16(selected) < count && int16(READ_LE_UINT16(state + 0x416 + selected * 2)) >= 24) ++selected;
	services.clearTrainingRegion(0);
	for (uint line = 0; line < 4; ++line) { services.setTrainingCursor(1, 19 + line); services.writeTrainingString(READ_LE_UINT16(state + 0x57da + state[0x392] * 8 + line * 2)); }
	g_engine->updateScreen(); uint16 key; state[0x42f] = 0;
	do { if (!services.animateMonsterInput(key)) return false; if (state[uint16(0x482b + key)] & 2) key -= 0x20; } while (key != 'Y' && key != 'N');
	if (key == 'Y' && count > 0 && selected < uint(count)) {
		state[0x42f] = 1; state[0x430] |= 1; services.drawServiceJunctions(); services.clearTrainingRegion(2); services.drawTrainingEscape();
		services.engine.drawText(2, 17, " Blacksmith ", 0, services.textColor, false);
		services.engine.drawText(2, 19, "Gold=", services.textColor, false);
		services.engine.drawText(2, 20, "G-Gather Gold", services.textColor, false);
		services.engine.drawText(2, 21, "#-Other Char", services.textColor, false);
		auto memberFor = [&]() -> byte * {
			const uint16 slot = READ_LE_UINT16(state + 0x416 + selected * 2);
			return slot < 48 ? state + 0x7e20 + slot * 0x82 : nullptr;
		};
		auto drawMember = [&]() {
			byte *member = memberFor(); if (!member) return false;
			WRITE_LE_UINT16(state + 0x583e, uint16(member - state)); WRITE_LE_UINT16(state + 0x57d8, selected);
			services.setTrainingCursor(2, 18); services.writeTrainingCharacter('1' + selected); services.writeTrainingCharacter(')'); services.writeTrainingString(uint16(member - state));
			services.engine.clearMenu2Cells(7, 19, 14, 19); services.setTrainingCursor(7, 19); services.writeTrainingGold(READ_LE_UINT32(member + 0x66)); return true;
		};
		auto showResult = [&](uint result) {
			services.clearTrainingRegion(7);
			for (uint i = 0; i < 2; ++i) { services.setTrainingCursor(18, 19 + i); services.writeTrainingString(READ_LE_UINT16(state + 0x5814 + (result + i) * 2)); }
			g_engine->updateScreen(); uint16 ignored; return services.animateMonsterInput(ignored);
		};
		auto readUpper = [&](uint16 &value) {
			if (!services.animateMonsterInput(value)) return false;
			if (state[uint16(0x482b + value)] & 2) value -= 0x20;
			return true;
		};
		auto selectMember = [&](uint16 value) {
			if (value < '1' || value >= '1' + count || uint(value - '1') == selected) return false;
			const uint candidate = value - '1';
			if (int16(READ_LE_UINT16(state + 0x416 + candidate * 2)) >= 24) return false;
			selected = candidate; return true;
		};
		if (!drawMember()) return false;
		for (;;) {
			services.engine.drawText(2, 22, "Select (A-F) ", services.textColor, false); services.clearTrainingRegion(7);
			for (uint i = 0; i < 6; ++i) { services.setTrainingCursor(16, 17 + i); services.writeTrainingString(READ_LE_UINT16(state + 0x582c + i * 2)); }
			g_engine->updateScreen();
			if (!readUpper(key)) return false;
			if (key == 0x1b) break;
			if (key == 'G') { if (!services.gatherTrainingGold(selected) || !drawMember()) return false; continue; }
			if (selectMember(key)) { if (!drawMember()) return false; continue; }
			if (key < 'A' || key > 'F') continue;
			const uint mode = key - 'A' + 1; WRITE_LE_UINT16(state + 0x582a, mode);
			for (;;) {
				byte *member = memberFor(); if (!member) return false;
				byte ids[6], charges[6] = {}, attributes[6] = {};
				if (mode >= 5) {
					for (uint i = 0; i < 6; ++i) { ids[i] = member[0x3a + i]; charges[i] = member[0x40 + i]; attributes[i] = member[0x46 + i]; }
				} else {
					const uint16 stock = mode == 1 ? 0x43c8 : mode == 2 ? 0x447c : mode == 3 ? 0x4404 : 0x4440;
					const uint16 metadata = mode == 1 ? 0x43e6 : mode == 2 ? 0x447c : mode == 3 ? 0x4422 : 0x445e;
					for (uint i = 0; i < 6; ++i) { ids[i] = state[stock + state[0x392] * 6 + i]; attributes[i] = state[metadata + state[0x392] * 6 + i]; }
					if (mode == 2) {
						const int16 century = int16(READ_LE_UINT16(state + 0x3ca)); const uint16 address = uint16(0x3a2 + century * 2);
						if (address == 0xffff) return false;
						const int16 day = int16(READ_LE_UINT16(state + address)); const int16 within = day % 30;
						const byte bonus = state[uint16(within == 29 ? 0x449a + day / 30 : 0x44a0 + within)];
						for (uint i = 0; i < 6; ++i) attributes[i] = bonus;
					}
					if (mode == 4) {
						for (uint i = 0; i < 6; ++i) { charges[i] = attributes[i]; attributes[i] = 0; }
						if (state[0x392] == 1) { attributes[2] = 5; attributes[4] = 2; }
					}
				}
				uint32 prices[6] = {};
				services.engine.drawText(2, 22, mode == 6 ? "Identify(A-F)" : mode == 5 ? "Sell (A-F)   " : "Buy (A-F)    ", services.textColor, false);
				services.clearTrainingRegion(7);
				for (uint i = 0; i < 6; ++i) {
					const uint16 item = uint16(0x6960 + ids[i] * 0x14);
					state[0x57ba + i] = ids[i]; state[0x5840 + i] = charges[i]; state[0x580e + i] = attributes[i];
					WRITE_LE_UINT16(state + 0x5802 + i * 2, item); state[0x5838 + i] = state[item + 0x0d];
					if (ids[i]) {
						byte bonus = attributes[i] & 0x3f;
						if (mode == 6) prices[i] = bonus ? bonus * 100 : 10;
						else {
							prices[i] = READ_LE_UINT16(state + item + 0x12);
							if (bonus) { prices[i] <<= 1; --bonus; }
							prices[i] += bonus * 1000;
							const byte skills = member[0x50]; const bool merchant = (skills & 15) == 10 || (skills >> 4) == 10;
							if (mode == 5) { prices[i] >>= 1; if (!merchant) prices[i] >>= 1; }
							else if (merchant) prices[i] >>= 1;
						}
					}
					WRITE_LE_UINT32(state + 0x57c0 + i * 4, prices[i]);
					const byte classId = member[0x0f]; if (classId >= 8) return false;
					services.setTrainingCursor(15, 17 + i); services.writeTrainingCharacter(state[0x5838 + i] & state[0x44be + classId] ? '-' : ' ');
					services.writeTrainingCharacter('A' + i); services.writeTrainingCharacter(')'); services.writeTrainingCharacter(' ');
					if (ids[i]) {
						services.writeTrainingString(item);
						if (attributes[i] & 0x3f) { services.setTrainingCursor(31, 17 + i); services.writeTrainingCharacter('+'); services.writeTrainingNumber(attributes[i] & 0x3f); }
						services.setTrainingCursor(34, 17 + i); services.writeTrainingCharacter('-');
						if (prices[i] >= 1000) { services.writeTrainingGold(prices[i] / 1000); services.writeTrainingCharacter('K'); }
						else services.writeTrainingGold(prices[i]);
					}
				}
				g_engine->updateScreen(); if (!readUpper(key)) return false;
				if (key == 0x1b) break;
				if (key == 'G') { if (!services.gatherTrainingGold(selected) || !drawMember()) return false; continue; }
				if (selectMember(key)) { if (!drawMember()) return false; continue; }
				if (key < 'A' || key > 'F') continue;
				const uint itemIndex = key - 'A';
				if (member[0x26]) { if (!showResult(8)) return false; continue; }
				if (mode >= 5 && !ids[itemIndex]) { if (!showResult(6)) return false; continue; }
				if (mode == 6) {
					const uint32 gold = READ_LE_UINT32(member + 0x66);
					if (gold < prices[itemIndex]) { if (!showResult(4)) return false; continue; }
					WRITE_LE_UINT32(member + 0x66, gold - prices[itemIndex]);
					if (!drawMember()) return false;
					static const char *const labels[] = {"Identify -", "Class rating(s) -", "Equipable -", "Use item -", "Charges ="};
					static const char *const alignments[] = {"", "evil only", "good only", "neutral only"};
					static const char *const equipmentNames[] = {"Might", "Intellect", "Personality", "Speed", "Accuracy", "Luck", "Magic", "Fire", "Electric", "Cold", "Energy", "Sleep", "Poison", "Acid", "Thievery", "Armor class"};
					static const char *const effectNames[] = {"Max HP", "Might", "Speed", "Accuracy", "Align", "Level", "Sp Level", "Sp Pts"};
					static const byte classNames[] = {'K','P','A','C','S','R','N','B'};
					static const byte spellBases[] = {0,7,14,20,26,31,36,40,44};
					const uint16 item = READ_LE_UINT16(state + 0x5802 + itemIndex * 2);
					const byte attributesValue = attributes[itemIndex];
					services.clearTrainingRegion(2);
					for (uint i = 0; i < 5; ++i) services.engine.drawText(2, 17 + i, labels[i], services.textColor, false);
					services.setTrainingCursor(13, 17); services.writeTrainingString(item);
					if (attributesValue & 0x3f) { services.writeTrainingCharacter('+'); services.writeTrainingNumber(attributesValue & 0x3f); }
					if (attributesValue >> 6) services.engine.drawText(20, 20, alignments[attributesValue >> 6], services.textColor, false);
					const byte forbidden = state[0x5838 + itemIndex];
					services.setTrainingCursor(20, 18);
					if (!forbidden) {
						for (const char *ch = "( classless )"; *ch; ++ch) services.writeTrainingCharacter(*ch);
					} else {
						bool written = false;
						for (uint i = 0; i < 8; ++i) if (!(forbidden & state[0x44be + i])) {
							if (written) services.writeTrainingCharacter(',');
							services.writeTrainingCharacter(classNames[i]); written = true;
						}
					}
					const byte equipment = state[item + 0x0e];
					services.engine.drawText(14, 19, equipment == 0xf0 ? "No" : "Yes", services.textColor, false);
					if (equipment != 0xf0 && (equipment & 15)) {
						services.engine.drawText(20, 19, Common::String::format("%s+%u", equipmentNames[equipment >> 4],
							(attributesValue & 0x3f) + (equipment & 15)), services.textColor, false);
					}
					byte effect = state[item + 0x0f];
					services.engine.drawText(13, 20, effect ? "Yes" : "No", services.textColor, false);
					if (effect && effect < 0x80 && ((attributesValue & 0x3f) || (effect & 15))) {
						services.engine.drawText(20, 21, Common::String::format("%s+%u", effectNames[(effect & 0x70) >> 4],
							(effect & 15) + (attributesValue & 0x3f)), services.textColor, false);
					} else if (effect >= 0x80) {
						effect &= 0x7f; byte school = 'S';
						if (effect > 0x30) { school = 'C'; effect -= 0x30; }
						if (!effect) return false;
						const byte spell = effect - 1; uint level = 0;
						while (level < 8 && spell >= spellBases[level + 1]) ++level;
						services.engine.drawText(20, 21, Common::String::format("Spell Number %c %u-%u", school, level + 1, spell - spellBases[level] + 1), services.textColor, false);
					}
					services.setTrainingCursor(12, 21); services.writeTrainingNumber(charges[itemIndex]);
					const byte itemId = ids[itemIndex], bonus = attributesValue & 0x3f;
					if (itemId < 0x6f) {
						services.setTrainingCursor(2, 22);
						const char *label = "Damage = 1-"; while (*label) services.writeTrainingCharacter(*label++);
						services.writeTrainingNumber(state[item + 0x10]);
						if (bonus) { services.writeTrainingCharacter('+'); services.writeTrainingNumber(bonus); }
					} else if (itemId >= 0x73 && itemId <= 0x9f) {
						services.setTrainingCursor(2, 22);
						const char *label = "Armor bonus = "; while (*label) services.writeTrainingCharacter(*label++);
						services.writeTrainingNumber(byte(bonus + state[item + 0x10]));
					}
					g_engine->updateScreen();
					do { if (!services.animateMonsterInput(key)) return false; } while (key != 0x1b);
					services.clearTrainingRegion(2); services.drawTrainingEscape();
					services.engine.drawText(2, 17, " Blacksmith ", 0, services.textColor, false);
					services.engine.drawText(2, 19, "Gold=", services.textColor, false);
					services.engine.drawText(2, 20, "G-Gather Gold", services.textColor, false);
					services.engine.drawText(2, 21, "#-Other Char", services.textColor, false);
					if (!drawMember()) return false;
					continue;
				}
				if (mode == 5) {
					WRITE_LE_UINT32(member + 0x66, READ_LE_UINT32(member + 0x66) + prices[itemIndex]);
					if (!drawMember() || !showResult(0) || !Data::removeBackpackSlot(member, 0x82, itemIndex)) return false;
				} else {
					uint freeSlot = 0; while (freeSlot < 6 && member[0x3a + freeSlot]) ++freeSlot;
					if (freeSlot == 6) { if (!showResult(2)) return false; continue; }
					const uint32 gold = READ_LE_UINT32(member + 0x66);
					if (gold < prices[itemIndex]) { if (!showResult(4)) return false; continue; }
					WRITE_LE_UINT32(member + 0x66, gold - prices[itemIndex]);
					member[0x3a + freeSlot] = ids[itemIndex]; member[0x40 + freeSlot] = charges[itemIndex]; member[0x46 + freeSlot] = attributes[itemIndex];
					if (!drawMember() || !showResult(0)) return false;
				}
			}
		}
		services.drawPlayStatusSeparator();
	}
	return Views::handleDirtyRegions(state, services.engine.playResidentState().size(), services);
}

} // namespace Views
} // namespace MM2
} // namespace MM
