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

#include "m4/riddle/rooms/demo/room905.h"
#include "m4/riddle/vars.h"
#include "m4/adv_r/adv_control.h"
#include "m4/adv_r/adv_player.h"
#include "m4/fileio/info.h"
#include "m4/gui/gui_sys.h"
#include "m4/gui/gui_mouse.h"
#include "m4/graphics/gr_series.h"
#include "m4/platform/keys.h"
#include "m4/gui/gui_buffer.h"
#include "m4/gui/gui_vmng.h"
#include "m4/m4.h"

namespace M4 {
namespace Riddle {
namespace Rooms {
namespace Demo {

void Room905::preload() {
	_G(player).walker_type = WALKER_ALT;
	_G(player).shadow_type = SHADOW_ALT;
	_G(player).walker_in_this_scene = false;
}

void Room905::init() {
	_topBuff = new GrBuff(640, _G(kernel).letter_box_y);
	Buffer *buf = _topBuff->get_buffer();
	Common::fill(buf->data, buf->data + 640 * _G(kernel).letter_box_y, 0);
	gui_GrBuff_register(0, 0, _topBuff, SF_SURFACE, nullptr);
	gui_buffer_activate((Buffer *)_topBuff);
	vmng_screen_show(_topBuff);

	_bottomBuff = new GrBuff(640, 77);
	buf = _bottomBuff->get_buffer();
	Common::fill(buf->data, buf->data + 640 * 77, 0);
	gui_GrBuff_register(0, 403, _bottomBuff, SF_SURFACE, nullptr);
	gui_buffer_activate((Buffer *)_bottomBuff);
	vmng_screen_show(_bottomBuff);

	MoveScreenDelta(_G(game_buff_ptr), 0, -(_G(kernel).letter_box_y + 748));

	series_load("905 hold frame", -1, nullptr);
	g_engine->adv_camera_pan_step(3);
	player_set_commands_allowed(false);
	interface_hide();
	AddSystemHotkey(KEY_ESCAPE, escapePressed);
	adv_kill_digi_between_rooms(false);
	_G(kernel).call_daemon_every_loop = true;
	_stream = series_stream("RIP EATS SAND WITH HIS ANUS", 5, 0xa00, 666);
	series_stream_break_on_frame(_stream, 50, 3);
}

void Room905::daemon() {
	switch (_G(kernel).trigger) {
	case 3:
		g_engine->camera_shift_xy(0, 0);
		kernel_timing_trigger(120, 4);
		digi_play("statue moans", 1, 255, -1);
		kernel_timing_trigger(60, 1000);
		break;

	case 4:
		if (g_engine->game_camera_panning())
			kernel_timing_trigger(120, 4);
		else
			kernel_timing_trigger(150, 20);
		break;

	case 20:
		fadeOut(30);
		break;

	case 30:
		_G(game).setRoom(906);
		break;

	case 56:
		endDemo();
		break;

	case 666:
		series_plain_play("905 hold frame", -1, 0, 100, 0x100, 3000, -1, 0);
		break;

	case 1000:
		digi_stop(2);
		break;

	default:
		break;
	}
}

void Room905::shutdown() {
	if (_topBuff) {
		gui_buffer_deregister((Buffer *)_topBuff);
		delete _topBuff;
		_topBuff = nullptr;
	}

	if (_bottomBuff) {
		gui_buffer_deregister((Buffer *)_bottomBuff);
		delete _bottomBuff;
		_bottomBuff = nullptr;
	}
}

} // namespace Demo
} // namespace Rooms
} // namespace Riddle
} // namespace M4
