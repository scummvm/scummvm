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

#include "m4/riddle/rooms/demo/room413.h"
#include "m4/fileio/info.h"
#include "m4/riddle/vars.h"
#include "m4/adv_r/adv_control.h"
#include "m4/gui/gui_sys.h"
#include "m4/platform/keys.h"

namespace M4 {
namespace Riddle {
namespace Rooms {
namespace Demo {

void Room413::preload() {
	_G(player).walker_in_this_scene = false;
}

void Room413::init() {
	interface_hide();
	player_set_commands_allowed(false);
	kernel_timing_trigger(1, 25);
	AddSystemHotkey(KEY_ESCAPE, escapePressed);
	_G(kernel).call_daemon_every_loop = true;
}

void Room413::daemon() {
	switch (_G(kernel).trigger) {
	case 25:
		kernel_timing_trigger(30, 27);
		break;

	case 27:
		digi_play("413r01", 1, 255, 30);
		break;

	case 30:
		kernel_timing_trigger(30, 50);
		break;

	case 50:
		fadeOut(75, 6);
		break;

	case 75:
		endDemo();
		break;

	case 499:
		fadeOut(525, 6);
		break;

	case 525:
		_G(game).setRoom(f_info_exists("MAG.FLG") || f_info_exists("38.FLG") ? 498 : 499);
		break;

	default:
		break;
	}

	if (_G(MouseState).ButtonState && _G(kernel).call_daemon_every_loop) {
		_G(MouseState).Event = 0;
		_G(kernel).call_daemon_every_loop = false;
		kernel_timing_trigger(1, 50);
	}
}

void Room413::escapePressed(void *, void *) {
	_G(kernel).trigger_mode = KT_DAEMON;
	kernel_timing_trigger(1, 499);
}

} // namespace Demo
} // namespace Rooms
} // namespace Riddle
} // namespace M4
