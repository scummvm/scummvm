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
#include "mm/mm2/play/play_services.h"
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
