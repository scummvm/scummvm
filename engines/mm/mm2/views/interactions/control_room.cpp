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
#include "mm/mm2/data/string_bank.h"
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
	Focus focus(*this);
	byte *state = services.engine.playResidentState().data();
	state[0x50ff] = 0xfd;
	services.clearTrainingRegion(0);
	Common::fill(state + 0x9680, state + 0x968b, 0);
	for (uint i = 0; i < 4; ++i) {
		services.setTrainingCursor(1, byte(19 + i));
		services.writeTrainingString(READ_LE_UINT16(state + 0x58b8 + i * 2));
	}
	uint16 key;
	if (!services.animateMonsterInput(key)) return false;
	static const byte monsters[] = {0xff, 0xe1, 0xc2, 0xc1, 0xe0};
	Common::copy(monsters, monsters + sizeof(monsters), state + 0x9680);
	state[0x415] = 0x83;
	Common::fill(state + 0x9685, state + 0x968b, 0);
	if (!services.startPlayEncounter()) return false;
	if (!state[0x509]) { state[0x395] = 1; return true; }
	return visit(services);
}

bool ControlRoom::visit(ScriptServices &services) {
	byte *state = services.engine.playResidentState().data();
	services.selectDisplayPage(0);
	if (!Data::loadStringBank(state, services.engine.playResidentState().size(), 3)) return false;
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
	Gfx::ImageResource image;
	if (!image.loadFile(services.engine.getImageResourceName("endgame"))) return false;
	const Gfx::ImageFrame *frame = image.find(0);
	if (!frame) return false;
	services.engine.drawImageFrame(*frame, 0x40, 0x20);
	services.clearTrainingRegion(0);
	services.engine.drawText(3, 20, "A vaccuum tube sucks the party into", state[0x346], false);
	services.engine.drawText(3, 21, "        the control room...", state[0x346], false);
	g_engine->updateScreen(); services.waitKey(300);
	services.drawTrainingJunctions(); services.clearTrainingRegion(2);
	for (uint i = 0; i < 4; ++i) {
		services.setTrainingCursor(1, byte(17 + i));
		services.writeTrainingString(READ_LE_UINT16(state + 0x58c0 + i * 2));
	}
	services.centeredWindow = Gfx::TextWindowState{0, 0, 39, 24, 1, 21, true};
	byte input[11] = {};
	uint length;
	do { if (!services.readScriptTextLine(input, 10, length)) return false; } while (!length);
	for (uint i = length; i < 10; ++i) input[i] = ' ';
	bool correct = true;
	static const char expected[] = "WAFE      ";
	for (uint i = 0; i < 10; ++i) {
		byte character = input[i];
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
		g_engine->updateScreen(); services.waitKey(300);
		services.engine.drawText(2, 21, "Error, Error!  Computer malfunction.", state[0x346], false);
		services.engine.drawText(2, 22, "    Internal program override...", state[0x346], false);
		g_engine->updateScreen(); services.waitKey(300);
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
		for (;;) {
			services.engine.clearMenu2Cells(28, 22, 38, 22);
			uint entered = 0;
			byte code[9] = {};
			byte key;
			do {
				uint16 polled;
				do {
					if (services.engine.shouldQuit()) return false;
					polled = services.pollKey();
					const uint32 timer = READ_LE_UINT32(state + 0x436);
					services.engine.drawText(15, 0, Common::String::format(" %02u:%02u:%02u ", timer / 60000,
						(timer % 60000) / 1000, (timer % 1000) / 10), state[0x346], false);
					if (!timer) polled = 13;
					else WRITE_LE_UINT32(state + 0x436, timer - 75);
					if (!polled) {
						uint16 spinner = READ_LE_UINT16(state + 0x512);
						if (spinner >= 8) return false;
						services.engine.drawText(28 + entered, 22, Gfx::glyphString(state[0x50a + spinner]), state[0x346], false);
						WRITE_LE_UINT16(state + 0x512, (spinner + 1) == 8 ? 0 : spinner + 1);
						g_engine->updateScreen();
						if (!services.waitScriptTimerTicks(50)) return false;
					}
				} while (!polled);
				services.engine.drawText(28 + entered, 22, " ", state[0x346], false);
				key = byte(polled);
				if ((key == 8 || key == 0xf0) && entered) {
					--entered; services.engine.drawText(28 + entered, 22, " ", state[0x346], false);
				} else if (key >= 0x20 && key <= 0x7f && entered < 8) {
					code[entered] = key;
					services.engine.drawText(28 + entered, 22, Gfx::glyphString(key), state[0x346], false);
					++entered;
				}
				g_engine->updateScreen();
			} while (key != 0x1b && key != 13);
			if (key == 0x1b) entered = 0;
			const bool timeout = READ_LE_UINT32(state + 0x436) == 0;
			bool matched = entered == 8;
			for (uint i = 0; matched && i < 8; ++i) {
				byte value = code[i], expectedValue = state[0x58ae + i];
				if (value >= 'a' && value <= 'z') value -= 'a' - 'A';
				if (expectedValue >= 'a' && expectedValue <= 'z') expectedValue -= 'a' - 'A';
				if (value != expectedValue) matched = false;
			}
			if (timeout) {
				state[0x395] = 3; WRITE_LE_UINT32(state + 0x436, 0);
				return true;
			}
			if (matched) {
				services.selectDisplayPage(1);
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
				services.copyPage(1, 0);
				services.selectDisplayPage(0);
				uint frameIndex = 0;
				uint16 exitKey;
				do {
					const Gfx::ImageFrame *animationFrame = image.find(frameIndex);
					if (!animationFrame) return false;
					services.engine.drawSurface(animationFrame->_surface, 0x10, frameIndex ? 0x23 : 0x0d, &animationFrame->_mask, false);
					g_engine->updateScreen();
					if (!services.waitScriptTimerTicks(75)) return false;
					frameIndex = (frameIndex + 1) % 12;
					exitKey = services.pollKey();
				} while (!exitKey && !services.engine.shouldQuit());
				if (services.engine.shouldQuit() || !services.syncControlRoster()) return false;
				state[0x395] = 2; WRITE_LE_UINT32(state + 0x436, 0);
				return true;
			}
		}
	}
	services.engine.drawText(15, 22, "Incorrect!", state[0x346], false);
	g_engine->updateScreen(); services.waitKey(200);
	state[0x393] = 0; state[0x394] = 0;
	services.refreshBoundary(); state[0x430] = 7;
	if (!Views::handleDirtyRegions(state, services.engine.playResidentState().size(), services)) return false;
	services.selectDisplayPage(0);
	if (state[0x3ce] == 1) services.engine.mapView().drawAutomapPanel();
	WRITE_LE_UINT32(state + 0x436, 0);
	return true;
}

} // namespace Views
} // namespace MM2
} // namespace MM
