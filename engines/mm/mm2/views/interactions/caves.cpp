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
#include "common/endian.h"
#include "common/str.h"
#include "common/util.h"
#include "mm/mm2/data/characters.h"
#include "mm/mm2/data/items.h"
#include "mm/mm2/data/monsters.h"
#include "mm/mm2/data/string_bank.h"
#include "mm/mm2/gfx/text_window.h"
#include "mm/mm2/maps/event_script.h"
#include "mm/mm2/maps/navigation.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/utils/random.h"
#include "mm/mm2/views/interactions/caves.h"
#include "mm/mm2/views/play/modal.h"
#include "mm/mm2/views/play/redraw.h"
#include "mm/mm2/views/rest.h"
#include "mm/mm2/views/text_entry.h"

namespace MM {
namespace MM2 {
namespace Views {

bool Caves::leave() {
	Common::Array<byte> &state = g_engine->playResidentState();
	_monsters.clear();
	return handleDirtyRegions(state.data(), state.size(), scripts()) && endDialog();
}

void Caves::drawTextAt(uint column, uint row, uint16 address) {
	scripts().setTrainingCursor(column, row);
	scripts().writeTrainingString(address);
}

bool Caves::drawMonster(byte id) {
	Common::Array<byte> &state = g_engine->playResidentState();
	state[0x9680] = id;
	return uint(id + 1) * 26 <= _monsters.size() &&
		Data::decodeEncounterMonster(_monsters.data() + id * 26, 26, state.data(), state.size());
}

bool Caves::visitQuest(ScriptServices &services, byte lord) {
	beginDialog();
	byte *state = services.engine.playResidentState().data();
	const int16 count = int16(READ_LE_UINT16(state + 0x426));
	if (count < 0 || count > 8 || lord > 1 || !Data::loadResidentItemRecords(state, services.engine.playResidentState().size())) return false;
	if (!Data::loadMonsterRecords(_monsters)) return false;
	byte *members[8];
	for (int i = 0; i < count; ++i) {
		const uint16 slot = READ_LE_UINT16(state + 0x416 + i * 2);
		if (slot >= 48) return false;
		members[i] = state + 0x7e20 + slot * 0x82;
	}
	auto findItem = [&](byte item, uint &member, uint &slot) {
		for (member = 0; member < uint(count); ++member)
			for (slot = 0; slot < 6; ++slot) if (members[member][0x3a + slot] == item) return true;
		return false;
	};
	auto removeItem = [&](byte item) {
		uint member, slot;
		return findItem(item, member, slot) && Data::removeBackpackSlot(members[member], 0x82, slot);
	};
	auto grant = [&](byte *character) {
		const byte target = character[0x78];
		if (lord == 1) {
			if (!(character[0x7c] & 2)) return false;
			if (!state[0x55c2]) state[0x55c2] = target;
			if (target != state[0x55c2] || character[0x26] >= 0x80) return false;
			uint tier = 0; while (tier < 10 && target >= state[0x3e3e + tier]) ++tier;
			const uint32 reward = READ_LE_UINT32(state + 0x3e48 + tier * 4);
			WRITE_LE_UINT32(state + 0x3e70, reward); WRITE_LE_UINT32(character + 0x62, READ_LE_UINT32(character + 0x62) + reward);
			character[0x78] = 0; character[0x7c] &= 0xfd; return true;
		}
		if (!target || (state[0x55c3] && target != state[0x55c3])) return false;
		bool hasItem = state[0x55c3] != 0;
		uint memberIndex, itemSlot;
		if (!hasItem && findItem(target, memberIndex, itemSlot)) {
			hasItem = true; state[0x55c3] = target;
			if (!Data::removeBackpackSlot(members[memberIndex], 0x82, itemSlot)) return false;
		}
		if (!hasItem || character[0x26] >= 0x80) return false;
		character[0x78] = 0;
		const uint32 reward = uint32(READ_LE_UINT16(state + uint16(0x6972 + target * 0x14))) << 3;
		WRITE_LE_UINT32(state + 0x3e70, reward); WRITE_LE_UINT32(character + 0x62, READ_LE_UINT32(character + 0x62) + reward);
		return true;
	};
	state[0x50ff] = 0xfd; state[0x430] = 7; services.drawServiceJunctions(); services.clearTrainingRegion(2); state[0x55c4] = lord;
	uint activity = 0, eligibleLatch = 0; uint32 completionReward = 0;
	for (int i = 0; i < count; ++i) {
		byte *character = members[i]; const byte flags = character[0x7c];
		if ((flags & 4) && (flags & 1) == lord) {
			if (lord == 1) {
				if ((flags & 0xe0) == 0xe0) { character[0x7c] &= 0x1f; if (!(flags & 0x10)) ++eligibleLatch; }
			} else if (!(flags & 8)) {
				if (!activity) {
					uint memberIndex, itemSlot;
					if (findItem(0xe2, memberIndex, itemSlot) && findItem(0xe3, memberIndex, itemSlot) && findItem(0xe4, memberIndex, itemSlot)) {
						if (!removeItem(0xe2) || !removeItem(0xe3) || !removeItem(0xe4)) return false;
						activity = 1;
					}
				}
				if (activity) ++eligibleLatch;
			}
			if (eligibleLatch) {
				++activity; character[0x7c] = (character[0x7c] & 0xfb) | (lord ? 0x10 : 8);
				completionReward = lord ? 1000000 : 100000;
				WRITE_LE_UINT32(character + 0x62, READ_LE_UINT32(character + 0x62) + completionReward);
			}
		}
	}
	if (activity) {
		drawTextAt(1, 18, 0x3ebb); drawTextAt(2, 19, 0x3ee2); services.writeTrainingGold(completionReward); drawTextAt(9, 20, 0x3efe);
	}
	for (int i = 0; i < count; ++i) {
		state[0x55c3] = state[0x55c2] = 0;
		if (grant(members[i])) {
			for (int j = 0; j < count; ++j) grant(members[j]);
			drawTextAt(2, 18, READ_LE_UINT16(state + 0x3e74));
			drawTextAt(4, 19, READ_LE_UINT16(state + 0x3e76));
			if (lord) { if (!drawMonster(state[0x55c2])) return false; services.writeTrainingString(0x9e0e); }
			else services.writeTrainingString(uint16(0x6960 + state[0x55c3] * 0x14));
			drawTextAt(3, 20, READ_LE_UINT16(state + 0x3e78));
			drawTextAt(3, 21, READ_LE_UINT16(state + 0x3e7a)); services.writeTrainingGold(READ_LE_UINT32(state + 0x3e70));
			++activity;
		}
	}
	bool foundQuest = false;
	if (!activity) {
		for (int i = 0; i < count; ++i) {
			const byte flags = members[i][0x7c]; uint16 text;
			if (!(flags & 4)) {
				const byte target = members[i][0x78]; if (!target) continue;
				if (!(flags & 1)) { state[0x55c3] = target; text = uint16(0x6960 + target * 0x14); }
				else { state[0x55c2] = target; if (!drawMonster(target)) return false; text = 0x9e0e; }
			} else text = flags & 1 ? 0x3f13 : 0x3f21;
			drawTextAt(2, 18, READ_LE_UINT16(state + 0x3e08));
			drawTextAt(4, 19, READ_LE_UINT16(state + 0x3e0a)); services.writeTrainingString(text);
			drawTextAt(5, 20, 0x3f2f); drawTextAt(14, 21, 0x3f4f); foundQuest = true; break;
		}
	}
	if (!activity && !foundQuest) {
		for (uint line = 0; line < 4; ++line) drawTextAt(1, 17 + line, READ_LE_UINT16(state + 0x3dd2 + lord * 8 + line * 2));
		g_engine->updateScreen();
		_phase = kQuestOffer;
		waitMonster();
		return tick();
	}
	return showQuestResult() && tick();
}

bool Caves::showQuestResult() {
	scripts().drawPlayStatusSeparator();
	scripts().drawPressSpacePrompt();
	_phase = kSpace;
	return waitMonster();
}

bool Caves::questChoice(uint16 key) {
	ScriptServices &services = scripts();
	byte *state = g_engine->playResidentState().data();
	const byte lord = state[0x55c4];
	const int16 count = int16(READ_LE_UINT16(state + 0x426));
	byte *members[8];
	for (int i = 0; i < count; ++i) {
		const uint16 slot = READ_LE_UINT16(state + 0x416 + i * 2);
		if (slot >= 48) return false;
		members[i] = state + 0x7e20 + slot * 0x82;
	}
	if (state[uint16(0x482b + key)] & 2) key -= 0x20;
	if ((_phase == kQuestOffer && key == 'N') || (_phase == kQuestChoice && key == 0x1b)) {
		services.clearTrainingRegion(2);
		drawTextAt(10, 19, 0x3f86);
		g_engine->updateScreen();
		_phase = kDecline;
		return waitKeyboard(100);
	}
	if (_phase == kQuestOffer) {
		if (key != 'Y') return waitMonster();
		services.clearTrainingRegion(2); services.drawTrainingEscape();
		for (uint line = 0; line < 3; ++line) drawTextAt(2, 18 + line, READ_LE_UINT16(state + 0x3dfa + line * 2));
		drawTextAt(2, 21, lord ? 0x3f78 : 0x3f68); services.engine.clearMenu2Cells(21, 18, 38, 21);
		for (uint line = 0; line < 4; ++line) drawTextAt(21, 18 + line, READ_LE_UINT16(state + 0x3e00 + line * 2));
		g_engine->updateScreen();
		_phase = kQuestChoice;
		return waitMonster();
	}
	if (key < 'A' || key > 'D') return waitMonster();
	const uint choice = key - 'A';
	if (choice < 3) {
		ResidentRandom rng(READ_LE_UINT16(state + 0x4a14)); uint16 roll; byte target;
		if (lord) {
			if (!rng.range(1, state[0x3e36 + choice], roll)) return false;
			target = byte(roll + state[0x3e3a + choice]); state[0x55c2] = target;
		} else {
			const uint row = choice * 8;
			if (!rng.range(1, state[0x3e1e + row], roll)) return false;
			byte remaining = byte(roll - 1); uint bucket = 1;
			while (bucket < 7) { if (remaining < state[0x3e1e + bucket + row]) break; remaining -= state[0x3e1f + bucket + row]; ++bucket; }
			target = byte(remaining + state[0x3e0b + bucket + choice * 6]); state[0x55c3] = target;
		}
		WRITE_LE_UINT16(state + 0x4a14, rng.seed());
		for (int i = 0; i < count; ++i) { members[i][0x78] = target; members[i][0x7c] = (members[i][0x7c] & 0xfe) | lord; }
		services.clearTrainingRegion(2); drawTextAt(1, 18, 0x3e7c); drawTextAt(3, 19, 0x3ea3);
		if (lord) { if (!drawMonster(target)) return false; services.writeTrainingString(0x9e0e); }
		else services.writeTrainingString(uint16(0x6960 + target * 0x14));
		for (uint line = 0; line < 2; ++line) drawTextAt(2, 20 + line, READ_LE_UINT16(state + 0x3df2 + lord * 4 + line * 2));
		return showQuestResult();
	}
	uint changed = 0; const byte completeMask = lord ? 0x10 : 8;
	for (int i = 0; i < count; ++i) if (!(members[i][0x7c] & completeMask)) {
		++changed; members[i][0x7c] = (members[i][0x7c] & 0xfe) | 4 | lord;
	}
	if (changed) {
		services.clearTrainingRegion(2);
		for (uint line = 0; line < 4; ++line) drawTextAt(1, 18 + line, READ_LE_UINT16(state + 0x3de2 + lord * 8 + line * 2));
		return showQuestResult();
	}
	g_engine->updateScreen();
	return waitMonster();
}

bool Caves::visitJoke(ScriptServices &services) {
	beginDialog();
	byte *state = services.engine.playResidentState().data();
	if (!Data::loadStringBank(state, services.engine.playResidentState().size(), 0)) return false;
	uint16 cursor = 0;
	for (uint i = 0; i < 88; ++i) {
		if (cursor >= 0x960) return false;
		WRITE_LE_UINT16(state + 0x55c6 + i * 2, 0xa06e + cursor);
		while (cursor < 0x960 && state[0xa06e + cursor++]) {}
	}
	WRITE_LE_UINT16(state + 0x52f2, cursor);
	state[0x430] |= 6;
	const int16 century = int16(READ_LE_UINT16(state + 0x3ca));
	const uint16 dayAddress = uint16(0x3a2 + century * 2);
	if (dayAddress == 0xffff) return false;
	const int16 day = int16(READ_LE_UINT16(state + dayAddress));
	const uint16 firstPointer = uint16(0x55c6 + (day % 22) * 8);
	services.clearTrainingRegion(0);
	for (uint i = 0; i < 4; ++i) {
		const uint16 pointerAddress = uint16(firstPointer + i * 2);
		if (pointerAddress == 0xffff) return false;
		const uint16 line = READ_LE_UINT16(state + pointerAddress);
		if (!services.engine.drawPlayWrappedText(reinterpret_cast<const char *>(state + line), 0, 0, 39, 24,
				1, byte(19 + i), 0, services.textColor, 0)) return false;
	}
	services.drawPressSpacePrompt();
	_phase = kSpace;
	waitMonster();
	return tick();
}

bool Caves::visitCircus(ScriptServices &services) {
	beginDialog();
	static const char *const intro[] = {
		"Children's laughter, merry music and", "growls of vicious animals emulate from",
		"cheerfully striped tents.  Game booths", "line the circus grounds.  Play (y/n)?"
	};
	byte *state = services.engine.playResidentState().data();
	const int16 count = int16(READ_LE_UINT16(state + 0x426));
	if (count > 8) return false;
	state[0x430] |= 2;
	services.clearTrainingRegion(0);
	for (uint i = 0; i < ARRAYSIZE(intro); ++i)
		if (!services.engine.drawPlayWrappedText(intro[i], 0, 0, 39, 24, 1, byte(19 + i), 0, services.textColor, 0)) return false;
	g_engine->updateScreen();
	state[0x42f] = 0;
	_phase = kCircus;
	if (state[0x39d]) waitKey(); else waitIndoor();
	return tick();
}

bool Caves::showBooths() {
	ScriptServices &services = scripts();
	byte *state = g_engine->playResidentState().data();
	static const char *const menu[] = {
		"Select one:", "", " 1) Test of Strength  5) Sack Race",
		" 2) Kissing Booth     6) Lucky Dice", " 3) Horseshoes        7) Shell Game", " 4) Head Dunk"
	};
	const int16 count = int16(READ_LE_UINT16(state + 0x426));
	if (count > 8) return false;
	_eligible = false;
	for (int i = 0; i < count && !_eligible; ++i) {
		const uint16 slot = READ_LE_UINT16(state + 0x416 + i * 2);
		if (slot >= 48) return false;
		_eligible = (state[0x7e20 + slot * 0x82 + 0x7d] & 2) != 0;
	}
	services.clearTrainingRegion(2);
	for (uint i = 0; i < ARRAYSIZE(menu); ++i)
		if (!services.engine.drawPlayWrappedText(menu[i], 0, 0, 39, 24, 2, byte(17 + i), 0, services.textColor, 0)) return false;
	g_engine->updateScreen();
	_phase = kBooth;
	return waitKey();
}

bool Caves::playBooth(byte booth) {
	ScriptServices &services = scripts();
	byte *state = g_engine->playResidentState().data();
	static const char *const result[] = {
		"  You rang the bell!  Win +10 might.", "  You scored!  Win +10 personality!",
		" You got a ringer!  Win +10 accuracy.", "  You survived!  Win +10 endurance.",
		"         You won!  +10 speed.", "    You rolled a 7!  Win +10 luck!",
		"Incredible memory!  Win +10 intellect.", "      Your feeble attempt failed.",
		"           You were denied!", "              You missed.",
		"            You passed out.", "        You fell on your face.",
		"   You didn't roll the lucky seven.", "     You picked the wrong shell.",
		"         You won a cupie doll!"
	};
	static const byte attribute[] = {0x10, 0x12, 0x14, 0x27, 0x13, 0x15, 0x11};
	const int16 count = int16(READ_LE_UINT16(state + 0x426));
	if (count > 8) return false;
	uint message = booth;
	if (_eligible) {
		for (int i = 0; i < count; ++i) {
			const uint16 slot = READ_LE_UINT16(state + 0x416 + i * 2);
			if (slot >= 48) return false;
			byte *member = state + 0x7e20 + slot * 0x82;
			if (member[0x7d] & 2) {
				member[0x7d] &= 0xfd;
				byte &stat = member[attribute[booth]];
				stat = stat < 91 ? stat + 10 : 100;
			}
		}
	} else {
		message = booth + 7;
		ResidentRandom rng(READ_LE_UINT16(state + 0x4a14));
		uint16 roll;
		if (!rng.range(1, 254, roll)) return false;
		WRITE_LE_UINT16(state + 0x4a14, rng.seed());
		if (int16(roll) < 128) {
			bool found = false;
			for (int i = 0; i < count && !found; ++i) {
				const uint16 slot = READ_LE_UINT16(state + 0x416 + i * 2);
				if (slot >= 48) return false;
				byte *member = state + 0x7e20 + slot * 0x82;
				for (uint item = 0; item < 6; ++item) {
					if (!member[0x3a + item]) {
						member[0x3a + item] = 0xda;
						member[0x40 + item] = member[0x46 + item] = 0;
						found = true; message = 14; break;
					}
				}
			}
		}
	}
	services.clearTrainingRegion(2);
	if (!services.engine.drawPlayWrappedText(result[message], 0, 0, 39, 24, 1, 19, 0, services.textColor, 0)) return false;
	g_engine->updateScreen();
	_phase = kPrize;
	return waitKey();
}

bool Caves::visitWayback(ScriptServices &services) {
	beginDialog();
	byte *state = services.engine.playResidentState().data();
	state[0x430] |= 3;
	services.clearTrainingRegion(0);
	const int16 count = int16(READ_LE_UINT16(state + 0x426));
	if (count > 8) return false;
	bool permitted = false;
	for (int i = 0; i < count && !permitted; ++i) {
		const uint16 slot = READ_LE_UINT16(state + 0x416 + i * 2);
		if (slot >= 48) return false;
		permitted = (state[0x7e20 + slot * 0x82 + 0x80] & 2) != 0;
	}
	if (!permitted) {
		const char *const lines[] = {"If you wish to use the wayback machine", "see Lord Peabody."};
		for (uint i = 0; i < 2; ++i)
			if (!services.engine.drawPlayWrappedText(lines[i], 0, 0, 39, 24, 0, byte(20 + i), 2, services.textColor, 0)) return false;
		g_engine->updateScreen();
		_phase = kNotice;
		return waitKey();
	}
	services.engine.drawText(4, 20, "What era do you desire (1-8)?", services.textColor, false);
	services.drawTrainingEscape();
	g_engine->updateScreen();
	_phase = kEra;
	return waitKey();
}

bool Caves::selectEra(uint16 key) {
	ScriptServices &services = scripts();
	byte *state = g_engine->playResidentState().data();
	static const byte xTable[] = {0, 0, 15, 15, 7, 5, 8, 14};
	static const byte yTable[] = {0, 15, 15, 0, 6, 5, 3, 4};
	static const byte mapTable[] = {15, 5, 33, 40, 11, 37, 6, 38};
	if (key != 0x1b && (key < '1' || key > '8')) return waitKey();
	services.drawPlayStatusSeparator();
	if (byte(key) == 0x1b) return endDialog();
	const byte index = byte(key) - '1';
	if (index >= 4) WRITE_LE_UINT16(state + 0x3ca, index + 1);
	state[0x393] = xTable[index];
	state[0x394] = yTable[index];
	if (!Maps::transitionPlayMap(mapTable[index], xTable[index], yTable[index],
			state, services.engine.playResidentState().size(), services)) return false;
	state[0x430] = 0;
	return leave();
}

bool Caves::visitTeleport(ScriptServices &services) {
	beginDialog();
	byte *state = services.engine.playResidentState().data();
	state[0x430] |= 6;
	services.clearTrainingRegion(0);
	services.engine.drawText(5, 19, "What is the magical location:", services.textColor, false);
	services.engine.drawText(5, 21, "       X ( 0-15 ) ?", services.textColor, false);
	services.engine.drawText(5, 22, "       Y ( 0-15 ) ?", services.textColor, false);
	g_engine->updateScreen();
	_phase = kX;
	_coordinate = Gfx::TextWindowState{0, 0, 39, 24, 25, 21, true};
	waitNumber(_coordinate, 2);
	return tick();
}

bool Caves::visitSlide(ScriptServices &services) {
	beginDialog();
	static const byte sourceX[] = {1, 1, 4, 4, 7, 7, 5, 10, 13, 13};
	static const byte sourceY[] = {13, 2, 5, 10, 2, 13, 10, 10, 2, 13};
	static const byte targetX[] = {1, 1, 4, 4, 7, 7, 10, 10, 13, 13};
	static const byte targetY[] = {14, 1, 4, 11, 1, 14, 4, 11, 1, 14};
	byte *state = services.engine.playResidentState().data();
	uint index = 0;
	while (index < ARRAYSIZE(sourceX) &&
			(sourceX[index] != state[0x393] || sourceY[index] != state[0x394])) ++index;
	if (index == ARRAYSIZE(sourceX)) return endDialog();
	state[uint16(0x5ad6 + state[0x393] + state[0x394] * 16)] &= 0x7f;
	state[0x59c8] &= 0x7f;
	state[0x393] = targetX[index];
	state[0x394] = targetY[index];
	services.refreshBoundary();
	state[0x42e] = 1;
	state[0x430] |= 5;
	services.drawCenteredMessage("Magical slide trap!");
	_phase = kSlide;
	return waitKey();
}

bool Caves::finishSlide() {
	byte *state = g_engine->playResidentState().data();
	const int16 count = int16(READ_LE_UINT16(state + 0x426));
	if (count > 8) return false;
	for (int i = 0; i < count; ++i) {
		const uint16 slot = READ_LE_UINT16(state + 0x416 + i * 2);
		if (slot >= 48) return false;
		byte *member = state + 0x7e20 + slot * 0x82;
		for (uint offset = 0x6a; offset <= 0x73; ++offset) member[offset] >>= 1;
		WRITE_LE_UINT16(member + 0x58, READ_LE_UINT16(member + 0x58) >> 1);
	}
	return leave();
}

bool Caves::visitItem(ScriptServices &services, byte rack) {
	beginDialog();
	static const byte ranges[] = {13, 6, 7};
	static const byte bases[] = {66, 92, 127};
	if (rack >= ARRAYSIZE(ranges)) return false;
	byte *state = services.engine.playResidentState().data();
	ResidentRandom rng(READ_LE_UINT16(state + 0x4a14));
	uint16 roll;
	if (!rng.range(1, ranges[rack], roll)) return false;
	WRITE_LE_UINT16(state + 0x4a14, rng.seed());
	const byte item = byte(roll + bases[rack] - 1);
	const int16 count = int16(READ_LE_UINT16(state + 0x426));
	if (count > 8) return false;
	bool found = false;
	for (int i = 0; i < count && !found; ++i) {
		const uint16 slot = READ_LE_UINT16(state + 0x416 + i * 2);
		if (slot >= 48) return false;
		byte *member = state + 0x7e20 + slot * 0x82;
		for (uint position = 0; position < 6; ++position) {
			if (!member[0x3a + position]) {
				member[0x3a + position] = item;
				found = true;
				break;
			}
		}
	}
	if (found) {
		state[0x430] |= 2;
		services.clearTrainingRegion(0);
		if (!Data::loadResidentItemRecords(state, services.engine.playResidentState().size())) return false;
		const uint16 itemOffset = uint16(0x6960 + item * 0x14);
		const Common::String message = Common::String("You have found a ") + reinterpret_cast<const char *>(state + itemOffset);
		if (!services.engine.drawPlayWrappedText(message.c_str(), 0, 0, 39, 24, 7, 20, 0, services.textColor, 0)) return false;
		g_engine->updateScreen();
		_phase = kItem;
		return waitKey();
	}
	return leave();
}

bool Caves::visitTrade(ScriptServices &services, byte command) {
	beginDialog();
	byte *resident = services.engine.playResidentState().data();
	const int16 count = int16(READ_LE_UINT16(resident + 0x426));
	if (count < 0 || count > 8) return false;
	resident[0x430] |= 2;
	_trade = command;
	if (command == 0xcc) {
		for (int i = 0; i < count; ++i) {
			const int16 slot = int16(READ_LE_UINT16(resident + 0x416 + i * 2));
			if (slot < 0) return false;
			if (slot < 24) {
				byte *member = resident + 0x7e20 + slot * 0x82;
				const uint32 gold = READ_LE_UINT32(member + 0x66);
				WRITE_LE_UINT32(member + 0x66, 0);
				WRITE_LE_UINT32(member + 0x62, READ_LE_UINT32(member + 0x62) + gold * 3);
			}
		}
	} else {
		if (!count) return false;
		services.clearTrainingRegion(0);
		const char *first = command == 0xcb ? "Which character shall trade gold" : "Which character shall donate all";
		const char *second = command == 0xcb ? "    for experience (1-8) ?" : "   his or her gems (1-8) ?";
		if (command == 0xce) services.engine.drawText(9, 20, "Which character (1-8) ?", services.textColor, false);
		else {
			services.engine.drawText(4, 20, first, services.textColor, false);
			services.engine.drawText(4, 21, second, services.textColor, false);
		}
		g_engine->updateScreen();
		_phase = kTrade;
		return waitKey();
	}
	return tradeMessage(6);
}

bool Caves::tradeMember(uint16 key) {
	byte *resident = g_engine->playResidentState().data();
	const int16 count = int16(READ_LE_UINT16(resident + 0x426));
	if (key < '1' || key > '0' + count) return waitKey();
	uint message = _trade == 0xcd ? 8 : 0;
	const uint index = byte(key) - '1';
	const int16 slot = int16(READ_LE_UINT16(resident + 0x416 + index * 2));
	if (slot < 0 || slot >= 48) return false;
	byte *member = resident + 0x7e20 + slot * 0x82;
	if (_trade == 0xce) {
		static const byte classBonus[] = {12, 10, 10, 8, 6, 8, 8, 15};
		if (slot < 24) {
			if (member[0x0f] >= ARRAYSIZE(classBonus)) return false;
			byte modifier = 0xfd;
			uint16 levelIndex = 0;
			do {
				if (resident[uint16(0x4d84 + levelIndex)] >= member[0x27]) break;
				++levelIndex;
				++modifier;
			} while (levelIndex);
			if (!levelIndex && resident[0x4d84] < member[0x27]) return false;
			const uint16 candidate = uint16(member[0x20] * byte(modifier + classBonus[member[0x0f]]));
			if (READ_LE_UINT16(member + 0x60) < candidate && READ_LE_UINT16(member + 0x68) >= 15) {
				WRITE_LE_UINT16(member + 0x74, candidate);
				WRITE_LE_UINT16(member + 0x60, candidate);
			}
		}
		return endDialog();
	} else if (_trade == 0xcb) {
		const uint32 gold = READ_LE_UINT32(member + 0x66);
		if (slot >= 24) message = 2;
		else if (!gold) message = 4;
		else {
			WRITE_LE_UINT32(member + 0x62, READ_LE_UINT32(member + 0x62) + gold);
			WRITE_LE_UINT32(member + 0x66, 0);
		}
	} else {
		const uint16 gems = READ_LE_UINT16(member + 0x5c);
		if (!gems) message = 10;
		else {
			WRITE_LE_UINT32(member + 0x62, READ_LE_UINT32(member + 0x62) + uint32(gems) * 10);
			WRITE_LE_UINT16(member + 0x5c, 0);
		}
	}
	return tradeMessage(message);
}

bool Caves::tradeMessage(uint message) {
	ScriptServices &services = scripts();
	static const char *const lines[] = {
		"Come back real soon.", "", "This fountain does not recognize", "hirelings.",
		"You have no gold", "", "Your experience has multiplied", "three-fold.",
		"Was it worth your while?  A gem was", "worth ten experience points to me.",
		"You have no gems.", ""
	};
	services.clearTrainingRegion(0);
	for (int line = 0; line < 2; ++line)
		if (!services.engine.drawPlayWrappedText(lines[message + line], 0, 0, 39, 24, 0, byte(20 + line), 2, services.textColor, 0)) return false;
	g_engine->updateScreen();
	_phase = kNotice;
	return waitKey();
}

bool Caves::handleInput(uint16 key) {
	ScriptServices &services = scripts();
	byte *state = g_engine->playResidentState().data();
	switch (_phase) {
	case kQuestOffer:
	case kQuestChoice:
		return questChoice(key);
	case kDecline: {
		const byte lord = state[0x55c4];
		state[0x393] = lord ? 3 : 9; state[0x394] = lord ? 5 : 10;
		services.refreshBoundary(); state[0x42e] = 1;
		services.drawPlayStatusSeparator();
		return leave();
	}
	case kSpace:
		if (key != ' ') return waitMonster();
		services.drawPlayStatusSeparator();
		return leave();
	case kCircus:
		if (state[uint16(0x482b + key)] & 2) key -= 0x20;
		if (key == 'N') return leave();
		if (key != 'Y') return state[0x39d] ? waitKey() : waitIndoor();
		state[0x42f] = 1;
		services.drawTrainingEscape();
		state[0x430] |= 1;
		services.drawServiceJunctions();
		return showBooths();
	case kBooth:
		if (key == 0x1b) {
			services.drawPlayStatusSeparator();
			return leave();
		}
		return key >= '1' && key <= '7' ? playBooth(key - '1') : waitKey();
	case kPrize:
		return showBooths();
	case kEra:
		return selectEra(key);
	case kX:
	case kY:
		if (key > 15) return waitNumber(_coordinate, 2);
		if (_phase == kX) {
			_x = key;
			_phase = kY;
			_coordinate = Gfx::TextWindowState{0, 0, 39, 24, 25, 22, true};
			return waitNumber(_coordinate, 2);
		}
		state[0x393] = _x;
		state[0x394] = byte(key);
		services.refreshBoundary();
		if (!handleDirtyRegions(state, g_engine->playResidentState().size(), services)) return false;
		state[0x42e] = 1;
		return endDialog();
	case kSlide:
		return finishSlide();
	case kItem:
		state[uint16(0x5ad6 + state[0x393] + state[0x394] * 16)] &= 0x7f;
		state[0x59c8] &= 0x7f;
		return leave();
	case kTrade:
		return tradeMember(key);
	case kNotice:
		return leave();
	}
	return false;
}

} // namespace Views
} // namespace MM2
} // namespace MM
