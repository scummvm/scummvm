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

#include "m4/riddle/rooms/demo/room906.h"
#include "m4/riddle/vars.h"
#include "m4/adv_r/adv_control.h"
#include "m4/adv_r/adv_player.h"
#include "m4/fileio/info.h"
#include "m4/gui/gui_sys.h"
#include "m4/gui/gui_mouse.h"
#include "m4/graphics/gr_series.h"
#include "m4/platform/keys.h"
#include "m4/graphics/gr_font.h"
#include "m4/graphics/gr_pal.h"
#include "m4/gui/gui_vmng.h"
#include "m4/gui/gui_vmng_screen.h"
#include "m4/wscript/ws_machine.h"

namespace M4 {
namespace Riddle {
namespace Rooms {
namespace Demo {

bool Room906::isInteractive() {
	return f_info_exists("BIT.FLG");
}

void Room906::preload() {
	_G(player).walker_type = WALKER_ALT;
	_G(player).shadow_type = SHADOW_ALT;
	_G(player).walker_in_this_scene = false;
}

void Room906::init() {
	adv_kill_digi_between_rooms(false);
	player_set_commands_allowed(false);
	series_load("hold frame 906", -1, nullptr);
	interface_hide();
	digi_preload("906r01");

	if (isInteractive())
		digi_preload("morse code");

	AddSystemHotkey(KEY_ESCAPE, escapePressed);
	_G(kernel).call_daemon_every_loop = true;
	digi_change_volume(1, 100);
	_stream = series_stream("EVERYTHING IN 906", 6, 0xa00, 200);
	series_stream_break_on_frame(_stream, 2, 2);
}

void Room906::daemon() {
	switch (_G(kernel).trigger) {
	case 2:
		if (isInteractive())
			digi_play("907r01", 3, 255, -1);

		series_stream_break_on_frame(_stream, 10, 15);
		break;

	case 15:
		if (!isInteractive())
			digi_play("906r01", 2, 225, -1);
		break;

	case 30:
		if (isInteractive()) {
			adv_kill_digi_between_rooms(true);
			interface_show();
			_G(game).setRoom(203);
		} else {
			_G(game).setRoom(907);
		}
		break;

	case 56:
		endDemo();
		break;

	case 200:
		series_plain_play("hold frame 906", -1, 0, 100, 0x100, 3000, -1, 0);
		digi_play("wind", 2, 255, -1);
		kernel_timing_trigger(120, 201);
		break;

	case 201:
		if (isInteractive()) {
			showNotice();
			digi_stop(1);
			digi_stop(2);
			digi_stop(3);
			digi_play("morse code", 1, 255, -1);
			kernel_timing_trigger(500, 202);
		} else {
			fadeOut(30);
		}
		break;

	case 202:
		digi_stop(1);
		clearNotice();
		fadeOut(30);
		break;

	default:
		break;
	}
}

void Room906::showNotice() {
	static const char *const LINES[3] = {
		"Attention, Everyone!  We interrupt the introduction to",
		"The Riddle of Master Lu so you can play an",
		"interactive section of the game!"
	};
	static const int LINE_Y[3] = { 60, 80, 100 };

	Room::showNotice(LINES, LINE_Y, 3);
}

void Room906::clearNotice() {
	Room::clearNotice();
}

} // namespace Demo
} // namespace Rooms
} // namespace Riddle
} // namespace M4
