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

#include "ngi/adv/anigames/app.h"
#include "ngi/adv/anigames/inifile.h"
#include "ngi/adv/anigames/resources.h"

namespace NGI {

namespace AniGames {

// StateMachine_set (412980)
void StateMachine::set(int state, int argument) {
	switch (state) {
	case kMainMenu:
		_host->showMainMenu();
		break;

	case kIntro:
		_host->startClient(8);
		break;

	case kSystemMenu:
		_host->showSystemMenu();
		break;

	case kMiniGame:
		_host->startClient(argument);
		break;

	case kOutro:
		_host->showOutro(argument);
		break;

	default:
		break;
	}

	_state = state;
}

// App_ctor (40FE30)
App::App(Resources *resources, AppHost *host)
	: _resources(resources), _host(host), _dispatcher(&_timer), _cursors(resources), _state(host), _ticker(host) {
}

// App_start (410130)
void App::start(const IniFile &ini) {
	_resources->loadFolders(ini);
	_frames.add(&_ticker);

	_host->createWindow(_resources->getText("game_title"), ini.getInt("startup", "dd_exclusive") != 0);
	_host->initSound();
	_host->initDisplay();

	// Cursor_init (412050) puts the mouse in the middle of the screen
	_cursors.init();
	_dispatcher.setMouse(512, 384);
	_cursors.push(CursorStack::kWait, true);

	_host->newGame();
	_host->createMainScreen();

	if (ini.getInt("startup", "intro")) {
		_state.set(StateMachine::kIntro, 0);
	} else {
		_state.set(StateMachine::kPlay, 0);
		_host->showMainScreen();
	}

	_loading = false;
	_cursors.pop();
}

// FrameList_run (411A90)
void App::frame() {
	_timer.update();
	_frames.tickLast();
	_host->present();
}

// App_setActive (40FB50), App_isActive (410770)
void App::setActive(bool active) {
	if (_active == active)
		return;

	_active = active;

	if (_running)
		_timer.setPaused(!active);
}

} // End of namespace AniGames

} // End of namespace NGI
