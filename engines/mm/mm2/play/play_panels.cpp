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
	const byte color = _renderMode == Common::kRenderCGA ? 3 : 15;
	if (_playResidentState.size() < 0x10000)
		error("MM2: Play resident state is not initialized");
	for (uint i = 0; i < 8; ++i) {
		const uint col = (i & 1) ? 0x14 : 1;
		const uint row = 0x13 + i / 2;
		const uint16 slot = READ_LE_UINT16(&_playResidentState[0x416 + i * 2]);
		if (slot == 0xffff) {
			clearMenu2Cells(col, row, col + 0x12, row);
			continue;
		}
		const uint16 offset = uint16(0x7e20 + slot * 0x82);
		Common::String name;
		uint j = 0;
		while (j < 0x10000 && _playResidentState[uint16(offset + j)])
			name += (char)_playResidentState[uint16(offset + j++)];
		if (j == 0x10000)
			error("MM2: Unterminated play roster name");
		const Common::String prefix = Common::String::format(" %u)", i + 1);
		const Common::String highlightedName = " " + name + " ";
		drawText(col, row, prefix, color, false);
		if (_playResidentState[uint16(offset + 0x26)])
			drawText(col + 3, row, highlightedName, 0, color, false);
		else
			drawText(col + 3, row, highlightedName, color, false);
		const uint16 hpOffset = uint16(offset + 0x5e);
		const uint hp = _playResidentState[hpOffset] | (uint(_playResidentState[uint16(hpOffset + 1)]) << 8);
		const Common::String hpText = hp < 1000 ? Common::String::format("/%-3u", hp) : "/+++";
		drawText(col + 3 + highlightedName.size(), row, hpText, color, false);
	}
}

void MM2Engine::drawPlayIndoorSidePanel() {
	static const char *const labels[] = {
		"  OPTIONS  ", "\x05\x05\x05\x05\x05\x05\x05\x05\x05\x05\x05",
		"\x18 Forward  ", "\x19 Move Back", "\x1a Turn Left", "\x1b Turn Rght",
		"B Bash Door", "C Controls ", "D Dismiss  ", "E Exchange ",
		"Q Quick Ref", "R Rest     ", "S Search   ", "U Unlock   ", "# View Char"
	};
	const byte color = _renderMode == Common::kRenderCGA ? 3 : 15;
	const byte border = _renderMode == Common::kRenderCGA ? 2 : 4;
	clearMenu2Cells(0x1c, 1, 0x26, 0x0f);
	drawText(0x1b, 9, glyphString(0x0b), border, false);
	drawText(0x27, 9, glyphString(0x0b), border, false);
	for (uint i = 0; i < ARRAYSIZE(labels); ++i)
		drawText(0x1c, i + 1, labels[i], color, false);
	if (_playResidentState[0x3ce]) {
		drawPlayStatusBar();
		drawText(1, 0x11, "'P' Protect", color, false);
		_playResidentState[0x3ce] = 0;
	}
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
