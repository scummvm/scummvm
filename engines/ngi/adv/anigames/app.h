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

#ifndef NGI_ANIGAMES_APP_H
#define NGI_ANIGAMES_APP_H

#include "common/array.h"
#include "common/str.h"

#include "ngi/adv/anigames/input.h"
#include "ngi/adv/anigames/timer.h"

namespace NGI {

namespace AniGames {

class IniFile;
class Resources;

// What App_start (410130) and StateMachine_set (412980) leave to the window, screens and game
class AppHost {
public:
	virtual ~AppHost() {}

	// Window_create (40FCA0)
	virtual void createWindow(const Common::String &title, bool exclusive) {}
	// Nas_init (411AE0)
	virtual void initSound() {}
	// the display set up (416010)
	virtual void initDisplay() {}
	// Game_initNew (4211A0)
	virtual void newGame() {}
	// the object of 41CF30 and its slot 3
	virtual void createMainScreen() {}
	virtual void showMainScreen() {}
	// the slot 0 of the tick element of the application (4105B0): the game and the main screen work
	virtual void updateFrame() {}
	// FrameList_present (410600): the tooltip and ambient ticks, the flush
	virtual void present() {}
	// FlushInput (45B6B0): the keys and the mouse messages that wait are dropped
	virtual void flushInput() {}
	// the screens and the client of the states
	virtual void showMainMenu() {}
	virtual void showSystemMenu() {}
	virtual void startClient(int kind) {}
	virtual void showOutro(int kind) {}
	// Sound_play (411C30): the sound of the table of Resources, stopped first when asked
	virtual void playSound(int id, bool restart) {}
	// Sound_isPlaying (411D20), Sound_stop (411CA0)
	virtual bool soundPlaying(int id) { return false; }
	virtual void stopSound(int id) {}
	// Nas_getVolume, Nas_setVolume: the volume 0 to 100 of the sounds
	virtual int volume() const { return 100; }
	// dword_482CDC: the sound works
	virtual bool volumeAvailable() const { return true; }
	virtual void setVolume(int volume) {}
	// AmbientMusic_hide (413EF0), _refresh (414000): the screens fade the map music out and in
	virtual void hideAmbient(bool stop) {}
	virtual void refreshAmbient() {}
	// IniFile_writeInt (45A2E0): a value of the [settings] of Leo.ini
	virtual void writeSetting(const char *key, int value) {}
};

// StateMachine_set (412980): the screen the game is on
class StateMachine {
public:
	enum State {
		kNone = 0,
		kMainMenu = 1,
		kIntro = 2,
		kSystemMenu = 3,
		kPlay = 4,
		kMiniGame = 5,
		kOutro = 6
	};

	explicit StateMachine(AppHost *host) : _host(host) {}

	// StateMachine_reset (412970)
	void reset() {
		_state = kNone;
		_flag = false;
	}
	void set(int state, int argument);
	int state() const { return _state; }
	bool flag() const { return _flag; }
	void setFlag(bool flag) { _flag = flag; }

private:
	AppHost *_host;
	int _state = kNone;
	bool _flag = false;
};

// The tick elements of the frame (FrameList_run 411A90): the last one works; the object has the
// shape of the dispatcher: all elements, the modal ones and a capture element
class FrameList {
public:
	// Dialog_ctor (4089C0): a modal element is in both vectors
	void add(Ticker *ticker, bool modal = false) {
		_tickers.push_back(ticker);

		if (modal)
			_modal.push_back(ticker);
	}
	// the end of the destructors of the dialogs and menus (408C40, 42B8E0)
	void removeLast() {
		if (_tickers.empty())
			return;

		Ticker *last = _tickers.back();

		if (_capture == last)
			_capture = nullptr;

		if (!_modal.empty() && _modal.back() == last)
			_modal.pop_back();

		_tickers.pop_back();
	}
	uint size() const { return _tickers.size(); }
	uint modals() const { return _modal.size(); }
	void tickLast() {
		if (!_tickers.empty())
			_tickers.back()->tick();
	}

private:
	Common::Array<Ticker *> _tickers;
	Common::Array<Ticker *> _modal;
	Ticker *_capture = nullptr;
};

// The first tick element of the frame list (46D750, 4105B0): the game and the main screen
class AppTicker : public Ticker {
public:
	explicit AppTicker(AppHost *host) : _host(host) {}

	void tick() override { _host->updateFrame(); }

private:
	AppHost *_host;
};

// The application of Leo.exe (App 0x9C bytes, ctor 40FE30)
class App {
public:
	App(Resources *resources, AppHost *host);

	// App_start (410130): the data, the window, the cursors, the new game and the first state
	void start(const IniFile &ini);
	// FrameList_run (411A90), the idle part of App_run (40FA90)
	void frame();
	// App_setActive (40FB50) and App_isActive (410770): the timer stands while the window is inactive
	void setActive(bool active);
	// the loop of App_run ends
	void quit() { _running = false; }

	bool isActive() const { return _active; }
	bool isRunning() const { return _running; }
	// the loading picture shows until the start is done
	bool isLoading() const { return _loading; }

	HiResTimer &timer() { return _timer; }
	Dispatcher &dispatcher() { return _dispatcher; }
	CursorStack &cursors() { return _cursors; }
	StateMachine &state() { return _state; }
	FrameList &frames() { return _frames; }
	AppHost *host() const { return _host; }
	// sub_4107A0: the main screen object draws itself again
	void redrawMain() { _host->showMainScreen(); }

private:
	Resources *_resources;
	AppHost *_host;
	HiResTimer _timer;
	Dispatcher _dispatcher;
	CursorStack _cursors;
	StateMachine _state;
	AppTicker _ticker;
	FrameList _frames;
	bool _active = false;
	bool _running = true;
	bool _loading = true;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
