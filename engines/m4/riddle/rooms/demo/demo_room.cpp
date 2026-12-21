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

#include "m4/riddle/rooms/demo/demo_room.h"
#include "m4/fileio/info.h"
#include "m4/graphics/krn_pal.h"
#include "m4/graphics/gr_font.h"
#include "m4/graphics/gr_pal.h"
#include "m4/gui/gui_vmng.h"
#include "m4/gui/gui_vmng_screen.h"
#include "m4/riddle/vars.h"

namespace M4 {
namespace Riddle {
namespace Rooms {
namespace Demo {

const char *DEMO_MEI_SHADOW_NAMES[] = {
	"candleman shadow3",
	"candleman shadow3",
	"candleman shadow3",
	"candleman shadow4",
	"candleman shadow5"
};

void Room::fadeOut(int trigger, int ticks) {
	pal_fade_init(_G(master_palette), 21, 255, 0, ticks, trigger);
}

void Room::escapePressed(void *, void *) {
	// Runs outside the daemon dispatch, so the trigger mode is restored afterwards
	const KernelTriggerType oldMode = _G(kernel).trigger_mode;
	_G(kernel).trigger_mode = KT_DAEMON;
	fadeOut(56);
	_G(kernel).trigger_mode = oldMode;
}

void Room::showNotice(const char *const *lines, const int *ys, int count) {
	Buffer *buf = _G(gameDrawBuff)->get_buffer();
	gr_color_set(0);
	gr_font_set_color(gr_pal_get_ega_color(15));
	gr_font_set(_G(font_inter));

	for (int i = 0; i < count; ++i) {
		const int x = (640 - gr_font_string_width(lines[i], 0)) / 2;
		gr_font_write(buf, lines[i], x, ys[i], 0, 0);
	}

	_G(gameDrawBuff)->release();

	int32 status;
	ScreenContext *screen = vmng_screen_find(_G(gameDrawBuff), &status);
	RestoreScreensInContext(0, 0, 639, 479, screen);
}

void Room::clearNotice() {
	Buffer *buf = _G(gameDrawBuff)->get_buffer();
	gr_color_set(0);
	gr_buffer_rect_fill(buf, 0, 0, 640, 375);
	_G(gameDrawBuff)->release();

	int32 status;
	ScreenContext *screen = vmng_screen_find(_G(gameDrawBuff), &status);
	RestoreScreensInContext(0, 0, 639, 225, screen);
}

void Room::endDemo() {
	if (f_info_exists("MAG.FLG") || f_info_exists("38.FLG"))
		_G(game).setRoom(498);
	else if (f_info_exists("BIT.FLG"))
		_G(game).setRoom(497);
	else
		_G(game).setRoom(499);
}

} // namespace Demo
} // namespace Rooms
} // namespace Riddle
} // namespace M4
