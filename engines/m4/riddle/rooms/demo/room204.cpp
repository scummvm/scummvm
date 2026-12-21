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

#include "m4/riddle/rooms/demo/room204.h"
#include "m4/riddle/rooms/section2/section2.h"
#include "m4/riddle/vars.h"
#include "m4/riddle/walker.h"
#include "m4/adv_r/adv_control.h"
#include "m4/adv_r/adv_hotspot.h"
#include "m4/adv_r/conv_io.h"
#include "m4/core/imath.h"
#include "m4/graphics/gr_series.h"
#include "m4/gui/gui_sys.h"
#include "m4/gui/gui_vmng.h"
#include "m4/platform/keys.h"
#include "m4/m4.h"

namespace M4 {
namespace Riddle {
namespace Rooms {
namespace Demo {

void Room204::preload() {
	_G(player).walker_type = WALKER_ALT;
	_G(player).shadow_type = SHADOW_ALT;
}

void Room204::init() {
	LoadWSAssets("OTHER SCRIPT", _G(master_palette));
	digi_preload("950_s02");
	digi_preload("950_s03");
	digi_preload("950_s04");
	digi_play("950_s02", 2, 70, -1);
	kernel_timing_trigger(1500, 557);
	initWalkerSeries();

	if (_G(flags)[V070] != 1)
		digi_preload("204_S02");

	_haltSeries = series_load("ACOLYTE SAYS HALT", -1, nullptr);
	series_load("COURTYARD GONG", -1, nullptr);
	series_load("MALLET SPRITE", -1, nullptr);
	_ripActive = 0;
	_ripTrigger = -1;
	_ripTrigger3 = -1;
	_meiSide = 0;
	_meiTrigger2 = -1;
	_meiTrigger = -1;
	_meiTrigger3 = -1;
	_meiTrigger4 = -1;
	kernel_timing_trigger(1, 561);

	if (!inv_player_has("BUTTERFLY"))
		_butterflyMach = series_place_sprite("SILVER BUTTERFLY COIN", 0, 1280, 0, 100, 3840);

	series_place_sprite("COURTYARD GONG", 0, 0, 0, 100, 2304);
	_malletMach = series_place_sprite("MALLET SPRITE", 0, 0, 0, 100, 2304);
	_malletActive = 0;

	if (_G(game).previous_room == KERNEL_RESTORING_GAME)
		return;

	if (_G(flags)[V070] == 0) {
		_meiWalker = triggerMachineByHash_3000(8, 4, *S2_MEI_NORMAL_DIRS, *S2_MEI_SHADOW_DIRS, 1864, 334, 9, Walker::player_walker_callback, "mc walker room 204");
		_ripDropsSeries = series_load("RIP DROPS", -1, nullptr);
		_meiPassesSeries = series_load("MEI SHOWS RIP HER PASSES", -1, nullptr);
		player_set_commands_allowed(false);
		ws_demand_location(_G(my_walker), 1864, 334);
		ws_demand_facing(_G(my_walker), 3);
		_headTurnSeries = series_load("RIP TREK HEAD TURN POS5", -1, nullptr);
		_G(flags)[V070] = 1;
		_G(flags)[V068] = 1;
		MoveScreenDelta(_G(game_buff_ptr), -1280, 0);
		kernel_timing_trigger(1, 500);
	} else {
		player_set_commands_allowed(false);
		ws_demand_location(_G(my_walker), 1864, 334);
		ws_demand_facing(_G(my_walker), 9);
		_meiWalker = triggerMachineByHash_3000(8, 4, *S2_MEI_NORMAL_DIRS, *S2_MEI_SHADOW_DIRS, 1600, 340, 4, Walker::player_walker_callback, "mc walker room 204");
		kernel_timing_trigger(480, 531);
		MoveScreenDelta(_G(game_buff_ptr), -1280, 0);
	}
}

void Room204::parser() {
	const bool lookFlag = player_said_any("look", "look at");
	const bool takeFlag = player_said("take");
	const bool talkFlag = player_said_any("talk", "talk to");
	const bool gearFlag = player_said("gear");

	if (player_said("conv201a")) {
		convHandler();
		_G(player).command_ready = false;
		return;
	}

	if (_G(kernel).trigger == 747) {
		_G(kernel).trigger_mode = KT_DAEMON;
		kernel_timing_trigger(1, 578);
		_G(player).command_ready = false;
		return;
	}

	if (inv_player_has("MALLET")) {
		player_update_info();
		const int x = _G(player_info).x;
		const int y = _G(player_info).y;

		if (!((x == 510 && y == 325) || (x == 473 && y == 331) || (x == 497 && y == 325))) {
			_malletActive = 1;
			player_set_commands_allowed(false);
			_savedX = x;
			_savedY = y;
			_savedFacing = _G(player_info).facing;
		}
	}

	if (_malletActive == 1) {
		switch (_G(kernel).trigger) {
		case -1:
		case 666:
			_handSeries = series_load("RIP TREK MED REACH HAND POS1", -1, nullptr);
			ws_walk(_G(my_walker), 473, 331, nullptr, 2, 1, true);
			break;

		case 2:
			_ripState = 11;
			_ripActive = 1;
			_ripTrigger = kernel_trigger_create(3);
			_G(kernel).trigger_mode = KT_DAEMON;
			kernel_timing_trigger(2, 553);
			break;

		case 3:
			_ripState = 12;
			_ripTrigger2 = kernel_trigger_create(4);
			break;

		case 4:
			hotspot_set_active(_G(currentSceneDef).hotspots, "MALLET", true);
			_malletMach = series_place_sprite("MALLET SPRITE", 0, 0, 0, 100, 2304);
			inv_put_thing_in("MALLET", 204);
			_ripState = 11;
			_ripTrigger = kernel_trigger_create(5);
			break;

		case 5:
			_ripStop = 1;
			kernel_timing_trigger(1, 6);
			break;

		case 6:
			series_unload(_handSeries);
			ws_walk(_G(my_walker), _savedX, _savedY, nullptr, 7, _savedFacing, true);
			break;

		case 7:
			_malletActive = 0;
			player_set_commands_allowed(true);
			break;

		default:
			break;
		}

		_G(player).command_ready = false;
		return;
	}

	if (lookFlag && player_said("ZHENMU SHOU FIGURINE")) {
		digi_play("204R27", 1);
	} else if (lookFlag && player_said(" ")) {
		digi_play("204R06", 1);
	} else if (lookFlag && player_said("BRONZE LANTERN")) {
		digi_play("204R07", 1);
	} else if (lookFlag && player_said("PAGODA")) {
		digi_play("204R08", 1);
	} else if (lookFlag && player_said("GIANT URN")) {
		digi_play("204R09", 1);
	} else if (lookFlag && player_said("GONG")) {
		digi_play("204R10", 1);
	} else if (lookFlag && player_said("MALLET")) {
		digi_play("204R11", 1);
	} else if (lookFlag && player_said("ACOLYTE")) {
		digi_play("204R12", 1);
	} else if (lookFlag && player_said("YOUNG PRIEST")) {
		digi_play("204R13", 1);
	} else if (lookFlag && player_said("FOO DOG")) {
		digi_play("204R28", 1);
	} else if (lookFlag && player_said("BUTTERFLY")) {
		switch (_G(kernel).trigger) {
		case -1:
		case 666:
			player_set_commands_allowed(false);
			_ripState = 13;
			_ripTrigger = kernel_trigger_create(2);
			_G(kernel).trigger_mode = KT_DAEMON;
			kernel_timing_trigger(2, 553);
			break;

		case 2:
			_ripState = 15;
			_ripTrigger3 = kernel_trigger_create(3);
			break;

		case 3:
			digi_play("204R40", 1, 255, 4);
			break;

		case 4:
			_ripState = 13;
			_ripTrigger = kernel_trigger_create(5);
			break;

		case 5:
			_ripStop = 1;
			kernel_timing_trigger(1, 6);
			break;

		case 6:
			player_set_commands_allowed(true);
			break;

		default:
			break;
		}
	} else if (lookFlag && player_said("GIANT URN")) {
		digi_play("204R09", 1);
	} else if (lookFlag && parseMeiTablets()) {
		meiTalksAboutTablet();
	} else if (player_said("walk through", "arch")) {
		_G(kernel).trigger_mode = KT_DAEMON;
		kernel_timing_trigger(2, 580);
		return;
	} else if ((player_said("enter", "PAGODA") || player_said("walk to", "PAGODA") ||
			player_said("walk to", "stairs")) && _acolyteState != 2) {
		_acolyteOrder = 2;
	} else if ((player_said("enter", "PAGODA") || player_said("walk to", "PAGODA") ||
			player_said("walk to", "stairs")) && _acolyteState == 2) {
		_acolyteOrder = 1;
	} else if (takeFlag && player_said("MALLET")) {
		switch (_G(kernel).trigger) {
		case -1:
		case 666:
			_handSeries = series_load("RIP TREK MED REACH HAND POS1", -1, nullptr);
			kernel_timing_trigger(1, 1);
			break;

		case 1:
			player_set_commands_allowed(false);
			_ripState = 11;
			_ripActive = 1;
			_ripTrigger = kernel_trigger_create(2);
			_G(kernel).trigger_mode = KT_DAEMON;
			kernel_timing_trigger(2, 553);
			break;

		case 2:
			_ripState = 12;
			_ripTrigger2 = kernel_trigger_create(3);
			break;

		case 3:
			inv_give_to_player("MALLET");
			terminateMachine(_malletMach);
			_ripState = 11;
			_ripTrigger = kernel_trigger_create(4);
			break;

		case 4:
			_ripStop = 1;
			kernel_timing_trigger(1, 5);
			break;

		case 5:
			ws_walk(_G(my_walker), 510, 325, nullptr, 6, 9, true);
			break;

		case 6:
			hotspot_set_active(_G(currentSceneDef).hotspots, "MALLET", false);
			series_unload(_handSeries);
			player_set_commands_allowed(true);
			break;

		default:
			break;
		}
	} else if (player_said("MALLET", "GONG")) {
		switch (_G(kernel).trigger) {
		case -1:
		case 666:
			player_set_commands_allowed(false);
			_bangSeries = series_load("RIP BANGS GONG", -1, nullptr);
			ws_walk(_G(my_walker), 510, 325, nullptr, 1, 9, true);
			break;

		case 1:
			_ripState = 8;
			_ripTrigger = kernel_trigger_create(2);
			_G(kernel).trigger_mode = KT_DAEMON;
			kernel_timing_trigger(2, 554);
			break;

		case 2:
			_ripState = 9;
			_ripTrigger4 = kernel_trigger_create(3);
			break;

		case 3:
			digi_play("204_S03", 1);
			_ripState = 10;
			_ripTrigger = kernel_trigger_create(4);
			break;

		case 4:
			_ripStop = 1;
			kernel_timing_trigger(1, 5);
			break;

		case 5:
			series_unload(_bangSeries);
			_G(kernel).trigger_mode = KT_DAEMON;
			kernel_timing_trigger(1, 571);
			break;

		default:
			break;
		}
	} else if (player_said("MALLET", "ACOLYTE")) {
		switch (_G(kernel).trigger) {
		case -1:
		case 666:
			player_set_commands_allowed(false);
			ws_walk(_G(my_walker), 497, 325, nullptr, 1, 9, true);
			break;

		case 1:
			_acolyteOrder = 3;
			_acolyteTrigger = kernel_trigger_create(2);
			break;

		case 2:
			kernel_timing_trigger(1, 3);
			break;

		case 3:
			ws_walk(_G(my_walker), 510, 325, nullptr, 3, 9, true);
			player_set_commands_allowed(true);
			break;

		default:
			break;
		}
	} else if (takeFlag && player_said("GONG")) {
		digi_play("204r26", 1);
	} else if (takeFlag && player_said("BUTTERFLY")) {
		switch (_G(kernel).trigger) {
		case -1:
		case 666:
			player_set_commands_allowed(false);
			_ripState = 13;
			_ripTrigger = kernel_trigger_create(2);
			_G(kernel).trigger_mode = KT_DAEMON;
			kernel_timing_trigger(2, 553);
			break;

		case 2:
			_ripState = 14;
			_ripTrigger5 = kernel_trigger_create(3);
			break;

		case 3:
			inv_give_to_player("BUTTERFLY");
			terminateMachine(_butterflyMach);
			digi_play("204R41", 1, 255, 4);
			break;

		case 4:
			_ripState = 13;
			_ripTrigger = kernel_trigger_create(5);
			break;

		case 5:
			_ripStop = 1;
			kernel_timing_trigger(1, 6);
			break;

		case 6:
			player_set_commands_allowed(true);
			break;

		default:
			break;
		}
	} else if (talkFlag && player_said("MEI CHEN")) {
		switch (_G(kernel).trigger) {
		case -1:
		case 666:
			player_set_commands_allowed(false);
			_talkSeries = series_load("RIP TREK TWO HAND TALK POS2", -1, nullptr);
			ws_get_walker_info(_meiWalker, &_G(player_info).x, &_G(player_info).y,
				&_G(player_info).scale, &_G(player_info).depth, &_G(player_info).facing);
			_meiFacing = _G(player_info).facing;
			sendWSMessage_10000(_meiWalker, _G(player_info).x + 1, _G(player_info).y + 1, 4, 3, 1);
			break;

		case 3:
			_meiSide = 0;
			_meiOrder = 4;
			_meiTrigger = kernel_trigger_create(4);
			_G(kernel).trigger_mode = KT_DAEMON;
			kernel_timing_trigger(1, 558);
			break;

		case 4:
			_meiOrder = 10;
			_meiTrigger3 = kernel_trigger_create(5);
			break;

		case 5:
			_ripState = 13;
			_ripActive = 1;
			_ripTrigger = kernel_trigger_create(6);
			_G(kernel).trigger_mode = KT_DAEMON;
			kernel_timing_trigger(2, 553);
			break;

		case 6:
			_ripState = 16;
			_ripTrigger6 = kernel_trigger_create(7);
			break;

		case 7:
			_ripState = 17;
			switch (imath_ranged_rand(1, 3)) {
			case 1:
				digi_play("204r17", 1, 255, 8);
				break;

			case 2:
				digi_play("204r18", 1, 255, 8);
				break;

			default:
				digi_play("204r19", 1, 255, 8);
				break;
			}
			break;

		case 8:
			_ripState = 13;
			_ripTrigger = kernel_trigger_create(9);
			// fall through

		case 9:
			_meiOrder = 11;
			_meiTrigger4 = kernel_trigger_create(10);
			break;

		case 10:
			_meiOrder = 12;
			switch (imath_ranged_rand(1, 3)) {
			case 1:
				digi_play("204M16", 1, 255, 11);
				break;

			case 2:
				digi_play("204M17", 1, 255, 11);
				break;

			default:
				digi_play("204M18", 1, 255, 11);
				break;
			}
			break;

		case 11:
			_meiOrder = 4;
			_meiTrigger = kernel_trigger_create(12);
			break;

		case 12:
			_meiDone = 1;
			_ripStop = 1;
			kernel_timing_trigger(1, 13);
			break;

		case 13:
			sendWSMessage_10000(_meiWalker, _meiTargetX, 323, _meiFacing, 14, 1);
			break;

		case 14:
			series_unload(_talkSeries);
			player_set_commands_allowed(true);
			break;

		default:
			break;
		}
	} else if (talkFlag && player_said("YOUNG PRIEST")) {
		switch (_G(kernel).trigger) {
		case -1:
		case 666:
			player_set_commands_allowed(false);
			_priestFlag = 1;
			_ripState = 18;
			_ripActive = 1;
			_ripTrigger = kernel_trigger_create(2);
			_G(kernel).trigger_mode = KT_DAEMON;
			kernel_timing_trigger(2, 553);
			break;

		case 2:
			_ripState = 19;
			player_set_commands_allowed(true);
			break;

		default:
			break;
		}
	} else if (player_said("AMERICAN CURRENCY", "ACOLYTE") || player_said("CHINESE CURRENCY", "ACOLYTE") ||
			player_said("AMERICAN CURRENCY", "YOUNG PRIEST") || player_said("CHINESE CURRENCY", "YOUNG PRIEST")) {
		digi_play("204r25", 1);
	} else if (takeFlag) {
		static const char *const TAKE_REPLIES[] = { "204r20", "204r21", "204r22", "204r31", "204r32", "204r33" };
		digi_play(TAKE_REPLIES[imath_ranged_rand(1, 6) - 1], 1);
		return;
	} else if (gearFlag) {
		static const char *const GEAR_REPLIES[] = { "204r20", "204r23", "204r22", "204r31", "204r32", "204r33" };
		digi_play(GEAR_REPLIES[imath_ranged_rand(1, 6) - 1], 1);
		return;
	} else {
		return;
	}

	_G(player).command_ready = false;
}
bool Room204::parseMeiTablets() {
	struct Tablet {
		const char *_name;
		int _side;
		int _targetX;
		int _minX;
		int _maxX;
	};
	static const Tablet TABLETS[] = {
		{ "SHIH CHI TABLETS",     0, 1663, 1501, 9999 },
		{ "LI SAO TABLETS",       0, 1576, 1501, 9999 },
		{ "SHIH CHING TABLETS",   0, 1494, 1401, 9999 },
		{ "CONFUCIAN ANALECTS",   0, 1412, 1281, 9999 },
		{ "TAO-TE CHING TABLETS", 0, 1328, -9999, 9999 },
		{ "SHIH CHI TABLETS",     0, 1245, -9999, 1299 },
		{ "LAO-TZU TABLETS",      1, 800, 701, 9999 },
		{ "SHANG TABLETS",        1, 717, -9999, 899 },
		{ "TABLETS OF HISTORY",   1, 670, -9999, 9999 },
		{ "CONFUCIAN ANALECTS",   1, 555, -9999, 1279 },
		{ "LAO-TZU TABLETS",      1, 472, -9999, 639 }
	};

	player_update_info();
	const int x = _G(player_info).x;
	bool found = false;

	for (const Tablet &t : TABLETS) {
		if (player_said(t._name) && x >= t._minX && x <= t._maxX) {
			_meiSide = t._side;
			_meiTargetX = t._targetX;
			found = true;
		}
	}

	return found;
}

void Room204::meiTalksAboutTablet() {
	switch (_G(kernel).trigger) {
	case -1:
	case 666:
		player_set_commands_allowed(false);
		kernel_timing_trigger(1, _meiX != _meiTargetX ? 2 : 5);
		break;

	case 2:
		player_update_info();
		ws_get_walker_info(_meiWalker, &_meiNewX, &_G(player_info).y, &_G(player_info).scale,
			&_G(player_info).depth, &_G(player_info).facing);
		_G(kernel).trigger_mode = KT_DAEMON;
		kernel_timing_trigger(1, 569);
		break;

	case 3:
		placeMeiOffScreen();
		sendWSMessage_10000(_meiWalker, _meiTargetX, 323, _meiSide == 1 ? 10 : 2, 4, 1);
		break;

	case 4:
		deleteMeiHotspot();
		addMeiHotspot();
		_meiX = _meiTargetX;
		kernel_timing_trigger(1, 5);
		break;

	case 5:
		_meiOrder = 3;
		_G(kernel).trigger_mode = KT_DAEMON;
		kernel_timing_trigger(1, 558);
		_G(kernel).trigger_mode = KT_PARSE;
		_meiTrigger = kernel_trigger_create(6);
		break;

	case 6:
		_meiOrder = 7;
		_meiTrigger2 = kernel_trigger_create(7);
		break;

	case 7:
		digi_play(meiTabletSound(), 1, 255, 8);
		break;

	case 8:
		_meiOrder = 3;
		_meiTrigger = kernel_trigger_create(9);
		break;

	case 9:
		_meiDone = 1;
		kernel_timing_trigger(1, 10);
		break;

	case 10:
		player_set_commands_allowed(true);
		break;

	default:
		break;
	}
}

const char *Room204::meiTabletSound() const {
	switch (_meiTargetX) {
	case 1663: return "204M09";
	case 1576: return "204M08";
	case 1494: return "204M07";
	case 1412: return "204M06";
	case 1328: return "204M14";
	case 1245: return "204M15";
	case 800: return "204M04";
	case 717: return "204M05";
	case 670: return "204M10";
	case 555: return "204M13";
	default: return "204M11";
	}
}

void Room204::placeMeiOffScreen() {
	int32 status;
	ScreenContext *screen = vmng_screen_find(_G(gameDrawBuff), &status);
	const int scroll = imath_abs(screen->x1);

	if (_G(player_info).x > _meiNewX && scroll > _meiNewX) {
		sendWSMessage_60000(_meiWalker);
		_meiWalker = triggerMachineByHash_3000(8, 4, *S2_MEI_NORMAL_DIRS, *S2_MEI_SHADOW_DIRS, scroll - 20, 323, 3, Walker::player_walker_callback, "mc walker room 204");
	}

	if (_G(player_info).x < _meiNewX && scroll + 639 < _meiNewX) {
		sendWSMessage_60000(_meiWalker);
		_meiWalker = triggerMachineByHash_3000(8, 4, *S2_MEI_NORMAL_DIRS, *S2_MEI_SHADOW_DIRS, scroll + 680, 323, 3, Walker::player_walker_callback, "mc walker room 204");
	}
}

void Room204::convHandler() {
	const int32 who = conv_whos_talking();

	if (_G(kernel).trigger == 1) {
		if (who == 0)
			_priestFlag = 1;
		else if (who == 1)
			_ripState = 21;

		conv_resume(conv_get_handle());
	} else {
		if (who == 0)
			_priestFlag = 2;
		else if (who == 1)
			_ripState = 20;

		if (conv_sound_to_play()) {
			digi_play(conv_sound_to_play(), 1, 255, 1);
			return;
		}

		conv_resume(conv_get_handle());
	}
}

void Room204::initWalkerSeries() {
	ws_walk_load_walker_series(S2_MEI_NORMAL_DIRS, S2_MEI_NORMAL_NAMES, false);
	ws_walk_load_shadow_series(S2_MEI_SHADOW_DIRS, DEMO_MEI_SHADOW_NAMES);
}

void Room204::addMeiHotspot() {
	HotSpotRec *spot = hotspot_new(_meiTargetX - 10, 273, _meiTargetX + 10, 323);
	hotspot_newVerb(spot, "TALK TO");
	hotspot_newVocab(spot, "MEI CHEN");

	spot->cursor_number = 7;
	spot->feet_x = _meiTargetX + 20;
	spot->feet_y = 333;
	spot->facing = 10;

	_G(currentSceneDef).hotspots = hotspot_add(_G(currentSceneDef).hotspots, spot, true);
}

void Room204::deleteMeiHotspot() {
	for (HotSpotRec *spot = _G(currentSceneDef).hotspots; spot != nullptr; spot = spot->next) {
		if (!scumm_stricmp(spot->vocab, "MEI CHEN")) {
			_G(currentSceneDef).hotspots = hotspot_delete_record(_G(currentSceneDef).hotspots, spot);
			break;
		}
	}
}

void Room204::fireTrigger(int32 &trigger) {
	if (trigger != -1) {
		kernel_trigger_dispatchx(trigger);
		trigger = -1;
	}
}

void Room204::ripAnim(int series, int first, int last, int hold1, int hold2) {
	sendWSMessage_10000(1, _ripMach, series, first, last, 555, series, hold1, hold2, 0);
}

void Room204::meiAnim(int series, int first, int last, int hold1, int hold2) {
	sendWSMessage_10000(1, _meiMach, series, first, last, 559, series, hold1, hold2, 0);
}

void Room204::acolyteAnim(int series, int first, int last, int trigger, int hold) {
	sendWSMessage_10000(1, _acolyteMach, series, first, last, trigger, series, hold, hold, 0);
}

void Room204::startRip(bool absolute) {
	_ripPose = 1;
	_ripStop = 0;
	player_update_info();
	ws_hide_walker(_G(my_walker));

	if (!absolute) {
		_ripTrigger4 = -1;
		_ripMach = TriggerMachineByHash(1, 1, 0, 0, 0, 0, 0, 0, 100, _G(player_info).depth, false, triggerMachineByHashCallback, "Rip Delta Machine State");

		if (_ripState == 8) {
			ripAnim(_bangSeries, 1, 1, 1, 1);
			_ripPose = 8;
		}

		_ripShadow = series_place_sprite("SAFARI SHADOW 3", 0, _G(player_info).x, _G(player_info).y, _G(player_info).scale, _G(player_info).depth);
		return;
	}

	_ripMach = TriggerMachineByHash(1, 1, 0, 0, 0, 0, _G(player_info).x, _G(player_info).y, _G(player_info).scale, _G(player_info).depth, _ripActive != 0, triggerMachineByHashCallback, "Rip Absolute Machine State");

	const char *shadow = nullptr;
	switch (_ripState) {
	case 2:
		ripAnim(_headTurnSeries, 1, 1, 1, 1);
		shadow = "SAFARI SHADOW 5";
		_ripPose = 2;
		break;

	case 5:
		_talk4Series = series_load("RIP TREK L HAND TALK POS4", -1, nullptr);
		ripAnim(_talk4Series, 1, 1, 1, 1);
		shadow = "SAFARI SHADOW 4";
		_ripPose = 5;
		break;

	case 8:
		ripAnim(_bangSeries, 1, 1, 1, 1);
		shadow = "SAFARI SHADOW 3";
		_ripPose = 8;
		break;

	case 11:
		ripAnim(_handSeries, 1, 1, 1, 1);
		shadow = "SAFARI SHADOW 1";
		_ripPose = 11;
		break;

	case 13:
		_lowReachSeries = series_load("RIP TREK LOW REACH POS2", -1, nullptr);
		ripAnim(_lowReachSeries, 1, 1, 1, 1);
		shadow = "SAFARI SHADOW 2";
		_ripPose = 13;
		break;

	case 18:
		_talk3Series = series_load("RIP TREK HAND TALK POS3", -1, nullptr);
		shadow = "SAFARI SHADOW 3";
		ripAnim(_talk3Series, 1, 1, 1, 1);
		_ripPose = 18;
		break;

	default:
		break;
	}

	if (shadow)
		_ripShadow = series_place_sprite(shadow, 0, _G(player_info).x, _G(player_info).y, _G(player_info).scale, 3840);
}

void Room204::ripDispatch() {
	const int pose = _ripPose;
	const int want = _ripState;

	if (pose == 11 && want == 11)
		fireTrigger(_ripTrigger);
	if (pose == 12 && want == 12)
		fireTrigger(_ripTrigger2);
	if (pose == 2 && want == 2)
		fireTrigger(_ripTrigger);
	if (pose == 8 && want == 8)
		fireTrigger(_ripTrigger);
	if (pose == 4 && want == 4)
		fireTrigger(_ripTrigger8);
	if (pose == 3 && want == 3)
		fireTrigger(_ripTrigger7);
	if (pose == 5 && want == 5)
		fireTrigger(_ripTrigger);
	if (pose == 6 && want == 6)
		fireTrigger(_ripTrigger6);
	if (pose == 9 && want == 9)
		fireTrigger(_ripTrigger4);
	if (pose == 14 && want == 14)
		fireTrigger(_ripTrigger5);
	if (pose == 15 && want == 15)
		fireTrigger(_ripTrigger3);
	if (pose == 13 && want == 13)
		fireTrigger(_ripTrigger);
	if (pose == 16 && want == 16)
		fireTrigger(_ripTrigger6);
	if (pose == 18 && want == 18)
		fireTrigger(_ripTrigger);
	if (pose == 21 && want == 21)
		fireTrigger(_ripTrigger6);

	if (_ripStop != 0) {
		terminateMachine(_ripMach);
		ws_unhide_walker(_G(my_walker));
		terminateMachine(_ripShadow);
		_ripActive = 0;

		if (_ripPose == 18)
			series_unload(_talk3Series);
		if (_ripPose == 5)
			series_unload(_talk4Series);
	} else {
		kernel_timing_trigger(1, 556);
	}
}

void Room204::ripPoseStep() {
	const int want = _ripState;

	switch (_ripPose) {
	case 2:
		if (want == 2) {
			ripAnim(_headTurnSeries, 1, 1, 1, 1);
		} else if (want == 3) {
			ripAnim(_headTurnSeries, 1, 5, 5, 5);
			_ripPose = 3;
		} else if (want == 4) {
			ripAnim(_headTurnSeries, 6, 10, 10, 10);
			_ripPose = 4;
		}
		break;

	case 3:
		if (want == 2) {
			ripAnim(_headTurnSeries, 5, 1, 1, 1);
			_ripPose = 2;
		} else if (want == 3) {
			ripAnim(_headTurnSeries, 5, 5, 5, 5);
		}
		break;

	case 4:
		if (want == 2) {
			ripAnim(_headTurnSeries, 10, 5, 5, 5);
			_ripPose = 2;
		} else if (want == 4) {
			ripAnim(_headTurnSeries, 10, 10, 10, 10);
		}
		break;

	case 5:
		if (want == 5) {
			ripAnim(_talk4Series, 1, 1, 1, 1);
		} else if (want == 6 || want == 7) {
			ripAnim(_talk4Series, 1, 5, 5, 5);
			_ripPose = 6;
		}
		break;

	case 6:
		if (want == 6) {
			ripAnim(_talk4Series, 5, 5, 5, 5);
		} else if (want == 7) {
			const int frame = imath_ranged_rand(6, 9);
			ripAnim(_talk4Series, frame, frame, frame, frame);
		} else if (want == 5) {
			ripAnim(_talk4Series, 10, 17, 1, 1);
			_ripPose = 5;
		}
		break;

	case 8:
		if (want == 8) {
			ripAnim(_bangSeries, 1, 1, 1, 1);
		} else if (want == 9) {
			ripAnim(_bangSeries, 1, 16, 16, 16);
			_ripPose = 9;
		}
		break;

	case 9:
		if (want == 9) {
			ripAnim(_bangSeries, 16, 16, 16, 16);
		} else if (want == 10) {
			ripAnim(_bangSeries, 17, 34, 34, 34);
			_ripPose = 8;
			_ripState = 8;
		}
		break;

	case 11:
		if (want == 11) {
			ripAnim(_handSeries, 1, 1, 1, 1);
		} else if (want == 12) {
			ripAnim(_handSeries, 1, 10, 10, 10);
			_ripPose = 12;
		}
		break;

	case 12:
		if (want == 12) {
			ripAnim(_handSeries, 10, 10, 10, 10);
		} else if (want == 11) {
			ripAnim(_handSeries, 10, 1, 1, 1);
			_ripPose = 11;
		}
		break;

	case 13:
		if (want == 13) {
			ripAnim(_lowReachSeries, 1, 1, 1, 1);
		} else if (want == 14) {
			ripAnim(_lowReachSeries, 1, 16, 16, 16);
			_ripPose = 14;
		} else if (want == 15) {
			ripAnim(_lowReachSeries, 1, 14, 14, 14);
			_ripPose = 15;
		} else if (want == 16 || want == 17) {
			ripAnim(_talkSeries, 1, 5, 5, 5);
			_ripPose = 16;
		}
		break;

	case 14:
		if (want == 14) {
			ripAnim(_lowReachSeries, 16, 16, 16, 16);
		} else if (want == 13) {
			ripAnim(_lowReachSeries, 16, 1, 1, 1);
			_ripPose = 13;
		}
		break;

	case 15:
		if (want == 15) {
			ripAnim(_lowReachSeries, 14, 14, 14, 14);
		} else if (want == 13) {
			ripAnim(_lowReachSeries, 14, 1, 1, 1);
			_ripPose = 13;
		}
		break;

	case 16:
		if (want == 16) {
			ripAnim(_talkSeries, 5, 5, 5, 5);
		} else if (want == 17) {
			const int frame = imath_ranged_rand(6, 12);
			ripAnim(_talkSeries, frame, frame, frame, frame);
		} else if (want == 13) {
			ripAnim(_talkSeries, 13, 19, 19, 19);
			_ripPose = 13;
		}
		break;

	case 18:
		if (want == 18) {
			ripAnim(_talk3Series, 1, 1, 1, 1);
		} else if (want == 19) {
			_ripState = 21;
			_ripTrigger6 = kernel_trigger_create(577);
			kernel_timing_trigger(1, 555);
		} else if (want == 20 || want == 21) {
			ripAnim(_talk3Series, 1, 7, 7, 7);
			_ripPose = 21;
		}
		break;

	case 21:
		if (want == 21) {
			ripAnim(_talk3Series, 8, 8, 8, 8);
		} else if (want == 20) {
			const int frame = imath_ranged_rand(8, 10);
			ripAnim(_talk3Series, frame, frame, frame, frame);
		} else if (want == 18) {
			ripAnim(_talk3Series, 9, 16, 16, 16);
			_ripPose = 18;
		}
		break;

	default:
		break;
	}
}

void Room204::startMei() {
	_meiTrigger5 = -1;
	_meiTrigger6 = -1;
	_meiDone = -1;
	_meiPrevPose = -1;

	ws_get_walker_info(_meiWalker, &_G(player_info).x, &_G(player_info).y, &_G(player_info).scale,
		&_G(player_info).depth, &_G(player_info).facing);
	if (_G(player_info).y == 323)
		_G(player_info).depth = 3840;

	_meiMach = TriggerMachineByHash(1, 1, 0, 0, 0, 0, _G(player_info).x, _G(player_info).y, _G(player_info).scale, _G(player_info).depth, _meiSide != 0, triggerMachineByHashCallback, "Mei Chen other states machine");
	_meiShadow = series_place_sprite("SAFARI SHADOW 2", 0, _G(player_info).x, _G(player_info).y, _G(player_info).scale, 3840);

	if (_meiOrder == 3) {
		_meiHandOutSeries = series_load("MEI TREK RT HAND OUT POS2", -1, nullptr);
		meiAnim(_meiHandOutSeries, 1, 1, 1, 1);
		_meiPose = 3;
	} else if (_meiOrder == 4) {
		_meiTalkLoopSeries = series_load("MEI TREK TALK LOOP POS4", -1, nullptr);
		meiAnim(_meiTalkLoopSeries, 1, 1, 1, 1);
		_meiPose = 4;
	}

	ws_hide_walker(_meiWalker);
}

void Room204::meiDispatch() {
	const int pose = _meiPose;
	const int order = _meiOrder;

	if (pose == 3 && order == 3)
		fireTrigger(_meiTrigger);
	if (pose == 4 && order == 4)
		fireTrigger(_meiTrigger);
	if (pose == 10 && order == 10)
		fireTrigger(_meiTrigger3);
	if (pose == 11 && order == 11)
		fireTrigger(_meiTrigger4);
	if (pose == 5 && order == 5)
		fireTrigger(_meiTrigger5);
	if (pose == 6 && order == 6)
		fireTrigger(_meiTrigger6);
	if (pose == 9 && (order == 7 || order == 9))
		fireTrigger(_meiTrigger2);

	if (_meiDone == 1) {
		terminateMachine(_meiMach);
		ws_unhide_walker(_G(my_walker));
		_meiSide = 0;
		terminateMachine(_meiShadow);
		ws_unhide_walker(_meiWalker);

		if (_meiPose == 3)
			series_unload(_meiHandOutSeries);
		else if (_meiPose == 4)
			series_unload(_meiTalkLoopSeries);
	} else {
		kernel_timing_trigger(1, 560);
	}
}

void Room204::meiPoseStep() {
	const int order = _meiOrder;

	switch (_meiPose) {
	case 3:
		if (order == 3) {
			meiAnim(_meiHandOutSeries, 1, 1, 1, 1);
			if (_meiPrevPose == 9)
				series_unload(_meiReadSeries);
		} else if (order == 5) {
			meiAnim(_meiHandOutSeries, 1, 10, 10, 10);
			_meiPose = 5;
		} else if (order == 6) {
			meiAnim(_meiPassesSeries, 1, 6, 6, 6);
			_meiPose = 6;
		} else if (order == 7 || order == 9) {
			_meiReadSeries = series_load("MEI READS TABLETS", -1, nullptr);
			meiAnim(_meiReadSeries, 1, 15, 15, 15);
			_meiPose = 9;
		} else if (order == 14) {
			meiAnim(_mcTurnSeries, 1, 19, 19, 19);
			digi_play("204M30", 1);
			_meiOrder = 15;
		} else if (order == 15) {
			meiAnim(_mcTurnSeries, 20, 55, 55, 55);
			_meiOrder = 3;
		}
		break;

	case 4:
		if (order == 4) {
			meiAnim(_meiTalkLoopSeries, 1, 1, 1, 1);
		} else if (order >= 10 && order <= 12) {
			sendWSMessage_10000(1, _meiMach, _meiTalkLoopSeries, 1, 14, 559, _meiTalkLoopSeries, 15, 15, 0);
			_meiPose = 10;
		}
		break;

	case 5:
		if (order == 3) {
			meiAnim(_meiHandOutSeries, 10, 1, 1, 1);
			_meiPose = 3;
		} else if (order == 5) {
			meiAnim(_meiHandOutSeries, 10, 10, 10, 10);
		}
		break;

	case 6:
		if (order == 3) {
			meiAnim(_meiPassesSeries, 6, 1, 1, 1);
			_meiPose = 3;
		} else if (order == 6) {
			meiAnim(_meiPassesSeries, 6, 6, 6, 6);
		}
		break;

	case 9:
		if (order == 3) {
			meiAnim(_meiReadSeries, 15, 1, 1, 1);
			_meiPrevPose = _meiPose;
			_meiPose = 3;
		} else if (order == 7) {
			meiAnim(_meiReadSeries, 16, 29, 29, 16);
			_ripState = 8;
		} else if (order == 8) {
			meiAnim(_meiReadSeries, 29, 16, 16, 16);
			_meiOrder = 7;
		} else if (order == 9) {
			meiAnim(_meiReadSeries, 15, 15, 15, 15);
		}
		break;

	case 10:
		if (order == 4) {
			meiAnim(_meiTalkLoopSeries, 15, 1, 1, 1);
			_meiPose = 4;
		} else if (order == 10) {
			meiAnim(_meiTalkLoopSeries, 15, 15, 15, 15);
		} else if (order == 11 || order == 12) {
			meiAnim(_meiTalkLoopSeries, 42, 51, 51, 51);
			_meiPose = 11;
		} else if (order == 13) {
			meiAnim(_meiTalkLoopSeries, 29, 41, 41, 41);
		}
		break;

	case 11:
		if (order == 4 || order == 10) {
			meiAnim(_meiTalkLoopSeries, 56, 65, 65, 65);
			_meiPose = 10;
		} else if (order == 11) {
			meiAnim(_meiTalkLoopSeries, 51, 51, 51, 51);
		} else if (order == 12) {
			const int frame = imath_ranged_rand(51, 55);
			meiAnim(_meiTalkLoopSeries, frame, frame, frame, frame);
		}
		break;

	default:
		break;
	}
}

void Room204::startAcolyte() {
	_acolyteState = 1;
	_acolyteOrder = 1;
	_acolyteTrigger = -1;
	_acolyteMach = TriggerMachineByHash(1, 1, 0, 0, 0, 0, 0, 0, 100, 2048, false, triggerMachineByHashCallback, "Acolyte Guarding Entrance");
	acolyteAnim(_haltSeries, 1, 1, 562, 1);
	_acolyteState = 1;
}

void Room204::acolyteStep() {
	switch (_acolyteState) {
	case 1:
		if (_acolyteOrder == 1) {
			acolyteAnim(_haltSeries, 1, 1, -1, 1);
			kernel_timing_trigger(60, 562);
		} else if (_acolyteOrder == 2) {
			acolyteAnim(_haltSeries, 1, 16, 562, 16);
			_acolyteState = 2;
		} else if (_acolyteOrder == 3) {
			ws_hide_walker(_G(my_walker));
			_grabSeries = series_load("ACOLYTE GRABS MALLET", -1, nullptr);
			acolyteAnim(_grabSeries, 1, 6, 562, 6);
			_acolyteState = 3;
			_acolyteOrder = 4;
		}
		break;

	case 2:
		if (_acolyteOrder == 1) {
			acolyteAnim(_haltSeries, 16, 1, 562, 1);
			_acolyteState = 1;
		} else if (_acolyteOrder == 2) {
			acolyteAnim(_haltSeries, 16, 16, 562, 16);
		}
		break;

	case 3:
		if (_acolyteOrder == 1) {
			ws_unhide_walker(_G(my_walker));
			acolyteAnim(_haltSeries, 1, 1, 562, 1);
			_acolyteState = 1;
			hotspot_set_active(_G(currentSceneDef).hotspots, "MALLET", true);
			_malletMach = series_place_sprite("MALLET SPRITE", 0, 0, 0, 100, 2304);
			inv_put_thing_in("MALLET", 204);
			series_unload(_grabSeries);
		} else if (_acolyteOrder == 3) {
			acolyteAnim(_grabSeries, 6, 6, 562, 6);
		} else if (_acolyteOrder == 4) {
			acolyteAnim(_grabSeries, 7, 43, 562, 43);
			digi_play("204_s01", 1);
			_acolyteOrder = 1;
		}
		break;

	default:
		break;
	}
}

void Room204::startPriest() {
	_priestPose = 1;
	_priestFlag = 1;
	_priestTrigger = -1;
	_priestMach = TriggerMachineByHash(1, 1, 0, 0, 0, 0, 360, 305, 100, 2048, false, triggerMachineByHashCallback, "Young Priest State Machine");
	_priestSeries = series_load("PRIEST WALKER", -1, nullptr);
	sendWSMessage_10000(1, _priestMach, _priestSeries, 2, 2, 575, _priestSeries, 2, 2, 0);
	_priestPose = 1;
}

void Room204::priestStep() {
	if (_priestFlag == 1) {
		sendWSMessage_10000(1, _priestMach, _priestSeries, 2, 2, 575, _priestSeries, 2, 2, 0);
	} else if (_priestFlag == 2) {
		const int frame = imath_ranged_rand(1, 2);
		sendWSMessage_10000(1, _priestMach, _priestSeries, frame, frame, 575, _priestSeries, frame, frame, 0);
	}
}

void Room204::addPriestHotspot() {
	HotSpotRec *spot = hotspot_new(350, 255, 370, 305);
	hotspot_newVerb(spot, "TALK TO");
	hotspot_newVocab(spot, "YOUNG PRIEST");

	spot->cursor_number = 7;
	spot->feet_x = 510;
	spot->feet_y = 325;
	spot->facing = 9;

	_G(currentSceneDef).hotspots = hotspot_add(_G(currentSceneDef).hotspots, spot, true);
}

void Room204::daemon() {
	switch (_G(kernel).trigger) {
	case 50:
		player_set_commands_allowed(true);
		break;

	case 500:
		kernel_timing_trigger(120, 501);
		break;

	case 501:
		_ripMach = TriggerMachineByHash(1, 1, 0, 0, 0, 0, 0, 0, 100, _G(player_info).depth, false, triggerMachineByHashCallback, "Rip Delta Machine State");
		sendWSMessage_10000(1, _ripMach, _ripDropsSeries, 1, 2, 502, _ripDropsSeries, 2, 2, 0);
		break;

	case 502:
		digi_play("204_s02", 1);
		sendWSMessage_10000(1, _ripMach, _ripDropsSeries, 3, 40, 503, _ripDropsSeries, 40, 40, 0);
		break;

	case 503:
		terminateMachine(_ripMach);
		ws_demand_location(_G(my_walker), 1751, 330);
		ws_demand_facing(_G(my_walker), 5);
		_ripState = 2;
		_ripTrigger = kernel_trigger_create(504);
		kernel_timing_trigger(2, 553);
		break;

	case 504:
		_ripState = 3;
		_ripTrigger7 = kernel_trigger_create(505);
		break;

	case 505:
		_ripState = 2;
		_ripTrigger = kernel_trigger_create(506);
		break;

	case 506:
		_ripState = 4;
		_ripTrigger8 = kernel_trigger_create(507);
		break;

	case 507:
		_ripState = 2;
		_ripTrigger = kernel_trigger_create(508);
		sendWSMessage_10000(_meiWalker, 1760, 335, 10, 514, 1);
		break;

	case 508:
		_ripStop = 1;
		kernel_timing_trigger(1, 509);
		break;

	case 509:
		ws_walk(_G(my_walker), 1752, 331, nullptr, 512, 4, true);
		break;

	case 512:
		_ripState = 5;
		_ripTrigger = kernel_trigger_create(513);
		kernel_timing_trigger(1, 553);
		break;

	case 513:
		_ripState = 6;
		break;

	case 514:
		_ripTrigger6 = kernel_trigger_create(515);
		break;

	case 515:
		_ripState = 7;
		digi_play("204r01", 1, 255, 516);
		break;

	case 516:
		_ripState = 6;
		_ripTrigger6 = kernel_trigger_create(518);
		break;

	case 518:
		_meiOrder = 3;
		_meiSide = 1;
		kernel_timing_trigger(1, 558);
		kernel_timing_trigger(2, 519);
		break;

	case 519:
		_meiOrder = 3;
		_meiTrigger = kernel_trigger_create(520);
		break;

	case 520:
		_meiOrder = 5;
		_meiTrigger5 = kernel_trigger_create(521);
		break;

	case 521:
		digi_play("204m01", 1, 255, 522);
		break;

	case 522:
		_meiOrder = 3;
		_meiTrigger = kernel_trigger_create(523);
		break;

	case 523:
		_ripState = 6;
		_ripTrigger6 = kernel_trigger_create(524);
		break;

	case 524:
		_ripState = 7;
		digi_play("204r02", 1, 255, 525);
		break;

	case 525:
		_ripState = 6;
		_meiOrder = 6;
		_meiTrigger6 = kernel_trigger_create(526);
		break;

	case 526:
		digi_play("204m02", 1);
		_meiOrder = 3;
		_meiTrigger = kernel_trigger_create(527);
		break;

	case 527:
		_ripState = 7;
		digi_play("204r03", 1, 255, 528);
		break;

	case 528:
		inv_give_to_player("HALL OF CLASSICS PASS");
		_ripState = 5;
		_ripTrigger = kernel_trigger_create(529);
		break;

	case 529:
		_meiOrder = 3;
		_meiTrigger = kernel_trigger_create(530);
		break;

	case 530:
		_meiDone = 1;
		_ripStop = 1;
		kernel_timing_trigger(2, 551);
		break;

	case 531:
		_meiOrder = 4;
		_meiSide = 0;
		kernel_timing_trigger(1, 558);
		kernel_timing_trigger(3, 532);
		break;

	case 532:
		_meiTrigger = kernel_trigger_create(533);
		break;

	case 533:
		_meiOrder = 10;
		_meiTrigger3 = kernel_trigger_create(534);
		break;

	case 534:
		ws_walk(_G(my_walker), 1620, 347, nullptr, 535, 10, true);
		break;

	case 535:
		_talkSeries = series_load("RIP TREK TWO HAND TALK POS2", -1, nullptr);
		_ripState = 13;
		_ripActive = 1;
		kernel_timing_trigger(2, 553);
		kernel_timing_trigger(4, 536);
		break;

	case 536:
		_ripState = 16;
		_ripTrigger6 = kernel_trigger_create(537);
		break;

	case 537:
		_ripState = 17;
		digi_play("204r34", 1, 255, 538);
		break;

	case 538:
		_ripState = 16;
		_meiOrder = 13;
		kernel_timing_trigger(60, 539);
		break;

	case 539:
		_meiOrder = 11;
		_meiTrigger4 = kernel_trigger_create(540);
		break;

	case 540:
		_meiOrder = 12;
		digi_play("204M20", 1, 255, 541);
		break;

	case 541:
		_meiOrder = 10;
		_ripState = 17;
		digi_play("204r35", 1, 255, 542);
		break;

	case 542:
		digi_play("204r36", 1, 255, 543);
		break;

	case 543:
		_ripState = 13;
		_meiTrigger3 = kernel_trigger_create(544);
		break;

	case 544:
		_meiOrder = 11;
		_meiTrigger4 = kernel_trigger_create(545);
		break;

	case 545:
		_meiOrder = 12;
		digi_play("204M21", 1, 255, 546);
		break;

	case 546:
		_meiOrder = 4;
		_ripTrigger = kernel_trigger_create(547);
		break;

	case 547:
		_meiTrigger = kernel_trigger_create(548);
		_ripStop = 1;
		break;

	case 548:
		_meiDone = 1;
		player_set_commands_allowed(true);
		kernel_timing_trigger(1, 549);
		break;

	case 549:
		series_unload(_talkSeries);
		_meiTargetX = 1494;
		sendWSMessage_10000(_meiWalker, _meiTargetX, 323, 2, 550, 1);
		break;

	case 550:
		addMeiHotspot();
		player_set_commands_allowed(true);
		break;

	case 551:
		_meiTargetX = 1663;
		sendWSMessage_10000(_meiWalker, 1710, 335, 9, 566, 1);
		_meiTrigger = kernel_trigger_create(50);
		series_unload(_ripDropsSeries);
		series_unload(_meiPassesSeries);
		break;

	case 553:
		startRip(true);
		break;

	case 554:
		startRip(false);
		break;

	case 555:
		ripDispatch();
		break;

	case 556:
		ripPoseStep();
		break;

	case 557:
		switch (imath_ranged_rand(1, 3)) {
		case 1:
			digi_play("950_s02", 2, 60, -1);
			kernel_timing_trigger(1500, 557);
			break;

		case 2:
			digi_play("950_s03", 2, 60, -1);
			kernel_timing_trigger(1020, 557);
			break;

		default:
			digi_play("950_s04", 2, 60, -1);
			kernel_timing_trigger(540, 557);
			break;
		}
		break;

	case 558:
		startMei();
		break;

	case 559:
		meiDispatch();
		break;

	case 560:
		meiPoseStep();
		break;

	case 561:
		startAcolyte();
		break;

	case 562:
		if (_acolyteOrder == 1 && _acolyteState == 1)
			fireTrigger(_acolyteTrigger);

		kernel_timing_trigger(1, 563);
		break;

	case 563:
		acolyteStep();
		break;

	case 564:
		if (_meiX != _meiTargetX) {
			_meiOrder = 3;
			_meiTrigger = kernel_trigger_create(565);
		}
		break;

	case 565:
		_meiDone = 1;
		kernel_timing_trigger(1, 566);
		break;

	case 566:
		addMeiHotspot();
		sendWSMessage_10000(_meiWalker, _meiTargetX, 323, 2, 567, 1);
		break;

	case 567:
		_meiX = _meiTargetX;
		player_set_commands_allowed(true);
		break;

	case 569:
		_G(kernel).trigger_mode = KT_PARSE;
		kernel_timing_trigger(5, g_engine->game_camera_panning() ? 2 : 3);
		break;

	case 570:
		kernel_timing_trigger(1, g_engine->game_camera_panning() ? 581 : 582);
		break;

	case 571:
		kernel_timing_trigger(1, 574);
		kernel_timing_trigger(2, 572);
		break;

	case 572:
		_priestTrigger = kernel_trigger_create(573);
		break;

	case 573:
		addPriestHotspot();
		player_set_commands_allowed(true);
		break;

	case 574:
		startPriest();
		break;

	case 575:
		if (_priestFlag == 1 && _priestPose == 1)
			fireTrigger(_priestTrigger);

		kernel_timing_trigger(1, 576);
		break;

	case 576:
		priestStep();
		break;

	case 577:
		_G(kernel).trigger_mode = KT_PARSE;
		conv_load("conv201a", -5, 10, 747);
		conv_play();
		break;

	case 578:
		_ripState = 18;
		_ripTrigger = kernel_trigger_create(579);
		_priestFlag = 1;
		break;

	case 579:
		_ripStop = 1;
		player_set_commands_allowed(true);
		break;

	case 580:
		if (_meiTargetX != 0)
			player_set_commands_allowed(false);

		_talkSeries = series_load("RIP TREK TWO HAND TALK POS2", -1, nullptr);
		_mcTurnSeries = series_load("MC TURN AND TALK", -1, nullptr);

		switch (_meiX) {
		case 472:
		case 555:
		case 670:
		case 717:
		case 800:
		case 1245:
			_meiTargetX = 1412;
			kernel_timing_trigger(1, 581);
			break;

		default:
			kernel_timing_trigger(1, 583);
			break;
		}
		break;

	case 581:
		player_update_info();
		ws_get_walker_info(_meiWalker, &_meiNewX, &_G(player_info).y, &_G(player_info).scale,
			&_G(player_info).depth, &_G(player_info).facing);
		kernel_timing_trigger(1, 570);
		break;

	case 582:
		placeMeiOffScreen();
		sendWSMessage_10000(_meiWalker, _meiTargetX, 323, 2, 583, 1);
		break;

	case 583:
		ws_walk(_G(my_walker), _meiTargetX + 30, 328, nullptr, 584, 10, true);
		break;

	case 584:
		_ripState = 13;
		_ripActive = 1;
		_ripTrigger = kernel_trigger_create(585);
		kernel_timing_trigger(2, 553);
		_meiSide = 0;
		_meiOrder = 3;
		kernel_timing_trigger(1, 558);
		break;

	case 585:
		_ripState = 16;
		_ripTrigger6 = kernel_trigger_create(586);
		break;

	case 586:
		_ripState = 17;
		digi_play("204r29", 1, 255, 587);
		break;

	case 587:
		_ripState = 13;
		_meiOrder = 14;
		_meiTrigger = kernel_trigger_create(588);
		break;

	case 588:
		_meiDone = 1;
		_ripTrigger = kernel_trigger_create(589);
		break;

	case 589:
		_ripStop = 1;
		kernel_timing_trigger(5, 590);
		break;

	case 590:
		ws_walk(_G(my_walker), 1874, 333, nullptr, 591, 9, true);
		break;

	case 591:
		series_unload(_talkSeries);
		series_unload(_mcTurnSeries);
		fadeOut(592, 30);
		break;

	case 592:
		digi_stop(2);
		_G(game).setRoom(203);
		break;

	default:
		break;
	}
}

} // namespace Demo
} // namespace Rooms
} // namespace Riddle
} // namespace M4
