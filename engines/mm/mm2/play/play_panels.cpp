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

void MM2Engine::drawPlayScreenFrame(byte color) {
	drawWindowRecordFrame(0, 0, 0x27, 0x17, color);
	drawTextHorizontalBorder(0, 0x27, 0x10, color);
	drawTextHorizontalBorder(0, 0x27, 0x12, color);
	drawTextVerticalBorder(0, 0x10, 0x1b, color);
	drawTextVerticalBorder(0x10, 0x12, 0x0c, color);
	drawTextVerticalBorder(0x10, 0x12, 0x15, color);
	drawTextVerticalBorder(0x10, 0x12, 0x1f, color);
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
	const byte border = _playResidentState[0x33e];
	drawTextVerticalBorder(0x10, 0x12, 0x0c, border);
	drawTextVerticalBorder(0x10, 0x12, 0x15, border);
	drawTextVerticalBorder(0x10, 0x12, 0x1f, border);
	_playFacing = _playResidentState[0x3cf];
	drawPlayDateAndFacing();
}

void MM2Engine::drawPlayDateAndFacing() {
	const byte color = _renderMode == Common::kRenderCGA ? 3 : 15;
	const uint calendarIndex = READ_LE_UINT16(&_playResidentState[0x3ca]);
	if (calendarIndex >= 10)
		error("MM2: Invalid calendar index %u", calendarIndex);
	const uint day = READ_LE_UINT16(&_playResidentState[0x3a2 + calendarIndex * 2]);
	const uint year = READ_LE_UINT16(&_playResidentState[0x3b6 + calendarIndex * 2]);
	if (_playResidentState[0x3ce] == 0)
		drawText(1, 0x11, "'P' Protect", color, false);
	else if (_playResidentState[0x3ce] == 1)
		drawText(1, 0x11, "'O' Options", color, false);
	drawText(0x0d, 0x11, Common::String::format("Day=%3u ", day), color, false);
	drawText(0x16, 0x11, Common::String::format("Year=%4u", year), color, false);
	drawText(0x20, 0x11, Common::String::format("Face= %c", _playFacing), color, false);
	_playResidentState[0x39a] = 0;
}

} // namespace MM2
} // namespace MM
