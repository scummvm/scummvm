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

#include "m4/riddle/rooms/demo/room951.h"
#include "m4/riddle/vars.h"
#include "m4/adv_r/adv_control.h"
#include "m4/adv_r/adv_player.h"
#include "m4/fileio/info.h"
#include "m4/graphics/gr_series.h"
#include "m4/graphics/krn_pal.h"
#include "m4/gui/gui_sys.h"
#include "m4/gui/gui_mouse.h"
#include "m4/platform/keys.h"
#include "m4/platform/sound/midi.h"

namespace M4 {
namespace Riddle {
namespace Rooms {
namespace Demo {

static const char *const VOICES[] = {
	"955_001",
	"955_003",
	"955N001",
	"955_004",
	"955_002",
	"952_001",
	"952N001",
	"952_002",
	"952_006",
	"952_007",
	"952_003",
	"952_004",
	"952_008",
	"956_001",
	"956V009",
	"957_005",
	"957V001",
	"957V002",
	"957N001",
	"957_004",
	"957_001",
	"957_006",
	"957V004",
	"959_001",
	"959N001",
	"959_002",
	"959_003",
	"959_006",
	"959_007",
	"959_004",
	"959_005",
	"959_008",
	"960_001",
	"960_002"
};

void Room951::preload() {
	_G(kernel).letter_box_y = 0;
	player_set_commands_allowed(false);
	_G(player).walker_in_this_scene = false;
}

void Room951::init() {
	mouse_hide();
	AddSystemHotkey(KEY_ESCAPE, escapePressed);
	player_set_commands_allowed(false);
	midi_play("INTRO", 255, true, -1, -1);
	preloadVoices();
	interface_hide();
	_G(kernel).suppress_fadeup = true;
	pal_fade_set_start(_G(master_palette), 0);
	pal_fade_init(_G(master_palette), 0, 255, 100, 40, 1);
}

void Room951::daemon() {
	switch (_G(kernel).trigger) {
	case 1:
		kernel_timing_trigger(30, 2);
		break;

	case 2:
		kernel_timing_trigger(250, 3);
		break;

	case 3:
		kernel_timing_trigger(1, 4);
		break;

	case 4:
		startScene("Space Station Panorama A", 13, 1, 5);
		break;

	case 5:
		voice("955_001", 3, 150, 3, 6);
		break;

	case 6:
		voice("955_003", 2, 180, 17, 7);
		break;

	case 7:
		voice("955N001", 1, 255, 19, 8);
		break;

	case 8:
		voice("955_004", 2, 200, 28, 9);
		break;

	case 9:
		voice("955_003", 2, 200, 46, 10);
		break;

	case 10:
		digi_play("955_004", 2, 200, -1);
		voice("955_001", 3, 180, 59, 10);
		break;

	case 11:
		voice("955_002", 2, 200, 58, 69);
		break;

	case 13:
		startScene("Planet X Low Ground Shot", 28, 1, 14);
		break;

	case 14:
		voice("952_001", 3, 70, 5, 15);
		break;

	case 15:
		voice("952N001", 2, 255, 52, 23);
		break;

	case 19:
		voice("952_003", 1, 235, 61, 20);
		break;

	case 20:
		voice("952_004", 1, 225, 72, 21);
		break;

	case 21:
		voice("952_004", 1, 245, 87, 22);
		break;

	case 22:
		voice("952_004", 1, 235, 91, 25);
		break;

	case 23:
		digi_play("952_006", 1, 180, -1);
		kernel_timing_trigger(60, 24);
		series_stream_break_on_frame(_stream, 60, 19);
		break;

	case 24:
		digi_play("952_007", 2, 180, -1);
		digi_stop(1);
		break;

	case 25:
		voice("952_008", 2, 180, 92, 26);
		break;

	case 26:
		digi_stop(3);
		series_stream_break_on_frame(_stream, 93, 69);
		break;

	case 28:
		startScene("Cargo Transfer Area A", 34, 1, 29);
		break;

	case 29:
		voice("956_001", 3, 180, 5, 30);
		break;

	case 30:
		voice("956V009", 1, 255, 37, 69);
		break;

	case 34:
		startScene("VP's Office A", 44, 0, 35);
		break;

	case 35:
		voice("957_005", 3, 150, 1, 36);
		break;

	case 36:
		voice("957V001", 1, 255, 56, 37);
		break;

	case 37:
		voice("957V002", 1, 255, 70, 38);
		break;

	case 38:
		voice("957N001", 1, 255, 83, 39);
		break;

	case 39:
		voice("957_004", 2, 230, 114, 40);
		break;

	case 40:
		voice("957_001", 2, 150, 120, 41);
		break;

	case 41:
		voice("957_006", 3, 50, 124, 42);
		break;

	case 42:
		voice("957V004", 1, 255, 190, 69);
		break;

	case 44:
		startScene("Cargo Transfer Controls", 62, 1, 51);
		digi_stop(3);
		break;

	case 45:
		voice("959N001", 1, 255, 5, 54);
		break;

	case 51:
		voice("959_001", 3, 110, 2, 45);
		break;

	case 54:
		voice("959_002", 2, 200, 26, 55);
		break;

	case 55:
		voice("959_003", 2, 140, 53, 59);
		break;

	case 56:
		voice("959_004", 2, 200, 77, 57);
		break;

	case 57:
		voice("959_005", 2, 200, 105, 58);
		break;

	case 58:
		voice("959_008", 2, 220, 107, 69);
		break;

	case 59:
		voice("959_006", 2, 120, 66, 60);
		break;

	case 60:
		voice("959_007", 3, 150, 76, 56);
		break;

	case 62:
		pal_fade_set_start(_G(master_palette), 0);
		digi_stop(1);
		digi_stop(2);
		digi_stop(3);
		kernel_timing_trigger(1, 63);
		break;

	case 63:
		unloadVoices();
		digi_preload("960_001");
		digi_preload("960_002");
		digi_preload("960W001");
		startScene("Call To Action", 75, 1, 65);
		break;

	case 64:
		digi_play("960W001", 1, 255, -1);
		series_stream_break_on_frame(_stream, 92, 67);
		break;

	case 65:
		voice("960_001", 2, 255, 31, 66);
		break;

	case 66:
		voice("960_002", 3, 255, 62, 64);
		break;

	case 67:
		digi_play("960_001", 1, 255, -1);
		series_stream_break_on_frame(_stream, 138, 69);
		break;

	case 69:
		fadeScene(0, 30);
		break;

	case 70:
		fadeScene(100, 30);
		break;

	case 71:
		fadeScene(0, 60);
		break;

	case 72:
		fadeScene(100, 60);
		break;

	case 74:
	case 75:
		_G(game).setRoom(f_info_exists("BIT.FLG") ? 497 : 499);
		unloadVoices();
		midi_stop();
		break;

	default:
		break;
	}
}

void Room951::startScene(const char *name, int endTrigger, int frame, int trigger) {
	pal_fade_set_start(_G(master_palette), 0);
	_stream = series_stream(name, 6, 1, endTrigger);
	series_stream_break_on_frame(_stream, frame, trigger);
	pal_fade_init(_G(master_palette), 0, 255, 100, 30, -1);
}

void Room951::voice(const char *name, int channel, int vol, int frame, int trigger) {
	digi_play(name, channel, vol, -1);
	series_stream_break_on_frame(_stream, frame, trigger);
}

void Room951::fadeScene(int percent, int ticks) {
	pal_fade_init(_G(master_palette), 0, 255, percent, ticks, -1);
}

void Room951::preloadVoices() {
	for (const char *name : VOICES)
		digi_preload(name);
}

void Room951::unloadVoices() {
	for (const char *name : VOICES)
		digi_unload(name);
}

void Room951::escapePressed(void *, void *) {
	const KernelTriggerType oldMode = _G(kernel).trigger_mode;
	_G(kernel).trigger_mode = KT_DAEMON;
	fadeOut(74, 6);
	_G(kernel).trigger_mode = oldMode;
}

} // namespace Demo
} // namespace Rooms
} // namespace Riddle
} // namespace M4
