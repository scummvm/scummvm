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

#include "mm/mm2/gfx/text.h"
#include "mm/mm2/views/play/script_services.h"
#include "common/algorithm.h"
#include "common/endian.h"
#include "common/str.h"
#include "common/util.h"
#include "mm/mm2/gfx/images.h"
#include "mm/mm2/gfx/text_window.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/utils/random.h"
#include "mm/mm2/views/interactions/control_room.h"
#include "mm/mm2/views/play/map_view.h"
#include "mm/mm2/views/play/modal.h"
#include "mm/mm2/views/play/redraw.h"
#include "mm/mm2/views/rest.h"

namespace MM {
namespace MM2 {
namespace Views {

bool ControlRoom::enter(ScriptServices &services) {
	beginDialog();
	byte *state = services.engine.playResidentState().data();
	state[0x50ff] = 0xfd;
	services.clearTrainingRegion(0);
	Common::fill(state + 0x9680, state + 0x968b, 0);
	for (uint i = 0; i < 4; ++i) {
		services.setTrainingCursor(1, byte(19 + i));
		services.writeTrainingString(READ_LE_UINT16(state + 0x58b8 + i * 2));
	}
	_phase = kEntrance;
	waitMonster();
	return tick();
}

bool ControlRoom::handleInput(uint16 key) {
	ScriptServices &services = scripts();
	byte *state = g_engine->playResidentState().data();
	switch (_phase) {
	case kEntrance: {
		static const byte monsters[] = {0xff, 0xe1, 0xc2, 0xc1, 0xe0};
		Common::copy(monsters, monsters + sizeof(monsters), state + 0x9680);
		state[0x415] = 0x83;
		Common::fill(state + 0x9685, state + 0x968b, 0);
		_phase = kBattle;
		waitChild();
		return services.startPlayEncounter();
	}
	case kBattle:
		if (state[0x509])
			return visit(services);
		state[0x395] = 1;
		return leave();
	case kArrive:
		services.drawTrainingJunctions(); services.clearTrainingRegion(2);
		for (uint i = 0; i < 4; ++i) {
			services.setTrainingCursor(1, byte(17 + i));
			services.writeTrainingString(READ_LE_UINT16(state + 0x58c0 + i * 2));
		}
		services.centeredWindow = Gfx::TextWindowState{0, 0, 39, 24, 1, 21, true};
		_length = 0;
		_phase = kPassword;
		return waitCursor(1, 21);
	case kPassword: {
		bool ended;
		if (!services.editScriptText(key, _answer, 10, _length, ended)) return false;
		if (ended && _length) return checkPassword();
		return waitCursor(services.centeredWindow.column, services.centeredWindow.row);
	}
	case kAccepted:
		services.engine.drawText(2, 21, "Error, Error!  Computer malfunction.", state[0x346], false);
		services.engine.drawText(2, 22, "    Internal program override...", state[0x346], false);
		g_engine->updateScreen();
		_phase = kOverride;
		return waitKeyboard(300);
	case kOverride:
		return beginCipher();
	case kCode:
		return pollCipher();
	case kEnding:
		if (!pollKey())
			return showFrame();
		if (!services.syncControlRoster()) return false;
		state[0x395] = 2;
		WRITE_LE_UINT32(state + 0x436, 0);
		return leave();
	case kRejected:
		state[0x393] = 0; state[0x394] = 0;
		services.refreshBoundary(); state[0x430] = 7;
		if (!Views::handleDirtyRegions(state, services.engine.playResidentState().size(), services)) return false;
		g_engine->getScreen()->selectPage(0);
		if (state[0x3ce] == 1) services.engine.mapView().drawAutomapPanel();
		WRITE_LE_UINT32(state + 0x436, 0);
		return leave();
	}
	return false;
}

bool ControlRoom::visit(ScriptServices &services) {
	byte *state = services.engine.playResidentState().data();
	g_engine->getScreen()->selectPage(0);
	if (!Resources::loadStringBank(state, services.engine.playResidentState().size(), 3)) return false;
	static const uint16 tables[] = {0x58b8, 0x58c0, 0x5892, 0x5846, 0x5868, 0x587e};
	static const byte counts[] = {4, 4, 14, 4, 11, 10};
	uint16 cursor = 0;
	for (uint group = 0; group < ARRAYSIZE(tables); ++group) {
		for (uint i = 0; i < counts[group]; ++i) {
			if (cursor >= 0x960) return false;
			WRITE_LE_UINT16(state + tables[group] + i * 2, 0xa06e + cursor);
			while (cursor < 0x960 && state[0xa06e + cursor++]) {}
		}
	}
	WRITE_LE_UINT16(state + 0x52f2, cursor);
	if (!services.engine.resources().loadImage("endgame", _image)) return false;
	const Gfx::ImageFrame *frame = _image.find(0);
	if (!frame) return false;
	services.engine.drawImageFrame(*frame, 0x40, 0x20);
	services.clearTrainingRegion(0);
	services.engine.drawText(3, 20, "A vaccuum tube sucks the party into", state[0x346], false);
	services.engine.drawText(3, 21, "        the control room...", state[0x346], false);
	g_engine->updateScreen();
	_phase = kArrive;
	return waitKeyboard(300);
}

bool ControlRoom::checkPassword() {
	ScriptServices &services = scripts();
	byte *state = g_engine->playResidentState().data();
	for (uint i = _length; i < 10; ++i) _answer[i] = ' ';
	bool correct = true;
	static const char expected[] = "WAFE      ";
	for (uint i = 0; i < 10; ++i) {
		byte character = _answer[i];
		if (character >= 'a' && character <= 'z') character -= 'a' - 'A';
		if (character != byte(expected[i])) correct = false;
	}
	bool hasFlag = false;
	const int16 count = int16(READ_LE_UINT16(state + 0x426));
	if (count > 8) return false;
	for (int i = 0; i < count; ++i) {
		const uint16 slot = READ_LE_UINT16(state + 0x416 + i * 2);
		if (slot >= 48) return false;
		if (state[0x7e20 + slot * 0x82 + 0x81] & 0x20) { hasFlag = true; break; }
	}
	if (correct && hasFlag) {
		services.clearTrainingRegion(2);
		services.engine.drawText(5, 18, "         Thank you.", state[0x346], false);
		services.engine.drawText(5, 19, "Recalculating trajectory now...", state[0x346], false);
		g_engine->updateScreen();
		_phase = kAccepted;
		return waitKeyboard(300);
	}
	services.engine.drawText(15, 22, "Incorrect!", state[0x346], false);
	g_engine->updateScreen();
	_phase = kRejected;
	return waitKeyboard(200);
}

bool ControlRoom::beginCipher() {
	ScriptServices &services = scripts();
	byte *state = g_engine->playResidentState().data();
	services.clearTrainingRegion(4);
	services.engine.drawCharacterFrame(state[0x345]);
	for (uint i = 0; i < 14; ++i) {
		services.setTrainingCursor(1, byte(i + 2));
		services.writeTrainingString(READ_LE_UINT16(state + 0x5892 + i * 2));
	}
	bool used[26] = {};
	ResidentRandom rng(READ_LE_UINT16(state + 0x4a14));
	for (uint i = 0; i < 26; ++i) {
		uint16 roll;
		do { if (!rng.range(1, 26, roll)) return false; } while (used[roll - 1]);
		used[roll - 1] = true; state[0x584e + i] = byte(roll - 1);
	}
	WRITE_LE_UINT16(state + 0x4a14, rng.seed());
	auto encode = [&](byte character) {
		if (state[0x482b + character] & 1) return byte(state[0x580d + character] + 'A');
		if (state[0x482b + character] & 2) return byte(state[0x57ed + character] + 'a');
		return character;
	};
	for (uint i = 0; i < 4; ++i) {
		uint16 text = READ_LE_UINT16(state + 0x5846 + i * 2);
		services.setTrainingCursor(1, byte(i + 17));
		while (state[text]) { services.writeTrainingCharacter(encode(state[text])); ++text; }
	}
	services.engine.drawText(1, 22, "Answer= Preamble     Code=", state[0x346], false);
	static const char answer[] = "Preamble";
	for (uint i = 0; i < 8; ++i) state[0x58ae + i] = encode(byte(answer[i]));
	state[0x58b6] = 0;
	WRITE_LE_UINT32(state + 0x436, 900000);
	_length = 0;
	services.engine.clearMenu2Cells(28, 22, 38, 22);
	_phase = kCode;
	return waitTicks(0);
}

bool ControlRoom::pollCipher() {
	ScriptServices &services = scripts();
	byte *state = g_engine->playResidentState().data();
	uint16 polled = pollKey();
	const uint32 timer = READ_LE_UINT32(state + 0x436);
	services.engine.drawText(15, 0, Common::String::format(" %02u:%02u:%02u ", timer / 60000,
		(timer % 60000) / 1000, (timer % 1000) / 10), state[0x346], false);
	if (!timer) polled = 13;
	else WRITE_LE_UINT32(state + 0x436, timer - 75);
	if (!polled) {
		uint16 spinner = READ_LE_UINT16(state + 0x512);
		if (spinner >= 8) return false;
		services.engine.drawText(28 + _length, 22, Gfx::glyphString(state[0x50a + spinner]), state[0x346], false);
		WRITE_LE_UINT16(state + 0x512, (spinner + 1) == 8 ? 0 : spinner + 1);
		g_engine->updateScreen();
		return waitTicks(50);
	}
	services.engine.drawText(28 + _length, 22, " ", state[0x346], false);
	const byte key = byte(polled);
	if ((key == 8 || key == 0xf0) && _length) {
		--_length; services.engine.drawText(28 + _length, 22, " ", state[0x346], false);
	} else if (key >= 0x20 && key <= 0x7f && _length < 8) {
		_answer[_length] = key;
		services.engine.drawText(28 + _length, 22, Gfx::glyphString(key), state[0x346], false);
		++_length;
	}
	g_engine->updateScreen();
	if (key != 0x1b && key != 13)
		return waitTicks(0);
	if (key == 0x1b) _length = 0;
	const bool timeout = READ_LE_UINT32(state + 0x436) == 0;
	bool matched = _length == 8;
	for (uint i = 0; matched && i < 8; ++i) {
		byte value = _answer[i], expectedValue = state[0x58ae + i];
		if (value >= 'a' && value <= 'z') value -= 'a' - 'A';
		if (expectedValue >= 'a' && expectedValue <= 'z') expectedValue -= 'a' - 'A';
		if (value != expectedValue) matched = false;
	}
	if (timeout) {
		state[0x395] = 3; WRITE_LE_UINT32(state + 0x436, 0);
		return leave();
	}
	if (matched)
		return showScore();
	services.engine.clearMenu2Cells(28, 22, 38, 22);
	_length = 0;
	return waitTicks(0);
}

bool ControlRoom::showScore() {
	ScriptServices &services = scripts();
	byte *state = g_engine->playResidentState().data();
	const int16 count = int16(READ_LE_UINT16(state + 0x426));
	if (count > 8) return false;
	g_engine->getScreen()->selectPage(1);
	uint32 score = 0;
	for (int i = 0; i < count; ++i) {
		const uint16 slot = READ_LE_UINT16(state + 0x416 + i * 2);
		if (slot >= 48) return false;
		byte *member = state + 0x7e20 + slot * 0x82;
		if (!(member[0x81] & 8)) {
			member[0x81] |= 8;
			WRITE_LE_UINT32(member + 0x62, READ_LE_UINT32(member + 0x62) + 50000000U);
		}
		score += READ_LE_UINT32(member + 0x62);
	}
	services.engine.drawCharacterFrame(state[0x345]);
	services.clearTrainingRegion(3);
	for (uint i = 0; i < 11; ++i) {
		services.setTrainingCursor(15, byte(i + 1));
		services.writeTrainingString(READ_LE_UINT16(state + 0x5868 + i * 2));
	}
	for (uint i = 0; i < 10; ++i) {
		services.setTrainingCursor(1, byte(i + 13));
		services.writeTrainingString(READ_LE_UINT16(state + 0x587e + i * 2));
	}
	services.setTrainingCursor(13, 13); services.writeTrainingNumber(READ_LE_UINT16(state + 0x410));
	services.setTrainingCursor(25, 13); services.writeTrainingNumber(READ_LE_UINT16(state + 0x412));
	services.setTrainingCursor(21, 14); services.writeTrainingGold(score);
	const byte border = state[0x33e];
	services.engine.drawText(1, 1, Gfx::glyphString(0x10), border, false);
	services.engine.drawText(14, 1, Gfx::glyphString(0x11), border, false);
	services.engine.drawText(1, 12, Gfx::glyphString(0x12), border, false);
	services.engine.drawText(14, 12, Gfx::glyphString(0x13), border, false);
	for (uint column = 2; column < 14; ++column) {
		services.engine.drawText(column, 1, Gfx::glyphString(0x0e), border, false);
		services.engine.drawText(column, 12, Gfx::glyphString(0x0f), border, false);
	}
	for (uint row = 2; row < 12; ++row) {
		services.engine.drawText(1, row, Gfx::glyphString(0x14), border, false);
		services.engine.drawText(14, row, Gfx::glyphString(0x15), border, false);
	}
	g_engine->getScreen()->copyPage(1, 0);
	g_engine->getScreen()->selectPage(0);
	_frame = 0;
	_phase = kEnding;
	return showFrame();
}

bool ControlRoom::showFrame() {
	const Gfx::ImageFrame *frame = _image.find(_frame);
	if (!frame) return false;
	g_engine->drawSurface(frame->_surface, 0x10, _frame ? 0x23 : 0x0d, &frame->_mask, false);
	g_engine->updateScreen();
	_frame = (_frame + 1) % 12;
	return waitTicks(75);
}

bool ControlRoom::leave() {
	_image.clear();
	return endDialog();
}

} // namespace Views
} // namespace MM2
} // namespace MM
