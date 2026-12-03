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

#include "m4/riddle/rooms/demo/room497.h"
#include "m4/riddle/vars.h"
#include "m4/adv_r/adv_control.h"
#include "m4/adv_r/adv_inv.h"
#include "m4/graphics/gr_series.h"
#include "m4/gui/gui_sys.h"
#include "m4/gui/gui_mouse.h"
#include "m4/platform/keys.h"
#include "m4/platform/sound/midi.h"

namespace M4 {
namespace Riddle {
namespace Rooms {
namespace Demo {

static const char *const BUTTON_SERIES[] = {
	"497 rip BUTTON", "497 ob BUTTON", "497 EXIT BUTTON"
};

static const Common::Rect BUTTON_RECTS[] = {
	{ 100, 51, 304, 257 },
	{ 337, 51, 542, 257 },
	{ 565, 153, 607, 180 }
};

void Room497::preload() {
	_G(kernel).letter_box_y = LETTERBOX_Y;
	_G(player).walker_type = WALKER_ALT;
	_G(player).shadow_type = SHADOW_ALT;
	_G(player).walker_in_this_scene = false;
}

void Room497::init() {
	midi_stop();
	digi_preload("gallery background sound");
	digi_play_loop("gallery background sound", 1, 255, -1);
	mouse_show();
	interface_hide();
	_G(kernel).call_daemon_every_loop = true;
	AddSystemHotkey(KEY_ESCAPE, escapePressed);
	RemoveSystemHotkey(KEY_F2);
	RemoveSystemHotkey(KEY_F3);
	_G(flags)[V003] = 0;

	_hoverMachine = nullptr;
	_hovered = -1;
	_wasPressed = false;

	for (const char *name : BUTTON_SERIES)
		series_load(name, -1, nullptr);
}

void Room497::daemon() {
	switch (_G(kernel).trigger) {
	case 666:
		_G(kernel).going = false;
		break;

	case 901:
		startDemo();
		break;

	case 951:
		digi_stop(1);
		digi_unload("gallery background sound");
		_G(game).setRoom(951);
		break;

	default:
		break;
	}

	const int hovered = getHoveredButton();
	if (hovered != _hovered) {
		terminateMachineAndNull(_hoverMachine);
		_hovered = hovered;

		if (hovered != -1)
			_hoverMachine = series_show_sprite(BUTTON_SERIES[hovered], 0, 0xf00);
	}

	const bool pressed = _G(MouseState).ButtonState != 0;
	if (pressed && !_wasPressed) {
		_G(MouseState).Event = 0;

		static const int TRIGGERS[BUTTON_COUNT_497] = { 901, 951, 666 };
		if (hovered != -1)
			fadeOut(TRIGGERS[hovered]);
	}

	_wasPressed = pressed;
}

void Room497::pre_parser() {
	_G(player).need_to_walk = false;
	_G(player).ready_to_walk = true;
	_G(player).waiting_for_walk = false;
}

void Room497::escapePressed(void *, void *) {
	_G(kernel).going = false;
}

int Room497::getHoveredButton() {
	const int x = _G(MouseState).CursorColumn;
	const int y = _G(MouseState).CursorRow - _G(kernel).letter_box_y;

	for (int i = 0; i < BUTTON_COUNT_497; ++i) {
		const Common::Rect &r = BUTTON_RECTS[i];
		if (x >= r.left && x <= r.right && y >= r.top && y <= r.bottom)
			return i;
	}

	return -1;
}

void Room497::startDemo() {
	_G(flags).reset();
	inv_put_thing_in("SOLDIER'S HELMET", 203);
	inv_put_thing_in("BUCKET", 203);
	inv_put_thing_in("RIPLEY PHOTO", 998);
	inv_put_thing_in("LEAD PIPE", 207);
	inv_put_thing_in("SIX SPOKES", 207);
	inv_put_thing_in("REBUS AMULET", 207);
	inv_put_thing_in("DRIFTWOOD PUFFIN", 608);
	inv_put_thing_in("US DOLLARS", 998);
	inv_put_thing_in("CHINESE YUAN", 998);
	inv_put_thing_in("METAL RIM", 207);
	inv_put_thing_in("JOURNAL", 998);
	conv_reset_all();
	_G(game).setRoom(901);
}

} // namespace Demo
} // namespace Rooms
} // namespace Riddle
} // namespace M4
