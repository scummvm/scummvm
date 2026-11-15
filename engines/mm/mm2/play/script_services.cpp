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

#include "common/config-manager.h"
#include "common/events.h"
#include "common/file.h"
#include "common/rendermode.h"
#include "common/str.h"
#include "common/system.h"
#include "engines/util.h"
#include "graphics/fonts/dosfont.h"
#include "graphics/managed_surface.h"
#include "graphics/framelimiter.h"
#include "mm/mm2/console.h"
#include "mm/mm2/formats/event_script.h"
#include "mm/mm2/formats/images.h"
#include "mm/mm2/formats/monster_record.h"
#include "mm/mm2/formats/sound_effect.h"
#include "mm/mm2/formats/spellcasting.h"
#include "mm/mm2/formats/text_input.h"
#include "mm/mm2/formats/wrapped_text.h"
#include "mm/mm2/formats/text_window.h"
#include "mm/mm2/gfx/gfx.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/sound.h"
#include "mm/mm2/timing.h"
#include "mm/mm2/views/views.h"
#include <functional>
#include "mm/mm2/play/play_services.h"

namespace MM {
namespace MM2 {

bool ScriptServices::mixDosClock() {
	engine._residentSeed = READ_LE_UINT16(&engine._playResidentState[0x4a14]);
	engine.mixResidentSeedWithClock();
	WRITE_LE_UINT16(&engine._playResidentState[0x4a14], engine._residentSeed);
	return true;
}

void ScriptServices::resetViewport() {
	freeMonsterFrames();
	WRITE_LE_UINT16(&engine._playResidentState[0x386], 0);
	WRITE_LE_UINT16(&engine._playResidentState[0x388], 0);
}

void ScriptServices::reloadMapResources() {
	if (engine._playResidentState[0x398] && !reloadResources())
		error("MM2: Reloading released play resources is not implemented");
	engine._playResidentState[0x398] = 0;
}

void ScriptServices::copyPlayView() {
	g_engine->getScreen()->copyRectToSurface((const byte *)engine._playDisplayPage.getBasePtr(8, 8),
		engine._playDisplayPage.pitch, 8, 8, 0xd0, 0x78);
	g_engine->updateScreen();
}

void ScriptServices::drawCenteredMessage(const char *message) {
	const byte border = engine._renderMode == Common::kRenderCGA ? 2 : 4;
	const byte color = engine._renderMode == Common::kRenderCGA ? 3 : 15;
	textColor = color;
	engine.drawTextHorizontalBorder(0, 0x27, 0x12, border);
	if (!engine._playResidentState[0x39a]) {
		static const byte columns[] = {0x0c, 0x15, 0x1f};
		for (byte column : columns) {
			engine.drawText(column, 0x10, glyphString(5), border, false);
			engine.drawText(column, 0x12, glyphString(5), border, false);
		}
	}
	engine.clearMenu2Cells(1, 0x11, 0x26, 0x11);
	if (!engine.drawPlayWrappedText(message, 0, 0, 39, 24, 0, 0x11, 2, color, 0, &centeredWindow))
		error("MM2: Could not draw script message in its text window");
	if (!engine._activeDisplayPage)
		g_engine->updateScreen();
}

void ScriptServices::drawMessageAtRow(byte row, const char *message) {
	engine.clearMenu2Cells(1, row, 0x26, 0x16);
	engine.drawText(1, row, message, textColor, false);
	if (!engine._activeDisplayPage)
		g_engine->updateScreen();
}

void ScriptServices::drawServiceJunctions() {
	const byte border = engine._playResidentState[0x33e];
	engine.drawText(0, 0x12, glyphString(0x0b), border, false);
	engine.drawText(0x27, 0x12, glyphString(0x0b), border, false);
	static const byte columns[] = {0x0c, 0x15, 0x1f};
	for (byte column : columns)
		engine.drawText(column, 0x10, glyphString(5), border, false);
	textColor = engine._playResidentState[0x346];
}

void ScriptServices::clearScreenRegion(byte region) {
	static const byte left[] = {1, 1, 1, 1, 0, 1, 1, 15, 1};
	static const byte top[] = {19, 20, 17, 1, 0, 11, 1, 17, 1};
	static const byte right[] = {38, 38, 38, 38, 39, 38, 38, 38, 26};
	static const byte bottom[] = {22, 22, 22, 22, 24, 22, 9, 22, 15};
	if (region >= ARRAYSIZE(left))
		error("MM2: Script screen region %u is not implemented", region);
	engine.clearMenu2Cells(left[region], top[region], right[region], bottom[region]);
}

void ScriptServices::drawOverlayMessage(const char *message) {
	const int difference = 28 - int(Common::String(message).size());
	const byte column = byte(difference >= 0 ? difference / 2 : -((1 - difference) / 2));
	if (!engine.drawPlayWrappedText(message, 0, 0, 39, 24, column, 3, 0, textColor, 0xff))
		error("MM2: Could not draw overlay message in its text window");
	if (!engine._activeDisplayPage)
		g_engine->updateScreen();
}

void ScriptServices::drawMessageBox(const char *message, byte lineCount) {
	const byte half = lineCount >> 1;
	const byte row = half < 5 ? 4 - half : 0;
	const byte color = engine._renderMode == Common::kRenderCGA ? 3 : 15;
	if (!engine.drawPlayWrappedText(message, 4, 3, 0x18, 0x0d, 0, row, 2, color, 0xff))
		error("MM2: Could not draw message box text");
	if (!engine._activeDisplayPage)
		g_engine->updateScreen();
}

void ScriptServices::drawFramedMessage(const char *message) {
	const byte frameColor = engine._playResidentState[0x345];
	engine.drawText(7, 7, glyphString(0x10), frameColor, false);
	for (uint column = 8; column <= 18; ++column)
		engine.drawText(column, 7, glyphString(0x0e), frameColor, false);
	engine.drawText(19, 7, glyphString(0x11), frameColor, false);
	for (uint row = 8; row <= 9; ++row) {
		engine.drawText(7, row, glyphString(0x14), frameColor, false);
		engine.drawText(8, row, "           ", frameColor, false);
		engine.drawText(19, row, glyphString(0x15), frameColor, false);
	}
	engine.drawText(7, 10, glyphString(0x12), frameColor, false);
	for (uint column = 8; column <= 18; ++column)
		engine.drawText(column, 10, glyphString(0x0f), frameColor, false);
	engine.drawText(19, 10, glyphString(0x13), frameColor, false);
	const Common::String stem = glyphString(0x15) + glyphString(0x7e) + glyphString(0x14);
	for (uint row = 11; row <= 13; ++row)
		engine.drawText(12, row, stem, frameColor, 0xff, false);
	const Common::String end = glyphString(0x13) + glyphString(0x7e) + glyphString(0x12);
	engine.drawText(12, 14, end, frameColor, 0xff, false);
	textColor = engine._playResidentState[0x346];
	engine.clearMenu2Cells(8, 8, 18, 9);
	const byte color = engine._renderMode == Common::kRenderCGA ? 3 : 15;
	if (!engine.drawPlayWrappedText(message, 8, 8, 18, 9, 0, 0, 2, color, 0))
		error("MM2: Could not draw framed message text");
	if (!engine._activeDisplayPage)
		g_engine->updateScreen();
}

void ScriptServices::drawPressSpacePrompt() {
	engine.drawText(9, 0x17, "('Space' to continue)", textColor, false);
	if (!engine._activeDisplayPage)
		g_engine->updateScreen();
}

void ScriptServices::drawPlayStatusSeparator() {
	const byte border = engine._playResidentState[0x33e];
	for (uint column = 2; column < 0x26; ++column)
		engine.drawText(column, 0x17, glyphString(5), border, false);
	textColor = engine._playResidentState[0x346];
	if (!engine._activeDisplayPage)
		g_engine->updateScreen();
}

bool ScriptServices::readCenteredNumber(uint16 &number) {
	uint16 flags = READ_LE_UINT16(&engine._playResidentState[0x4964]);
	uint16 frameIndex = READ_LE_UINT16(&engine._playResidentState[0x512]);
	WindowInput input(*this, flags, centeredWindow, textColor, 0);
	byte digits[5] = {};
	uint length = 0;
	for (;;) {
		uint16 key;
		const bool read = Formats::readAnimatedKey(flags, frameIndex, key, input);
		WRITE_LE_UINT16(&engine._playResidentState[0x4964], flags);
		WRITE_LE_UINT16(&engine._playResidentState[0x512], frameIndex);
		if (!read) return false;
		const Formats::TextInputAction action = Formats::processNumericInput(key, digits, 4, length, number);
		if (action == Formats::kTextAppend) {
			if (!input.writeCharacter(byte(key))) return false;
		} else if (action == Formats::kTextErase) {
			if (!centeredWindow.eraseCharacters(1, input)) return false;
		} else if (action == Formats::kTextCancel || action == Formats::kTextComplete) {
			return true;
		}
	}
}

bool ScriptServices::readPromptInput(Formats::PromptInputMode mode, uint16 &key) {
	if (mode == Formats::kPromptAnimationStep)
		return animateMonsterInput(key);
	if (mode == Formats::kPromptIndoorAnimation)
		return animateInput(key);
	if (mode == Formats::kPromptOutdoorPoll) {
		key = engine.pollPlayKeyboard();
		return !engine.shouldQuit();
	}
	return false;
}

bool ScriptServices::waitScriptTimerTicks(uint16 ticks) {
	const uint32 deadline = g_system->getMillis() + timerTicksToMillis(ticks);
	while (!engine.shouldQuit() && g_system->getMillis() < deadline)
		g_engine->sleepMillis(1);
	return !engine.shouldQuit();
}

bool ScriptServices::writeScriptTextSpace() {
	uint16 flags = READ_LE_UINT16(&engine._playResidentState[0x4964]);
	WindowInput input(*this, flags, centeredWindow, textColor, 0);
	return input.writeCharacter(' ');
}

bool ScriptServices::readScriptTextLine(byte *buffer, uint maxLength, uint &length) {
	if (!buffer) return false;
	uint16 flags = READ_LE_UINT16(&engine._playResidentState[0x4964]);
	uint16 frameIndex = READ_LE_UINT16(&engine._playResidentState[0x512]);
	WindowInput input(*this, flags, centeredWindow, textColor, 0);
	length = 0;
	for (;;) {
		uint16 key;
		const bool read = Formats::readAnimatedKey(flags, frameIndex, key, input);
		WRITE_LE_UINT16(&engine._playResidentState[0x4964], flags);
		WRITE_LE_UINT16(&engine._playResidentState[0x512], frameIndex);
		if (!read) return false;
		const uint previousLength = length;
		const Formats::TextInputAction action = Formats::processTextInputKey(byte(key), buffer, maxLength, length);
		if (action == Formats::kTextAppend) {
			if (!input.writeCharacter(byte(key))) return false;
		} else if (action == Formats::kTextErase) {
			if (!centeredWindow.eraseCharacters(1, input)) return false;
		} else if (action == Formats::kTextCancel) {
			if (!centeredWindow.eraseCharacters(previousLength, input)) return false;
			return true;
		} else if (action == Formats::kTextComplete) {
			return true;
		}
	}
}

bool ScriptServices::runScriptOverlay(byte command) {
	if (engine._playResidentState.size() < 0x10000)
		return false;
	if (command == 1) {
		byte *state = engine._playResidentState.data();
		if (state[0x392] >= 5) return false;
		state[0x430] = 6; clearTrainingRegion(0);
		for (uint i = 0; i < 4; ++i) {
			const uint16 text = READ_LE_UINT16(state + 0x20ba + state[0x392] * 8 + i * 2);
			if (text) { setTrainingCursor(1, 19 + i); writeTrainingString(text); }
		}
		state[0x50ff] = 0xfd; state[0x42f] = 0; g_engine->updateScreen();
		uint16 key;
		do { if (!animateMonsterInput(key)) return false; if (state[uint16(0x482b + key)] & 2) key -= 0x20; }
		while (key != 'Y' && key != 'N');
		if (key == 'N') return Formats::WorldData::handleDirtyRegions(state, engine._playResidentState.size(), *this);
		state[0x42f] = 1;
		const int16 count = int16(READ_LE_UINT16(state + 0x426));
		if (count > 8) return false;
		for (int i = 0; i < count; ++i) {
			const uint16 roster = READ_LE_UINT16(state + 0x416 + i * 2);
			if (roster >= 48) return false;
			state[0x7e2b + roster * 0x82] = state[0x392] + 1;
		}
		state[0x3d4] = state[0x392];
		return selectInnParty(false);
	}
	if (command == 7) return processBrainDetox();
	if (command == 3) return processTavern();
	if (command == 4 || command == 5) return processTempleVisit(command == 5);
	if (command == 6) return processSmithShop();
	if (command == 8) return processBrainArena();
	if (command == 0xfd) {
		if (!processControlEncounter()) return false;
		byte *state = engine._playResidentState.data();
		if (state[0x395] == 2) {
			state[0x392] = state[0x3d4];
			return selectInnParty(2);
		}
		if (state[0x395] == 3) return resumeControlDeath();
		state[0x395] = 1;
		return true;
	}
	if (command == 0xe2) return processCavesJoke();
	if (command == 0xc9 || command == 0xca) return processCavesQuest(command - 0xc9);
	if (command == 0x64) return processCavesCircus();
	if (command == 0xcf) return processCavesWayback();
	if (command == 0x7e) return processCavesTeleport();
	if (command == 0x80) return processCavesSlide();
	if (command >= 0x81 && command <= 0x83) return processCavesItem(command - 0x81);
	if (command == 0x7f) {
		byte *state = engine._playResidentState.data();
		for (uint i = 0; i < 11; ++i) state[0x9680 + i] = 0;
		state[0x508] = 0;
		Formats::ResidentRandom rng(READ_LE_UINT16(state + 0x4a14));
		uint16 roll;
		if (!rng.range(1, 16, roll)) return false;
		WRITE_LE_UINT16(state + 0x4a14, rng.seed());
		const int16 count = int16(READ_LE_UINT16(state + 0x426));
		if (count > 8) return false;
		for (int i = 0; i < count; ++i) state[0x9680 + i] = byte(roll - 1 + state[0x394] * 16);
		return beginEncounter();
	}
	if (command >= 0xcb && command <= 0xce) return processCavesTrade(command);
	if (command != 2) return false;
	const byte *resident = engine._playResidentState.data();
	const byte town = resident[0x392];
	if (!READ_LE_UINT16(resident + 0x2e3c + town * 8) ||
			!READ_LE_UINT16(resident + 0x2f0e + town * 2) || !READ_LE_UINT16(resident + 0x4a0))
		return false;
	return Formats::WorldData::processTrainingHall(engine._playResidentState.data(),
		engine._playResidentState.size(), *this);
}

bool ScriptServices::processControlEncounter() {
	byte *state = engine._playResidentState.data();
	state[0x50ff] = 0xfd;
	clearTrainingRegion(0);
	Common::fill(state + 0x9680, state + 0x968b, 0);
	for (uint i = 0; i < 4; ++i) {
		setTrainingCursor(1, byte(19 + i));
		writeTrainingString(READ_LE_UINT16(state + 0x58b8 + i * 2));
	}
	uint16 key;
	if (!animateMonsterInput(key)) return false;
	static const byte monsters[] = {0xff, 0xe1, 0xc2, 0xc1, 0xe0};
	Common::copy(monsters, monsters + sizeof(monsters), state + 0x9680);
	state[0x415] = 0x83;
	Common::fill(state + 0x9685, state + 0x968b, 0);
	if (!beginEncounter()) return false;
	if (!state[0x509]) { state[0x395] = 1; return true; }
	return processControlRoom();
}

bool ScriptServices::processControlRoom() {
	byte *state = engine._playResidentState.data();
	engine._activeDisplayPage = 0;
	if (!Formats::WorldData::loadStringBank(state, engine._playResidentState.size(), 3)) return false;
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
	Formats::ImageResource image;
	if (!image.loadFile(engine.getImageResourceName("endgame"))) return false;
	const Formats::ImageFrame *frame = image.find(0);
	if (!frame) return false;
	engine.drawSurface(frame->_surface, 0x40, 0x20, &frame->_mask, false);
	clearTrainingRegion(0);
	engine.drawText(3, 20, "A vaccuum tube sucks the party into", state[0x346], false);
	engine.drawText(3, 21, "        the control room...", state[0x346], false);
	g_engine->updateScreen(); engine.waitPlayKeyboard(300);
	drawTrainingJunctions(); clearTrainingRegion(2);
	for (uint i = 0; i < 4; ++i) {
		setTrainingCursor(1, byte(17 + i));
		writeTrainingString(READ_LE_UINT16(state + 0x58c0 + i * 2));
	}
	centeredWindow = Formats::TextWindowState{0, 0, 39, 24, 1, 21, true};
	byte input[11] = {};
	uint length;
	do { if (!readScriptTextLine(input, 10, length)) return false; } while (!length);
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
		clearTrainingRegion(2);
		engine.drawText(5, 18, "         Thank you.", state[0x346], false);
		engine.drawText(5, 19, "Recalculating trajectory now...", state[0x346], false);
		g_engine->updateScreen(); engine.waitPlayKeyboard(300);
		engine.drawText(2, 21, "Error, Error!  Computer malfunction.", state[0x346], false);
		engine.drawText(2, 22, "    Internal program override...", state[0x346], false);
		g_engine->updateScreen(); engine.waitPlayKeyboard(300);
		clearTrainingRegion(4);
		engine.drawWindowRecordFrame(0, 0, 39, 23, state[0x345]);
		for (uint i = 0; i < 14; ++i) {
			setTrainingCursor(1, byte(i + 2));
			writeTrainingString(READ_LE_UINT16(state + 0x5892 + i * 2));
		}
		bool used[26] = {};
		Formats::ResidentRandom rng(READ_LE_UINT16(state + 0x4a14));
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
			setTrainingCursor(1, byte(i + 17));
			while (state[text]) { writeTrainingCharacter(encode(state[text])); ++text; }
		}
		engine.drawText(1, 22, "Answer= Preamble     Code=", state[0x346], false);
		static const char answer[] = "Preamble";
		for (uint i = 0; i < 8; ++i) state[0x58ae + i] = encode(byte(answer[i]));
		state[0x58b6] = 0;
		WRITE_LE_UINT32(state + 0x436, 900000);
		for (;;) {
			engine.clearMenu2Cells(28, 22, 38, 22);
			uint entered = 0;
			byte code[9] = {};
			byte key;
			do {
				uint16 polled;
				do {
					if (engine.shouldQuit()) return false;
					polled = engine.pollPlayKeyboard();
					const uint32 timer = READ_LE_UINT32(state + 0x436);
					engine.drawText(15, 0, Common::String::format(" %02u:%02u:%02u ", timer / 60000,
						(timer % 60000) / 1000, (timer % 1000) / 10), state[0x346], false);
					if (!timer) polled = 13;
					else WRITE_LE_UINT32(state + 0x436, timer - 75);
					if (!polled) {
						uint16 spinner = READ_LE_UINT16(state + 0x512);
						if (spinner >= 8) return false;
						engine.drawText(28 + entered, 22, glyphString(state[0x50a + spinner]), state[0x346], false);
						WRITE_LE_UINT16(state + 0x512, (spinner + 1) == 8 ? 0 : spinner + 1);
						g_engine->updateScreen();
						if (!waitScriptTimerTicks(50)) return false;
					}
				} while (!polled);
				engine.drawText(28 + entered, 22, " ", state[0x346], false);
				key = byte(polled);
				if ((key == 8 || key == 0xf0) && entered) {
					--entered; engine.drawText(28 + entered, 22, " ", state[0x346], false);
				} else if (key >= 0x20 && key <= 0x7f && entered < 8) {
					code[entered] = key;
					engine.drawText(28 + entered, 22, glyphString(key), state[0x346], false);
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
				engine._activeDisplayPage = 1;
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
				engine.drawWindowRecordFrame(0, 0, 39, 23, state[0x345]);
				clearTrainingRegion(3);
				for (uint i = 0; i < 11; ++i) {
					setTrainingCursor(15, byte(i + 1));
					writeTrainingString(READ_LE_UINT16(state + 0x5868 + i * 2));
				}
				for (uint i = 0; i < 10; ++i) {
					setTrainingCursor(1, byte(i + 13));
					writeTrainingString(READ_LE_UINT16(state + 0x587e + i * 2));
				}
				setTrainingCursor(13, 13); writeTrainingNumber(READ_LE_UINT16(state + 0x410));
				setTrainingCursor(25, 13); writeTrainingNumber(READ_LE_UINT16(state + 0x412));
				setTrainingCursor(21, 14); writeTrainingGold(score);
				const byte border = state[0x33e];
				engine.drawText(1, 1, glyphString(0x10), border, false);
				engine.drawText(14, 1, glyphString(0x11), border, false);
				engine.drawText(1, 12, glyphString(0x12), border, false);
				engine.drawText(14, 12, glyphString(0x13), border, false);
				for (uint column = 2; column < 14; ++column) {
					engine.drawText(column, 1, glyphString(0x0e), border, false);
					engine.drawText(column, 12, glyphString(0x0f), border, false);
				}
				for (uint row = 2; row < 12; ++row) {
					engine.drawText(1, row, glyphString(0x14), border, false);
					engine.drawText(14, row, glyphString(0x15), border, false);
				}
				g_engine->getScreen()->copyRectToSurface(static_cast<const byte *>(engine._playDisplayPage.getPixels()),
					engine._playDisplayPage.pitch, 0, 0, engine._playDisplayPage.w, engine._playDisplayPage.h);
				engine._activeDisplayPage = 0;
				uint frameIndex = 0;
				uint16 exitKey;
				do {
					const Formats::ImageFrame *animationFrame = image.find(frameIndex);
					if (!animationFrame) return false;
					engine.drawSurface(animationFrame->_surface, 0x10, frameIndex ? 0x23 : 0x0d, &animationFrame->_mask, false);
					g_engine->updateScreen();
					if (!waitScriptTimerTicks(75)) return false;
					frameIndex = (frameIndex + 1) % 12;
					exitKey = engine.pollPlayKeyboard();
				} while (!exitKey && !engine.shouldQuit());
				if (engine.shouldQuit() || !syncControlRoster()) return false;
				state[0x395] = 2; WRITE_LE_UINT32(state + 0x436, 0);
				return true;
			}
		}
	}
	engine.drawText(15, 22, "Incorrect!", state[0x346], false);
	g_engine->updateScreen(); engine.waitPlayKeyboard(200);
	state[0x393] = 0; state[0x394] = 0;
	refreshBoundary(); state[0x430] = 7;
	if (!Formats::WorldData::handleDirtyRegions(state, engine._playResidentState.size(), *this)) return false;
	engine._activeDisplayPage = 0;
	if (state[0x3ce] == 1) drawOutdoor();
	WRITE_LE_UINT32(state + 0x436, 0);
	return true;
}

bool ScriptServices::processCavesQuest(byte lord) {
	byte *state = engine._playResidentState.data();
	const int16 count = int16(READ_LE_UINT16(state + 0x426));
	if (count < 0 || count > 8 || lord > 1 || !Formats::WorldData::loadResidentItemRecords(state, engine._playResidentState.size())) return false;
	Common::Array<byte> monsters;
	if (!Formats::WorldData::loadMonsterRecords(monsters)) return false;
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
		return findItem(item, member, slot) && Formats::removeBackpackSlot(members[member], 0x82, slot);
	};
	auto drawTextAt = [&](uint column, uint row, uint16 address) {
		setTrainingCursor(column, row); writeTrainingString(address);
	};
	auto drawMonster = [&](byte id) {
		state[0x9680] = id;
		return uint(id + 1) * 26 <= monsters.size() &&
			Formats::decodeEncounterMonster(monsters.data() + id * 26, 26, state, engine._playResidentState.size());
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
			if (!Formats::removeBackpackSlot(members[memberIndex], 0x82, itemSlot)) return false;
		}
		if (!hasItem || character[0x26] >= 0x80) return false;
		character[0x78] = 0;
		const uint32 reward = uint32(READ_LE_UINT16(state + uint16(0x6972 + target * 0x14))) << 3;
		WRITE_LE_UINT32(state + 0x3e70, reward); WRITE_LE_UINT32(character + 0x62, READ_LE_UINT32(character + 0x62) + reward);
		return true;
	};
	state[0x50ff] = 0xfd; state[0x430] = 7; drawServiceJunctions(); clearTrainingRegion(2); state[0x55c4] = lord;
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
		drawTextAt(1, 18, 0x3ebb); drawTextAt(2, 19, 0x3ee2); writeTrainingGold(completionReward); drawTextAt(9, 20, 0x3efe);
	}
	for (int i = 0; i < count; ++i) {
		state[0x55c3] = state[0x55c2] = 0;
		if (grant(members[i])) {
			for (int j = 0; j < count; ++j) grant(members[j]);
			drawTextAt(2, 18, READ_LE_UINT16(state + 0x3e74));
			drawTextAt(4, 19, READ_LE_UINT16(state + 0x3e76));
			if (lord) { if (!drawMonster(state[0x55c2])) return false; writeTrainingString(0x9e0e); }
			else writeTrainingString(uint16(0x6960 + state[0x55c3] * 0x14));
			drawTextAt(3, 20, READ_LE_UINT16(state + 0x3e78));
			drawTextAt(3, 21, READ_LE_UINT16(state + 0x3e7a)); writeTrainingGold(READ_LE_UINT32(state + 0x3e70));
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
			drawTextAt(4, 19, READ_LE_UINT16(state + 0x3e0a)); writeTrainingString(text);
			drawTextAt(5, 20, 0x3f2f); drawTextAt(14, 21, 0x3f4f); foundQuest = true; break;
		}
	}
	bool decline = false;
	if (!activity && !foundQuest) {
		for (uint line = 0; line < 4; ++line) drawTextAt(1, 17 + line, READ_LE_UINT16(state + 0x3dd2 + lord * 8 + line * 2));
		g_engine->updateScreen(); uint16 key;
		do { if (!animateMonsterInput(key)) return false; if (state[uint16(0x482b + key)] & 2) key -= 0x20; } while (key != 'Y' && key != 'N');
		if (key == 'N') decline = true;
		else {
			clearTrainingRegion(2); drawTrainingEscape();
			for (uint line = 0; line < 3; ++line) drawTextAt(2, 18 + line, READ_LE_UINT16(state + 0x3dfa + line * 2));
			drawTextAt(2, 21, lord ? 0x3f78 : 0x3f68); engine.clearMenu2Cells(21, 18, 38, 21);
			for (uint line = 0; line < 4; ++line) drawTextAt(21, 18 + line, READ_LE_UINT16(state + 0x3e00 + line * 2));
			for (;;) {
				g_engine->updateScreen();
				do { if (!animateMonsterInput(key)) return false; if (state[uint16(0x482b + key)] & 2) key -= 0x20; } while (key != 0x1b && (key < 'A' || key > 'D'));
				if (key == 0x1b) { decline = true; break; }
				const uint choice = key - 'A';
				if (choice < 3) {
					Formats::ResidentRandom rng(READ_LE_UINT16(state + 0x4a14)); uint16 roll; byte target;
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
					clearTrainingRegion(2); drawTextAt(1, 18, 0x3e7c); drawTextAt(3, 19, 0x3ea3);
					if (lord) { if (!drawMonster(target)) return false; writeTrainingString(0x9e0e); }
					else writeTrainingString(uint16(0x6960 + target * 0x14));
					for (uint line = 0; line < 2; ++line) drawTextAt(2, 20 + line, READ_LE_UINT16(state + 0x3df2 + lord * 4 + line * 2));
					break;
				}
				uint changed = 0; const byte completeMask = lord ? 0x10 : 8;
				for (int i = 0; i < count; ++i) if (!(members[i][0x7c] & completeMask)) {
					++changed; members[i][0x7c] = (members[i][0x7c] & 0xfe) | 4 | lord;
				}
				if (changed) {
					clearTrainingRegion(2);
					for (uint line = 0; line < 4; ++line) drawTextAt(1, 18 + line, READ_LE_UINT16(state + 0x3de2 + lord * 8 + line * 2));
					break;
				}
			}
		}
	}
	if (!decline) {
		drawPlayStatusSeparator(); drawPressSpacePrompt(); uint16 key;
		do { if (!animateMonsterInput(key)) return false; } while (key != ' ');
	} else {
		clearTrainingRegion(2); drawTextAt(10, 19, 0x3f86); g_engine->updateScreen(); engine.waitPlayKeyboard(100);
		state[0x393] = lord ? 3 : 9; state[0x394] = lord ? 5 : 10;
		refreshBoundary(); state[0x42e] = 1;
	}
	drawPlayStatusSeparator();
	return Formats::WorldData::handleDirtyRegions(state, engine._playResidentState.size(), *this);
}

bool ScriptServices::processSmithShop() {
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
	byte *state = engine._playResidentState.data();
	if (state[0x392] >= 5 || !Formats::WorldData::loadStringBank(state, engine._playResidentState.size(), 2) ||
			!Formats::WorldData::loadResidentItemRecords(state, engine._playResidentState.size())) return false;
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
	clearTrainingRegion(0);
	for (uint line = 0; line < 4; ++line) { setTrainingCursor(1, 19 + line); writeTrainingString(READ_LE_UINT16(state + 0x57da + state[0x392] * 8 + line * 2)); }
	g_engine->updateScreen(); uint16 key; state[0x42f] = 0;
	do { if (!animateMonsterInput(key)) return false; if (state[uint16(0x482b + key)] & 2) key -= 0x20; } while (key != 'Y' && key != 'N');
	if (key == 'Y') {
		if (count <= 0 || selected >= uint(count)) return false;
		state[0x42f] = 1; state[0x430] |= 1; drawServiceJunctions(); clearTrainingRegion(2); drawTrainingEscape();
		engine.drawText(2, 17, " Blacksmith ", 0, textColor, false);
		engine.drawText(2, 19, "Gold=", textColor, false);
		engine.drawText(2, 20, "G-Gather Gold", textColor, false);
		engine.drawText(2, 21, "#-Other Char", textColor, false);
		auto memberFor = [&]() -> byte * {
			const uint16 slot = READ_LE_UINT16(state + 0x416 + selected * 2);
			return slot < 48 ? state + 0x7e20 + slot * 0x82 : nullptr;
		};
		auto drawMember = [&]() {
			byte *member = memberFor(); if (!member) return false;
			WRITE_LE_UINT16(state + 0x583e, uint16(member - state)); WRITE_LE_UINT16(state + 0x57d8, selected);
			setTrainingCursor(2, 18); writeTrainingCharacter('1' + selected); writeTrainingCharacter(')'); writeTrainingString(uint16(member - state));
			engine.clearMenu2Cells(7, 19, 14, 19); setTrainingCursor(7, 19); writeTrainingGold(READ_LE_UINT32(member + 0x66)); return true;
		};
		auto showResult = [&](uint result) {
			clearTrainingRegion(7);
			for (uint i = 0; i < 2; ++i) { setTrainingCursor(18, 19 + i); writeTrainingString(READ_LE_UINT16(state + 0x5814 + (result + i) * 2)); }
			g_engine->updateScreen(); uint16 ignored; return animateMonsterInput(ignored);
		};
		auto readUpper = [&](uint16 &value) {
			if (!animateMonsterInput(value)) return false;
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
			engine.drawText(2, 22, "Select (A-F) ", textColor, false); clearTrainingRegion(7);
			for (uint i = 0; i < 6; ++i) { setTrainingCursor(16, 17 + i); writeTrainingString(READ_LE_UINT16(state + 0x582c + i * 2)); }
			g_engine->updateScreen();
			if (!readUpper(key)) return false;
			if (key == 0x1b) break;
			if (key == 'G') { if (!gatherTrainingGold(selected) || !drawMember()) return false; continue; }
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
				engine.drawText(2, 22, mode == 6 ? "Identify(A-F)" : mode == 5 ? "Sell (A-F)   " : "Buy (A-F)    ", textColor, false);
				clearTrainingRegion(7);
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
					setTrainingCursor(15, 17 + i); writeTrainingCharacter(state[0x5838 + i] & state[0x44be + classId] ? '-' : ' ');
					writeTrainingCharacter('A' + i); writeTrainingCharacter(')'); writeTrainingCharacter(' ');
					if (ids[i]) {
						writeTrainingString(item);
						if (attributes[i] & 0x3f) { setTrainingCursor(31, 17 + i); writeTrainingCharacter('+'); writeTrainingNumber(attributes[i] & 0x3f); }
						setTrainingCursor(34, 17 + i); writeTrainingCharacter('-');
						if (prices[i] >= 1000) { writeTrainingGold(prices[i] / 1000); writeTrainingCharacter('K'); }
						else writeTrainingGold(prices[i]);
					}
				}
				g_engine->updateScreen(); if (!readUpper(key)) return false;
				if (key == 0x1b) break;
				if (key == 'G') { if (!gatherTrainingGold(selected) || !drawMember()) return false; continue; }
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
					clearTrainingRegion(2);
					for (uint i = 0; i < 5; ++i) engine.drawText(2, 17 + i, labels[i], textColor, false);
					setTrainingCursor(13, 17); writeTrainingString(item);
					if (attributesValue & 0x3f) { writeTrainingCharacter('+'); writeTrainingNumber(attributesValue & 0x3f); }
					if (attributesValue >> 6) engine.drawText(20, 20, alignments[attributesValue >> 6], textColor, false);
					const byte forbidden = state[0x5838 + itemIndex];
					setTrainingCursor(20, 18);
					if (!forbidden) {
						for (const char *ch = "( classless )"; *ch; ++ch) writeTrainingCharacter(*ch);
					} else {
						bool written = false;
						for (uint i = 0; i < 8; ++i) if (!(forbidden & state[0x44be + i])) {
							if (written) writeTrainingCharacter(',');
							writeTrainingCharacter(classNames[i]); written = true;
						}
					}
					const byte equipment = state[item + 0x0e];
					engine.drawText(14, 19, equipment == 0xf0 ? "No" : "Yes", textColor, false);
					if (equipment != 0xf0 && (equipment & 15)) {
						engine.drawText(20, 19, Common::String::format("%s+%u", equipmentNames[equipment >> 4],
							(attributesValue & 0x3f) + (equipment & 15)), textColor, false);
					}
					byte effect = state[item + 0x0f];
					engine.drawText(13, 20, effect ? "Yes" : "No", textColor, false);
					if (effect && effect < 0x80 && ((attributesValue & 0x3f) || (effect & 15))) {
						engine.drawText(20, 21, Common::String::format("%s+%u", effectNames[(effect & 0x70) >> 4],
							(effect & 15) + (attributesValue & 0x3f)), textColor, false);
					} else if (effect >= 0x80) {
						effect &= 0x7f; byte school = 'S';
						if (effect > 0x30) { school = 'C'; effect -= 0x30; }
						if (!effect) return false;
						const byte spell = effect - 1; uint level = 0;
						while (level < 8 && spell >= spellBases[level + 1]) ++level;
						engine.drawText(20, 21, Common::String::format("Spell Number %c %u-%u", school, level + 1, spell - spellBases[level] + 1), textColor, false);
					}
					setTrainingCursor(12, 21); writeTrainingNumber(charges[itemIndex]);
					const byte itemId = ids[itemIndex], bonus = attributesValue & 0x3f;
					if (itemId < 0x6f) {
						setTrainingCursor(2, 22);
						const char *label = "Damage = 1-"; while (*label) writeTrainingCharacter(*label++);
						writeTrainingNumber(state[item + 0x10]);
						if (bonus) { writeTrainingCharacter('+'); writeTrainingNumber(bonus); }
					} else if (itemId >= 0x73 && itemId <= 0x9f) {
						setTrainingCursor(2, 22);
						const char *label = "Armor bonus = "; while (*label) writeTrainingCharacter(*label++);
						writeTrainingNumber(byte(bonus + state[item + 0x10]));
					}
					g_engine->updateScreen();
					do { if (!animateMonsterInput(key)) return false; } while (key != 0x1b);
					clearTrainingRegion(2); drawTrainingEscape();
					engine.drawText(2, 17, " Blacksmith ", 0, textColor, false);
					engine.drawText(2, 19, "Gold=", textColor, false);
					engine.drawText(2, 20, "G-Gather Gold", textColor, false);
					engine.drawText(2, 21, "#-Other Char", textColor, false);
					if (!drawMember()) return false;
					continue;
				}
				if (mode == 5) {
					WRITE_LE_UINT32(member + 0x66, READ_LE_UINT32(member + 0x66) + prices[itemIndex]);
					if (!drawMember() || !showResult(0) || !Formats::removeBackpackSlot(member, 0x82, itemIndex)) return false;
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
		drawPlayStatusSeparator();
	}
	return Formats::WorldData::handleDirtyRegions(state, engine._playResidentState.size(), *this);
}

bool ScriptServices::processTavern() {
	static const byte tables[] = {
		10,0,50,0,100,0,232,3,208,7,184,11,200,0,100,0,232,3,136,19,244,1,232,3,
		20,0,50,0,250,0,20,0,250,0,40,0,120,0,40,0,5,0,5,0,20,0,20,0,50,0,100,0,
		2,0,3,0,3,0,3,0,3,0,5,0,5,20,10,10,3,1,100,100,100,100,50,9
	};
	static const uint16 specialties[] = {1,2,4,0x1000,0x2000,0x4000,0x40,0x80,0x100,0x200,0x400,0x800,8,16,32};
	static const uint16 destinations[] = {0x573e,0x5766,0x5722,0x56d2,0x5676,0x56c6,0x577e};
	static const byte counts[] = {20,6,14,40,40,6,30};
	static const byte drinkFields[] = {0x6b,0x6f,0x6d,0x6c,0x71,0x72};
	byte *state = engine._playResidentState.data();
	if (state[0x392] >= 5 || !Formats::WorldData::loadStringBank(state, engine._playResidentState.size(), 1)) return false;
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
	clearDrinks(); state[0x50ff] = 0xfd; engine._activeDisplayPage = 0;
	clearTrainingRegion(0);
	const int16 count = int16(READ_LE_UINT16(state + 0x426));
	if (count <= 0 || count > 8) return false;
	uint selected = 0;
	while (selected < uint(count) && int16(READ_LE_UINT16(state + 0x416 + selected * 2)) >= 24) ++selected;
	if (selected >= uint(count)) return false;
	for (uint line = 0; line < 3; ++line) {
		setTrainingCursor(1, 19 + line); writeTrainingString(READ_LE_UINT16(state + 0x573e + state[0x392] * 8 + line * 2));
	}
	if (state[0x392] != 1) { setTrainingCursor(1, 22); writeTrainingString(READ_LE_UINT16(state + 0x5744 + state[0x392] * 8)); }
	g_engine->updateScreen();
	uint16 key;
	state[0x42f] = 0;
	do { if (!animateMonsterInput(key)) return false; if (state[uint16(0x482b + key)] & 2) key -= 0x20; }
	while (key != 'Y' && key != 'N');
	state[0x430] |= 6;
	if (key == 'Y') {
		state[0x42f] = 1; state[0x430] |= 1;
		drawServiceJunctions(); drawTrainingEscape(); clearTrainingRegion(2);
		engine.drawText(2, 17, "   Tavern   ", 0, textColor, false);
		engine.drawText(2, 20, "G-Gather Gold", textColor, false);
		engine.drawText(2, 21, "#-Other Char", textColor, false);
		auto record = [&]() -> byte * {
			const uint16 slot = READ_LE_UINT16(state + 0x416 + selected * 2);
			return slot < 48 ? state + 0x7e20 + slot * 0x82 : nullptr;
		};
		auto drawCharacter = [&]() {
			byte *member = record(); if (!member) return false;
			const uint16 offset = uint16(member - state);
			setTrainingCursor(2, 18); writeTrainingCharacter('1' + selected); writeTrainingCharacter(')'); writeTrainingString(offset);
			engine.drawText(2, 19, "Gold=         ", textColor, false);
			setTrainingCursor(7, 19); writeTrainingGold(READ_LE_UINT32(member + 0x66));
			return true;
		};
		auto showPair = [&](uint16 pair, byte column) {
			clearTrainingRegion(7);
			for (uint line = 0; line < 2; ++line) {
				setTrainingCursor(column, 19 + line); writeTrainingString(READ_LE_UINT16(state + pair + line * 2));
			}
			g_engine->updateScreen(); uint16 ignored; return animateMonsterInput(ignored);
		};
		auto showResult = [&](uint index) { return showPair(0x5722 + index * 2, 18); };
		auto spend = [&](byte *member, uint32 price) {
			const uint32 gold = READ_LE_UINT32(member + 0x66);
			if (gold < price) return false;
			WRITE_LE_UINT32(member + 0x66, gold - price);
			engine.clearMenu2Cells(7, 19, 15, 19); setTrainingCursor(7, 19); writeTrainingGold(gold - price);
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
			Formats::ResidentRandom rng(READ_LE_UINT16(state + 0x4a14));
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
				engine.drawText(2, 22, "Select (A-E)", textColor, false); clearTrainingRegion(7);
				for (uint i = 0; i < 6; ++i) { setTrainingCursor(16, 17 + i); writeTrainingString(READ_LE_UINT16(state + 0x5766 + i * 2)); }
				setTrainingCursor(33, 18); writeTrainingNumber(READ_LE_UINT16(state + 0x4226 + state[0x392] * 2)); writeTrainingCharacter(')');
			}
			refreshMenu = true; g_engine->updateScreen();
			if (!animateMonsterInput(key)) return false;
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
				engine.drawText(2, 22, drinks ? "Buy (A-F)   " : "Buy (A-C)   ", textColor, false);
				for (;;) {
					member = record(); if (!member) return false;
					if (redraw) {
						clearTrainingRegion(7);
						if (drinks) {
							for (uint i = 0; i < 6; ++i) { setTrainingCursor(16, 17 + i); writeTrainingString(READ_LE_UINT16(state + 0x56c6 + i * 2)); writeTrainingNumber(READ_LE_UINT16(state + 0x4230 + i * 2)); }
						} else {
							for (uint i = 0; i < 3; ++i) {
								for (uint line = 0; line < 2; ++line) { setTrainingCursor(16, 17 + i * 2 + line); writeTrainingString(READ_LE_UINT16(state + 0x577e + state[0x392] * 12 + i * 4 + line * 2)); }
								setTrainingCursor(34, 18 + i * 2); writeTrainingNumber(READ_LE_UINT16(state + 0x4208 + state[0x392] * 6 + i * 2));
							}
						}
					}
					redraw = true; g_engine->updateScreen();
					if (!animateMonsterInput(key)) return false;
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
						if (key == 'G') { if (!gatherTrainingGold(selected) || !spend(member, 0)) return false; }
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
				if (key == 'G') { if (!gatherTrainingGold(selected) || !spend(member, 0)) return false; }
				else if (key >= '1' && key < '1' + count && uint(key - '1') != selected) {
					const uint next = key - '1';
					if (int16(READ_LE_UINT16(state + 0x416 + next * 2)) < 24) { clearDrinks(); selected = next; refreshCharacter = true; }
				}
			}
		}
		drawPlayStatusSeparator();
	}
	return Formats::WorldData::handleDirtyRegions(state, engine._playResidentState.size(), *this);
}

bool ScriptServices::processTempleVisit(bool guild) {
	static const byte templeData[] = {
		1,0,5,0,2,0,3,0,2,0,48,49,53,128,90,94,95,128,62,66,71,128,73,78,85,128,56,59,61,128,
		10,10,129,0,148,165,170,0,68,65,69,0,130,131,138,0,57,67,66,0,0,2,6,9,41,42,44,45,
		21,22,26,28,31,33,35,37,13,14,17,20,10,129,37,65,165,165,170,170,70,130,131,131,
		133,133,133,153,68,66,129,69,7,14,20,26,31,36,40,44,0,0,1,2,4,8,16,32,64,128
	};
	static const byte bases[] = {0,7,14,20,26,31,36,40,44};
	byte *state = engine._playResidentState.data();
	if (state[0x392] >= 5 || !Formats::WorldData::loadStringBank(state, engine._playResidentState.size(), 4)) return false;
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
	if (guild) return processMageGuild();
	for (uint i = 0; i < 3; ++i) {
		const uint16 address = READ_LE_UINT16(state + 0x58d8 + i * 2);
		state[address] = 'D' + i;
		state[uint16(address + 9)] = 'C';
	}
	WRITE_LE_UINT16(state + 0x58c8, 0xffff);
	state[0x50ff] = 0xfd;
	state[0x430] |= 6;
	WRITE_LE_UINT16(state + 0x58e0, 0);
	clearTrainingRegion(0);
	for (uint i = 0; i < 3; ++i) {
		setTrainingCursor(1, 19 + i);
		writeTrainingString(READ_LE_UINT16(state + 0x58fa + state[0x392] * 6 + i * 2));
	}
	g_engine->updateScreen();
	state[0x42f] = 0;
	uint16 key;
	do {
		if (!animateMonsterInput(key)) return false;
		if (state[uint16(0x482b + key)] & 2) key -= 0x20;
	} while (key != 'Y' && key != 'N');
	if (key == 'Y') {
		state[0x42f] = 1;
		state[0x430] |= 1;
		const int16 count = int16(READ_LE_UINT16(state + 0x426));
		if (count <= 0 || count > 8) return false;
		uint selected = 0;
		while (selected < uint(count) && int16(READ_LE_UINT16(state + 0x416 + selected * 2)) >= 24) ++selected;
		if (selected >= uint(count)) return false;
		drawServiceJunctions();
		drawTrainingEscape();
		auto showMessage = [&](uint index) {
			clearTrainingRegion(7);
			for (uint line = 0; line < 4; ++line) {
				setTrainingCursor(16, 18 + line);
				writeTrainingString(READ_LE_UINT16(state + 0x591e + (index + line) * 2));
			}
			g_engine->updateScreen();
			uint16 ignored;
			return animateMonsterInput(ignored);
		};
		for (;;) {
			const uint16 slot = READ_LE_UINT16(state + 0x416 + selected * 2);
			if (slot >= 48) return false;
			byte *member = state + 0x7e20 + slot * 0x82;
			if (slot >= 24) {
				clearTrainingRegion(2);
				const bool changed = member[0x26] || member[0x6a] != member[0x0d] || READ_LE_UINT16(member + 0x5e) < READ_LE_UINT16(member + 0x60);
				member[0x26] = 0;
				member[0x6a] = member[0x0d];
				if (READ_LE_UINT16(member + 0x5e) < READ_LE_UINT16(member + 0x60)) {
					WRITE_LE_UINT16(member + 0x5e, READ_LE_UINT16(member + 0x60));
					WRITE_LE_UINT16(member + 0x74, READ_LE_UINT16(member + 0x60));
				}
				setTrainingCursor(13, 18); writeTrainingCharacter('1' + selected); writeTrainingCharacter(')');
				writeTrainingCharacter(' '); writeTrainingString(uint16(0x7e20 + slot * 0x82));
				engine.drawText(5, 19, changed ? "has been healed.  Select another" : "  is healthy.  Select another", textColor, false);
				engine.drawText(17, 20, "character.", textColor, false);
			} else {
				clearTrainingRegion(2);
				engine.drawText(2, 17, "  Temple  ", 0, textColor, false);
				for (uint i = 0; i < 4; ++i) { setTrainingCursor(2, 19 + i); writeTrainingString(READ_LE_UINT16(state + 0x58ca + i * 2)); }
				clearTrainingRegion(7);
				for (uint i = 0; i < 6; ++i) { setTrainingCursor(19, 17 + i); writeTrainingString(READ_LE_UINT16(state + 0x58d2 + i * 2)); }
				setTrainingCursor(2, 18); writeTrainingCharacter('1' + selected); writeTrainingCharacter(')');
				writeTrainingString(uint16(0x7e20 + slot * 0x82));
				setTrainingCursor(7, 19); writeTrainingGold(READ_LE_UINT32(member + 0x66));
				const uint16 factor = READ_LE_UINT16(state + 0x46a8 + state[0x392] * 2);
				const uint32 level = member[0x71] ? member[0x71] : 1;
				uint32 price[6];
				price[0] = (member[0x26] == 0xff ? 1000 : member[0x26] >= 0x80 ? 100 :
					(member[0x26] || READ_LE_UINT16(member + 0x60) != READ_LE_UINT16(member + 0x5e)) ? 10 : 0) * level * factor;
				price[1] = member[0x0d] == member[0x6a] ? 0 : 100 * level * factor;
				price[2] = uint16(factor * 100);
				byte offered[3];
				for (uint i = 0; i < 3; ++i) {
					const uint index = state[0x392] * 4 + i;
					offered[i] = byte(state[0x46b2 + index] - 48);
					uint spellLevel = 0;
					while (spellLevel < 8 && offered[i] >= bases[spellLevel + 1]) ++spellLevel;
					engine.drawText(31, 20 + i, Common::String::format("%u-%u", spellLevel + 1, offered[i] - bases[spellLevel] + 1), textColor, false);
					const byte code = state[0x46c6 + index];
					price[3 + i] = 0;
					if ((member[0x0f] == 1 || member[0x0f] == 3) && spellLevel + 1 <= member[0x23] && offered[i] < 48 &&
							!(member[0x51 + offered[i] / 8] & (1 << (offered[i] % 8)))) {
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
					engine.drawText(35, 17 + i, amount, textColor, false);
				}
				g_engine->updateScreen();
				for (;;) {
					if (!animateMonsterInput(key)) return false;
					if (state[uint16(0x482b + key)] & 2) key -= 0x20;
					if (key == 'G') {
						if (!gatherTrainingGold(selected)) return false;
						setTrainingCursor(7, 19); writeTrainingGold(READ_LE_UINT32(member + 0x66));
						continue;
					}
					if (key >= 'A' && key <= 'F') {
						const uint index = key - 'A';
						if (index < 3 && !price[index]) continue;
						uint message = 4;
						if (index >= 3 && !price[index]) message = 24;
						else if (index >= 3 && member[0x26]) message = 8;
						else if (READ_LE_UINT32(member + 0x66) < price[index]) message = 12;
						else {
							WRITE_LE_UINT32(member + 0x66, READ_LE_UINT32(member + 0x66) - price[index]);
							if (index == 0) {
								const uint16 hp = READ_LE_UINT16(member + 0x60);
								if (READ_LE_UINT16(member + 0x5e) < hp) { WRITE_LE_UINT16(member + 0x5e, hp); WRITE_LE_UINT16(member + 0x74, hp); }
								member[0x26] = 0; message = 16;
							} else if (index == 1) { member[0x6a] = member[0x0d]; message = 20; }
							else if (index == 2) {
								state[0x3e2] |= state[0x470c + state[0x392]];
								Formats::ResidentRandom rng(READ_LE_UINT16(state + 0x4a14)); uint16 roll;
								if (!rng.range(1, 100, roll)) return false;
								WRITE_LE_UINT16(state + 0x4a14, rng.seed());
								if (state[0x3e2] == 0x1f) { state[0x434] = 0xfe; state[0x6950] = 0xd4; state[0x3e2] = 0; }
								if (int16(roll) > 90) {
									message = 0; state[0x3d5] = 200; state[0x3d6] = state[0x3d7] = 60;
									state[0x3d8] = state[0x3d9] = state[0x3da] = 1; state[0x3db] = 0;
									state[0x3dc] = state[0x3dd] = state[0x3de] = state[0x3df] = 1;
									state[0x3e0] = state[0x3e1] = 200;
									WRITE_LE_UINT16(state + 0x58e0, READ_LE_UINT16(state + 0x58e0) + 1);
								}
							} else member[0x51 + offered[index - 3] / 8] |= 1 << (offered[index - 3] % 8);
						}
						if (!showMessage(message)) return false;
						break;
					}
					if (key == 0x1b || (key >= '1' && key < '1' + count && uint(key - '1') != selected)) break;
				}
				if (key == 0x1b) break;
				if (key >= '1' && key < '1' + count) selected = key - '1';
				continue;
			}
			g_engine->updateScreen();
			do { if (!animateMonsterInput(key)) return false; } while (key != 0x1b && (key < '1' || key >= '1' + count));
			if (key == 0x1b) break;
			selected = key - '1';
		}
		drawPlayStatusSeparator();
	}
	if (!Formats::WorldData::handleDirtyRegions(state, engine._playResidentState.size(), *this)) return false;
	if (int16(READ_LE_UINT16(state + 0x58e0)) != 0) {
		engine._activeDisplayPage = 0; state[0x3ce] = 0;
		drawOutdoor();
	}
	return true;
}

bool ScriptServices::processMageGuild() {
	static const byte bases[] = {0,7,14,20,26,31,36,40,44};
	static const byte townMask[] = {2,4,8,16,32};
	byte *state = engine._playResidentState.data();
	const int16 count = int16(READ_LE_UINT16(state + 0x426));
	if (count < 0 || count > 8 || state[0x392] >= ARRAYSIZE(townMask)) return false;
	WRITE_LE_UINT16(state + 0x58c8, 0xffff);
	bool membership = false;
	for (int i = 0; i < count && !membership; ++i) {
		const uint16 slot = READ_LE_UINT16(state + 0x416 + i * 2);
		if (slot >= 48) return false;
		membership = (state[0x7e20 + slot * 0x82 + 0x79] & townMask[state[0x392]]) != 0;
	}
	for (uint i = 0; i < 3; ++i) {
		const uint16 address = READ_LE_UINT16(state + 0x58d8 + i * 2);
		state[address] = 'A' + i;
		state[uint16(address + 9)] = 'S';
	}
	state[0x50ff] = 0xfd;
	state[0x430] |= 6;
	clearTrainingRegion(0);
	for (uint line = 0; line < 3; ++line) {
		setTrainingCursor(1, 19 + line);
		writeTrainingString(READ_LE_UINT16(state + 0x5956 + state[0x392] * 6 + line * 2));
	}
	g_engine->updateScreen();
	state[0x42f] = 0;
	uint16 key;
	do {
		if (!animateMonsterInput(key)) return false;
		if (state[uint16(0x482b + key)] & 2) key -= 0x20;
	} while (key != 'Y' && key != 'N');
	if (key == 'Y') {
		state[0x42f] = 1;
		state[0x430] |= 1;
		uint selected = 0;
		while (selected < uint(count) && int16(READ_LE_UINT16(state + 0x416 + selected * 2)) >= 24) ++selected;
		if (selected >= uint(count)) return false;
		drawServiceJunctions(); drawTrainingEscape(); clearTrainingRegion(2);
		engine.drawText(2, 17, " Mage Guild ", 0, textColor, false);
		for (uint line = 0; line < 3; ++line) {
			setTrainingCursor(2, 19 + line);
			writeTrainingString(READ_LE_UINT16(state + 0x58ca + line * 2));
		}
		if (membership) engine.drawText(2, 22, "Learn (A-D)", textColor, false);
		bool redraw = true;
		byte offered[4] = {};
		uint32 prices[4] = {};
		for (;;) {
			const uint16 slot = READ_LE_UINT16(state + 0x416 + selected * 2);
			if (slot >= 48) return false;
			byte *member = state + 0x7e20 + slot * 0x82;
			if (redraw) {
				redraw = false; clearTrainingRegion(7);
				if (!membership) {
					for (uint line = 0; line < 3; ++line) {
						setTrainingCursor(17, 18 + line);
						writeTrainingString(READ_LE_UINT16(state + 0x5918 + line * 2));
					}
				} else {
					for (uint i = 0; i < 4; ++i) {
						setTrainingCursor(20, 18 + i);
						writeTrainingString(READ_LE_UINT16(state + 0x58d2 + (i + 3) * 2));
						const uint table = state[0x392] * 4 + i;
						offered[i] = state[0x46da + table];
						uint level = 0;
						while (level < 8 && offered[i] >= bases[level + 1]) ++level;
						engine.drawText(31, 18 + i, Common::String::format("%u-%u", level + 1, offered[i] - bases[level] + 1), textColor, false);
						const byte code = state[0x46ee + table];
						prices[i] = 0;
						if ((member[0x0f] == 2 || member[0x0f] == 4) && level + 1 <= member[0x23] && offered[i] < 48 &&
								!(member[0x51 + offered[i] / 8] & (1 << (offered[i] % 8)))) {
							prices[i] = code & 0x1f;
							if (code & 0x20) prices[i] *= 10;
							if (code & 0x40) prices[i] *= 100;
							if (code & 0x80) prices[i] *= 1000;
						}
						WRITE_LE_UINT32(state + 0x58e2 + i * 4, prices[i]);
						const Common::String amount = !prices[i] ? "---" : prices[i] < 1000 ?
							Common::String::format("%u", prices[i]) : Common::String::format("%uK", prices[i] / 1000);
						engine.drawText(35, 18 + i, amount, textColor, false);
					}
				}
			}
			if (selected != READ_LE_UINT16(state + 0x58c8)) {
				WRITE_LE_UINT16(state + 0x58c8, selected);
				setTrainingCursor(2, 18); writeTrainingCharacter('1' + selected); writeTrainingCharacter(')');
				writeTrainingString(uint16(0x7e20 + slot * 0x82));
				engine.clearMenu2Cells(7, 19, 16, 19);
				setTrainingCursor(7, 19); writeTrainingGold(READ_LE_UINT32(member + 0x66));
			}
			g_engine->updateScreen();
			if (!animateMonsterInput(key)) return false;
			if (state[uint16(0x482b + key)] & 2) key -= 0x20;
			if (key == 0x1b) break;
			if (key >= 'A' && key <= 'D') {
				if (!membership) continue;
				const uint index = key - 'A';
				uint message = 4;
				if (!prices[index]) message = 24;
				else if (member[0x26]) message = 8;
				else if (READ_LE_UINT32(member + 0x66) < prices[index]) message = 12;
				else {
					WRITE_LE_UINT32(member + 0x66, READ_LE_UINT32(member + 0x66) - prices[index]);
					member[0x51 + offered[index] / 8] |= 1 << (offered[index] % 8);
				}
				clearTrainingRegion(7);
				for (uint line = 0; line < 4; ++line) {
					setTrainingCursor(16, 18 + line);
					writeTrainingString(READ_LE_UINT16(state + 0x591e + (message + line) * 2));
				}
				g_engine->updateScreen();
				uint16 ignored;
				if (!animateMonsterInput(ignored)) return false;
				if (key != 'D') WRITE_LE_UINT16(state + 0x58c8, 0xffff);
				redraw = true;
			} else if (key == 'G') {
				if (!gatherTrainingGold(selected)) return false;
				engine.clearMenu2Cells(7, 19, 16, 19);
				setTrainingCursor(7, 19); writeTrainingGold(READ_LE_UINT32(member + 0x66));
			} else if (key >= '1' && key < '1' + count && uint(key - '1') != selected) {
				const uint next = key - '1';
				if (int16(READ_LE_UINT16(state + 0x416 + next * 2)) < 24) { selected = next; redraw = true; }
			}
		}
		drawPlayStatusSeparator();
	}
	return Formats::WorldData::handleDirtyRegions(state, engine._playResidentState.size(), *this);
}

bool ScriptServices::processCavesJoke() {
	byte *state = engine._playResidentState.data();
	if (!Formats::WorldData::loadStringBank(state, engine._playResidentState.size(), 0)) return false;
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
	clearTrainingRegion(0);
	for (uint i = 0; i < 4; ++i) {
		const uint16 pointerAddress = uint16(firstPointer + i * 2);
		if (pointerAddress == 0xffff) return false;
		const uint16 line = READ_LE_UINT16(state + pointerAddress);
		if (!engine.drawPlayWrappedText(reinterpret_cast<const char *>(state + line), 0, 0, 39, 24,
				1, byte(19 + i), 0, textColor, 0)) return false;
	}
	drawPressSpacePrompt();
	uint16 key;
	do { if (!animateMonsterInput(key)) return false; } while (key != ' ');
	drawPlayStatusSeparator();
	return Formats::WorldData::handleDirtyRegions(state, engine._playResidentState.size(), *this);
}

bool ScriptServices::readKeyRange(byte first, byte last, uint16 &key) {
	do {
		if (engine.shouldQuit()) return false;
		key = byte(engine.pollPlayKeyboard());
		if (!key) g_engine->sleepMillis(1);
	} while (key != 0x1b && (key < first || key > last));
	return true;
}

bool ScriptServices::readAnimatedKeyRange(byte column, byte row, byte first, byte last, uint16 &key) {
	Formats::TextWindowState window{0, 0, 39, 24, column, row, true};
	uint16 flags = READ_LE_UINT16(&engine._playResidentState[0x4964]);
	uint16 frameIndex = READ_LE_UINT16(&engine._playResidentState[0x512]);
	WindowInput input(*this, flags, window, textColor, 0);
	do {
		const bool read = Formats::readAnimatedKey(flags, frameIndex, key, input);
		WRITE_LE_UINT16(&engine._playResidentState[0x4964], flags);
		WRITE_LE_UINT16(&engine._playResidentState[0x512], frameIndex);
		if (!read) return false;
		key &= 0xff;
	} while (key != 0x1b && (key < first || key > last));
	return true;
}

bool ScriptServices::processCavesCircus() {
	static const char *const intro[] = {
		"Children's laughter, merry music and", "growls of vicious animals emulate from",
		"cheerfully striped tents.  Game booths", "line the circus grounds.  Play (y/n)?"
	};
	static const char *const menu[] = {
		"Select one:", "", " 1) Test of Strength  5) Sack Race",
		" 2) Kissing Booth     6) Lucky Dice", " 3) Horseshoes        7) Shell Game", " 4) Head Dunk"
	};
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
	byte *state = engine._playResidentState.data();
	const int16 count = int16(READ_LE_UINT16(state + 0x426));
	if (count > 8) return false;
	state[0x430] |= 2;
	clearTrainingRegion(0);
	for (uint i = 0; i < ARRAYSIZE(intro); ++i)
		if (!engine.drawPlayWrappedText(intro[i], 0, 0, 39, 24, 1, byte(19 + i), 0, textColor, 0)) return false;
	g_engine->updateScreen();
	state[0x42f] = 0;
	uint16 key;
	do {
		const Formats::PromptInputMode mode = state[0x39d] ? Formats::kPromptOutdoorPoll : Formats::kPromptIndoorAnimation;
		if (!readPromptInput(mode, key)) return false;
		if (state[uint16(0x482b + key)] & 2) key -= 0x20;
	} while (key != 'Y' && key != 'N');
	if (key == 'Y') {
		state[0x42f] = 1;
		drawTrainingEscape();
		state[0x430] |= 1;
		drawServiceJunctions();
		bool eligible = false;
		for (;;) {
			for (int i = 0; i < count && !eligible; ++i) {
				const uint16 slot = READ_LE_UINT16(state + 0x416 + i * 2);
				if (slot >= 48) return false;
				eligible = (state[0x7e20 + slot * 0x82 + 0x7d] & 2) != 0;
			}
			clearTrainingRegion(2);
			for (uint i = 0; i < ARRAYSIZE(menu); ++i)
				if (!engine.drawPlayWrappedText(menu[i], 0, 0, 39, 24, 2, byte(17 + i), 0, textColor, 0)) return false;
			g_engine->updateScreen();
			if (!readKeyRange('1', '7', key)) return false;
			if (byte(key) == 0x1b) break;
			const byte booth = byte(key) - '1';
			uint message = booth;
			if (eligible) {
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
				eligible = false;
			} else {
				message = booth + 7;
				Formats::ResidentRandom rng(READ_LE_UINT16(state + 0x4a14));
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
			clearTrainingRegion(2);
			if (!engine.drawPlayWrappedText(result[message], 0, 0, 39, 24, 1, 19, 0, textColor, 0)) return false;
			g_engine->updateScreen();
			while (!engine.shouldQuit() && !engine.pollPlayKeyboard()) g_engine->sleepMillis(1);
			if (engine.shouldQuit()) return false;
		}
		drawPlayStatusSeparator();
	}
	return Formats::WorldData::handleDirtyRegions(state, engine._playResidentState.size(), *this);
}

bool ScriptServices::processCavesWayback() {
	static const byte xTable[] = {0, 0, 15, 15, 7, 5, 8, 14};
	static const byte yTable[] = {0, 15, 15, 0, 6, 5, 3, 4};
	static const byte mapTable[] = {15, 5, 33, 40, 11, 37, 6, 38};
	byte *state = engine._playResidentState.data();
	state[0x430] |= 3;
	clearTrainingRegion(0);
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
			if (!engine.drawPlayWrappedText(lines[i], 0, 0, 39, 24, 0, byte(20 + i), 2, textColor, 0)) return false;
		g_engine->updateScreen();
		while (!engine.shouldQuit() && !engine.pollPlayKeyboard()) g_engine->sleepMillis(1);
		return !engine.shouldQuit() && Formats::WorldData::handleDirtyRegions(state, engine._playResidentState.size(), *this);
	}
	engine.drawText(4, 20, "What era do you desire (1-8)?", textColor, false);
	drawTrainingEscape();
	g_engine->updateScreen();
	uint16 key;
	if (!readKeyRange('1', '8', key)) return false;
	drawPlayStatusSeparator();
	if (byte(key) == 0x1b) return true;
	const byte index = byte(key) - '1';
	if (index >= 4) WRITE_LE_UINT16(state + 0x3ca, index + 1);
	state[0x393] = xTable[index];
	state[0x394] = yTable[index];
	if (!Formats::WorldData::transitionPlayMap(mapTable[index], xTable[index], yTable[index],
			state, engine._playResidentState.size(), *this)) return false;
	state[0x430] = 0;
	return Formats::WorldData::handleDirtyRegions(state, engine._playResidentState.size(), *this);
}

bool ScriptServices::processCavesTeleport() {
	byte *state = engine._playResidentState.data();
	state[0x430] |= 6;
	clearTrainingRegion(0);
	engine.drawText(5, 19, "What is the magical location:", textColor, false);
	engine.drawText(5, 21, "       X ( 0-15 ) ?", textColor, false);
	engine.drawText(5, 22, "       Y ( 0-15 ) ?", textColor, false);
	g_engine->updateScreen();
	auto readCoordinate = [&](byte row, uint16 &result) {
		Formats::TextWindowState window{0, 0, 39, 24, 25, row, true};
		uint16 flags = READ_LE_UINT16(state + 0x4964);
		uint16 frameIndex = READ_LE_UINT16(state + 0x512);
		WindowInput input(*this, flags, window, textColor, 0);
		do {
			byte digits[2] = {};
			uint length = 0;
			result = 0;
			for (;;) {
				uint16 key;
				const bool read = Formats::readAnimatedKey(flags, frameIndex, key, input);
				WRITE_LE_UINT16(state + 0x4964, flags);
				WRITE_LE_UINT16(state + 0x512, frameIndex);
				if (!read) return false;
				const Formats::TextInputAction action = Formats::processNumericInput(key, digits, 2, length, result);
				if (action == Formats::kTextAppend) {
					if (!input.writeCharacter(byte(key))) return false;
				} else if (action == Formats::kTextErase) {
					if (!window.eraseCharacters(1, input)) return false;
				} else if (action == Formats::kTextCancel || action == Formats::kTextComplete) break;
			}
		} while (int16(result) > 15);
		return true;
	};
	uint16 x, y;
	if (!readCoordinate(21, x) || !readCoordinate(22, y)) return false;
	state[0x393] = byte(x);
	state[0x394] = byte(y);
	refreshBoundary();
	if (!Formats::WorldData::handleDirtyRegions(state, engine._playResidentState.size(), *this)) return false;
	state[0x42e] = 1;
	return true;
}

bool ScriptServices::processCavesSlide() {
	static const byte sourceX[] = {1, 1, 4, 4, 7, 7, 5, 10, 13, 13};
	static const byte sourceY[] = {13, 2, 5, 10, 2, 13, 10, 10, 2, 13};
	static const byte targetX[] = {1, 1, 4, 4, 7, 7, 10, 10, 13, 13};
	static const byte targetY[] = {14, 1, 4, 11, 1, 14, 4, 11, 1, 14};
	byte *state = engine._playResidentState.data();
	uint index = 0;
	while (index < ARRAYSIZE(sourceX) &&
			(sourceX[index] != state[0x393] || sourceY[index] != state[0x394])) ++index;
	if (index == ARRAYSIZE(sourceX)) return true;
	state[uint16(0x5ad6 + state[0x393] + state[0x394] * 16)] &= 0x7f;
	state[0x59c8] &= 0x7f;
	state[0x393] = targetX[index];
	state[0x394] = targetY[index];
	refreshBoundary();
	state[0x42e] = 1;
	state[0x430] |= 5;
	drawCenteredMessage("Magical slide trap!");
	while (!engine.shouldQuit() && !engine.pollPlayKeyboard()) g_engine->sleepMillis(1);
	if (engine.shouldQuit()) return false;
	const int16 count = int16(READ_LE_UINT16(state + 0x426));
	if (count > 8) return false;
	for (int i = 0; i < count; ++i) {
		const uint16 slot = READ_LE_UINT16(state + 0x416 + i * 2);
		if (slot >= 48) return false;
		byte *member = state + 0x7e20 + slot * 0x82;
		for (uint offset = 0x6a; offset <= 0x73; ++offset) member[offset] >>= 1;
		WRITE_LE_UINT16(member + 0x58, READ_LE_UINT16(member + 0x58) >> 1);
	}
	return Formats::WorldData::handleDirtyRegions(state, engine._playResidentState.size(), *this);
}

bool ScriptServices::processCavesItem(byte rack) {
	static const byte ranges[] = {13, 6, 7};
	static const byte bases[] = {66, 92, 127};
	if (rack >= ARRAYSIZE(ranges)) return false;
	byte *state = engine._playResidentState.data();
	Formats::ResidentRandom rng(READ_LE_UINT16(state + 0x4a14));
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
		clearTrainingRegion(0);
		if (!Formats::WorldData::loadResidentItemRecords(state, engine._playResidentState.size())) return false;
		const uint16 itemOffset = uint16(0x6960 + item * 0x14);
		const Common::String message = Common::String("You have found a ") + reinterpret_cast<const char *>(state + itemOffset);
		if (!engine.drawPlayWrappedText(message.c_str(), 0, 0, 39, 24, 7, 20, 0, textColor, 0)) return false;
		g_engine->updateScreen();
		while (!engine.shouldQuit() && !engine.pollPlayKeyboard()) g_engine->sleepMillis(1);
		if (engine.shouldQuit()) return false;
		state[uint16(0x5ad6 + state[0x393] + state[0x394] * 16)] &= 0x7f;
		state[0x59c8] &= 0x7f;
	}
	return Formats::WorldData::handleDirtyRegions(state, engine._playResidentState.size(), *this);
}

bool ScriptServices::processCavesTrade(byte command) {
	byte *resident = engine._playResidentState.data();
	const int16 count = int16(READ_LE_UINT16(resident + 0x426));
	if (count < 0 || count > 8) return false;
	resident[0x430] |= 2;
	int message = command == 0xcc ? 6 : command == 0xcd ? 8 : 0;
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
		clearTrainingRegion(0);
		const char *first = command == 0xcb ? "Which character shall trade gold" : "Which character shall donate all";
		const char *second = command == 0xcb ? "    for experience (1-8) ?" : "   his or her gems (1-8) ?";
		if (command == 0xce) engine.drawText(9, 20, "Which character (1-8) ?", textColor, false);
		else {
			engine.drawText(4, 20, first, textColor, false);
			engine.drawText(4, 21, second, textColor, false);
		}
		g_engine->updateScreen();
		uint16 key;
		do {
			if (!readKeyRange('1', byte(count + '0'), key)) return false;
		} while (key == 0x1b);
		const uint index = byte(key) - '1';
		const int16 slot = int16(READ_LE_UINT16(resident + 0x416 + index * 2));
		if (slot < 0 || slot >= 48) return false;
		byte *member = resident + 0x7e20 + slot * 0x82;
		if (command == 0xce) {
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
			return true;
		} else if (command == 0xcb) {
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
	}
	static const char *const lines[] = {
		"Come back real soon.", "", "This fountain does not recognize", "hirelings.",
		"You have no gold", "", "Your experience has multiplied", "three-fold.",
		"Was it worth your while?  A gem was", "worth ten experience points to me.",
		"You have no gems.", ""
	};
	clearTrainingRegion(0);
	for (int line = 0; line < 2; ++line)
		if (!engine.drawPlayWrappedText(lines[message + line], 0, 0, 39, 24, 0, byte(20 + line), 2, textColor, 0)) return false;
	g_engine->updateScreen();
	while (!engine.shouldQuit() && !engine.pollPlayKeyboard()) g_engine->sleepMillis(1);
	return !engine.shouldQuit() && Formats::WorldData::handleDirtyRegions(resident, engine._playResidentState.size(), *this);
}

bool ScriptServices::processBrainArena() {
	byte *resident = engine._playResidentState.data();
	resident[0x430] |= 2;
	bool found = false; uint16 record = 0, slot = 0; byte ticket = 0;
	for (uint16 member = 0; int16(member) < int16(READ_LE_UINT16(resident + 0x426)); ++member) {
		if (member >= 8) return false;
		const uint16 roster = READ_LE_UINT16(resident + 0x416 + member * 2);
		if (roster >= 48) return false;
		record = uint16(0x7e20 + roster * 0x82); slot = 0;
		do { ticket = resident[record + 0x3a + slot]; if (ticket > 0xcf && ticket < 0xd4) found = true; }
		while (!found && ++slot < 6);
		if (found) break;
	}
	if (!found) {
		clearTrainingRegion(0);
		setTrainingCursor(2, 20); writeTrainingString(0x4060);
		setTrainingCursor(9, 21); writeTrainingString(0x4085);
	} else {
		resident[0x42f] = byte(ticket + 0x30);
		if (!Formats::removeBackpackSlot(resident + record, 0x82, slot)) return false;
		clearTrainingRegion(0);
		setTrainingCursor(1, 20); writeTrainingString(0x409d);
		setTrainingCursor(9, 21); writeTrainingString(0x40c3);
		byte tier = resident[0x42f];
		const byte townTier = resident[0x4102 + resident[0x392]];
		Formats::ResidentRandom rng(READ_LE_UINT16(resident + 0x4a14));
		uint16 roll;
		if (!rng.range(1, 16, roll)) return false;
		WRITE_LE_UINT16(resident + 0x4a14, rng.seed());
		for (uint16 i = 0; i < 11; ++i) resident[0x9680 + i] = 0;
		const int16 count = int16(READ_LE_UINT16(resident + 0x426));
		if (count > 8) return false;
		for (int16 i = 0; i < count; ++i) resident[0x9680 + i] = byte((tier * 3 + townTier) * 16 + byte(roll));
		resident[0x415] = 0x80;
		if (!beginEncounter()) return false;
		if (!resident[0x509]) resident[0x395] = 1;
		else {
			resident[0x509] = 0;
			if (!Formats::WorldData::clearPendingTreasure(resident, engine._playResidentState.size())) return false;
			tier = byte(ticket + 0x30); byte town = resident[0x392]; if (town > 2) town = 2;
			const uint16 rewardOffset = uint16(0x4108 + tier * 12 + town * 4);
			uint32 reward = READ_LE_UINT32(resident + rewardOffset);
			const uint16 tableIndex = tier * 3 + town;
			for (uint16 i = 0; int16(i) < int16(READ_LE_UINT16(resident + 0x426)); ++i) {
				if (i >= 8) return false;
				const int16 roster = int16(READ_LE_UINT16(resident + 0x416 + i * 2));
				if (roster < 0 || roster >= 48) return false;
				const uint16 member = uint16(0x7e20 + roster * 0x82);
				if (roster < 24) {
					WRITE_LE_UINT32(resident + member + 0x66, READ_LE_UINT32(resident + member + 0x66) + reward);
					reward = 0;
				}
				resident[uint16(member + 0x79 + resident[0x4138 + tableIndex])] |= resident[0x4144 + tableIndex];
			}
			clearTrainingRegion(0); setTrainingCursor(5, 20); writeTrainingString(0x40da);
			writeTrainingGold(READ_LE_UINT32(resident + rewardOffset)); writeTrainingString(0x40ef);
		}
	}
	if (!resident[0x395]) {
		g_engine->updateScreen();
		while (!engine.shouldQuit() && !engine.pollPlayKeyboard()) {}
		if (engine.shouldQuit()) return false;
		if (!Formats::WorldData::handleDirtyRegions(resident, engine._playResidentState.size(), *this)) return false;
	}
	resident[0x59c8] |= 0x80;
	resident[uint16(0x5ad6 + resident[0x393] + resident[0x394] * 16)] |= 0x80;
	return true;
}

bool ScriptServices::processBrainDetox() {
	byte *resident = engine._playResidentState.data();
	auto readRange = [&](byte first, byte last, byte &key) {
		do { if (engine.shouldQuit()) return false; key = byte(engine.pollPlayKeyboard()); }
		while (key != 0x1b && (key < first || key > last));
		return true;
	};
	auto waitFrame = [&]() {
		uint16 key;
		do { if (!animateInput(key)) return false; } while (!key);
		return true;
	};
	if (resident[0x392]) {
		resident[0x430] |= 1;
		const uint16 prompt = READ_LE_UINT16(resident + 0x4100);
		resident[uint16(prompt + 30)] = byte(resident[0x426] + '0');
		drawTrainingEscape();
		drawCenteredMessage(reinterpret_cast<const char *>(resident + prompt));
		byte key;
		if (!readRange('1', resident[uint16(prompt + 30)], key)) return false;
		if (key != 0x1b) {
			trainingColumn = centeredWindow.column; trainingRow = centeredWindow.row;
			writeTrainingCharacter(key);
			const uint16 member = key - '1';
			if (member >= 8) return false;
			const uint16 slot = READ_LE_UINT16(resident + 0x416 + member * 2);
			if (slot >= 48) return false;
			const uint16 record = uint16(0x7e20 + slot * 0x82);
			resident[0x430] |= 2; clearTrainingRegion(0);
			static const uint16 labels[] = {0x4150, 0x415f, 0x416e, 0x417d, 0x418c, 0x419b, 0x41aa, 0x41b9};
			static const byte fields[] = {0x16, 0x1a, 0x17, 0x1b, 0x18, 0x1c, 0x19, 0x1d};
			for (uint16 i = 0; i < 8; ++i) {
				setTrainingCursor(i & 1 ? 22 : 2, byte(19 + i / 2));
				writeTrainingString(labels[i]); writeTrainingNumber(resident[record + fields[i]]);
			}
			g_engine->updateScreen();
			if (!waitFrame()) return false;
		}
		drawPlayStatusSeparator();
	} else {
		resident[0x430] |= 2; clearTrainingRegion(0);
		for (uint16 i = 0; i < 4; ++i) {
			setTrainingCursor(1, byte(i + 19)); writeTrainingString(READ_LE_UINT16(resident + 0x40f8 + i * 2));
		}
		g_engine->updateScreen();
		uint16 key;
		do {
			if (!animateInput(key)) return false;
			if (resident[uint16(0x482b + key)] & 2) key -= 0x20;
		} while (key != 'Y' && key != 'N');
		if (key == 'Y') {
			const uint16 prompt = READ_LE_UINT16(resident + 0x40f6);
			resident[uint16(prompt + 24)] = byte(resident[0x426] + '0');
			clearTrainingRegion(0); setTrainingCursor(6, 20); writeTrainingString(prompt); g_engine->updateScreen();
			byte selected;
			if (!readRange('1', resident[uint16(prompt + 24)], selected)) return false;
			if (selected != 0x1b) {
				const uint16 index = selected - '1';
				if (index >= 8) return false;
				const int16 slot = int16(READ_LE_UINT16(resident + 0x416 + index * 2));
				if (slot < 0 || slot >= 48) return false;
				const uint16 record = uint16(0x7e20 + slot * 0x82);
				clearTrainingCells(1, 20, 38, 20); setTrainingCursor(4, 20);
				if (slot < 24 && READ_LE_UINT32(resident + record + 0x66) < 100) writeTrainingString(0x41c8);
				else {
					const byte skills = resident[record + 0x50];
					if (!Formats::WorldData::removeBrainSkill(resident, engine._playResidentState.size(), record, skills & 15) ||
							!Formats::WorldData::removeBrainSkill(resident, engine._playResidentState.size(), record, skills >> 4)) return false;
					writeTrainingString(0x41e7); resident[record + 0x50] = 0;
				}
				g_engine->updateScreen(); if (!waitFrame()) return false;
			}
		}
	}
	finishTrainingRegions();
	return true;
}

void ScriptServices::writeTrainingString(uint16 offset) {
	const byte *resident = engine._playResidentState.data();
	uint end = offset;
	while (end < engine._playResidentState.size() && resident[end]) ++end;
	if (end == engine._playResidentState.size())
		error("MM2: Unterminated training text at %04x", offset);
	Formats::TextWindowState window;
	const byte color = engine._playResidentState[0x346];
	if (!engine.drawPlayWrappedText(reinterpret_cast<const char *>(resident + offset), 0, 0, 39, 24,
			trainingColumn, trainingRow, 0, trainingHighlight ? 0 : color, trainingHighlight ? color : 0, &window))
		error("MM2: Could not draw training text");
	trainingColumn = window.column;
	trainingRow = window.row;
}

void ScriptServices::writeTrainingCharacter(byte value) {
	const byte color = engine._playResidentState[0x346];
	engine.drawText(trainingColumn, trainingRow, glyphString(value), trainingHighlight ? 0 : color,
		trainingHighlight ? color : 0, false);
	++trainingColumn;
}

void ScriptServices::writeTrainingDecimal(uint32 value) {
	const Common::String text = Common::String::format("%u", value);
	const byte color = engine._playResidentState[0x346];
	Formats::TextWindowState window;
	if (!engine.drawPlayWrappedText(text.c_str(), 0, 0, 39, 24, trainingColumn, trainingRow, 0,
			trainingHighlight ? 0 : color, trainingHighlight ? color : 0, &window))
		error("MM2: Could not draw training number");
	trainingColumn = window.column; trainingRow = window.row;
}

void ScriptServices::clearTrainingCells(byte left, byte top, byte right, byte bottom) {
	engine.clearMenu2Cells(left, top, right, bottom);
}

bool ScriptServices::readTrainingKey(uint16 &key) {
	if (!animateMonsterInput(key)) return false;
	const uint16 classOffset = uint16(0x482b + key);
	if (engine._playResidentState[classOffset] & 2) key -= 0x20;
	return true;
}

bool ScriptServices::trainingStartupPrompt() {
	engine._playResidentState[0x50ff] = 0xfd;
	engine._playResidentState[0x42f] = 0;
	uint16 key;
	do { if (!readTrainingKey(key)) return false; } while (key != 'Y' && key != 'N');
	if (key == 'Y') ++engine._playResidentState[0x42f];
	return true;
}

void ScriptServices::drawTrainingEscape() {
	setTrainingCursor(11, 23);
	writeTrainingString(READ_LE_UINT16(&engine._playResidentState[0x4a0]));
}

bool ScriptServices::readEligibleMember(uint16 &selected) {
	byte *resident = engine._playResidentState.data();
	const uint16 prompt = READ_LE_UINT16(resident + 0x29a8);
	resident[uint16(prompt + 18)] = byte(resident[0x426] + '0');
	drawTrainingEscape();
	drawCenteredMessage(reinterpret_cast<const char *>(resident + prompt));
	for (;;) {
		if (engine.shouldQuit()) return false;
		const byte key = byte(engine.pollPlayKeyboard());
		if (key == 0x1b) { selected = key; break; }
		if (key < '1' || key > '8') continue;
		const uint16 index = key - '1';
		if (int16(index) >= int16(READ_LE_UINT16(resident + 0x426))) continue;
		const uint16 slot = READ_LE_UINT16(resident + 0x416 + index * 2);
		if (slot >= 48) return false;
		if (!(resident[0x7e20 + slot * 0x82 + 0x26] & 0xf0)) { selected = index; break; }
	}
	drawPlayStatusSeparator();
	return true;
}

bool ScriptServices::gatherTrainingGold(uint16 selected) {
	byte *resident = engine._playResidentState.data();
	const uint16 count = READ_LE_UINT16(resident + 0x426);
	if (selected >= count || count > 8) return false;
	const int16 targetSlot = int16(READ_LE_UINT16(resident + 0x416 + selected * 2));
	if (targetSlot < 0 || targetSlot >= 24) return false;
	uint32 total = 0;
	for (uint16 i = 0; i < count; ++i) {
		const int16 slot = int16(READ_LE_UINT16(resident + 0x416 + i * 2));
		if (slot < 0) return false;
		if (slot < 24) {
			byte *gold = resident + 0x7e20 + slot * 0x82 + 0x66;
			total += READ_LE_UINT32(gold); WRITE_LE_UINT32(gold, 0);
		}
	}
	WRITE_LE_UINT32(resident + 0x7e20 + targetSlot * 0x82 + 0x66, total);
	return true;
}

void ScriptServices::drawTrapMessage(uint16 offset) {
	drawCenteredMessage(reinterpret_cast<const char *>(&engine._playResidentState[offset]));
}

bool ScriptServices::readRestKey(bool indoor, uint16 &key) {
	if (indoor) { if (!animateInput(key)) return false; }
	else { key = engine.pollPlayKeyboard(); if (engine.shouldQuit()) return false; }
	if (engine._playResidentState[uint16(0x482b + key)] & 2) key -= 0x20;
	return true;
}

bool ScriptServices::restMapTransition(byte map, byte x, byte y) {
	return Formats::WorldData::transitionPlayMap(map, x, y, engine._playResidentState.data(),
		engine._playResidentState.size(), *this);
}

void ScriptServices::finishTrainingRegions() {
	if (!Formats::WorldData::handleDirtyRegions(engine._playResidentState.data(), engine._playResidentState.size(), *this))
		error("MM2: Could not redraw training hall changes");
}

void ScriptServices::playToneAndWait(uint16 frequency, uint16 ticks, byte enabled) {
	if (!engine._sound->playEffectToneAndWait(frequency, ticks, enabled))
		error("MM2: Could not play a script sound effect");
}

bool ScriptServices::performMapTransition(Formats::MapTransitionAction action, uint16 argument, uint32 &result) {
	return mapTransition(action, argument, result);
}

} // namespace MM2
} // namespace MM
