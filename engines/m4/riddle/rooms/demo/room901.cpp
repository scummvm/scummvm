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

#include "m4/riddle/rooms/demo/room901.h"
#include "m4/riddle/vars.h"
#include "m4/adv_r/adv_control.h"
#include "m4/adv_r/adv_player.h"
#include "m4/fileio/info.h"
#include "m4/gui/gui_sys.h"
#include "m4/gui/gui_mouse.h"
#include "m4/graphics/gr_series.h"
#include "m4/platform/keys.h"

namespace M4 {
namespace Riddle {
namespace Rooms {
namespace Demo {

void Room901::preload() {
	const int prevRoom = _G(game).room_id;
	if (f_info_exists("loop.flg") || (prevRoom >= 497 && prevRoom <= 499))
		digi_preload("wind");

	_G(player).walker_type = WALKER_ALT;
	_G(player).shadow_type = SHADOW_ALT;
	_G(player).walker_in_this_scene = false;
}

void Room901::init() {
	const int prevRoom = _G(game).previous_room;
	mouse_hide();
	player_set_commands_allowed(false);

	if (f_info_exists("loop.flg") || (prevRoom >= 497 && prevRoom <= 499)) {
		adv_kill_digi_between_rooms(false);
		digi_play_loop("wind", 1, 255, -1);
		kernel_timing_trigger(1, 10);
		interface_hide();
		AddSystemHotkey(KEY_ESCAPE, escapePressed);
		_G(kernel).call_daemon_every_loop = true;

		if (prevRoom != 499)
			_G(flags)[V003] = 1;
	} else {
		kernel_timing_trigger(1, 5);
		interface_hide();
		AddSystemHotkey(KEY_ESCAPE, escapePressed);
	}
}

void Room901::daemon() {
	switch (_G(kernel).trigger) {
	case 5:
		kernel_timing_trigger(300, 6);
		break;

	case 6:
		fadeOut(7);
		break;

	case 7:
	case 56:
		endDemo();
		break;

	case 10:
		kernel_timing_trigger(300, 20);
		break;

	case 20:
		digi_play_loop("wind", 2, 255, -1);
		kernel_timing_trigger(100, 21);
		fadeOut(30);
		break;

	case 21:
		digi_stop(1);
		break;

	case 30:
		_G(game).setRoom(902);
		break;

	default:
		break;
	}
}

} // namespace Demo
} // namespace Rooms
} // namespace Riddle
} // namespace M4
