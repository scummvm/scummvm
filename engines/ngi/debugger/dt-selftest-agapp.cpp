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

#include "common/debug.h"
#include "common/memstream.h"
#include "common/str.h"
#include "graphics/cursorman.h"

#include "ngi/ngi.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/adv/anigames/ambient.h"
#include "ngi/adv/anigames/app.h"
#include "ngi/adv/anigames/inifile.h"
#include "ngi/adv/anigames/model/gameclock.h"
#include "ngi/adv/anigames/resources.h"
#include "ngi/adv/anigames/sound.h"

namespace NGI {
namespace DT {

namespace {

using namespace AniGames;

struct Counter {
	uint _done = 0;
	uint _failed = 0;
};

void check(Counter &count, bool ok, const char *what) {
	count._done++;

	if (!ok) {
		count._failed++;
		debug("DT agapp FAILED %s", what);
	}
}

// FNV-1a of the values, to compare them with the original
uint32 hashText(uint32 hash, const Common::String &text) {
	for (uint i = 0; i < text.size(); i++)
		hash = (hash ^ (byte)text[i]) * 16777619u;

	return hash;
}

// the timer: pause, resume and the seconds
void testTimer(Counter &count) {
	HiResTimer timer;

	timer.setManual(true);
	timer.advanceManual(1000);
	timer.update();
	check(count, timer.ticks() == 1000, "ticks");
	check(count, timer.secondsSince(0) > 0.99 && timer.secondsSince(0) < 1.01, "a second");

	timer.pause();
	timer.advanceManual(500);
	timer.update();
	check(count, timer.isPaused() && timer.ticks() == 1000, "a paused timer stands");
	timer.pause();
	timer.resume();
	check(count, timer.isPaused(), "one pause is left");
	timer.advanceManual(250);
	timer.resume();
	timer.update();
	check(count, !timer.isPaused() && timer.ticks() == 1000, "the time of the pause is lost");
	timer.advanceManual(40);
	timer.update();
	check(count, timer.ticks() == 1040, "it runs on");
	check(count, timer.secondsSince(1000) > 0.039 && timer.secondsSince(1000) < 0.041, "forty ticks");

	// a resume without a pause starts the count again (45B420)
	HiResTimer fresh;

	fresh.setManual(true);
	fresh.advanceManual(700);
	fresh.resume();
	fresh.update();
	check(count, fresh.ticks() == 0, "a resume of a timer that never stood");
}

// a listener that tells what it got
class Recorder : public InputListener {
public:
	Recorder(const char *name, Common::String *log) : _name(name), _log(log) {}

	bool _take = false;
	MouseEvent _mouse;
	KeyEvent _key;

	bool onMouseMove(const MouseEvent &event) override { return mouse("move", event); }
	bool onLeftDown(const MouseEvent &event) override { return mouse("ldown", event); }
	bool onLeftUp(const MouseEvent &event) override { return mouse("lup", event); }
	bool onRightDown(const MouseEvent &event) override { return mouse("rdown", event); }
	bool onRightUp(const MouseEvent &event) override { return mouse("rup", event); }
	bool onLeftDoubleClick(const MouseEvent &event) override { return mouse("dbl", event); }
	bool onMouseWheel(const MouseEvent &event) override { return mouse("wheel", event); }
	bool onChar(const KeyEvent &event) override { return key("char", event); }
	bool onKeyDown(const KeyEvent &event) override { return key("kdown", event); }
	bool onKeyUp(const KeyEvent &event) override { return key("kup", event); }
	bool onSysKeyDown(const KeyEvent &event) override { return key("skdown", event); }
	bool onSysKeyUp(const KeyEvent &event) override { return key("skup", event); }

private:
	bool mouse(const char *slot, const MouseEvent &event) {
		_mouse = event;
		*_log += Common::String::format("%s.%s ", _name, slot);

		return _take;
	}

	bool key(const char *slot, const KeyEvent &event) {
		_key = event;
		*_log += Common::String::format("%s.%s ", _name, slot);

		return _take;
	}

	const char *_name;
	Common::String *_log;
};

class TooltipCounter : public TooltipTarget {
public:
	int _cleared = 0;

	void clearTarget() override { _cleared++; }
};

int pack(int x, int y) {
	return (y << 16) | (x & 0xFFFF);
}

// the dispatcher: the order of the listeners, the modal ones, the capture listener
void testDispatcher(Counter &count) {
	HiResTimer timer;
	Dispatcher dispatcher(&timer);
	TooltipCounter tooltip;
	Common::String log;
	Recorder a("A", &log), b("B", &log), c("C", &log), m("M", &log), n("N", &log);

	timer.setManual(true);
	dispatcher.setTooltip(&tooltip);

	check(count, !dispatcher.handleMessage(kMouseMove, 0, 0), "no listener");

	dispatcher.addListener(&a, false);
	dispatcher.addListener(&b, false);
	dispatcher.addListener(&c, false);

	b._take = true;
	check(count, dispatcher.handleMessage(kMouseMove, 0, pack(10, 20)) && log == "A.move B.move ", "the first that takes it");
	check(count, tooltip._cleared == 0, "the tooltip keeps its target on a move");

	log.clear();
	b._take = false;
	check(count, !dispatcher.handleMessage(kLeftDown, 1, pack(5, 6)) && log == "A.ldown B.ldown C.ldown ", "nobody takes it");
	check(count, tooltip._cleared == 1, "the tooltip drops its target");

	// the slots of the listener
	static const struct {
		uint _message;
		const char *_slot;
	} kSlots[] = {
		{ kMouseMove, "move" }, { kLeftDown, "ldown" }, { kLeftUp, "lup" }, { kRightDown, "rdown" },
		{ kRightUp, "rup" }, { kLeftDoubleClick, "dbl" }, { kMouseWheel, "wheel" }, { kChar, "char" },
		{ kKeyDown, "kdown" }, { kKeyUp, "kup" }, { kSysKeyDown, "skdown" }, { kSysKeyUp, "skup" }
	};

	dispatcher.setCapture(&c);

	for (uint i = 0; i < ARRAYSIZE(kSlots); i++) {
		log.clear();
		dispatcher.handleMessage(kSlots[i]._message, 3, pack(1, 2));
		check(count, log == Common::String::format("C.%s ", kSlots[i]._slot), kSlots[i]._slot);
	}

	check(count, c._mouse._x == 1 && c._mouse._y == 2 && c._mouse._capture == &c, "the capture listener is in the event");
	check(count, c._key._wParam == 3 && c._key._lParam == pack(1, 2), "the key event");

	// the capture listener alone, a taken message is true
	c._take = true;
	log.clear();
	check(count, dispatcher.handleMessage(kRightDown, 0, 0) && log == "C.rdown ", "the capture listener takes it");
	c._take = false;
	dispatcher.setCapture(nullptr);

	// the buttons going up are for the capture listener only
	log.clear();
	check(count, !dispatcher.handleMessage(kLeftUp, 0, 0) && !dispatcher.handleMessage(kRightUp, 0, 0) && log.empty(), "no up without capture");

	// a message that is not known
	int cleared = tooltip._cleared;

	check(count, !dispatcher.handleMessage(0x300, 0, 0) && log.empty() && tooltip._cleared == cleared, "an unknown message");

	// the modal listener is asked first and alone with the ones after it
	dispatcher.addListener(&m, true);
	log.clear();
	check(count, !dispatcher.handleMessage(kKeyDown, 65, 0) && log == "M.kdown ", "a modal listener");
	dispatcher.addListener(&n, true);
	log.clear();
	n._take = true;
	check(count, dispatcher.handleMessage(kSysKeyDown, 18, 0) && log == "N.skdown ", "the last modal listener");
	check(count, dispatcher.listeners() == 5 && dispatcher.modals() == 2, "five listeners, two modal");
	dispatcher.removeLast();
	log.clear();
	check(count, !dispatcher.handleMessage(kMouseWheel, 0, 0) && log == "M.wheel " && dispatcher.modals() == 1, "the modal one is gone");
	dispatcher.removeLast();
	log.clear();
	b._take = true;
	check(count, dispatcher.handleMessage(kChar, 'x', 0) && log == "A.char B.char " && dispatcher.modals() == 0, "the first listener again");

	// the capture listener goes with its widget
	dispatcher.setCapture(&c);
	dispatcher.removeLast();
	check(count, dispatcher.capture() == nullptr && dispatcher.listeners() == 2, "the capture listener goes");

	// the mouse
	dispatcher.handleMessage(kMouseMove, 0, pack(-5, 300));
	check(count, a._mouse._x == -5 && a._mouse._y == 300, "the coordinates are signed words");
	check(count, dispatcher.mouseX() == -5 && dispatcher.mouseY() == 300, "the position of the mouse");
	timer.advanceManual(500);
	timer.update();
	check(count, dispatcher.secondsSinceMouse() > 0.49 && dispatcher.secondsSinceMouse() < 0.51, "the time since the mouse moved");
	dispatcher.handleMessage(kLeftUp, 0, pack(7, 8));
	check(count, dispatcher.mouseX() == -5, "an up message without capture leaves the position");
	check(count, dispatcher.tooltipDelay() == 0.5f, "the tooltip delay");
}

// the cursors in a test: the shown ones are kept
class Cursors : public CursorStack {
public:
	explicit Cursors(Resources *resources) : CursorStack(resources) {}

	Common::String _shown;

protected:
	void show(int cursor) override { _shown += Common::String::format("%d ", cursor); }
};

void testCursors(Resources &res, Counter &count) {
	Cursors cursors(&res);

	cursors.init();
	check(count, cursors._shown == "0 " && cursors.current() == 0 && cursors.size() == 1, "the arrow after the init");
	cursors.push(CursorStack::kWait, true);
	check(count, cursors._shown == "0 1 " && cursors.size() == 2, "the wait cursor");
	cursors.push(CursorStack::kWait, true);
	check(count, cursors._shown == "0 1 " && cursors.size() == 3, "the same cursor is not shown again");
	cursors.push(CursorStack::kFinger, false);
	check(count, cursors.current() == 8 && cursors.size() == 3, "a cursor that is not kept");
	cursors.pop();
	check(count, cursors._shown == "0 1 8 1 " && cursors.current() == 1 && cursors.size() == 2, "the pop");
	cursors.pop();
	cursors.pop();
	check(count, cursors._shown == "0 1 8 1 0 -1 " && cursors.current() == -1 && cursors.size() == 0, "the first cursor is the one of the start");
	cursors.pop();
	check(count, cursors.size() == 0, "a pop of an empty stack");

	// the images of the cursors of the game
	CursorStack real(&res);

	real.init();

	for (int i = 0; i <= CursorStack::kFinger; i++)
		real.push(i, false);

	check(count, real.current() == CursorStack::kFinger && CursorMan.isVisible(), "the cursor images");
}

class RecordingHost : public AppHost {
public:
	Common::String _log;

	void createWindow(const Common::String &title, bool exclusive) override {
		_log += Common::String::format("window(%s,%d) ", title.c_str(), exclusive);
	}
	void initSound() override { _log += "sound "; }
	void initDisplay() override { _log += "display "; }
	void newGame() override { _log += "game "; }
	void createMainScreen() override { _log += "screen "; }
	void showMainScreen() override { _log += "show "; }
	void present() override { _log += "present "; }
	void showMainMenu() override { _log += "menu "; }
	void showSystemMenu() override { _log += "system "; }
	void startClient(int kind) override { _log += Common::String::format("client(%d) ", kind); }
	void showOutro(int kind) override { _log += Common::String::format("outro(%d) ", kind); }
};

class CountTicker : public Ticker {
public:
	int _ticks = 0;

	void tick() override { _ticks++; }
};

void testStateMachine(Counter &count) {
	RecordingHost host;
	StateMachine machine(&host);

	machine.set(StateMachine::kMainMenu, 0);
	machine.set(StateMachine::kIntro, 0);
	machine.set(StateMachine::kSystemMenu, 0);
	machine.set(StateMachine::kPlay, 0);
	machine.set(StateMachine::kMiniGame, 5);
	machine.set(StateMachine::kOutro, 9);
	check(count, host._log == "menu client(8) system client(5) outro(9) " && machine.state() == StateMachine::kOutro, "the states");
	machine.setFlag(true);
	machine.reset();
	check(count, machine.state() == 0 && !machine.flag(), "the reset");
	machine.set(42, 0);
	check(count, machine.state() == 42, "another state is only kept");
}

void testApp(Resources &res, Counter &count) {
	IniFile ini;

	check(count, ini.load("Leo.ini"), "Leo.ini");

	RecordingHost host;
	App app(&res, &host);

	check(count, !app.isActive() && app.isRunning() && app.isLoading(), "the state before the start");
	app.start(ini);
	check(count, host._log == Common::String::format("window(%s,1) sound display game screen client(8) ", res.getText("game_title").c_str()),
	      "the start with the intro");
	check(count, app.state().state() == StateMachine::kIntro && !app.isLoading(), "the intro state");
	check(count, app.cursors().current() == CursorStack::kArrow && app.cursors().size() == 1, "the cursors after the start");
	check(count, app.dispatcher().mouseX() == 512 && app.dispatcher().mouseY() == 384, "the mouse in the middle");

	IniFile plain;
	RecordingHost plainHost;
	App plainApp(&res, &plainHost);

	plain.setText("[startup]\nintro=0\ndd_exclusive=0\n");
	plainApp.start(plain);
	check(count, plainHost._log == Common::String::format("window(%s,0) sound display game screen show ", res.getText("game_title").c_str()) &&
	      plainApp.state().state() == StateMachine::kPlay, "the start without the intro");

	// the frame: the clock, the last tick element, the present
	CountTicker first;
	CountTicker second;

	app.timer().setManual(true);
	app.frames().add(&first);
	app.frames().add(&second);
	host._log.clear();
	app.timer().advanceManual(30);
	app.frame();
	check(count, first._ticks == 0 && second._ticks == 1 && host._log == "present " && app.timer().ticks() == 30, "a frame");
	app.frames().removeLast();
	app.frame();
	check(count, first._ticks == 1 && second._ticks == 1, "the last element works");

	// the timer stands while the window is not active
	app.setActive(true);
	app.timer().advanceManual(100);
	app.timer().update();
	uint64 ticks = app.timer().ticks();

	app.setActive(false);
	check(count, app.timer().isPaused(), "the timer stands");
	app.timer().advanceManual(900);
	app.setActive(true);
	app.timer().update();
	check(count, !app.timer().isPaused() && app.timer().ticks() == ticks, "the timer goes on");
	app.quit();
	app.setActive(false);
	check(count, !app.isRunning() && !app.timer().isPaused(), "no pause once the app has ended");
}

// the clock listener of the test: its records go to the log
class ClockRecorder : public GameClock::Listener {
public:
	uint32 _days = 0;
	uint32 _events[5] = { 0, 0, 0, 0, 0 };
	uint32 _crc = 2166136261u;
	uint32 _textCrc = 2166136261u;

	void onClockEvent(GameClock *clock, int events) override {
		for (int i = 0; i < 5; i++) {
			if (events & (1 << i))
				_events[i]++;
		}

		if (events & GameClock::kSpeed)
			return;

		_days++;
		_crc = hashText(_crc, Common::String::format("%d %d %d %d %d %d %d %d\n", events, clock->year(), clock->month(), clock->day(),
		                                              clock->dayOfYear(), clock->decade(), clock->totalDays(), clock->totalMonths()));

		if (events & GameClock::kMonth)
			_textCrc = hashText(_textCrc, clock->dateText() + "\n");
	}
};

class ClockHost : public GameClock::Host {
public:
	bool _running = false;
	int _mode = 3;
	Common::String _status;

	bool eventRunning() const override { return _running; }
	int gameMode() const override { return _mode; }
	void setStatus(const Common::String &text) override { _status = text; }
};

void testClock(Resources &res, Counter &count) {
	HiResTimer timer;
	ClockHost host;
	GameClock calendar(&timer, &res, &host);
	ClockRecorder recorder;

	timer.setManual(true);
	calendar.addListener(&recorder);

	calendar.reset();
	check(count, calendar.speed() == 0 && calendar.dateText() == "\xC3\xEE\xE4 1, " + res.getText("month_jan"), "the date after the reset");
	check(count, host._status == res.getText("txt_speed_0") && !host._status.empty(), "the status of the speed 0");

	// the speeds: a day takes 2, 1, 0.5 and 0.02 seconds
	static const uint kStep[] = { 0, 2000, 1000, 500, 20 };

	for (int speed = 1; speed <= 4; speed++) {
		calendar.setSpeed(speed);
		check(count, host._status == res.getText(Common::String::format("txt_speed_%d", speed)), "the status of a speed");

		int day = calendar.totalDays();

		timer.advanceManual(kStep[speed] - 1);
		timer.update();
		calendar.tick();
		check(count, calendar.totalDays() == day, "not yet a day");
		timer.advanceManual(1);
		timer.update();
		calendar.tick();
		check(count, calendar.totalDays() == day + 1, "a day");
	}

	// the calendar waits for a modal window and an event
	calendar.reset();
	calendar.setSpeed(4);
	calendar.pause();
	timer.advanceManual(100);
	timer.update();
	calendar.tick();
	check(count, calendar.totalDays() == 0, "the calendar waits for a modal window");
	calendar.resume();
	timer.advanceManual(10);
	timer.update();
	calendar.tick();
	check(count, calendar.totalDays() == 0, "the time of the pause does not count");
	timer.advanceManual(10);
	timer.update();
	host._running = true;
	calendar.tick();
	check(count, calendar.totalDays() == 0, "the calendar waits for an event");
	host._running = false;
	calendar.tick();
	check(count, calendar.totalDays() == 1, "the calendar goes on");

	// the mode of the game: no game, the fastest speed
	host._mode = 0;
	calendar.reset();
	check(count, calendar.speed() == 4, "the speed without a game");
	host._mode = 3;

	// the 30 years
	ClockRecorder years;
	GameClock full(&timer, &res, &host);

	full.reset();
	full.setSpeed(4);
	full.addListener(&years);

	uint ticks = 0;

	while (full.year() < GameClock::kYears && ticks < 20000) {
		timer.advanceManual(20);
		timer.update();
		full.tick();
		ticks++;
	}

	timer.advanceManual(20);
	timer.update();
	full.tick();
	check(count, ticks == 10950 && full.totalDays() == 10950 && full.totalMonths() == 360 && full.decade() == 1095, "30 years of 365 days");
	check(count, full.year() == 30 && full.month() == 0 && full.day() == 0, "the end of the calendar");
	check(count, full.dateText() == "\xC3\xEE\xE4 31, " + res.getText("month_jan"), "the date text at the end");
	debug("DT agapp clock days %u year %d month %d day %d doy %d decade %d months %d total %d", years._days, full.year(), full.month(),
	      full.day(), full.dayOfYear(), full.decade(), full.totalMonths(), full.totalDays());
	debug("DT agapp clock events day %u decade %u month %u year %u", years._events[0], years._events[1], years._events[2], years._events[3]);
	debug("DT agapp clock crc %08x text %08x", years._crc, years._textCrc);

	GameDate date;

	date._year = 30;
	check(count, full.isDate(date), "the date of the end");
	date._day = 1;
	check(count, !full.isDate(date), "another date");

	// the save: eight dwords, the calendar stands after the load
	Common::MemoryWriteStreamDynamic out(DisposeAfterUse::YES);
	GameClock mid(&timer, &res, &host);

	mid.reset();
	mid.setSpeed(3);

	for (int i = 0; i < 40; i++) {
		timer.advanceManual(500);
		timer.update();
		mid.tick();
	}

	mid.save(out);
	check(count, out.size() == 32, "eight dwords");

	Common::MemoryReadStream in(out.getData(), out.size());
	GameClock loaded(&timer, &res, &host);

	loaded.load(in);
	check(count, loaded.speed() == 0 && loaded.totalDays() == mid.totalDays() && loaded.month() == mid.month() &&
	      loaded.dayOfYear() == mid.dayOfYear() && loaded.dateText() == mid.dateText() && mid.totalDays() == 40, "a calendar loaded");
}


// ---- the music of the map: dttest=agambient, the lines of the log ----

enum AmbientAction {
	kAmbientTick,
	kAmbientSwitch,
	kAmbientHide,
	kAmbientStop,
	kAmbientRefresh,
	kAmbientPause,
	kAmbientResume
};

// the music of the four environments and the sounds that play at random
const int kAmbientMusic[AmbientMusic::kEnvironmentCount] = { 6, 1, 11, 15 };
const int kAmbientSounds[] = { 2, 3, 4, 5, 7, 8, 9, 10, 12, 13, 14 };

struct AmbientRun {
	AmbientRun(Resources *res) : _bank(res), _music(&_bank, &_timer), _step(0) {
		_timer.setManual(true);
		_timer.update();
	}

	// the time goes on, the action is done, the frame ticks, the state is written
	void step(int advance, int action, int arg) {
		_timer.advanceManual(advance);

		if (action == kAmbientPause)
			_timer.pause();
		else if (action == kAmbientResume)
			_timer.resume();

		_timer.update();

		for (uint i = 0; i < ARRAYSIZE(kAmbientSounds); i++)
			_bank.stop(kAmbientSounds[i]);

		switch (action) {
		case kAmbientSwitch:
			_music.switchTo(arg, false);
			break;

		case kAmbientHide:
			_music.hide(false);
			break;

		case kAmbientStop:
			_music.hide(true);
			break;

		case kAmbientRefresh:
			_music.refresh();
			break;

		default:
			break;
		}

		_music.tick();

		Common::String states, delays, volumes, playing, sounds;

		for (int i = 0; i < AmbientMusic::kEnvironmentCount; i++) {
			uint32 bits;
			const float delay = _music.panel(i)->soundDelay();

			memcpy(&bits, &delay, sizeof(bits));
			states += Common::String::format(" %d", _music.panel(i)->state());
			delays += Common::String::format(" %08x", bits);
			volumes += Common::String::format(" %d", static_cast<Wave *>(_bank.wave(kAmbientMusic[i]))->buffer().volume());
			playing += _bank.isPlaying(kAmbientMusic[i]) ? "1" : "0";
		}

		for (uint i = 0; i < ARRAYSIZE(kAmbientSounds); i++) {
			if (_bank.isPlaying(kAmbientSounds[i]))
				sounds += Common::String::format("%s%d", sounds.empty() ? "" : ",", kAmbientSounds[i]);
		}

		debug("DT agambient step %d at %u action %d arg %d env %d states%s delays%s volumes%s playing %s sounds %s", ++_step, static_cast<uint>(_timer.ticks()), action, arg,
		      _music.environment(), states.c_str(), delays.c_str(), volumes.c_str(), playing.c_str(), sounds.empty() ? "-" : sounds.c_str());
	}

	// frames of 100 milliseconds
	void run(int frames) {
		for (int i = 0; i < frames; i++)
			step(100, kAmbientTick, 0);
	}

	HiResTimer _timer;
	SoundBank _bank;
	AmbientMusic _music;
	int _step;
};

void testAmbient(Resources &res, Counter &count) {
	const uint32 seed = 77;
	Common::RandomSource clone("agstream");
	Common::String line;

	clone.setSeed(seed);

	for (int i = 0; i < 400; i++) {
		line += Common::String::format(" %u", clone.getRandomNumber(32767));

		if (i % 30 == 29 || i == 399) {
			debug("DT agambient stream%s", line.c_str());
			line.clear();
		}
	}

	g_ngi->_rnd.setSeed(seed);

	AmbientRun run(&res);

	debug("DT agambient start");

	// the panels exist for the four environments and are quiet
	check(count, run._music.environment() == AmbientMusic::kNoEnvironment && run._music.panel(4) == nullptr && run._music.panel(-1) == nullptr, "ambient: no environment");
	run.step(0, kAmbientTick, 0);

	// the first music fades in for a second, plays, and plays the sounds in turns
	run.step(0, kAmbientSwitch, 0);
	run.run(250);

	// the next environment: the music that was fades out, the new one fades in
	run.step(0, kAmbientSwitch, 1);
	run.run(14);

	// hidden, shown again from the stop, hidden in a fade, shown again in the fade out
	run.step(0, kAmbientHide, 0);
	run.run(14);
	run.step(0, kAmbientRefresh, 0);
	run.run(4);
	run.step(0, kAmbientHide, 0);
	run.run(5);
	run.step(0, kAmbientRefresh, 0);
	run.run(30);

	// the clock stands still: the fade does not go on
	run.step(0, kAmbientHide, 0);
	run.run(3);
	run.step(0, kAmbientPause, 0);
	run.step(5000, kAmbientTick, 0);
	run.step(0, kAmbientResume, 0);
	run.run(10);

	// stopped at once, then the overview that has no sounds, then the environment with three sounds
	run.step(0, kAmbientRefresh, 0);
	run.run(3);
	run.step(0, kAmbientStop, 0);
	run.run(3);
	run.step(0, kAmbientSwitch, 3);
	run.run(120);
	run.step(0, kAmbientSwitch, 2);
	run.run(200);

	// no environment keeps the music of the last one, an environment that is not there is ignored
	run.step(0, kAmbientSwitch, 5);
	run.run(12);
	run.step(0, kAmbientSwitch, 9);
	run.step(0, kAmbientRefresh, 0);
	run.run(12);
	check(count, run._music.environment() == 2, "ambient: the last environment stays");
}

} // namespace

bool selfTestAnigamesApp(const Common::String &what) {
	if (what != "agapp" && what != "agambient")
		return false;

	Counter count;
	Resources res;
	IniFile ini;

	check(count, ini.load("Leo.ini"), "Leo.ini");
	res.loadFolders(ini);

	if (what == "agambient") {
		testAmbient(res, count);
		debug("DT agambient checks %u failed %u", count._done, count._failed);

		return true;
	}

	testTimer(count);
	testDispatcher(count);
	testCursors(res, count);
	testStateMachine(count);
	testApp(res, count);
	testClock(res, count);
	debug("DT agapp checks %u failed %u", count._done, count._failed);

	return true;
}

} // namespace DT
} // namespace NGI
