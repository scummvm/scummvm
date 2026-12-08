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
#include "mm/mm2/views/locations/tavern.h"
#include "mm/mm2/views/play/modal.h"
#include "mm/mm2/views/play/redraw.h"
#include "mm/mm2/views/rest.h"

namespace MM {
namespace MM2 {
namespace Views {

bool Tavern::visit(ScriptServices &services) {
	Focus focus(*this);
	static const byte tables[] = {
		10,0,50,0,100,0,232,3,208,7,184,11,200,0,100,0,232,3,136,19,244,1,232,3,
		20,0,50,0,250,0,20,0,250,0,40,0,120,0,40,0,5,0,5,0,20,0,20,0,50,0,100,0,
		2,0,3,0,3,0,3,0,3,0,5,0,5,20,10,10,3,1,100,100,100,100,50,9
	};
	static const uint16 specialties[] = {1,2,4,0x1000,0x2000,0x4000,0x40,0x80,0x100,0x200,0x400,0x800,8,16,32};
	static const uint16 destinations[] = {0x573e,0x5766,0x5722,0x56d2,0x5676,0x56c6,0x577e};
	static const byte counts[] = {20,6,14,40,40,6,30};
	static const byte drinkFields[] = {0x6b,0x6f,0x6d,0x6c,0x71,0x72};
	byte *state = services.engine.playResidentState().data();
	if (state[0x392] >= 5 || !Data::loadStringBank(state, services.engine.playResidentState().size(), 1)) return false;
	Common::copy(tables, tables + sizeof(tables), state + 0x4208);
	for (uint i = 0; i < ARRAYSIZE(specialties); ++i) WRITE_LE_UINT16(state + 0x4a4 + i * 2, specialties[i]);
	uint16 cursor = 0;
	for (uint group = 0; group < ARRAYSIZE(destinations); ++group) {
		for (uint i = 0; i < counts[group]; ++i) {
			if (cursor >= 0x960) return false;
			WRITE_LE_UINT16(state + destinations[group] + i * 2, 0xa06e + cursor);
			while (cursor < 0x960 && state[0xa06e + cursor++]) {}
		}
	}
	WRITE_LE_UINT16(state + 0x52f2, cursor);
	auto clearDrinks = [&]() { for (uint i = 0; i < 6; ++i) WRITE_LE_UINT16(state + 0x5772 + i * 2, 0); };
	clearDrinks(); state[0x50ff] = 0xfd; services.selectDisplayPage(0);
	services.clearTrainingRegion(0);
	const int16 count = int16(READ_LE_UINT16(state + 0x426));
	if (count <= 0 || count > 8) return false;
	uint selected = 0;
	while (selected < uint(count) && int16(READ_LE_UINT16(state + 0x416 + selected * 2)) >= 24) ++selected;
	for (uint line = 0; line < 3; ++line) {
		services.setTrainingCursor(1, 19 + line); services.writeTrainingString(READ_LE_UINT16(state + 0x573e + state[0x392] * 8 + line * 2));
	}
	if (state[0x392] != 1) { services.setTrainingCursor(1, 22); services.writeTrainingString(READ_LE_UINT16(state + 0x5744 + state[0x392] * 8)); }
	g_engine->updateScreen();
	uint16 key;
	state[0x42f] = 0;
	do { if (!services.animateMonsterInput(key)) return false; if (state[uint16(0x482b + key)] & 2) key -= 0x20; }
	while (key != 'Y' && key != 'N');
	state[0x430] |= 6;
	if (key == 'Y') {
		state[0x42f] = 1; state[0x430] |= 1;
		services.drawServiceJunctions(); services.drawTrainingEscape(); services.clearTrainingRegion(2);
		services.engine.drawText(2, 17, "   Tavern   ", 0, services.textColor, false);
		services.engine.drawText(2, 20, "G-Gather Gold", services.textColor, false);
		services.engine.drawText(2, 21, "#-Other Char", services.textColor, false);
		auto record = [&]() -> byte * {
			const uint16 slot = READ_LE_UINT16(state + uint16(0x416 + selected * 2));
			return state + uint16(0x7e20 + slot * 0x82);
		};
		auto drawCharacter = [&]() {
			byte *member = record(); if (!member) return false;
			const uint16 offset = uint16(member - state);
			services.setTrainingCursor(2, 18); services.writeTrainingCharacter('1' + selected); services.writeTrainingCharacter(')'); services.writeTrainingString(offset);
			services.engine.drawText(2, 19, "Gold=         ", services.textColor, false);
			services.setTrainingCursor(7, 19); services.writeTrainingGold(READ_LE_UINT32(member + 0x66));
			return true;
		};
		auto showPair = [&](uint16 pair, byte column) {
			services.clearTrainingRegion(7);
			for (uint line = 0; line < 2; ++line) {
				services.setTrainingCursor(column, 19 + line); services.writeTrainingString(READ_LE_UINT16(state + pair + line * 2));
			}
			g_engine->updateScreen(); uint16 ignored; return services.animateMonsterInput(ignored);
		};
		auto showResult = [&](uint index) { return showPair(0x5722 + index * 2, 18); };
		auto spend = [&](byte *member, uint32 price) {
			const uint32 gold = READ_LE_UINT32(member + 0x66);
			if (gold < price) return false;
			WRITE_LE_UINT32(member + 0x66, gold - price);
			services.engine.clearMenu2Cells(7, 19, 15, 19); services.setTrainingCursor(7, 19); services.writeTrainingGold(gold - price);
			return true;
		};
		auto dayIndex = [&]() {
			const int16 century = int16(READ_LE_UINT16(state + 0x3ca));
			const uint16 address = uint16(0x3a2 + century * 2);
			if (address == 0xffff) return int16(-1);
			const int16 day = int16(READ_LE_UINT16(state + address));
			return int16(day == 180 ? 3 : day % 30 == 0 ? day / 30 : ((byte(day) & 1) ^ 1));
		};
		auto randValue = [&](uint16 maximum, uint16 &roll) {
			ResidentRandom rng(READ_LE_UINT16(state + 0x4a14));
			const bool ok = rng.range(1, maximum, roll); WRITE_LE_UINT16(state + 0x4a14, rng.seed()); return ok;
		};
		auto endurance = [&](byte *member, byte &modifier) {
			modifier = 0xfd; uint16 index = 0;
			do { if (state[uint16(0x4d84 + index)] >= member[0x73]) return true; ++index; ++modifier; } while (index);
			return false;
		};
		bool refreshCharacter = true, refreshMenu = true;
		for (;;) {
			byte *member = record(); if (!member) return false;
			if (refreshCharacter) { if (!drawCharacter()) return false; refreshCharacter = false; }
			if (refreshMenu) {
				services.engine.drawText(2, 22, "Select (A-E)", services.textColor, false); services.clearTrainingRegion(7);
				for (uint i = 0; i < 6; ++i) { services.setTrainingCursor(16, 17 + i); services.writeTrainingString(READ_LE_UINT16(state + 0x5766 + i * 2)); }
				services.setTrainingCursor(33, 18); services.writeTrainingNumber(READ_LE_UINT16(state + 0x4226 + state[0x392] * 2)); services.writeTrainingCharacter(')');
			}
			refreshMenu = true; g_engine->updateScreen();
			if (!services.animateMonsterInput(key)) return false;
			if (state[uint16(0x482b + key)] & 2) key -= 0x20;
			if (key == 0x1b) break;
			if (key == 'A') {
				const uint32 cost = uint32(int32(int16(READ_LE_UINT16(state + 0x4226 + state[0x392] * 2))));
				if (!spend(member, cost)) { if (!showResult(2)) return false; }
				else {
					for (int i = 0; i < count; ++i) {
						const uint16 slot = READ_LE_UINT16(state + 0x416 + i * 2); if (slot >= 48) return false;
						byte &food = state[0x7e45 + slot * 0x82]; if (food < 40) food = 40;
					}
					if (!showResult(0)) return false;
				}
			} else if (key == 'B' || key == 'C') {
				const bool drinks = key == 'B'; bool redraw = true;
				services.engine.drawText(2, 22, drinks ? "Buy (A-F)   " : "Buy (A-C)   ", services.textColor, false);
				for (;;) {
					member = record(); if (!member) return false;
					if (redraw) {
						services.clearTrainingRegion(7);
						if (drinks) {
							for (uint i = 0; i < 6; ++i) { services.setTrainingCursor(16, 17 + i); services.writeTrainingString(READ_LE_UINT16(state + 0x56c6 + i * 2)); services.writeTrainingNumber(READ_LE_UINT16(state + 0x4230 + i * 2)); }
						} else {
							for (uint i = 0; i < 3; ++i) {
								for (uint line = 0; line < 2; ++line) { services.setTrainingCursor(16, 17 + i * 2 + line); services.writeTrainingString(READ_LE_UINT16(state + 0x577e + state[0x392] * 12 + i * 4 + line * 2)); }
								services.setTrainingCursor(34, 18 + i * 2); services.writeTrainingNumber(READ_LE_UINT16(state + 0x4208 + state[0x392] * 6 + i * 2));
							}
						}
					}
					redraw = true; g_engine->updateScreen();
					if (!services.animateMonsterInput(key)) return false;
					if (state[uint16(0x482b + key)] & 2) key -= 0x20;
					if (key == 0x1b) break;
					if (key >= 'A' && key < (drinks ? 'G' : 'D')) {
						const uint index = key - 'A'; uint result;
						if (member[0x26]) result = 4;
						else {
							const uint16 address = drinks ? 0x4230 + index * 2 : 0x4208 + state[0x392] * 6 + index * 2;
							const uint32 cost = uint32(int32(int16(READ_LE_UINT16(state + address))));
							if (!spend(member, cost)) result = 2;
							else {
								if (drinks) {
									const uint16 amount = READ_LE_UINT16(state + 0x5772 + index * 2);
									if (int16(amount) < int16(READ_LE_UINT16(state + 0x423c + index * 2))) WRITE_LE_UINT16(state + 0x5772 + index * 2, amount + 1);
									else {
										const byte gain = state[0x4248 + index]; byte &stat = member[drinkFields[index]]; const byte candidate = byte(stat + gain);
										if (candidate < state[0x424e + index] && candidate >= gain) stat = candidate;
										if (member[0x6e] > 1) member[0x6e] -= 2;
									}
								}
								byte modifier; uint16 roll;
								if (!endurance(member, modifier) || !randValue(uint16(modifier) + (drinks ? 10 : 5), roll)) return false;
								if (roll == (drinks ? 2 : 1)) {
									if (drinks) {
										static const byte src[] = {0x10,0x14,0x12,0x11,0x20,0x23,0x13};
										static const byte dst[] = {0x6b,0x6f,0x6d,0x6c,0x71,0x72,0x6e};
										for (uint i = 0; i < 7; ++i) member[dst[i]] = member[src[i]];
										member[0x26] |= 8; result = 8;
									} else { member[0x26] |= 4; result = 10; }
								} else {
									if (!drinks) WRITE_LE_UINT16(member + 0x76, READ_LE_UINT16(member + 0x76) | READ_LE_UINT16(state + 0x4a4 + state[0x392] * 6 + index * 2));
									result = drinks ? 6 : 12;
								}
							}
						}
						if (!showResult(result)) return false;
					} else {
						redraw = false;
						if (key == 'G') { if (!services.gatherTrainingGold(selected) || !spend(member, 0)) return false; }
						else if (key >= '1' && key < '1' + count && uint(key - '1') != selected) {
							const uint next = key - '1';
							if (int16(READ_LE_UINT16(state + 0x416 + next * 2)) < 24) { selected = next; if (drinks) clearDrinks(); if (!drawCharacter()) return false; }
						}
					}
				}
			} else if (key == 'D' || key == 'E') {
				if (member[0x26]) { if (!showResult(4)) return false; }
				else if (key == 'D' && !spend(member, 1)) { if (!showResult(2)) return false; }
				else {
					bool show = key == 'E';
					if (!show) { byte modifier; uint16 roll; if (!endurance(member, modifier) || !randValue(uint16(modifier) + 5, roll)) return false; show = roll == 1; }
					if (!show) { if (!showResult(0)) return false; }
					else {
						const int16 day = dayIndex();
						const uint16 pair = uint16((key == 'E' ? 0x56d2 : 0x5676) + state[0x392] * 16 + day * 4);
						if (!showPair(pair, key == 'E' ? 17 : 18)) return false;
					}
				}
			} else {
				refreshMenu = false;
				if (key == 'G') { if (!services.gatherTrainingGold(selected) || !spend(member, 0)) return false; }
				else if (key >= '1' && key < '1' + count && uint(key - '1') != selected) {
					const uint next = key - '1';
					if (int16(READ_LE_UINT16(state + 0x416 + next * 2)) < 24) { clearDrinks(); selected = next; refreshCharacter = true; }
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
