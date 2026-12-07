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
#include "mm/mm2/views/play/play_services.h"
#include <functional>
#include "common/endian.h"
#include "common/random.h"
#include "common/savefile.h"
#include "mm/mm2/formats/resident_random.h"
#include "mm/mm2/internal.h"

namespace MM {
namespace MM2 {

void MM2Engine::drawPlayBorderJunctions() {
	Gfx::Windows &w = windows();
	w.setTextColor(_playResidentState[0x33e]);
	w.setTextCursor(0, 0x12);
	w.writeCharacter(0x0b);
	w.setTextCursor(0x27, 0x12);
	w.writeCharacter(0x0b);
	w.setTextCursor(0x0c, 0x10);
	w.writeCharacter(5);
	w.setTextCursor(0x15, 0x10);
	w.writeCharacter(5);
	w.setTextCursor(0x1f, 0x10);
	w.writeCharacter(5);
	w.setTextColor(_playResidentState[0x346]);
}

void MM2Engine::drawPlayStatusSeparator() {
	Gfx::Windows &w = windows();
	w.setTextColor(_playResidentState[0x33e]);
	w.setTextCursor(2, 0x17);
	for (int remaining = 0x24; remaining; --remaining)
		w.writeCharacter(5);
	w.setTextColor(_playResidentState[0x346]);
}

void MM2Engine::drawPlayStatusSeparators() {
	Gfx::Windows &w = windows();
	w.drawVerticalBorder(0x10, 0x12, 0x0c);
	w.drawVerticalBorder(0x10, 0x12, 0x15);
	w.drawVerticalBorder(0x10, 0x12, 0x1f);
}

void MM2Engine::drawPlayScreenFrame() {
	Gfx::Windows &w = windows();
	w.setTextColor(_playResidentState[0x33e]);
	w.drawCharacterFrame();
	w.drawHorizontalBorder(0, 0x27, 0x10);
	w.drawHorizontalBorder(0, 0x27, 0x12);
	w.drawVerticalBorder(0, 0x10, 0x1b);
	drawPlayStatusSeparators();
	w.setTextColor(_playResidentState[0x346]);
}

void MM2Engine::drawPlayPartyList() {
	Gfx::Windows &w = windows();
	byte column = 1;
	for (uint16 index = 0; index < 8; ++index) {
		const byte row = byte(index / 2 + 0x13);
		const uint16 slot = READ_LE_UINT16(&_playResidentState[0x416 + index * 2]);
		if (slot == 0xffff) {
			w.clearTextCells(column, row, column + 0x12, row, _mainGraphicsWindow);
		} else {
			const byte *member = &_playResidentState[uint16(0x7e20 + slot * 0x82)];
			w.setTextCursor(column, row);
			w.writeCharacter(' ');
			w.writeCharacter(index + '1');
			w.writeCharacter(')');
			w.setTextHighlight(member[0x26] != 0);
			w.writeCharacter(' ');
			w.writeWrappedString(reinterpret_cast<const char *>(member));
			w.writeCharacter(' ');
			w.setTextHighlight(0);
			w.writeCharacter('/');
			const uint16 hitPoints = READ_LE_UINT16(member + 0x5e);
			if (hitPoints < 1000) {
				w.writePaddedNumber(hitPoints, 1, ' ');
				if (hitPoints < 100)
					w.writeCharacter(' ');
				if (hitPoints < 10)
					w.writeCharacter(' ');
			} else {
				w.writeWrappedString("+++");
			}
		}
		column = column == 1 ? 0x14 : 1;
	}
}

void MM2Engine::drawPlayIndoorSidePanel() {
	static const char *const labels[] = {
		"  OPTIONS  ", "\x05\x05\x05\x05\x05\x05\x05\x05\x05\x05\x05",
		"\x18 Forward  ", "\x19 Move Back", "\x1a Turn Left", "\x1b Turn Rght",
		"B Bash Door", "C Controls ", "D Dismiss  ", "E Exchange ",
		"Q Quick Ref", "R Rest     ", "S Search   ", "U Unlock   ", "# View Char"
	};
	Gfx::Windows &w = windows();
	w.clearTextCells(0x1c, 1, 0x26, 0x0f, _mainGraphicsWindow);
	w.setTextColor(_playResidentState[0x33e]);
	w.setTextCursor(0x1b, 9);
	w.writeCharacter(0x0b);
	w.setTextCursor(0x27, 9);
	w.writeCharacter(0x0b);
	w.setTextColor(_playResidentState[0x346]);
	for (uint i = 0; i < ARRAYSIZE(labels); ++i) {
		w.setTextCursor(0x1c, byte(i + 1));
		w.writeWrappedString(labels[i]);
	}
	if (_playResidentState[0x3ce]) {
		drawPlayStatusBar();
		w.setTextCursor(1, 0x11);
		w.writeWrappedString("'P' Protect");
		_playResidentState[0x3ce] = 0;
	}
}

void MM2Engine::drawCenteredPlayMessage(const char *text) {
	Gfx::Windows &w = windows();
	w.setTextColor(_playResidentState[0x33e]);
	w.drawHorizontalBorder(0, 0x27, 0x12);
	if (!_playResidentState[0x39a]) {
		w.setTextColor(_playResidentState[0x33e]);
		static const byte columns[] = { 0x0c, 0x15, 0x1f };
		for (byte row = 0x10; row <= 0x12; row += 2) {
			for (byte column : columns) {
				w.setTextCursor(column, row);
				w.writeCharacter(5);
			}
		}
	}
	w.setTextColor(_playResidentState[0x346]);
	w.clearTextCells(1, 0x11, 0x26, 0x11, _mainGraphicsWindow);
	w.setTextAlignment(2);
	w.setTextCursor(0, 0x11);
	w.writeWrappedString(text);
	w.setTextAlignment(0);
}

uint16 MM2Engine::readKeyWithAnimation() {
	Gfx::Windows &w = windows();
	const uint16 savedAdvance = w.cursorAdvance();
	w.setCursorAdvance(0);
	uint16 key;
	for (;;) {
		key = pollPlayKeyboard();
		if (key || shouldQuit())
			break;
		const uint16 frame = READ_LE_UINT16(&_playResidentState[0x512]);
		WRITE_LE_UINT16(&_playResidentState[0x512], uint16(frame + 1));
		w.writeCharacter(_playResidentState[uint16(0x50a + frame)]);
		if (READ_LE_UINT16(&_playResidentState[0x512]) == 8)
			WRITE_LE_UINT16(&_playResidentState[0x512], 0);
		g_engine->updateScreen();
		waitTimerTicks(0x32);
	}
	w.writeCharacter(' ');
	w.setCursorAdvance(savedAdvance);
	g_engine->updateScreen();
	if (key == 0x1b) {
		_residentSeed = READ_LE_UINT16(&_playResidentState[0x4a14]);
		mixResidentSeedWithClock();
		WRITE_LE_UINT16(&_playResidentState[0x4a14], _residentSeed);
	}
	return key;
}

byte MM2Engine::readKeyInRangeOrEscape(byte first, byte last) {
	for (;;) {
		const byte key = byte(readKeyWithAnimation());
		if (key == 0x1b || shouldQuit())
			return 0x1b;
		if (key >= first && key <= last)
			return key;
	}
}

void MM2Engine::handleTwoSlotPrompt(byte lastSlotKey, byte initialSlot, byte &firstSlot, byte &secondSlot) {
	byte *state = _playResidentState.data();
	const uint16 firstPrompt = READ_LE_UINT16(state + 0x2ad4), secondPrompt = READ_LE_UINT16(state + 0x2ad6);
	state[uint16(firstPrompt + 0x0e)] = lastSlotKey;
	state[uint16(secondPrompt + 10)] = lastSlotKey;
	setActiveDisplayPage(0);
	Gfx::Windows &w = windows();
	const uint16 window = w.createTextWindow(9, 8, 0x1e, 0x0d);
	w.textWindow(window).restoreMode = 1;
	w.textWindow(window).background = state[0x342];
	w.activateTextWindow(window);
	w.setTextWindowCachedFile(0);
	w.setTextColor(state[0x345]);
	w.drawStandardDialogBorder();
	w.setTextCursor(2, 1);
	w.writeWrappedString(reinterpret_cast<const char *>(state + firstPrompt));
	w.setTextCursor(6, 2);
	w.writeWrappedString(reinterpret_cast<const char *>(state + secondPrompt));
	w.setTextCursor(2, 4);
	w.writeWrappedString(reinterpret_cast<const char *>(state + READ_LE_UINT16(state + 0x4a0)));
	w.setTextCursor(0x13, 1);
	g_engine->updateScreen();
	byte second = 0x1b;
	byte first = initialSlot == 0xff ? readKeyInRangeOrEscape('1', lastSlotKey) : byte(initialSlot + '1');
	if (first != 0x1b) {
		w.writeCharacter(first);
		w.setTextCursor(0x13, 2);
		second = readKeyInRangeOrEscape('1', lastSlotKey);
		if (second != 0x1b) {
			w.writeCharacter(second);
			first -= '1';
			second -= '1';
		}
	}
	firstSlot = first;
	secondSlot = second;
	w.deactivateTextWindow(window);
	g_engine->updateScreen();
}

void MM2Engine::openSpellTextWindow(const byte *record) {
	Gfx::Windows &w = windows();
	_spellWindow = w.createTextWindow(10, 7, 0x1d, 0x13);
	w.textWindow(_spellWindow).restoreMode = 1;
	w.textWindow(_spellWindow).background = _playResidentState[0x342];
	w.activateTextWindow(_spellWindow);
	w.setTextWindowCachedFile(0);
	drawMenu2SpellGrid(record);
	w.setActiveTextWindow(_mainTextWindow);
}

void MM2Engine::restoreSpellTextWindow() {
	if (!_spellWindow)
		return;
	Gfx::Windows &w = windows();
	w.setActiveTextWindow(_spellWindow);
	w.deactivateTextWindow(_spellWindow);
	_spellWindow = 0;
	w.setActiveTextWindow(_mainTextWindow);
	w.setActiveGraphicsWindow(_mainGraphicsWindow);
	clearMenu2Cells(1, 0x13, 0x26, 0x16);
}

void MM2Engine::writeConditionName(byte condition) {
	static const char *const names[] = {
		"Good", "Cursed", "Silenced", "Diseased", "Poisoned", "Asleep",
		"Paralyzed", "Unconscious", "Dead", "Stone", "Eradicated"
	};
	byte index = 0;
	if (condition && condition < 0x80) {
		bool more;
		do {
			++index;
			more = condition != 1;
			condition >>= 1;
		} while (more);
	} else if (condition == 0x81) {
		index = 8;
	} else if (condition == 0x82) {
		index = 9;
	} else if (condition) {
		index = 10;
	}
	windows().writeWrappedString(names[index]);
}

void MM2Engine::drawQuickReference() {
	Gfx::Windows &w = windows();
	clearMenu2Cells(0, 0, 0x27, 0x18);
	w.setTextColor(_playResidentState[0x33e]);
	w.drawCharacterFrame();
	w.drawHorizontalBorder(0, 0x27, 0x0b);
	w.setTextColor(_playResidentState[0x346]);
	w.setTextCursor(1, 1);
	w.writeWrappedString("#     Name    Hit Points  Spell Points");
	w.setTextCursor(1, 0x0c);
	w.writeWrappedString("# Lvl SL AC Age Gems  Food Condition  ");
	for (uint16 index = 0; index < 8 && READ_LE_UINT16(&_playResidentState[0x416 + index * 2]) != 0xffff; ++index) {
		const byte *character = &_playResidentState[uint16(0x7e20 + READ_LE_UINT16(&_playResidentState[0x416 + index * 2]) * 0x82)];
		const byte row = byte(index + 3);
		w.setTextCursor(1, row);
		w.writeCharacter(index + '1');
		w.writeCharacter(')');
		w.writeCharacter(' ');
		w.writeWrappedString(reinterpret_cast<const char *>(character));
		w.writeCharacter(' ');
		w.writePaddedNumber(READ_LE_UINT16(character + 0x5e), 1, ' ');
		w.setTextCursor(0x14, row);
		w.writeCharacter('/');
		w.writePaddedNumber(READ_LE_UINT16(character + 0x74), 1, ' ');
		w.setTextCursor(0x1b, row);
		w.writePaddedNumber(READ_LE_UINT16(character + 0x58), 1, ' ');
		w.setTextCursor(0x20, row);
		w.writeCharacter('/');
		w.writePaddedNumber(READ_LE_UINT16(character + 0x5a), 1, ' ');
		const byte statRow = byte(index + 0x0e);
		w.setTextCursor(1, statRow);
		w.writeCharacter(index + '1');
		w.writeCharacter(')');
		w.writeCharacter(' ');
		w.writePaddedNumber(character[0x71], 1, ' ');
		w.setTextCursor(8, statRow);
		w.writePaddedNumber(character[0x72], 1, ' ');
		w.setTextCursor(10, statRow);
		w.writePaddedNumber(character[0x24], 1, ' ');
		w.setTextCursor(0x0e, statRow);
		w.writePaddedNumber(character[0x21], 1, ' ');
		w.setTextCursor(0x12, statRow);
		w.writePaddedNumber(READ_LE_UINT16(character + 0x5c), 1, ' ');
		w.setTextCursor(0x18, statRow);
		w.writePaddedNumber(character[0x25], 1, ' ');
		w.setTextCursor(0x1c, statRow);
		writeConditionName(character[0x26]);
	}
	drawEscToGoBackPrompt();
}

void MM2Engine::showSpellCastError(byte index) {
	static const char *const messages[] = {
		"", "", "Not in Combat", "Combat Only", "Outdoors Only", "Not Enough Gems", "Not Enough Pts"
	};
	Gfx::Windows &w = windows();
	const byte row = _playResidentState[0x3ce] == 2 ? 0x0f : 0x14;
	w.clearTextCells(1, row, 0x26, row + 2, _mainGraphicsWindow);
	w.setTextCursor(byte(0x10 - (strlen(messages[index]) >> 1)), row + 1);
	w.writeWrappedString("*** ");
	w.writeWrappedString(messages[index]);
	w.writeWrappedString(" ***");
	g_engine->updateScreen();
	waitPlayKeyboard(50);
}

void MM2Engine::drawPressSpacePrompt() {
	Gfx::Windows &w = windows();
	w.setTextCursor(9, 0x17);
	w.writeWrappedString("('Space' to continue)");
}

void MM2Engine::drawEscToGoBackPrompt() {
	Gfx::Windows &w = windows();
	w.setTextCursor(0x0b, 0x17);
	w.writeWrappedString("('ESC' to go back)");
}

void MM2Engine::drawPlayStatusBar() {
	Gfx::Windows &w = windows();
	w.setTextColor(_playResidentState[0x33e]);
	drawPlayStatusSeparators();
	w.setTextColor(_playResidentState[0x346]);
	drawPlayDateAndFacing();
}

void MM2Engine::drawPlayDateAndFacing() {
	Gfx::Windows &w = windows();
	w.setTextCursor(1, 0x11);
	if (_playResidentState[0x3ce] == 1)
		w.writeWrappedString("'O' Options");
	else if (_playResidentState[0x3ce] == 0)
		w.writeWrappedString("'P' Protect");
	const uint16 calendar = uint16(READ_LE_UINT16(&_playResidentState[0x3ca]) * 2);
	w.setTextCursor(0x0d, 0x11);
	w.writeWrappedString("Day=");
	w.writePaddedNumber(READ_LE_UINT16(&_playResidentState[uint16(0x3a2 + calendar)]), 3, ' ');
	w.writeCharacter(' ');
	w.setTextCursor(0x16, 0x11);
	w.writeWrappedString("Year=");
	w.writePaddedNumber(READ_LE_UINT16(&_playResidentState[uint16(0x3b6 + calendar)]), 4, ' ');
	w.setTextCursor(0x20, 0x11);
	w.writeWrappedString("Face= ");
	w.writeCharacter(_playResidentState[0x3cf]);
	_playResidentState[0x39a] = 0;
}

} // namespace MM2
} // namespace MM
