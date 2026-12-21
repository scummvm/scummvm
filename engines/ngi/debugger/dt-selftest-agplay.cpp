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

#include "common/algorithm.h"
#include "common/debug.h"
#include "common/events.h"
#include "common/hashmap.h"
#include "common/memstream.h"
#include "common/savefile.h"
#include "common/system.h"

#include "ngi/ngi.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/determinism.h"
#include "ngi/adv/anigames/ambient.h"
#include "ngi/adv/anigames/module.h"
#include "ngi/adv/anigames/client/client.h"
#include "ngi/adv/anigames/client/office.h"
#include "ngi/adv/anigames/model/funds.h"
#include "ngi/adv/anigames/ui/dialogs.h"
#include "ngi/adv/anigames/ui/finaldialog.h"
#include "ngi/adv/anigames/ui/goalscreens.h"
#include "ngi/adv/anigames/ui/listmenu.h"
#include "ngi/adv/anigames/ui/mainmenu.h"
#include "ngi/adv/anigames/ui/mapcontext.h"
#include "ngi/adv/anigames/ui/messagedialog.h"
#include "ngi/adv/anigames/ui/saveload.h"
#include "ngi/adv/anigames/ui/userform.h"

namespace NGI {
namespace DT {

namespace {

using namespace AniGames;

// The program of AniGames played from the host for years of game time (agplay) and the random input
// (agfuzz). Names: agplay[y<years>][d<difficulty>][s<seed>], agfuzz[f<frames>][s<seed>],
// agplayo[r<rounds>][d<difficulty>][s<seed>] (saved games and visits of the offices)
class Play {
public:
	Play(const Common::String &what);

	void check(bool ok, const char *what) {
		_done++;

		if (!ok) {
			_failed++;
			debug("DT agplay FAILED %s", what);
		}
	}

	App &app() { return *_module->app(); }
	Server &server() { return *_module->server(); }
	LeoGame &game() { return *_module->game(); }
	Client &client() { return *static_cast<Client *>(server().client()); }
	Dispatcher &dispatcher() { return app().dispatcher(); }

	// the numbers of the run
	uint32 rnd(uint32 range);
	bool chance(uint32 percent) { return rnd(100) < percent; }
	void mix(uint32 value);
	void count(const Common::String &name) { _counts[name]++; }

	// the host
	void manualClocks();
	void frames(int count, uint32 ms = 83);
	void shot(const char *name);
	void push(Common::EventType type, int x, int y);
	void key(Common::KeyCode code, uint16 ascii = 0);
	void click(int x, int y);
	void clickRight(int x, int y);
	void clickArea(const Area &area);
	void type(const Common::String &text);

	// the screens
	bool onMap() { return app().state().state() == StateMachine::kPlay && !server().running() && !app().frames().modals(); }
	Control *topModal();
	Common::String dialogName(Control *top);
	bool isMenu(Control *top);
	void describe(Control *top, const Common::String &name);
	void collect(Control *root, Common::Array<Control *> &out);
	void handleModal();
	void playClient();
	void serve();
	void closeAll();

	// the game
	void boot();
	void newGame(int difficulty);
	void tourMenus();
	void tourMap();
	void tourGoals();
	void tourScreens();
	void visitOffice(int kind);
	bool employeePoint(AniGames::Employee *employee, int &x, int &y);
	void officeLoads();
	void officeVisit(int kind);
	void officeStates(const char *when);
	void miniGames();
	void saveLoad();
	void badSaves();
	void afterLoad();
	void ending(int kind);
	void finalFlow(int kind);
	void longPlay(int years);
	void fuzz();
	void summary();
	bool safePoint(int x, int y);
	void randomInput();

	// the model
	void startEvent(int event);
	void leakCheck(const char *where);
	void invariants(const char *where);
	void monthLog();
	void modelActions();

	class Months : public GameClock::Listener {
	public:
		explicit Months(Play *play) : _play(play) {}

		void onClockEvent(GameClock *clock, int events) override {
			if (events & GameClock::kMonth)
				_play->monthLog();
		}

	private:
		Play *_play;
	};

	Module *_module;
	Months _months;
	uint32 _clock = 0;
	uint _done = 0;
	uint _failed = 0;
	uint32 _seed = 1;
	uint32 _hash = 2166136261U;
	int _years = 3;
	int _rounds = 24;
	int _difficulty = 2;
	int _fuzzFrames = 20000;
	bool _fuzzMode = false;
	bool _officeMode = false;
	int _shots = 0;
	int _maxShots = 70;
	int _negative = 0;
	int _visits = 0;
	int _stuck = 0;
	int _lastMonthLogged = -1;
	int _force = -1;
	int _lastOutro = 10;
	bool _allowLoad = false;
	uint _baseFrames = 0;
	uint _baseListeners = 0;
	int _leaks = 0;
	int _badCells = 0;
	Common::HashMap<Common::String, int> _counts;
	Common::HashMap<Common::String, bool> _seen;
	// the advisers and the ways they work that the offices have shown, and the answers
	int _advisers[8][4];
	int _answers[8][5];
};

Play::Play(const Common::String &what) : _module(static_cast<Module *>(g_ngi->_game.get())), _months(this) {
	_fuzzMode = what.hasPrefix("agfuzz");
	_allowLoad = _fuzzMode;

	if (_fuzzMode)
		_maxShots = 8;

	for (uint i = 0; i < 8; i++) {
		for (uint j = 0; j < 4; j++)
			_advisers[i][j] = 0;

		for (uint j = 0; j < 5; j++)
			_answers[i][j] = 0;
	}

	// the parameters: a letter and a number each
	const char *p = what.c_str() + 6;

	while (*p) {
		const char letter = *p++;
		int value = 0;

		while (*p >= '0' && *p <= '9')
			value = value * 10 + (*p++ - '0');

		if (letter == 'y')
			_years = value;
		else if (letter == 'd')
			_difficulty = value;
		else if (letter == 's')
			_seed = value;
		else if (letter == 'f')
			_fuzzFrames = value * 1000;
		else if (letter == 'r')
			_rounds = value;
		else if (letter == 'o')
			_officeMode = true;
	}

	_seed = _seed * 2654435761U + 12345;
}

uint32 Play::rnd(uint32 range) {
	_seed ^= _seed << 13;
	_seed ^= _seed >> 17;
	_seed ^= _seed << 5;

	return range ? _seed % range : 0;
}

void Play::mix(uint32 value) {
	_hash = (_hash ^ value) * 16777619U;
}

void Play::manualClocks() {
	app().timer().setManual(true);
	app().timer().advanceManual(g_system->getMillis());
	app().timer().update();
	client().pulser().useClock(&_clock);
}

// frames of 83 ms (the pulse of the client): the events that were pushed, then the frame
void Play::frames(int count, uint32 ms) {
	for (int i = 0; i < count; i++) {
		_clock += ms;
		app().timer().advanceManual(ms);
		_module->updateEvents();
		_module->updateScreen(ms);
	}
}

void Play::shot(const char *name) {
	if (_shots >= _maxShots)
		return;

	_shots++;
	debug("DT agplay shot %s state %d modals %u client %d year %d month %d", name, app().state().state(), app().frames().modals(), server().running() ? client().processor().gameKind() : 0,
	      game()._clock->year(), game()._clock->month());

	if (AmbientMusic *music = _module->ambient()) {
		debug("DT agplay ambient %s environment %d panels %d %d %d %d", name, music->environment(), music->panel(0)->state(), music->panel(1)->state(), music->panel(2)->state(),
		      music->panel(3)->state());
	}

	g_system->updateScreen();
	testShotNow();
}

void Play::push(Common::EventType type, int x, int y) {
	Common::Event event;

	event.type = type;
	event.mouse = Common::Point(x, y);
	g_system->getEventManager()->pushEvent(event);
}

void Play::key(Common::KeyCode code, uint16 ascii) {
	Common::Event event;

	event.type = Common::EVENT_KEYDOWN;
	event.kbd.keycode = code;
	event.kbd.ascii = ascii;
	g_system->getEventManager()->pushEvent(event);
	frames(1);
	event.type = Common::EVENT_KEYUP;
	g_system->getEventManager()->pushEvent(event);
	frames(1);
}

void Play::click(int x, int y) {
	push(Common::EVENT_MOUSEMOVE, x, y);
	frames(1);
	push(Common::EVENT_LBUTTONDOWN, x, y);
	frames(1);
	push(Common::EVENT_LBUTTONUP, x, y);
	frames(1);
}

void Play::clickRight(int x, int y) {
	push(Common::EVENT_MOUSEMOVE, x, y);
	frames(1);
	push(Common::EVENT_RBUTTONDOWN, x, y);
	frames(1);
	push(Common::EVENT_RBUTTONUP, x, y);
	frames(1);
}

void Play::clickArea(const Area &area) {
	click((area._left + area._right) / 2, (area._top + area._bottom) / 2);
}

void Play::type(const Common::String &text) {
	for (uint i = 0; i < text.size(); i++) {
		const char c = text[i];
		Common::KeyCode code = Common::KEYCODE_INVALID;

		if (c >= 'a' && c <= 'z')
			code = (Common::KeyCode)(Common::KEYCODE_a + c - 'a');
		else if (c >= '0' && c <= '9')
			code = (Common::KeyCode)(Common::KEYCODE_0 + c - '0');
		else if (c == ' ')
			code = Common::KEYCODE_SPACE;

		key(code, c);
	}
}

// the controls of a window that can take a click
void Play::collect(Control *root, Common::Array<Control *> &out) {
	for (Control *child = root->firstChild(); child; child = child->nextSibling()) {
		if (child->visible() && child->enabled() && child->area().width() > 0 && child->area().height() > 0)
			out.push_back(child);

		collect(child, out);
	}
}

// the window that has the input: the menu that holds the mouse, else the last modal widget
Control *Play::topModal() {
	if (dispatcher().capture() && dispatcher().capture() != static_cast<InputListener *>(&server()) && isMenu(static_cast<Widget *>(dispatcher().capture())))
		return static_cast<Widget *>(dispatcher().capture());

	if (!dispatcher().modals())
		return nullptr;

	return static_cast<Widget *>(dispatcher().modal(dispatcher().modals() - 1));
}

// the menus of the map are no dialogs: a list of rows that takes the mouse
bool Play::isMenu(Control *top) {
	InputListener *listener = static_cast<Widget *>(top);

	return listener == static_cast<Widget *>(GoalsScreen::instance()) || listener == static_cast<Widget *>(DealsScreen::instance()) || listener == static_cast<Widget *>(DifficultyMenu::instance()) ||
		listener == static_cast<Widget *>(FeedbackScreen::instance());
}

Common::String Play::dialogName(Control *top) {
	InputListener *listener = static_cast<Widget *>(top);

	if (listener == static_cast<Widget *>(MessageDialog::instance()))
		return "message";

	if (listener == static_cast<Widget *>(MessageDialog2::instance()))
		return "message2";

	if (listener == static_cast<Widget *>(MainMenu::instance()))
		return "mainmenu";

	if (listener == static_cast<Widget *>(FinalDialog::instance()))
		return "final";

	if (listener == static_cast<Widget *>(UserFormDialog::instance()))
		return "userform";

	if (listener == static_cast<Widget *>(SaveDialog::instance()))
		return "save";

	if (listener == static_cast<Widget *>(LoadDialog::instance()))
		return "load";

	for (int i = 0; i < ScenarioDialog::kKinds; i++) {
		if (ScenarioDialog::instance(i) && listener == static_cast<Widget *>(ScenarioDialog::instance(i)))
			return Common::String::format("goal%d", i);
	}

	if (isMenu(top))
		return "menu";

	return Common::String::format("dialog_%dx%d_%d", top->area().width(), top->area().height(), top->childCount());
}

void Play::describe(Control *top, const Common::String &name) {
	if (_seen.contains(name))
		return;

	_seen[name] = true;
	debug("DT agplay dialog %s frames %u listeners %u modals %u rect %d,%d,%d,%d children %d text '%s'", name.c_str(), app().frames().size(), dispatcher().listeners(), dispatcher().modals(), top->area()._left, top->area()._top, top->area()._right, top->area()._bottom, top->childCount(), top->text().c_str());
}

// one window of the stack: some clicks inside, then the way out
void Play::handleModal() {
	Control *top = topModal();

	if (!top)
		return;

	const Common::String name = dialogName(top);
	const bool menu = name == "menu";
	Dialog *dialog = menu ? nullptr : static_cast<Dialog *>(static_cast<Widget *>(top));

	describe(top, name);
	count("dialog " + name);
	const uint modals = app().frames().modals();
	mix(name.size() + top->childCount());

	if (name == "message" || name == "message2")
		count(Common::String::format("%s %s", name.c_str(), top->text().c_str()));

	if (_seen.size() < 40 && !_seen.contains(name + "_shot")) {
		_seen[name + "_shot"] = true;
		shot(name.c_str());
	}

	Common::Array<Control *> controls;

	collect(top, controls);

	if (name == "load" && !_allowLoad) {
		count("load refused");
		key(Common::KEYCODE_ESCAPE);
		frames(2);

		return;
	}

	if (name == "mainmenu") {
		// the menu of a game that runs: continue, load, save, the site, the credits; no new game, no quit
		MainMenu *main = MainMenu::instance();
		const int buttons[] = { 0, 2, 3, 4, 5 };
		Button *button = main->button(buttons[rnd(5)]);

		if (chance(30) || !button->enabled()) {
			count("mainmenu escape");
			key(Common::KEYCODE_ESCAPE);
		} else {
			count("mainmenu button");
			clickArea(button->area());
		}

		frames(2);

		if (app().frames().modals() == modals && topModal() == top && !main->credits()) {
			count("mainmenu stays");
		}

		if (main->credits() || (app().frames().modals() == modals && topModal() == top))
			key(Common::KEYCODE_ESCAPE);

		return;
	}

	if (menu) {
		const uint32 way = rnd(10);

		if (way < 6 && !controls.empty()) {
			count("menu row");
			clickArea(controls[rnd(controls.size())]->area());
		} else if (way < 8) {
			count("menu escape");
			key(Common::KEYCODE_ESCAPE);
		} else {
			count("menu outside");
			clickRight(5, 700);
		}

		frames(2);

		if (app().frames().modals() == modals && topModal() == top) {
			_stuck++;
			count("menu stays");
			key(Common::KEYCODE_ESCAPE);
		}

		return;
	}

	// some clicks on the controls inside
	const int inside = rnd(4);

	for (int i = 0; i < inside && !controls.empty(); i++) {
		Control *c = controls[rnd(controls.size())];

		if (c == dialog->okButton() || c == dialog->cancelButton() || c == dialog->helpButton() || c == dialog->minimizeButton())
			continue;

		if (chance(40))
			clickRight((c->area()._left + c->area()._right) / 2, (c->area()._top + c->area()._bottom) / 2);
		else
			clickArea(c->area());

		if (app().frames().modals() != modals || topModal() != top)
			return;

		if (chance(20))
			type(Common::String::format("%d", (int)rnd(1000)));
	}

	// the way out: ok, cancel, escape
	const uint32 way = rnd(10);

	if (way < 5 && dialog->okButton() && dialog->okButton()->enabled()) {
		count("dialog ok");
		clickArea(dialog->okButton()->area());
	} else if (way < 8 && dialog->cancelButton() && dialog->cancelButton()->enabled()) {
		count("dialog cancel");
		clickArea(dialog->cancelButton()->area());
	} else {
		count("dialog escape");
		key(Common::KEYCODE_ESCAPE);
	}

	frames(2);

	if (app().frames().modals() == modals && topModal() == top) {
		_stuck++;
		count("dialog stays");
		key(Common::KEYCODE_ESCAPE);

		if (app().frames().modals() == modals && topModal() == top && dialog->cancelButton() && dialog->cancelButton()->enabled())
			clickArea(dialog->cancelButton()->area());
	}
}

// every window that is open is dealt with
void Play::closeAll() {
	for (int i = 0; i < 12 && app().frames().modals() && !server().running(); i++)
		handleModal();
}

// a game of the client: the office is played, the others get the mouse and are left or won
void Play::playClient() {
	const int kind = client().processor().gameKind();

	count(Common::String::format("client %d", kind));

	if (kind == 1 || kind == 2) {
		visitOffice(kind);
		return;
	}

	if (kind >= 3 && kind <= 7) {
		const int steps = 20 + rnd(60);

		for (int i = 0; i < steps && server().running(); i++) {
			const int x = rnd(1024);
			const int y = rnd(768);

			if (chance(30))
				click(x, y);
			else
				push(Common::EVENT_MOUSEMOVE, x, y);

			frames(2);
		}

		if (!server().running())
			return;

		shot(Common::String::format("client%d", kind).c_str());

		if (_force == 0 || (_force < 0 && chance(50))) {
			count(Common::String::format("client %d left", kind));
			key(Common::KEYCODE_ESCAPE);
			frames(10);
		} else {
			count(Common::String::format("client %d won", kind));
			client().processor().endGame();

			const ScenarioParams &params = game()._scenario->params();

			server().finish(kind, kind == 3 ? params._photoGoal + (int)rnd(5) : 1);
			frames(3);
		}

		for (int i = 0; i < 6 && server().running(); i++) {
			key(Common::KEYCODE_ESCAPE);
			frames(10);
		}

		return;
	}

	if (kind >= 9)
		_lastOutro = kind;

	// the intro and the outros end with the escape key
	key(Common::KEYCODE_ESCAPE);
	frames(5);
}

void Play::serve() {
	for (int i = 0; i < 60; i++) {
		// the final dialog of a game of the play is played by its own script
		if (!_fuzzMode && FinalDialog::instance())
			return;

		if (server().running()) {
			playClient();
		} else if (app().frames().modals()) {
			handleModal();
		} else {
			return;
		}
	}
}

void Play::boot() {
	check(app().state().state() == StateMachine::kIntro, "the program starts in the intro");
	check(server().running(), "the client runs in the intro");
	manualClocks();
	game()._random = LcgRandom(_seed);
	ui()->map()->_host->_openLinks = false;
	frames(4);
	shot("intro_start");
	frames(60);
	shot("intro_later");
	key(Common::KEYCODE_ESCAPE);
	frames(3);
	check(!server().running() && app().state().state() == StateMachine::kMainMenu, "ESC leaves the intro");
	shot("greeting");
	key(Common::KEYCODE_ESCAPE);
	frames(3);
	check(app().state().state() == StateMachine::kSystemMenu && MainMenu::instance(), "the system menu follows the letter");
}

// the buttons of the system menu: the credits and back, then the new game
void Play::tourMenus() {
	MainMenu *menu = MainMenu::instance();

	for (int i = 0; i < MainMenu::kButtons; i++) {
		Button *button = menu->button(i);

		debug("DT agplay menu button %d text '%s' tip '%s' enabled %d visible %d area %d,%d,%d,%d", i, button->text().c_str(), button->tooltipText().c_str(), button->enabled(), button->visible(), button->area()._left,
		      button->area()._top, button->area()._right, button->area()._bottom);
	}

	shot("main_menu");
}

void Play::newGame(int difficulty) {
	// only the main menu is on
	for (int i = 0; i < 8 && app().frames().modals() > 1; i++) {
		key(Common::KEYCODE_ESCAPE);
		frames(3);
	}

	click(515, 394);
	frames(3);
	shot("difficulty");
	// the rows of the difficulty menu: 394, 424, 454
	const int row = 394 + 30 * CLIP(3 - difficulty, 0, 2);

	Control *top = topModal();
	Common::Array<Control *> controls;

	if (top) {
		collect(top, controls);

		for (uint i = 0; i < controls.size(); i++)
			debug("DT agplay difficulty control %u rect %d,%d,%d,%d text '%s'", i, controls[i]->area()._left, controls[i]->area()._top, controls[i]->area()._right, controls[i]->area()._bottom,
			      controls[i]->text().c_str());
	}

	click(735, row);
	frames(5);
	check(app().state().state() == StateMachine::kPlay, "the new game is on the map");
	debug("DT agplay new game mode %d", game().mode());
	shot("map");
}

// a point of the picture of the employee, the box first
bool Play::employeePoint(AniGames::Employee *employee, int &x, int &y) {
	const Common::Rect box = employee->box();
	bool found = false;

	for (y = box.top; y < box.bottom && !found; y += 2) {
		for (x = box.left; x < box.right && !found; x += 2)
			found = client().gameSystem().objectAtPoint(x, y) == employee->ani()->_id;
	}

	if (!found) {
		for (y = 0; y < 680 && !found; y += 4) {
			for (x = 0; x < 1024 && !found; x += 4)
				found = client().gameSystem().objectAtPoint(x, y) == employee->ani()->_id;
		}
	}

	return found;
}

void Play::visitOffice(int kind) {
	AniGames::Office *scene = static_cast<AniGames::Office *>(client().processor().activeScene());

	count(Common::String::format("office %d", kind));
	frames(8);

	if (!scene || !scene->current(0)) {
		key(Common::KEYCODE_ESCAPE);
		return;
	}

	// the ways the employees work, as the buttons of the card set them
	for (uint i = 0; i < 4; i++)
		scene->current(i)->setWorkMode((i + _visits) % 4);

	_visits++;

	const int place = rnd(4);
	AniGames::Employee *employee = scene->current(place);
	int x = 0;
	int y = 0;

	if (!employeePoint(employee, x, y)) {
		count("office employee not found");
		key(Common::KEYCODE_ESCAPE);
		return;
	}

	const int adviser = employee->adviserIndex();
	const int mode = employee->workMode();

	click(x, y);

	for (int i = 0; i < 80 && !scene->window()->isShown(); i++)
		frames(1);

	if (!scene->window()->isShown()) {
		count("office window not shown");
		key(Common::KEYCODE_ESCAPE);
		return;
	}

	if (adviser >= 0 && adviser < 8 && mode >= 0 && mode < 4)
		_advisers[adviser][mode]++;

	const uint variants = scene->window()->variantCount();

	count(Common::String::format("office adviser %d mode %d variants %u", adviser, mode, variants));
	mix(adviser * 16 + mode * 4 + variants);

	if (_visits <= 3)
		shot("office_window");

	if (!variants || chance(10)) {
		count("office window closed");
		key(Common::KEYCODE_ESCAPE);
		return;
	}

	const uint pick = rnd(variants);
	const Common::Rect rect = scene->window()->variantRect(pick);

	if (adviser >= 0 && adviser < 8 && pick < 5)
		_answers[adviser][pick]++;

	push(Common::EVENT_MOUSEMOVE, rect.left + rect.width() / 2, rect.top + rect.height() / 2);
	frames(1);
	click(rect.left + rect.width() / 2, rect.top + rect.height() / 2);
	frames(3);

	if (server().running()) {
		count("office answer stays");
		key(Common::KEYCODE_ESCAPE);
	}
}

// the states of the eight employees of the offices, counted
void Play::officeStates(const char *when) {
	AniGames::Office *scene = static_cast<AniGames::Office *>(client().processor().activeScene());

	for (uint i = 0; scene && i < AniGames::kEmployeeCount; i++) {
		AniGames::Employee *employee = scene->employee(i);

		count(Common::String::format("office %s state %d mode %d", when, employee->state(), employee->workMode()));
	}
}

// a visit of an office that leaves the employee in the state of the way out
void Play::officeVisit(int kind) {
	AniGames::Office *scene = static_cast<AniGames::Office *>(client().processor().activeScene());

	// the employees that were left in a state by the visits before are counted when the office starts
	frames(8);
	officeStates("start");

	if (!scene || !scene->current(0)) {
		key(Common::KEYCODE_ESCAPE);
		return;
	}

	// the cards set the way an employee works, a part of the visits
	if (chance(40))
		scene->current(rnd(4))->setWorkMode(rnd(4));

	uint first = rnd(4);
	AniGames::Employee *employee = nullptr;

	for (uint i = 0; i < 4 && !employee; i++) {
		if (scene->current((first + i) % 4)->workMode())
			employee = scene->current((first + i) % 4);
	}

	int x = 0;
	int y = 0;

	if (!employee || !employeePoint(employee, x, y)) {
		count("office nobody to ask");
		key(Common::KEYCODE_ESCAPE);
		return;
	}

	click(x, y);

	for (int i = 0; i < 80 && !scene->window()->isShown(); i++)
		frames(1);

	if (!scene->window()->isShown()) {
		count("office window not shown");
		key(Common::KEYCODE_ESCAPE);
		return;
	}

	const int way = rnd(6);

	count(Common::String::format("office way out %d state %d", way, employee->state()));

	// the way out comes when the employee has just started to speak, or when he speaks
	if (way >= 2 && way <= 4)
		frames(way == 2 ? 3 : 40);

	if (way == 0 || way == 3 || way == 4) {
		// an answer, or the end of the game of the client without the escape key
		const uint variants = scene->window()->variantCount();

		if (variants && way != 4) {
			const Common::Rect rect = scene->window()->variantRect(rnd(variants));

			push(Common::EVENT_MOUSEMOVE, rect.left + rect.width() / 2, rect.top + rect.height() / 2);
			frames(1);
			click(rect.left + rect.width() / 2, rect.top + rect.height() / 2);
			frames(3);
		} else {
			client().processor().endGame();
			server().finish(kind, 0);
			frames(3);
		}
	} else if (way == 1 || way == 2) {
		key(Common::KEYCODE_ESCAPE);
		frames(2);
	}

	officeStates("after");

	for (int i = 0; i < 6 && server().running(); i++) {
		key(Common::KEYCODE_ESCAPE);
		frames(5);
	}
}

// saved games of every way of working and visits of the offices, with a load between the visits
void Play::officeLoads() {
	game()._clock->setSpeed(0);
	closeAll();

	// the places: no adviser works, all of them work, a mix
	for (int place = 1; place <= 3; place++) {
		for (int i = 0; i < 8; i++)
			server().adviser(i)->setMode(place == 1 ? 0 : (place == 2 ? 1 + rnd(3) : rnd(4)));

		check(saveToSlot(game(), place, "office", false), "the place is saved");
	}

	for (int round = 0; round < _rounds; round++) {
		const int kind = 1 + rnd(2);

		count(Common::String::format("office round kind %d", kind));
		app().host()->startClient(kind);

		for (int i = 0; i < 40 && !server().running(); i++)
			frames(1);

		if (!server().running() || client().processor().gameKind() != kind) {
			count("office not started");
			continue;
		}

		officeVisit(kind);
		serve();
		closeAll();
		check(!server().running(), "the visit of the office ends");

		// the answers of the advisers and the saved games change the ways of working
		if (chance(20))
			server().adviser(rnd(8))->setMode(0);

		if (chance(60)) {
			const int place = 1 + rnd(3);
			const Common::Error result = _module->loadGameState(place);

			count(Common::String::format("office load of the place %d", place));
			check(result.getCode() == Common::kNoError, "the place loads");
			serve();
			closeAll();
			check(onMap(), "the map follows the load");
		}
	}
}

void Play::invariants(const char *where) {
	LeoGame &g = game();
	const GameClock &c = *g._clock;

	check(c.year() >= 0 && c.year() <= GameClock::kYears && c.month() >= 0 && c.month() < 12 && c.day() >= 0 && c.day() < 31, "the date is a date");

	for (int i = 1; i <= 8; i++) {
		if (g._funds.get(i) < 0) {
			_negative++;

			if (_negative < 20)
				debug("DT agplay NEGATIVE %s account %d = %d (date %d.%d.%d)", where, i, g._funds.get(i), c.year(), c.month(), c.day());
		}
	}

	const double total = g._leo.total();

	check(total == total && total >= 0 && total < 1e7, "the leopards are a number");

	const GridTotals &t = g._grid.totals();

	for (int i = 0; i < 4; i++)
		check(t._sum[i] == t._sum[i] && t._sum[i] >= -0.001f && t._sum[i] < 1e9f, "the sums of the grid are numbers");

	// every cell
	bool cells = true;

	for (int y = 0; y < Grid::kSize; y++) {
		for (int x = 0; x < Grid::kSize; x++) {
			const Cell *cell = g._grid.cell(x, y);
			bool ok = true;

			for (int i = 0; i < 4; i++)
				ok = ok && cell->_leo[i] == cell->_leo[i] && cell->_leo[i] > -1.0f;

			for (int i = 0; i < 6; i++)
				ok = ok && cell->_musk[i] == cell->_musk[i];

			for (int i = 0; i < 8; i++)
				ok = ok && cell->_roe[i] == cell->_roe[i] && cell->_deer[i] == cell->_deer[i];

			if (!ok) {
				cells = false;

				if (_badCells++ < 6)
					debug("DT agplay BADCELL %s x %d y %d leo %g %g %g %g musk %g %g %g %g roe %g %g %g %g deer %g %g %g %g (date %d.%d.%d)", where, x, y, cell->_leo[0], cell->_leo[1], cell->_leo[2], cell->_leo[3], cell->_musk[0],
					      cell->_musk[1], cell->_musk[2], cell->_musk[3], cell->_roe[0], cell->_roe[1], cell->_roe[2], cell->_roe[3], cell->_deer[0], cell->_deer[1], cell->_deer[2], cell->_deer[3], c.year(), c.month(), c.day());
			}
		}
	}

	check(cells, "every cell of the grid holds numbers");
	check(g._events.size() < 200, "the queue of the events does not grow");
	check(app().frames().modals() < 8, "the windows do not pile up");
}

// the state of a month: the line of the log
void Play::monthLog() {
	LeoGame &g = game();
	const GameClock &c = *g._clock;
	const int months = c.totalMonths();

	if (months == _lastMonthLogged)
		return;

	_lastMonthLogged = months;
	invariants("month");

	const GridTotals &t = g._grid.totals();

	debug("DT agplay month %d y%d m%d funds %d %d %d %d %d %d %d %d spent %d leo %.3f base %.3f grid %.3f %.3f %.3f queue %u modals %u speed %d state %d", months, c.year(), c.month(), g._funds.get(1), g._funds.get(2),
	      g._funds.get(3), g._funds.get(4), g._funds.get(5), g._funds.get(6), g._funds.get(7), g._funds.get(8), g._funds.spent(), g._leo.total(), g._leo.base(), t._sum[0], t._sum[1], t._sum[2], g._events.size(),
	      app().frames().modals(), c.speed(), app().state().state());
	mix(g._funds.get(1));
	mix(g._funds.get(7));
	mix((uint32)(g._leo.total() * 1000));
	mix((uint32)(t._sum[0] * 1000));
}

// every control of the map screen, the keys and the mouse of the map
void Play::tourMap() {
	check(onMap(), "the tour of the map starts on the map");

	Common::Array<Control *> controls;

	collect(ui()->mainScreen(), controls);
	debug("DT agplay map controls %u", controls.size());

	for (uint i = 0; i < controls.size(); i++) {
		Control *c = controls[i];

		// the area of the map itself is the mouse part below
		if (c->area().width() > 500)
			continue;

		clickArea(c->area());
		serve();
		count("map control click");
	}

	shot("map_after_controls");

	// the map: the wheel, the selection, the edges, the right button
	const int xs[] = { 300, 500, 700, 900 };
	const int ys[] = { 120, 300, 500, 650 };

	for (int i = 0; i < 4; i++) {
		push(Common::EVENT_MOUSEMOVE, xs[i], ys[i]);
		frames(1);

		Common::Event event;

		event.type = Common::EVENT_WHEELUP;
		event.mouse = Common::Point(xs[i], ys[i]);
		g_system->getEventManager()->pushEvent(event);
		frames(2);
		event.type = Common::EVENT_WHEELDOWN;
		g_system->getEventManager()->pushEvent(event);
		frames(2);
	}

	// a rectangle of cells
	push(Common::EVENT_MOUSEMOVE, 600, 250);
	frames(1);
	push(Common::EVENT_LBUTTONDOWN, 600, 250);
	frames(1);

	for (int i = 1; i <= 6; i++) {
		push(Common::EVENT_MOUSEMOVE, 600 + i * 20, 250 + i * 15);
		frames(1);
	}

	shot("map_selecting");
	push(Common::EVENT_LBUTTONUP, 720, 340);
	frames(2);
	serve();
	shot("map_selected");

	// the edges scroll the map
	const int edges[][2] = { { 1, 300 }, { 1022, 300 }, { 600, 1 }, { 600, 766 }, { 600, 400 } };

	for (int i = 0; i < 5; i++) {
		push(Common::EVENT_MOUSEMOVE, edges[i][0], edges[i][1]);
		frames(30);
	}

	shot("map_scrolled");

	for (int i = 0; i < 6; i++) {
		clickRight(300 + 100 * i, 200 + 60 * i);
		serve();
	}

	// the minimap: click and drag
	push(Common::EVENT_MOUSEMOVE, 60, 60);
	frames(1);
	push(Common::EVENT_LBUTTONDOWN, 60, 60);
	frames(1);
	push(Common::EVENT_MOUSEMOVE, 140, 120);
	frames(1);
	push(Common::EVENT_LBUTTONUP, 140, 120);
	frames(2);

	// the speed ruler: every speed
	const Common::KeyCode keys[] = { Common::KEYCODE_KP_PLUS, Common::KEYCODE_KP_MINUS, Common::KEYCODE_KP_MULTIPLY, Common::KEYCODE_KP_MULTIPLY };

	for (int i = 0; i < 4; i++) {
		const int speed = game()._clock->speed();

		key(keys[i]);
		debug("DT agplay speed key %d: %d -> %d", keys[i], speed, game()._clock->speed());
		check(game()._clock->speed() != speed, "the numpad key changes the speed");
		count(Common::String::format("speed key %d", keys[i]));
	}

	for (int speed = 0; speed <= 4; speed++) {
		game()._clock->setSpeed(speed);
		frames(30, 400);
	}

	game()._clock->setSpeed(4);

	// the keys of the screen: the pause, the help, the save and load screens, the menu
	const Common::KeyCode more[] = { Common::KEYCODE_PAUSE, Common::KEYCODE_F1, Common::KEYCODE_F5, Common::KEYCODE_F6, Common::KEYCODE_ESCAPE };

	for (int i = 0; i < 5; i++) {
		key(more[i]);
		frames(3);
		debug("DT agplay key %d modals %u", more[i], app().frames().modals());

		if (more[i] == Common::KEYCODE_PAUSE)
			check(app().frames().modals() > 0, "the pause key opens the pause window");


		if (app().frames().modals())
			shot("map_key");

		serve();
		closeAll();

		if (app().state().state() == StateMachine::kSystemMenu) {
			debug("DT agplay system menu from the map");
			shot("system_menu");
			key(Common::KEYCODE_ESCAPE);
			frames(3);
		}
	}

	check(onMap(), "the tour of the map ends on the map");
}

// every goal and deal of the map
void Play::tourGoals() {
	for (int round = 0; round < 2; round++) {
		// the kinds of the goals, the other numbers are no scenario
		static const int kinds[] = { 1, 2, 8, 13, 14, 15, 16, 18, 19, 20, 21, 23, 24, 25, 26, 27, 28, 31, 32, 33, 34 };

		for (uint k = 0; k < ARRAYSIZE(kinds); k++) {
			ui()->map()->_host->selectGoal(kinds[k]);
			frames(3);
			count("goal opened");
			serve();
			closeAll();
		}
	}

	check(onMap(), "the goals end on the map");
}

// the screens of the map host, the book with every article, the terrain and the villages
void Play::tourScreens() {
	MapHost *host = ui()->map()->_host;

	for (int screen = 0; screen <= MapHost::kPause; screen++) {
		host->showScreen(screen);
		frames(3);
		count(Common::String::format("screen %d", screen));
		serve();
		closeAll();
	}

	BookArticles &book = game()._book;

	debug("DT agplay book articles %u", book.size());

	for (uint i = 0; i < book.size(); i++) {
		const Article *article = book.at(i);

		if (article->_heading)
			continue;

		host->showHelp(article->_key.c_str());
		frames(2);

		if (i % 25 == 0)
			shot("book_article");

		count("article opened");
		serve();
		closeAll();
	}

	host->showHelp(nullptr);
	frames(3);
	serve();
	closeAll();
	host->showTerra();
	frames(3);
	serve();
	closeAll();

	int villages = 0;

	for (uint i = 0; i < game()._objects->size() && villages < 6; i++) {
		MapObject *object = game()._objects->at(i);

		if (object->_type == MapObject::kVillage) {
			host->showVillage(object);
			frames(3);
			serve();
			closeAll();
			villages++;
		}
	}

	check(onMap(), "the screens end on the map");
}

// an event of the game queue that starts a game of the client
void Play::startEvent(int event) {
	game()._events.push(event);

	for (int i = 0; i < 40 && !server().running(); i++)
		frames(1);
}

void Play::leakCheck(const char *where) {
	if (!onMap())
		return;

	if (app().frames().size() != _baseFrames || dispatcher().listeners() != _baseListeners) {
		_leaks++;

		if (_leaks < 10)
			debug("DT agplay LEAK %s frames %u (base %u) listeners %u (base %u)", where, app().frames().size(), _baseFrames, dispatcher().listeners(), _baseListeners);
	}
}

// every game of the client from its event: left and won
void Play::miniGames() {
	closeAll();

	const int events[] = { 40, 41, 42, 43, 44 };

	for (int round = 0; round < 2; round++) {
		for (int i = 0; i < 5; i++) {
			const int kind = 3 + i;

			_force = round;
			startEvent(events[i]);
			check(server().running() && client().processor().gameKind() == kind, "the event starts its game");

			if (server().running())
				playClient();

			check(!server().running(), "the game of the client ends");
			serve();
			closeAll();
			check(onMap(), "the map is back after the game");
			leakCheck("mini game");
		}
	}

	_force = -1;
}

// the saved games from the keys: the places of the list, the game of an older year comes back
void Play::saveLoad() {
	const GameClock &c = *game()._clock;

	game()._clock->setSpeed(0);
	closeAll();

	// a save of the date that is now in the place 1 and, later, one in the place 2
	int saved[2][2] = { { 0, 0 }, { 0, 0 } };
	int funds[2] = { 0, 0 };

	for (int slot = 0; slot < 2; slot++) {
		saved[slot][0] = c.year();
		saved[slot][1] = c.month();
		funds[slot] = game()._funds.get(1);
		key(Common::KEYCODE_F5);
		frames(3);
		check(SaveDialog::instance() != nullptr, "F5 opens the save window");

		if (SaveDialog::instance()) {
			shot("save_dialog");

			Control *row = SaveDialog::instance()->list()->child(slot);

			check(row != nullptr, "the list has the row of the place");

			if (row) {
				clickArea(row->area());
				frames(2);
			}

			clickArea(SaveDialog::instance()->okButton()->area());
			frames(3);
		}

		closeAll();

		AniGames::SaveHeader header;

		check(slotHeader(slot + 1, header) && header.valid(), "the place has a saved game");
		debug("DT agplay saved place %d header year %d month %d leopards %d (clock year %d month %d)", slot + 1, header._year, header._month, header._leopards, saved[slot][0], saved[slot][1]);

		// the time goes on between the saves
		game()._clock->setSpeed(4);

		for (int i = 0; i < 250 && !server().running(); i++) {
			frames(1, 25);
			serve();
		}

		game()._clock->setSpeed(0);
		closeAll();
	}

	// the first place comes back
	key(Common::KEYCODE_F6);
	frames(3);
	check(LoadDialog::instance() != nullptr, "F6 opens the load window");

	if (LoadDialog::instance()) {
		shot("load_dialog");

		Control *row = LoadDialog::instance()->list()->child(0);

		if (row) {
			clickArea(row->area());
			frames(2);
		}

		clickArea(LoadDialog::instance()->okButton()->area());
		frames(5);
	}

	// the days that pass while the windows are closed can pay the salaries
	closeAll();
	afterLoad();
	debug("DT agplay loaded date year %d month %d (saved year %d month %d) funds %d (saved %d) state %d", c.year(), c.month(), saved[0][0], saved[0][1], game()._funds.get(1), funds[0], app().state().state());
	check(c.year() == saved[0][0] && c.month() == saved[0][1] && ABS(game()._funds.get(1) - funds[0]) < 20000, "the load of the older save brings the old state back");
	check(onMap(), "the map follows the load");
	game()._clock->setSpeed(4);
	shot("after_load");
}

// the player works the advisers that the saved game has off (the offices of agplayo go without)
void Play::afterLoad() {
	for (int i = 0; i < 8; i++) {
		if (!server().adviser(i)->mode())
			server().adviser(i)->setMode(1);
	}
}

// a file that is no saved game, a saved game that is cut: the load fails and the game goes on
void Play::badSaves() {
	Common::ScopedPtr<Common::InSaveFile> file(g_system->getSavefileManager()->openForLoading(g_ngi->getSaveStateName(1)));
	Common::Array<byte> bytes;

	check(file != nullptr, "the saved game of the place 1 is there");

	if (!file)
		return;

	bytes.resize(file->size());
	file->read(bytes.data(), bytes.size());
	file.reset();

	const uint cuts[] = { 0, 10, 30, 400, bytes.size() / 2, bytes.size() - 5 };

	for (uint i = 0; i < ARRAYSIZE(cuts); i++) {
		Common::ScopedPtr<Common::OutSaveFile> out(g_system->getSavefileManager()->openForSaving(g_ngi->getSaveStateName(5)));

		out->write(bytes.data(), cuts[i]);
		out->finalize();
		out.reset();

		const Common::Error result = _module->loadGameState(5);

		debug("DT agplay load of a cut file (%u of %u bytes): code %d state %d", cuts[i], bytes.size(), result.getCode(), app().state().state());
		count(Common::String::format("cut save %d", result.getCode()));
		serve();
		closeAll();
	}

	// the garbage
	Common::ScopedPtr<Common::OutSaveFile> out(g_system->getSavefileManager()->openForSaving(g_ngi->getSaveStateName(5)));

	for (int i = 0; i < 4000; i++)
		out->writeByte(rnd(256));

	out->finalize();
	out.reset();

	const Common::Error result = _module->loadGameState(5);

	debug("DT agplay load of garbage: code %d", result.getCode());
	check(result.getCode() != Common::kNoError, "the load of garbage fails");

	// the game is a game after all of this: the real one comes back from the place 1
	check(_module->loadGameState(1).getCode() == Common::kNoError, "the real saved game loads after the broken ones");
	closeAll();
	afterLoad();
}

// the fields of the form of the report and the name of the table of the best
void Play::finalFlow(int kind) {
	FinalDialog *final = FinalDialog::instance();

	check(final != nullptr, "the final dialog is there");

	if (!final)
		return;

	describe(final, Common::String::format("final%d", kind));
	shot(Common::String::format("final%d", kind).c_str());
	debug("DT agplay final kind %d input %d ok %d rate '%s'", kind, final->input()->enabled(), final->okButton()->enabled(), final->rate()->text().c_str());

	if (kind == 9) {
		clickArea(final->input()->area());
		type("leo");
		key(Common::KEYCODE_RETURN);
		frames(2);

		Common::String table;

		check(ui()->map()->_host->readFile("score.ini", table) && table.contains("leo"), "the name is in the table of the best");
		shot("final_table");
	}

	if (final->okButton()->enabled()) {
		clickArea(final->okButton()->area());
		frames(3);

		UserFormDialog *form = UserFormDialog::instance();

		check(form != nullptr, "the user form follows the ok of the final dialog");

		if (form) {
			shot("user_form");

			for (int i = 0; i < UserFormData::kFields; i++) {
				// the sex is a pair of check boxes
				if (!form->input(i))
					continue;

				clickArea(form->input(i)->area());
				type(Common::String::format("t%d", i));
				key(Common::KEYCODE_RETURN);
			}

			clickArea(form->male()->area());
			frames(2);
			clickArea(form->okButton()->area());
			frames(3);

			Common::String report;

			check(ui()->map()->_host->readFile("wwf.dat", report) && report.size() > 100, "the report is written");

			// the file is the masked xml of the player
			Common::String plain;

			for (uint i = 0; i < report.size(); i++)
				plain += (char)((byte)report[i] ^ ((i & 255) ^ 0xAA));

			debug("DT agplay report %u bytes, starts '%.30s'", report.size(), plain.c_str());
			check(plain.contains("<") && plain.contains("t1"), "the report holds the xml with the fields of the player");
			form->close();
			frames(2);
		}
	}

	closeAll();

	// the last window of the final goes: the system menu is on
	frames(3);
	debug("DT agplay after the final: state %d modals %u", app().state().state(), app().frames().modals());
}

// the end of a game: the model makes the years pass, then the outro and the final dialog
void Play::ending(int kind) {
	LeoGame &g = game();

	closeAll();
	g._clock->setSpeed(4);

	if (kind == 9) {
		g._leo.add(5000);
	} else if (kind == 10) {
		g._misc._leoLoss = 1e9f;
	} else {
		g._misc._leoSuccess = 1e9f;
		g._misc._leoLoss = 0;

		// the last month of the 30th year, with the clock of the model
		Common::MemoryWriteStreamDynamic out(DisposeAfterUse::YES);

		out.writeSint32LE(4);
		out.writeSint32LE(29);
		out.writeSint32LE(11);
		out.writeSint32LE(1085);
		out.writeSint32LE(27);
		out.writeSint32LE(358);
		out.writeSint32LE(10948);
		out.writeSint32LE(359);

		Common::MemoryReadStream in(out.getData(), out.size());

		g._clock->load(in);
		// the clock stands after a load
		g._clock->setSpeed(4);
		debug("DT agplay the clock is at year %d month %d day %d", g._clock->year(), g._clock->month(), g._clock->day());
	}

	for (int i = 0; i < 1500 && !(server().running() && client().processor().gameKind() >= 9); i++) {
		frames(1, 25);

		if (server().running())
			break;

		if (app().frames().modals() && !FinalDialog::instance())
			handleModal();
	}

	debug("DT agplay end kind %d state %d running %d client kind %d year %d month %d day %d", kind, app().state().state(), server().running(), server().running() ? client().processor().gameKind() : 0, g._clock->year(),
	      g._clock->month(), g._clock->day());
	check(server().running() && client().processor().gameKind() == kind, "the end check starts the outro of the kind");

	frames(60);
	shot(Common::String::format("outro%d", kind).c_str());
	key(Common::KEYCODE_ESCAPE);
	frames(10);
	check(!server().running() && FinalDialog::instance(), "the final dialog follows the outro");
	finalFlow(kind);
	g._misc._leoLoss = 0;
}

// the counts and the coverage of the run
void Play::summary() {
	Common::Array<Common::String> names;

	for (Common::HashMap<Common::String, int>::iterator it = _counts.begin(); it != _counts.end(); ++it)
		names.push_back(it->_key);

	Common::sort(names.begin(), names.end());

	for (uint i = 0; i < names.size(); i++)
		debug("DT agplay count %s = %d", names[i].c_str(), _counts[names[i]]);

	for (int a = 0; a < 8; a++)
		debug("DT agplay adviser %d modes %d %d %d %d answers %d %d %d %d %d", a, _advisers[a][0], _advisers[a][1], _advisers[a][2], _advisers[a][3], _answers[a][0], _answers[a][1], _answers[a][2], _answers[a][3],
		      _answers[a][4]);

	debug("DT agplay negative balances %d, stuck windows %d, leaks %d, links %d, shots %d", _negative, _stuck, _leaks, ui()->map()->_host->_links, _shots);
}

// what the player does on the map, now and then
void Play::modelActions() {
	if (!onMap())
		return;

	const uint32 what = rnd(100);

	if (what < 12) {
		click(37, chance(50) ? 288 : 348);
		frames(8);
		serve();
	} else if (what < 30) {
		static const int kinds[] = { 1, 2, 8, 13, 14, 15, 16, 18, 19, 20, 21, 23, 24, 25, 26, 27, 28, 31, 32, 33, 34 };

		ui()->map()->_host->selectGoal(kinds[rnd(ARRAYSIZE(kinds))]);
		frames(3);
		serve();
	} else if (what < 45) {
		const int x = 230 + rnd(730);
		const int y = 20 + rnd(700);

		push(Common::EVENT_MOUSEMOVE, x, y);
		frames(1);

		if (chance(50)) {
			push(Common::EVENT_LBUTTONDOWN, x, y);
			frames(1);
			push(Common::EVENT_MOUSEMOVE, x + rnd(200), y + rnd(150));
			frames(1);
			push(Common::EVENT_LBUTTONUP, x + rnd(200), y + rnd(150));
			frames(1);
		} else {
			clickRight(x, y);
		}

		serve();
	} else if (what < 55) {
		game()._clock->setSpeed(1 + rnd(4));
		frames(10, 100);
		game()._clock->setSpeed(4);
	} else if (what < 62) {
		ui()->map()->_host->showScreen(rnd(2) ? MapHost::kStats : MapHost::kDeals);
		frames(3);
		serve();
	} else if (what < 66) {
		startEvent(40 + rnd(5));
		serve();
	}

	closeAll();
}

// the game goes on for the years: actions between the days, the final dialog of an end is played
void Play::longPlay(int years) {
	const int days = years * 365;
	int played = 0;
	int last = game()._clock->totalDays();
	int frameCount = 0;

	while (played < days && frameCount < days * 8) {
		frames(1, 25);
		frameCount++;
		serve();

		const int day = game()._clock->totalDays();

		if (day >= last)
			played += day - last;

		last = day;

		if (FinalDialog::instance()) {
			count(Common::String::format("natural end %d", _lastOutro));
			finalFlow(_lastOutro);

			for (int i = 0; i < 5 && app().state().state() != StateMachine::kSystemMenu; i++)
				frames(2);

			if (MainMenu::instance() && MainMenu::instance()->button(1)->enabled()) {
				newGame(_difficulty);
				last = game()._clock->totalDays();
				_baseFrames = app().frames().size();
				_baseListeners = dispatcher().listeners();
			} else {
				break;
			}

			continue;
		}

		if (app().state().state() != StateMachine::kPlay)
			continue;

		// the leopards of a player who plays on
		if (game()._leo.total() < 8)
			game()._leo.add(10);

		if (frameCount % 9 == 0)
			modelActions();

		if (frameCount % 500 == 0)
			leakCheck("long play");
	}

	debug("DT agplay long play ended after %d frames: %d days (of %d) state %d year %d month %d", frameCount, played, days, app().state().state(), game()._clock->year(), game()._clock->month());
}

// the places where the click of the fuzz would end the program or open the browser
bool Play::safePoint(int x, int y) {
	MainMenu *main = MainMenu::instance();

	if (main && main->button(6)->area().contains(x, y))
		return false;

	return true;
}

void Play::randomInput() {
	static const Common::KeyCode keys[] = {
		Common::KEYCODE_ESCAPE, Common::KEYCODE_RETURN, Common::KEYCODE_SPACE, Common::KEYCODE_TAB, Common::KEYCODE_BACKSPACE, Common::KEYCODE_DELETE, Common::KEYCODE_LEFT, Common::KEYCODE_RIGHT,
		Common::KEYCODE_UP, Common::KEYCODE_DOWN, Common::KEYCODE_PAGEUP, Common::KEYCODE_PAGEDOWN, Common::KEYCODE_HOME, Common::KEYCODE_END, Common::KEYCODE_F1, Common::KEYCODE_F5, Common::KEYCODE_F6,
		Common::KEYCODE_F10, Common::KEYCODE_KP_PLUS, Common::KEYCODE_KP_MINUS, Common::KEYCODE_KP_MULTIPLY, Common::KEYCODE_PAUSE, Common::KEYCODE_a, Common::KEYCODE_z, Common::KEYCODE_5
	};
	const uint32 what = rnd(100);
	const int x = rnd(1024);
	const int y = rnd(768);

	if (what < 30) {
		push(Common::EVENT_MOUSEMOVE, x, y);
	} else if (what < 50) {
		if (!safePoint(x, y))
			return;

		push(Common::EVENT_MOUSEMOVE, x, y);
		push(Common::EVENT_LBUTTONDOWN, x, y);
		push(Common::EVENT_LBUTTONUP, x, y);
	} else if (what < 58) {
		if (!safePoint(x, y))
			return;

		push(Common::EVENT_RBUTTONDOWN, x, y);
		push(Common::EVENT_RBUTTONUP, x, y);
	} else if (what < 64) {
		Common::Event event;

		event.type = rnd(2) ? Common::EVENT_WHEELUP : Common::EVENT_WHEELDOWN;
		event.mouse = Common::Point(x, y);
		g_system->getEventManager()->pushEvent(event);
	} else if (what < 70) {
		// a press that is held while the mouse moves
		if (!safePoint(x, y))
			return;

		push(Common::EVENT_LBUTTONDOWN, x, y);
		push(Common::EVENT_MOUSEMOVE, rnd(1024), rnd(768));
		push(Common::EVENT_LBUTTONUP, rnd(1024), rnd(768));
	} else if (what < 95) {
		Common::Event event;

		event.type = Common::EVENT_KEYDOWN;
		event.kbd.keycode = keys[rnd(ARRAYSIZE(keys))];
		event.kbd.ascii = event.kbd.keycode >= Common::KEYCODE_a && event.kbd.keycode <= Common::KEYCODE_z ? 'a' + event.kbd.keycode - Common::KEYCODE_a : 0;
		g_system->getEventManager()->pushEvent(event);
		event.type = Common::EVENT_KEYUP;
		g_system->getEventManager()->pushEvent(event);
	} else if (what < 98 && onMap()) {
		game()._events.push(rnd(60));
	} else {
		game()._clock->setSpeed(rnd(5));
	}
}

// random input into every state for a number of frames: no crash, no error, no hang
void Play::fuzz() {
	Common::HashMap<Common::String, int> states;
	int frameCount = 0;

	// the intro first, a part of it with random input
	for (int i = 0; i < 40; i++) {
		randomInput();
		frames(1);
	}

	if (app().state().state() == StateMachine::kIntro || server().running()) {
		key(Common::KEYCODE_ESCAPE);
		frames(5);
	}

	for (int round = 0; round < 4 && app().state().state() != StateMachine::kPlay; round++) {
		key(Common::KEYCODE_ESCAPE);
		frames(5);

		if (app().state().state() == StateMachine::kSystemMenu)
			newGame(round % 3);
	}

	check(app().state().state() == StateMachine::kPlay, "the fuzz starts a game");
	game()._clock->addListener(&_months);
	_baseFrames = app().frames().size();
	_baseListeners = dispatcher().listeners();

	while (frameCount < _fuzzFrames) {
		for (int i = 0; i < 1 + (int)rnd(3); i++)
			randomInput();

		// the clock runs fast in a part of the frames
		frames(1, chance(70) ? 25 : 83);
		frameCount++;

		if (!app().isRunning()) {
			debug("DT agplay the program ended by itself at frame %d", frameCount);
			break;
		}

		const Control *top = topModal();
		const Common::String name = top ? dialogName(const_cast<Control *>(top)) : Common::String("-");
		const Common::String signature = Common::String::format("s%d c%d m%u %s", app().state().state(), server().running() ? client().processor().gameKind() : 0, app().frames().modals(), name.c_str());

		if (!states.contains(signature)) {
			states[signature] = 0;

			if (states.size() % 8 == 1)
				shot("fuzz_state");
		}

		states[signature]++;

		// the game ended or the state of the program is a menu: start again
		if (app().state().state() == StateMachine::kSystemMenu && !MainMenu::instance() && chance(5)) {
			key(Common::KEYCODE_ESCAPE);
		}

		if (frameCount % 1000 == 0) {
			debug("DT agplay fuzz frame %d state %d year %d modals %u states %u hash %08x", frameCount, app().state().state(), game()._clock->year(), app().frames().modals(), states.size(), _hash);
			invariants("fuzz");
		}

		// the way out of a state that does not go on by itself: the windows are closed now and then
		if (frameCount % 300 == 0) {
			closeAll();
			game()._clock->setSpeed(4);
		}

		if (frameCount % 2500 == 0 && (app().state().state() == StateMachine::kMiniGame || app().state().state() == StateMachine::kOutro || app().state().state() == StateMachine::kSystemMenu)) {
			for (int i = 0; i < 6; i++) {
				key(Common::KEYCODE_ESCAPE);
				frames(5);
			}
		}
	}

	for (Common::HashMap<Common::String, int>::iterator it = states.begin(); it != states.end(); ++it)
		debug("DT agplay fuzz state %s frames %d", it->_key.c_str(), it->_value);

	debug("DT agplay fuzz %d frames, %u distinct states", frameCount, states.size());
}

} // End of anonymous namespace

bool selfTestAnigamesPlay(const Common::String &what) {
	if (!what.hasPrefix("agplay") && !what.hasPrefix("agfuzz"))
		return false;

	Play p(what);

	p.boot();
	p.tourMenus();

	if (p._fuzzMode) {
		p.fuzz();
		p.invariants("end");
		p.summary();
		debug("DT agplay checks %u failed %u hash %08x", p._done, p._failed, p._hash);

		return true;
	}

	p.newGame(p._difficulty);
	p.game()._clock->addListener(&p._months);
	p._baseFrames = p.app().frames().size();
	p._baseListeners = p.dispatcher().listeners();
	debug("DT agplay base frames %u listeners %u", p._baseFrames, p._baseListeners);
	if (p._officeMode) {
		p.officeLoads();
		p.summary();
		debug("DT agplay checks %u failed %u hash %08x", p._done, p._failed, p._hash);

		return true;
	}

	p.tourMap();
	p.leakCheck("tour of the map");
	p.tourGoals();
	p.leakCheck("tour of the goals");
	p.tourScreens();
	p.leakCheck("tour of the screens");
	p.game()._clock->setSpeed(4);
	p.longPlay(p._years);
	p.miniGames();
	p.saveLoad();
	p.badSaves();
	p.longPlay(1);
	p.ending(9);
	p.newGame(p._difficulty);
	p.ending(10);
	p.newGame(p._difficulty);
	p.ending(11);
	p.summary();
	debug("DT agplay checks %u failed %u hash %08x", p._done, p._failed, p._hash);

	return true;
}

} // namespace DT
} // namespace NGI
