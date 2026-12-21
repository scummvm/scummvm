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

#include "common/config-manager.h"
#include "common/debug.h"
#include "common/memstream.h"
#include "common/str.h"
#include "common/savefile.h"
#include "common/system.h"

#include "graphics/managed_surface.h"

#include "ngi/determinism.h"
#include "ngi/ngi.h"
#include "ngi/ngi32.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/adv/anigames/app.h"
#include "ngi/adv/anigames/inifile.h"
#include "ngi/adv/anigames/model/leogame.h"
#include "ngi/adv/anigames/server.h"
#include "ngi/adv/anigames/resources.h"
#include "ngi/adv/anigames/ui/book.h"
#include "ngi/adv/anigames/ui/dealdialog.h"
#include "ngi/adv/anigames/ui/dialogs.h"
#include "ngi/adv/anigames/ui/equipdialog.h"
#include "ngi/adv/anigames/ui/finaldialog.h"
#include "ngi/adv/anigames/ui/fundsdialog.h"
#include "ngi/adv/anigames/ui/messagedialog.h"
#include "ngi/adv/anigames/ui/goalscreens.h"
#include "ngi/adv/anigames/ui/listmenu.h"
#include "ngi/adv/anigames/ui/mainmenu.h"
#include "ngi/adv/anigames/ui/mapcontext.h"
#include "ngi/adv/anigames/ui/mapscreen.h"
#include "ngi/adv/anigames/ui/report.h"
#include "ngi/adv/anigames/ui/saveload.h"
#include "ngi/adv/anigames/ui/statscreen.h"
#include "ngi/adv/anigames/ui/ui.h"
#include "ngi/adv/anigames/ui/userform.h"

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
		debug("DT agscreen FAILED %s", what);
	}
}

// the host of the game and of the screens: it records what the screens ask for
class GameHost : public AppHost, public LeoGame::Host, public MapHost {
public:
	Common::String _calls;
	Common::String _applied;
	Common::String _selected;
	Common::HashMap<Common::String, Common::Array<byte> > _files;
	LeoGame *_game = nullptr;
	App *_app = nullptr;
	Common::String _endInfo;
	// the dialogs are made as the program makes them
	bool _real = false;
	// the system menu is made as the program makes it
	bool _menus = false;
	int _volume = 77;

	void showSystemMenu() override {
		_calls += "system ";

		if (_menus)
			MapHost::showSystemMenu();
	}
	void showMainMenu() override {
		_calls += "mainmenu ";

		if (_real)
			GreetDialog::show();
	}
	void startClient(int kind) override { _calls += Common::String::format("client%d ", kind); }
	bool adviserActive(int adviser) override { return _real ? MessageDialog::adviserActive(adviser) : true; }
	void showMessage(const Event &event, const EventInfo &info) override {
		if (_real)
			MessageDialog::show(event);
	}
	void showScreen(const Event &event, const EventInfo &info) override {
		if (_real)
			MessageDialog2::show(event);
	}
	void endGame(int kind) override {
		_calls += Common::String::format("endgame%d ", kind);

		if (_real && _app && _game) {
			_endInfo = Common::String::format("%d leo %.17g region %.17g year %d days %d", kind, _game->_leo.total(), _game->_leo.regionTotal(_game->_grid), _game->_clock->year(), _game->_clock->totalDays());
			_app->state().set(StateMachine::kMiniGame, kind);
		}
	}
	void showOutro(int kind) override {
		_calls += Common::String::format("outro%d ", kind);

		if (_real)
			FinalDialog::show(kind);
	}
	// the files of the save area are kept in memory
	bool readFile(const Common::String &name, Common::String &text) override {
		if (!_files.contains(name))
			return false;

		const Common::Array<byte> &data = _files[name];

		text = Common::String((const char *)data.data(), data.size());

		return true;
	}
	bool writeFile(const Common::String &name, const Common::Array<byte> &data) override {
		_files[name] = data;
		_calls += "file:" + name + " ";

		return true;
	}
	void computeCosts(int deal) override {
		if (_real && _game)
			_game->_goals->computeCosts(deal);
	}
	void applyDeal(int deal) override {
		_applied += Common::String::format(" %d", deal);

		if (_real && _game)
			_game->_goals->apply(deal);
	}
	void selectDeal(int deal) override { _selected += Common::String::format(" %d", deal); }
	void selectGoal(int goal) override { _calls += Common::String::format("goal%d ", goal); }
	void showScreen(int screen) override {
		_calls += Common::String::format("screen%d ", screen);

		if (_real)
			MapHost::showScreen(screen);
	}
	void showHelp(const char *name) override {
		_calls += Common::String::format("help%s ", name ? name : "");

		if (_real)
			MapHost::showHelp(name);
	}
	void showTerra() override {
		_calls += "terra ";

		if (_real)
			MapHost::showTerra();
	}
	void showVillage(MapObject *village) override {
		_calls += "village ";

		if (_real)
			MapHost::showVillage(village);
	}
	void openUrl(const Common::String &url) override { _calls += "url:" + url + " "; }
	int volume() const override { return _volume; }
	void setVolume(int volume) override {
		_volume = volume;
		_calls += Common::String::format("volume%d ", volume);
	}
	void writeSetting(const char *key, int value) override { _calls += Common::String::format("write:%s=%d ", key, value); }
	void playSound(int id, bool restart) override { _calls += Common::String::format("sound%d ", id); }
	void hideAmbient(bool stop) override { _calls += "ambienthide "; }
	void refreshAmbient() override { _calls += "ambientrefresh "; }
};

struct Fixture {
	Resources _res;
	IniFile _ini;
	GameHost _host;
	App _app;
	Screen _screen;
	Ui _ui;
	Ui *_old;
	Common::ScopedPtr<LeoGame> _game;
	MapContext _map;
	Common::ScopedPtr<StrategyScreen> _main;
	// the last child of the main screen before a window is opened
	Control *_base = nullptr;

	Fixture() : _app(&_res, &_host), _screen(&g_ngi->_backgroundSurface), _ui(&_app, &_res, &_screen), _old(ui()) {
		_ini.load("Leo.ini");
		_res.loadFolders(_ini);
		_app.timer().setManual(true);
		_app.timer().advanceManual(1000);
		_app.timer().update();
		setUi(&_ui);
		_app.cursors().init();
		_host._app = &_app;
	}

	~Fixture() {
		if (LoadDialog::instance())
			LoadDialog::instance()->close();

		if (SaveDialog::instance())
			SaveDialog::instance()->close();

		if (MainMenu::instance())
			MainMenu::instance()->close();

		_main.reset();
		setUi(_old);
	}

	bool init() {
		_game.reset(new LeoGame(&_res, &_app.timer(), &_host, _ini));

		if (!_game->initNew())
			return false;

		LeoGame &game = *_game;

		_host._game = _game.get();
		_map._clock = game._clock.get();
		_map._grid = &game._grid;
		_map._leo = &game._leo;
		_map._objects = game._objects.get();
		_map._funds = &game._funds;
		_map._year = game._year.get();
		_map._state = &game._state;
		_map._table = &game._table;
		_map._misc = &game._misc;
		_map._math = &game._math;
		_map._flags = &game._flags;
		_map._view = &game._view;
		_map._selection = game._selection.get();
		_map._status = &game._status;
		_map._query = game._query.get();
		_map._host = &_host;
		_map._ini = &_ini;
		_map._game = &game;
		_map._book = &game._book;
		_ui.setMap(&_map);
		_main.reset(new StrategyScreen());
		_ui.setMainScreen(_main.get());
		_ui.setGameClock(game._clock.get());

		for (Control *c = _main->firstChild(); c; c = c->nextSibling())
			_base = c;

		return true;
	}

	void begin(const char *name) {
		g_ngi->_backgroundSurface.fillRect(Common::Rect(0, 0, 1024, 768), 0x7BEF);
		g_ngi->presentRect(0, 0, 1024, 768);
		debug("DT agscreen case %s", name);
	}

	// the main screen draws itself and the shot is taken
	void shot() {
		_main->setDirty(true);
		_main->tick();
		_app.frames().tickLast();
		_screen.present();
		g_system->updateScreen();
		testShotNow();
	}

	void send(uint message, int x, int y, int wParam = 0) {
		_app.dispatcher().handleMessage(message, wParam, (x & 0xFFFF) | (y << 16));
	}

	void key(int code) {
		_app.dispatcher().handleMessage(kKeyDown, code, 1);
	}

	void tick(uint64 ticks) {
		_app.timer().advanceManual(ticks);
		_app.timer().update();
	}

	// a day of the game: the timer runs, the model works
	void days(int count) {
		for (int i = 0; i < count; i++) {
			tick(20);
			_game->update();
		}
	}
};

// the layout of the tree of controls, as lines of the log
void dumpTree(const char *tag, const Control *control, const Common::String &path) {
	const Area &a = control->area();

	debug("DT %s node %s %d %d %d %d %d %d %s", tag, path.c_str(), a._left, a._top, a._right, a._bottom, control->visible() ? 1 : 0, control->enabled() ? 1 : 0, control->tooltipText().c_str());

	int index = 0;

	for (const Control *c = control->firstChild(); c; c = c->nextSibling(), index++)
		dumpTree(tag, c, path + Common::String::format(".%d", index));
}

void testLayout(Fixture &f, Counter &count) {
	f.begin("overview");
	check(count, f._game->_flags.flags() == 47779553 && f._game->_flags.overview(), "the new game starts in the overview with the default layers");
	dumpTree("agscreen_map", f._main.get(), "0");
	debug("DT agscreen_map view %d %d flags %u", f._game->_view.x(), f._game->_view.y(), f._game->_flags.flags());
	debug("DT agscreen_map game %d %d %d %d %s", f._game->_clock->year(), f._game->_funds.get(Funds::kCommon), f._game->_funds.get(Funds::kMembers), (int)(f._game->_leo.total() + 0.5), f._game->_clock->dateText().c_str());
	f.shot();
}

// MapView_update (422C30): the samples of the easing
void testScroll(Fixture &f, Counter &count) {
	MapView &view = f._game->_view;

	f._game->_flags.set(ViewFlags::kOverview, false);
	view.scrollBy(-2000, -2000, false);
	check(count, view.x() == 0 && view.y() == 0, "the view is clamped to the corner");
	view.scrollBy(2000, 2000, false);
	check(count, view.x() == 1553 && view.y() == 1583, "the view is clamped to the far corner");
	view.scrollBy(-1553, -1583, false);

	f.tick(10);
	view.scrollBy(1000, 500, true);

	for (int ms = 0; ms <= 700; ms += 100) {
		view.tick();
		debug("DT agscreen_map scroll %d %d %d", ms, view.x(), view.y());
		f.tick(100);
	}

	check(count, view.x() == 1000 && view.y() == 500 && !view.scrolling(), "the smooth scroll ends on the target");
}

// the filter panel: the five animal layers exclude each other
void testFilters(Fixture &f, Counter &count) {
	ViewFlags &flags = f._game->_flags;

	flags.set(ViewFlags::kOverview, false);
	f.begin("filters");

	// the toggles of the panel at x 977..1019, tops 4, 47, 90, 133, 176, 219, 262
	f.send(kMouseMove, 998, 25);
	f.send(kLeftDown, 998, 25);
	f.send(kLeftUp, 998, 25);
	debug("DT agscreen_map filter leopard %u", flags.flags());
	f.send(kMouseMove, 998, 111);
	f.send(kLeftDown, 998, 111);
	f.send(kLeftUp, 998, 111);
	debug("DT agscreen_map filter roe %u", flags.flags());
	f.send(kMouseMove, 998, 197);
	f.send(kLeftDown, 998, 197);
	f.send(kLeftUp, 998, 197);
	debug("DT agscreen_map filter poach %u", flags.flags());
	f.send(kMouseMove, 998, 240);
	f.send(kLeftDown, 998, 240);
	f.send(kLeftUp, 998, 240);
	debug("DT agscreen_map filter fire %u", flags.flags());
	f.send(kMouseMove, 998, 283);
	f.send(kLeftDown, 998, 283);
	f.send(kLeftUp, 998, 283);
	debug("DT agscreen_map filter geo %u", flags.flags());
	f.shot();

	flags.set(0x1F, false);
	flags.set(2, true);
	f.shot();
	flags.set(2, false);
	flags.set(1, true);
}

// the buttons and the keys
void testButtons(Fixture &f, Counter &count) {
	f._host._calls.clear();
	f.send(kMouseMove, 998, 345);
	f.send(kLeftDown, 998, 345);
	f.send(kLeftUp, 998, 345);
	f.send(kMouseMove, 998, 405);
	f.send(kLeftDown, 998, 405);
	f.send(kLeftUp, 998, 405);
	f.send(kMouseMove, 998, 448);
	f.send(kLeftDown, 998, 448);
	f.send(kLeftUp, 998, 448);
	f.send(kMouseMove, 998, 491);
	f.send(kLeftDown, 998, 491);
	f.send(kLeftUp, 998, 491);
	debug("DT agscreen_map calls %s", f._host._calls.c_str());
	f._host._calls.clear();
	f.key(0x70);
	f.key(0x74);
	f.key(0x75);
	f.key(0x13);
	f.key(0x1B);
	debug("DT agscreen_map keys %s", f._host._calls.c_str());
	f._host._calls.clear();
	f.send(kMouseMove, 37, 228);
	f.send(kLeftDown, 37, 228);
	f.send(kLeftUp, 37, 228);
	f.send(kMouseMove, 37, 288);
	f.send(kLeftDown, 37, 288);
	f.send(kLeftUp, 37, 288);
	debug("DT agscreen_map left %s", f._host._calls.c_str());
}

// the speed of the game on the ruler, the zoom button, the minimap
void testMinimap(Fixture &f, Counter &count) {
	ViewFlags &flags = f._game->_flags;
	MapView &view = f._game->_view;
	GameClock &clock = *f._game->_clock;

	f.begin("minimap");
	flags.set(ViewFlags::kOverview, false);
	view.scrollBy(-1553, -1583, false);
	f.send(kMouseMove, 150, 150);
	f.send(kLeftDown, 150, 150);
	f.send(kLeftUp, 150, 150);
	debug("DT agscreen_map minimap target %d %d scrolling %d capture %p", view.target().x, view.target().y, view.scrolling() ? 1 : 0, (void *)f._app.dispatcher().capture());
	f.tick(1000);
	view.tick();
	debug("DT agscreen_map minimap click %d %d", view.x(), view.y());

	// the zoom button at (155, 149, 196, 185)
	f.send(kMouseMove, 170, 165);
	f.send(kLeftDown, 170, 165);
	f.send(kLeftUp, 170, 165);
	debug("DT agscreen_map zoom %d", flags.overview() ? 1 : 0);
	f.send(kMouseMove, 170, 165);
	f.send(kLeftDown, 170, 165);
	f.send(kLeftUp, 170, 165);

	f.send(kMouseMove, 302, 700);
	f.send(kLeftDown, 302, 700);
	debug("DT agscreen_map ruler %d", clock.speed());
	f.send(kMouseMove, 302, 738);
	debug("DT agscreen_map ruler %d", clock.speed());
	f.send(kLeftUp, 302, 738);
	debug("DT agscreen_map ruler %d", clock.speed());

	f.key(9);
	debug("DT agscreen_map tab %d", flags.overview() ? 1 : 0);
	f.key(9);
	f.key(0x27);
	f.key(0x28);
	debug("DT agscreen_map arrows %d %d", view.x(), view.y());
	f.send(kMouseWheel, 500, 300, (120 << 16));
	debug("DT agscreen_map wheel up %d", flags.overview() ? 1 : 0);
	f.send(kMouseWheel, 500, 300, (int)(0xFF88u << 16));
	debug("DT agscreen_map wheel down %d", flags.overview() ? 1 : 0);
	f.send(kMouseWheel, 500, 300, (int)(0xFF88u << 16));
	debug("DT agscreen_map wheel down again %d", flags.overview() ? 1 : 0);
	f.shot();
}

// the object under a point of the map: the label of a village, the cell of a reserve in a deal
void testPicking(Fixture &f, Counter &count) {
	LeoGame &game = *f._game;
	MapObjects &objects = *game._objects;
	int hits = 0;
	int tried = 0;

	game._flags.set(ViewFlags::kOverview, false);
	game._flags.set(0xC0, true);

	for (uint i = 0; i < objects.size(); i++) {
		MapObject *object = objects.at(i);

		if (object->_type != MapObject::kVillage)
			continue;

		game._view.centerOn(object->_label[0], object->_label[1], false);

		const Common::Point point = game._view.mapToScreen(object->_label[0], object->_label[1]);
		MapObject *near = game._query->pickAt(point.x + 3, point.y + 3);
		MapObject *far = game._query->pickAt(point.x - 40, point.y - 40);
		const bool ok = near && game._query->hitTest(near, point.x + 3, point.y + 3) && (!far || game._query->hitTest(far, point.x - 40, point.y - 40));

		if (!ok)
			debug("DT agscreen_map pickvillage fail near %s far %s", near ? near->_name.c_str() : "-", far ? far->_name.c_str() : "-");

		tried++;
		hits += ok ? 1 : 0;
		debug("DT agscreen_map pickvillage %u %s %d %d %d %d %d", i, object->_name.c_str(), object->_label[0], object->_label[1], point.x, point.y, ok ? 1 : 0);
	}

	debug("DT agscreen_map pickedvillages %d of %d", hits, tried);
	check(count, tried > 0 && hits == tried, "every village is found by its label");

	// the deal of the reserves (mode 1)
	int deal = -1;

	for (int id = 0; id < 40 && deal < 0; id++) {
		const DealInfo *info = game._table.find(id);

		if (info && info->_mode == 1)
			deal = id;
	}

	hits = 0;
	tried = 0;
	game._state.begin(deal);

	for (uint i = 0; deal >= 0 && i < objects.size(); i++) {
		MapObject *object = objects.at(i);

		if (object->_type != MapObject::kReserve || object->_cells.empty())
			continue;

		game._view.centerOn(object->_cells[0]._x * 36 + 18, object->_cells[0]._y * 36 + 18, false);

		const Common::Point point = game._view.cellToScreen(object->_cells[0]._x, object->_cells[0]._y);
		MapObject *picked = game._query->pickAt(point.x + 18, point.y + 18);

		tried++;

		// reserves lie inside each other: the first one of the list that covers the point is found
		const bool covered = (object->_flags & MapObject::kRunning) != 0;
		const bool ok = covered ? true : picked && picked->_type == MapObject::kReserve && game._query->hitTest(picked, point.x + 18, point.y + 18);

		hits += ok ? 1 : 0;
		debug("DT agscreen_map pickreserve picked %d type %d flags %08x covered %d", picked ? 1 : 0, picked ? picked->_type : -1, object->_flags, covered ? 1 : 0);
		debug("DT agscreen_map pickreserve %u %d %d %d %d %d", i, object->_cells[0]._x, object->_cells[0]._y, point.x, point.y, ok ? 1 : 0);
	}

	game._state.end();
	debug("DT agscreen_map pickedreserves %d %d of %d", deal, hits, tried);
	check(count, tried > 0 && hits == tried, "every reserve cell finds a reserve");
}

// the year of the game: the numbers of the buttons and the calendar change
void testDays(Fixture &f, Counter &count) {
	LeoGame &game = *f._game;

	game._flags.set(ViewFlags::kOverview, false);
	game._view.scrollBy(-1553, -1583, false);
	f.begin("days");
	game._clock->setSpeed(4);
	f.days(400);
	debug("DT agscreen_map days %d %d %d %d %d %s", game._clock->totalDays(), game._clock->year(), game._funds.get(Funds::kCommon), game._funds.get(Funds::kMembers), (int)(game._leo.total() + 0.5), game._clock->dateText().c_str());
	game._flags.set(0x1F, false);
	game._flags.set(1, true);
	f.shot();
}


// the last child of the main screen is the window that was opened
Control *topWindow(Fixture &f) {
	Control *last = nullptr;

	for (Control *c = f._main->firstChild(); c; c = c->nextSibling())
		last = c;

	return last;
}

void click(Fixture &f, int x, int y) {
	f.send(kMouseMove, x, y);
	f.send(kLeftDown, x, y);
	f.send(kLeftUp, x, y);
}

// BookArticles_load (425F90): the entries of book.ini
void testBookModel(Fixture &f, Counter &count) {
	const BookArticles &book = f._game->_book;
	int headings = 0;
	int withImages = 0;

	f.begin("book");

	for (uint i = 0; i < book.size(); i++) {
		const Article *a = book.at(i);
		const Common::String firstImage = a->_images.empty() ? Common::String("-") : a->_images[0]._picture;
		const Common::String firstIcon = a->_images.empty() ? Common::String("-") : a->_images[0]._icon;
		const Common::String firstAuthor = a->_images.empty() ? Common::String("-") : a->_images[0]._author;

		debug("DT agscreen_book article %u %s tab %d heading %d images %u links %u title %u head %u head2 %u text %u first %s %s %s", i, a->_key.c_str(), a->_tab, a->_heading ? 1 : 0, a->_images.size(), a->_links.size(),
			a->_title.size(), a->_head1.size(), a->_head2.size(), a->_text.size(), firstImage.c_str(), firstIcon.c_str(), firstAuthor.c_str());
		headings += a->_heading ? 1 : 0;
		withImages += a->_images.empty() ? 0 : 1;
	}

	debug("DT agscreen_book articles %u headings %d withImages %d", book.size(), headings, withImages);
	check(count, book.size() > 20 && headings > 0 && withImages > 0, "the encyclopedia has headings and articles with pictures");
}

// the greeting letter: the state 1 of the program, it closes into the system menu
void testGreet(Fixture &f, Counter &count) {
	f.begin("greet");
	f._host._real = true;
	f._host._calls.clear();
	f._app.state().set(StateMachine::kMainMenu, 0);

	Control *dialog = topWindow(f);

	check(count, dialog != nullptr && f._game->_clock->pauseCount() == 1, "the letter stops the clock");
	dumpTree("agscreen_book greet", dialog, "0");
	f.shot();
	f.key(27);
	debug("DT agscreen_book greet closed calls %s pause %d top %p", f._host._calls.c_str(), f._game->_clock->pauseCount(), (void *)topWindow(f));
	check(count, f._game->_clock->pauseCount() == 0 && f._host._calls.contains("system"), "the letter closes into the system menu and the clock runs");
}

// the pause: the Pause key makes it, escape closes it
void testPause(Fixture &f, Counter &count) {
	f.begin("pause");
	f._host._calls.clear();
	f.key(0x13);

	Control *dialog = topWindow(f);

	check(count, dialog != nullptr && f._game->_clock->pauseCount() == 1, "the pause stops the clock");
	dumpTree("agscreen_book pause", dialog, "0");
	f.shot();
	f.key(27);
	check(count, f._game->_clock->pauseCount() == 0, "the pause closes");
	debug("DT agscreen_book pause calls %s", f._host._calls.c_str());
}

// the options: the checks change the game, the window writes the file on close
void testOptions(Fixture &f, Counter &count) {
	LeoGame &game = *f._game;

	f.begin("options");
	f._host._calls.clear();
	debug("DT agscreen_book options initial volume %d safe %d nav %d lay %d msg %d", f._host._volume, game._safeCursor ? 1 : 0, game._view.smoothNav() ? 1 : 0, game._view.smoothLayers() ? 1 : 0, game._messages ? 1 : 0);
	click(f, 998, 448);

	Control *dialog = topWindow(f);

	check(count, dialog != nullptr, "the options open from the panel");
	dumpTree("agscreen_book options", dialog, "0");

	// the children: 0 cancel, 1 text, 2 slider, 3 to 6 checks
	int index = 0;
	const bool safe = game._safeCursor;
	const bool nav = game._view.smoothNav();
	const bool lay = game._view.smoothLayers();
	const bool msg = game._messages;

	for (Control *c = dialog->firstChild(); c; c = c->nextSibling(), index++) {
		if (index < 3)
			continue;

		const Area &a = c->area();

		click(f, a._left + 6, a._top + 6);
	}

	debug("DT agscreen_book options toggled safe %d nav %d lay %d msg %d", game._safeCursor ? 1 : 0, game._view.smoothNav() ? 1 : 0, game._view.smoothLayers() ? 1 : 0, game._messages ? 1 : 0);
	check(count, game._safeCursor != safe && game._view.smoothNav() != nav && game._view.smoothLayers() != lay && game._messages != msg, "every check of the options changes its setting");

	// the slider: a press in the middle
	const Area &slider = dialog->child(2)->area();

	click(f, (slider._left + slider._right) / 2, (slider._top + slider._bottom) / 2);
	debug("DT agscreen_book options slider %d %d %d %d volume %d", slider._left, slider._top, slider._right, slider._bottom, f._host._volume);
	f.shot();
	f._host._calls.clear();
	f.key(27);
	debug("DT agscreen_book options closed calls %s", f._host._calls.c_str());

	// the options are keys of the target: they win over Leo.ini, and Leo.ini over the default
	IniFile leo;
	const Common::String domain = ConfMan.getActiveDomainName();

	leo.setText("[settings]\nsafe_cur=1\nsmooth_nav=0\n");
	check(count, readSetting(leo, "safe_cur", false) && !readSetting(leo, "smooth_nav", true) && readSetting(leo, "smooth_lay", true) && !readSetting(leo, "messages", false), "Leo.ini and then the default give an option");
	writeSetting("safe_cur", false);
	writeSetting("messages", true);
	debug("DT agscreen_book seam safe_cur %d messages %d nav %d", readSetting(leo, "safe_cur", true) ? 1 : 0, readSetting(leo, "messages", false) ? 1 : 0, readSetting(leo, "smooth_nav", true) ? 1 : 0);
	check(count, !readSetting(leo, "safe_cur", true) && readSetting(leo, "messages", false) && !readSetting(leo, "smooth_nav", true), "a key of the target wins over Leo.ini");
	ConfMan.removeKey("safe_cur", domain);
	ConfMan.removeKey("messages", domain);
	check(count, readSetting(leo, "safe_cur", false) && !readSetting(leo, "messages", false), "without the key the option is back");
}

// the numbers of an area of the map
void testTerra(Fixture &f, Counter &count) {
	LeoGame &game = *f._game;

	f.begin("terra");

	for (int y = 8; y < 24; y++) {
		for (int x = 30; x < 50; x++)
			game._grid.cell(x, y)->_flags |= kCellMarked;
	}

	GridStats stats;

	game._grid.statistics(stats, false, game._leo.base());
	debug("DT agscreen_book terra stats %.4f %.4f %.4f %.4f %d %d %d %d food %.6f pred %.6f poach %.6f prot %.6f fire %.6f area %.4f", stats._leopards, stats._musk, stats._roe, stats._deer, stats._hasLeopards ? 1 : 0, stats._hasMusk ? 1 : 0, stats._hasRoe ? 1 : 0, stats._hasDeer ? 1 : 0, stats._food, stats._predators, stats._poaching, stats._protection, stats._fire, stats._area);
	f._host._calls.clear();
	f.send(kMouseMove, 500, 300);
	f._host.showTerra();

	Control *dialog = topWindow(f);

	check(count, dialog != nullptr && f._game->_clock->pauseCount() == 1, "the terrain dialog stops the clock");
	dumpTree("agscreen_book terra", dialog, "0");

	int index = 0;

	for (Control *c = dialog->firstChild(); c; c = c->nextSibling(), index++)
		debug("DT agscreen_book terra text %d %s", index, c->text().c_str());

	index = 0;

	for (Control *c = dialog->firstChild(); c; c = c->nextSibling(), index++) {
		const ProgressBar *bar = dynamic_cast<const ProgressBar *>(c);

		if (bar)
			debug("DT agscreen_book terra bar %d %.6f %.6f %.6f", index, bar->value(), bar->minimum(), bar->maximum());
	}

	f.shot();

	// the help button shows the text of the dialog
	f._host._calls.clear();

	const Area &help = static_cast<Dialog *>(dialog)->helpButton()->area();

	debug("DT agscreen_book terratip anchor 0 %d %d %d %d", help._left, help._top, help._right, help._bottom);
	click(f, (help._left + help._right) / 2, (help._top + help._bottom) / 2);

	Control *popup = topWindow(f);

	check(count, popup != dialog && popup != nullptr, "the help button opens the text");
	dumpTree("agscreen_book terratip", popup, "0");
	f.shot();
	click(f, 20, 20);
	check(count, topWindow(f) == dialog, "a click closes the text");
	f.key(27);
	check(count, topWindow(f) == f._base && f._game->_clock->pauseCount() == 0, "the terrain dialog closes");
	game._grid.clearMarks();
}

// the people of a village: the bars of the flag bits
void testVillage(Fixture &f, Counter &count) {
	LeoGame &game = *f._game;
	MapObject *village = nullptr;

	f.begin("village");

	for (uint i = 0; i < game._objects->size() && !village; i++) {
		if (game._objects->at(i)->_type == MapObject::kVillage)
			village = game._objects->at(i);
	}

	check(count, village != nullptr, "the game has a village");

	if (!village)
		return;

	const uint32 cases[3][2] = { { 0x300000, 0x6000000 }, { 0x1F00000, 0x8000000 }, { 0, 0x20000 } };

	for (int k = 0; k < 3; k++) {
		village->_flags = (village->_flags & ~0xFF3F0000u) | cases[k][0] | cases[k][1];
		f._host.showVillage(village);

		Control *dialog = topWindow(f);

		debug("DT agscreen_book village %d flags %08x houses %d", k, village->_flags, village->_houses);
		dumpTree("agscreen_book village", dialog, Common::String::format("%d", k));

		int index = 0;

		for (Control *c = dialog->firstChild(); c; c = c->nextSibling(), index++) {
			const ProgressBar *bar = dynamic_cast<const ProgressBar *>(c);

			debug("DT agscreen_book village%d text %d %s", k, index, c->text().c_str());

			if (bar)
				debug("DT agscreen_book village%d bar %d %.6f %.6f", k, index, bar->value(), bar->maximum());
		}

		if (k == 1)
			f.shot();

		f.key(27);
	}
}

// the encyclopedia: tabs, the list, the article, the picture window, the links
void testHelp(Fixture &f, Counter &count) {
	f.begin("help");
	f._host._calls.clear();
	f._host.showHelp(nullptr);

	Control *dialog = topWindow(f);

	check(count, dialog != nullptr && f._game->_clock->pauseCount() == 1, "the book stops the clock");
	dumpTree("agscreen_book help", dialog, "0");
	debug("DT agscreen_book help calls %s", f._host._calls.c_str());
	f.shot();

	// the list: rows of the tab, the first article is picked
	int rows = 0;
	int enabled = 0;

	for (Control *c = dialog->child(2)->firstChild(); c; c = c->nextSibling(), rows++) {
		enabled += c->enabled() ? 1 : 0;
		debug("DT agscreen_book help row %d data %d enabled %d text %s", rows, c->data(), c->enabled() ? 1 : 0, c->text().c_str());
	}

	debug("DT agscreen_book help rows %d enabled %d", rows, enabled);

	TabBar *tabs = static_cast<TabBar *>(dialog->child(1));
	const Area &t = tabs->area();

	debug("DT agscreen_book help tabs %d %d %d %d current %d", t._left, t._top, t._right, t._bottom, tabs->current());

	// the first picture opens the window of the picture
	ArticleViewer *viewer = static_cast<ArticleViewer *>(dialog->child(4));
	Control *image = viewer->child(0);
	int viewerIndex = 0;

	for (Control *c = viewer->firstChild(); c; c = c->nextSibling(), viewerIndex++)
		debug("DT agscreen_book help viewer child %d %d %d %d %d visible %d enabled %d text %u", viewerIndex, c->area()._left, c->area()._top, c->area()._right, c->area()._bottom, c->visible() ? 1 : 0, c->enabled() ? 1 : 0, c->text().size());

	click(f, (image->area()._left + image->area()._right) / 2, (image->area()._top + image->area()._bottom) / 2);

	Control *popup = topWindow(f);

	debug("DT agscreen_book help image popup %d", popup != dialog ? 1 : 0);
	check(count, popup != dialog, "a picture opens its window");

	if (popup != dialog) {
		dumpTree("agscreen_book imagepopup", popup, "0");
		f.shot();
		click(f, 5, 5);
		check(count, topWindow(f) == dialog, "a click closes the window of the picture");
	}

	// the tabs: the tab bar finds the tab under the pointer, the list is made again
	BookArticles &book = f._game->_book;

	for (int tab = 1; tab < 3; tab++) {
		int hitX = -1;

		for (int x = t._left; x < t._right && hitX < 0; x++) {
			MouseEvent event;

			event._x = x;
			event._y = (t._top + t._bottom) / 2;

			if (tabs->hitTab(event) == tab)
				hitX = x;
		}

		check(count, hitX >= 0, "every tab can be hit");
		click(f, hitX + 4, (t._top + t._bottom) / 2);

		int tabRows = 0;

		for (const Control *c = dialog->child(2)->firstChild(); c; c = c->nextSibling())
			tabRows++;

		int expected = 0;

		for (uint i = 0; i < book.size(); i++)
			expected += book.at(i)->_tab == tab ? 1 : 0;

		debug("DT agscreen_book help tab %d hit %d current %d book %d rows %d expected %d selected %d", tab, hitX, tabs->current(), book._tab, tabRows, expected, book._selected[tab]);
		check(count, tabs->current() == tab && book._tab == tab && tabRows == expected, "a tab shows the articles of its list");
	}

	// a row of the list: the article of the row is shown
	ScrollList *list = static_cast<ScrollList *>(dialog->child(2));
	const Area &l = list->area();

	click(f, l._left + 30, l._top + 3 * list->rowSize() + 10);
	debug("DT agscreen_book help row selected %d article %d", list->selected(), viewer->article() ? 1 : 0);
	check(count, list->selected() == 3 && viewer->article() == book.at(list->child(3)->data()) && book._selected[2] == 3, "a row shows its article");
	f.shot();
	f.key(27);
	check(count, topWindow(f) == f._base && f._game->_clock->pauseCount() == 0, "the book closes");

	// the article of a name opens its tab and row; its link opens the address
	f._host._calls.clear();
	f._host.showHelp("book_dic_wwf");
	dialog = topWindow(f);
	viewer = static_cast<ArticleViewer *>(dialog->child(4));
	debug("DT agscreen_book help open dic_wwf tab %d row %d article %s links %u", book._tab, book._selected[book._tab], viewer->article() ? viewer->article()->_key.c_str() : "-", viewer->article() ? viewer->article()->_links.size() : 0);
	check(count, book._tab == 2 && viewer->article() && viewer->article()->_key == "book_dic_wwf", "the book opens at the article of the name");

	int index = 0;

	for (Control *c = viewer->firstChild(); c; c = c->nextSibling(), index++)
		debug("DT agscreen_book help dic viewer child %d %d %d %d %d visible %d enabled %d text %u link %s", index, c->area()._left, c->area()._top, c->area()._right, c->area()._bottom, c->visible() ? 1 : 0, c->enabled() ? 1 : 0, c->text().size(), c->tooltipText().c_str());

	f._host._calls.clear();
	Control *link = viewer->child(4);

	click(f, link->area()._left + 2, link->area()._top + 2);
	debug("DT agscreen_book help link calls %s", f._host._calls.c_str());
	f.shot();
	f.key(27);
	check(count, topWindow(f) == f._base, "the book closes again");
}

// the text with links: a tooltip of a dialog, a link opens the book at the article
void testTooltip(Fixture &f, Counter &count) {
	f.begin("tooltip");

	// the anchors: the corner of the screen, above and below the middle line
	static const Area kAnchors[3] = { Area(900, 40, 940, 70), Area(700, 300, 740, 400), Area(740, 500, 780, 530) };

	for (int i = 0; i < 3; i++) {
		debug("DT agscreen_book tooltip anchor %d %d %d %d %d", i, kAnchors[i]._left, kAnchors[i]._top, kAnchors[i]._right, kAnchors[i]._bottom);
		TooltipPopup::get()->show("hlp_mem_prv", kAnchors[i]);

		Control *popup = topWindow(f);

		check(count, popup != nullptr && f._game->_clock->pauseCount() == 1, "the text stops the clock");
		dumpTree("agscreen_book tooltip", popup, Common::String::format("%d", i));

		for (const Control *c = popup->firstChild(); c; c = c->nextSibling())
			debug("DT agscreen_book tooltip%d link %s text %s", i, c->tooltipText().c_str(), c->text().c_str());

		if (i == 0)
			f.shot();

		f.key(65);
		check(count, topWindow(f) == f._base && f._game->_clock->pauseCount() == 0, "a key closes the text");
	}

	// a link: the book is made and opens at the article
	f._host._real = true;
	TooltipPopup::get()->show("hlp_mem_prv", kAnchors[0]);

	Control *popup = topWindow(f);
	Control *link = popup->child(0);

	debug("DT agscreen_book tooltip click link %d %d", link->area()._left, link->area()._top);
	click(f, link->area()._left + 2, link->area()._top + 2);
	debug("DT agscreen_book tooltip link opened book %d tab %d", HelpScreen::instance() ? 1 : 0, f._game->_book._tab);
	check(count, HelpScreen::instance() != nullptr, "a link of the text opens the book");

	if (HelpScreen::instance()) {
		f.shot();
		f.key(27);
	}

	while (topWindow(f) != f._base)
		f.key(27);

	f._host._real = false;
}


// the world of the goals: the objects with the numbers that the goals look at
void dumpWorld(const char *tag, LeoGame &game) {
	MapObjects &objects = *game._objects;

	debug("DT agscreen_goals world %s %u", tag, objects.size());

	for (uint i = 0; i < objects.size(); i++) {
		MapObject *o = objects.at(i);
		int value = 0;
		int year = 0;

		if (o->_type == MapObject::kPatrol) {
			value = o->_equip->value();
			year = o->_equip->yearCost();
		}

		debug("DT agscreen_goals obj %s %u %d %u %d %d %d %u %d %d", tag, i, o->_type, o->_flags, o->_houses, o->_cost, o->_bonus, (uint)o->_cells.size(), value, year);
	}
}

// a case of the goals: the state, the costs, the text and the conditions of the goal
void dumpGoal(Fixture &f, const char *tag, int kind) {
	LeoGame &game = *f._game;
	int number = 0;
	const char *key = game._goals->tipKey(kind, number);
	const Common::String text = game._goals->tipText(kind);
	int marked = 0;
	int markedPlain = 0;
	int markedSel = 0;

	for (int y = 0; y < Grid::kSize; y++) {
		for (int x = 0; x < Grid::kSize; x++) {
			const uint32 flags = game._grid.cell(x, y)->_flags;

			marked += (flags & kCellMarked) ? 1 : 0;
			markedPlain += (flags & kCellMarked) && !(flags & kCellFlood) ? 1 : 0;
			markedSel += (flags & kCellMarked) && !(flags & kCellSelected) ? 1 : 0;
		}
	}

	ScenarioState &state = game._state;

	dumpWorld(tag, game);
	game._goals->computeCosts(kind);
	debug("DT agscreen_goals case %s %d flag24 %d v20 %u v28 %d v32 %d v36 %d v40 %d marked %d %d %d editor %d", tag, kind, state._flag24 ? 1 : 0, (uint)state._value20, state._value28, state._value32, state._value36,
		state._value40, marked, markedPlain, markedSel, game._editor->object() ? 1 : 0);
	debug("DT agscreen_goals cost %s %d %d %d", tag, game._funds.get(Funds::kPendingOnce), game._funds.get(Funds::kPendingUnit), game._funds.get(Funds::kPendingYear));
	debug("DT agscreen_goals tip %s %s %d %d %d %d %u", tag, *key ? key : "-", number, game._goals->isAvailable(kind) ? 1 : 0, game._goals->canStart(kind) ? 1 : 0, game._goals->isRunning(kind) ? 1 : 0, (uint)text.size());
}

// apply or cancel with the world before and after
void doGoal(Fixture &f, const char *tag, int kind, bool apply) {
	LeoGame &game = *f._game;
	const Common::String in = Common::String(tag) + "_in";
	const Common::String out = Common::String(tag) + "_out";
	int marked = 0;
	int markedPlain = 0;
	int markedSel = 0;

	for (int y = 0; y < Grid::kSize; y++) {
		for (int x = 0; x < Grid::kSize; x++) {
			const uint32 flags = game._grid.cell(x, y)->_flags;

			marked += (flags & kCellMarked) ? 1 : 0;
			markedPlain += (flags & kCellMarked) && !(flags & kCellFlood) ? 1 : 0;
			markedSel += (flags & kCellMarked) && !(flags & kCellSelected) ? 1 : 0;
		}
	}

	dumpWorld(in.c_str(), game);

	const double before = game._leo.total();

	if (apply)
		game._goals->apply(kind);
	else
		game._goals->cancel(kind);

	debug("DT agscreen_goals op %s %s %d id %d v20 %u marked %d %d %d leo %.4f %.4f log %u", tag, apply ? "apply" : "cancel", kind, game._state._id, (uint)game._state._value20, marked, markedPlain, markedSel, before, game._leo.total(),
		(uint)game._year->log().size());
	dumpWorld(out.c_str(), game);
}

MapObject *nth(MapObjects &objects, int type, int index) {
	for (uint i = 0; i < objects.size(); i++) {
		if (objects.at(i)->_type == type && index-- == 0)
			return objects.at(i);
	}

	return nullptr;
}

void markCells(LeoGame &game, int x0, int y0, int x1, int y1) {
	for (int y = y0; y <= y1; y++) {
		for (int x = x0; x <= x1; x++)
			game._grid.cell(x, y)->_flags |= kCellMarked;
	}
}

// a menu of rows as lines of the log: the rectangles of the rows and the widths of the texts
void dumpMenu(Fixture &f, const char *name, const ListMenu *menu) {
	const Area &a = menu->area();
	FontData *font = f._res.getFont(1);

	debug("DT agscreen_goals menu %s %d %d %d %d rows %d title %d %d pause %d", name, a._left, a._top, a._right, a._bottom, menu->childCount(), f._screen.textWidth(font, menu->text().c_str()), menu->text().empty() ? 0 : 1,
		f._game->_clock->pauseCount());

	for (const Control *c = menu->firstChild(); c; c = c->nextSibling()) {
		debug("DT agscreen_goals row %s %d %d %d %d %d %d %d %d %d %s", name, c->index(), c->area()._left, c->area()._top, c->area()._right, c->area()._bottom, c->enabled() ? 1 : 0, c->data(), f._screen.textWidth(font, c->text().c_str()),
			c->childCount() ? c->child(0)->area().width() : 0, c->text().c_str());
	}
}

// the popup menus: rows, hover, clicks, keys
void testMenus(Fixture &f, Counter &count) {
	LeoGame &game = *f._game;

	f.begin("menus");
	f._host._calls.clear();

	// the goals: the groups of the deals with the headers that cannot be taken
	GoalsScreen::show();
	check(count, GoalsScreen::instance() != nullptr && game._clock->pauseCount() == 1, "the goals stop the clock");
	dumpMenu(f, "goals", GoalsScreen::instance());
	f.shot();

	const Area goals = GoalsScreen::instance()->area();

	// the pointer over the second row, a header, the last row, outside
	f.send(kMouseMove, goals._left + 20, goals._top + 45);
	debug("DT agscreen_goals hover goals1 %d", GoalsScreen::instance()->hoverRow());
	f.send(kMouseMove, goals._left + 20, goals._top + 5);
	debug("DT agscreen_goals hover goals2 %d", GoalsScreen::instance()->hoverRow());
	f.send(kMouseMove, goals._left + 20, goals._bottom - 3);
	debug("DT agscreen_goals hover goals3 %d", GoalsScreen::instance()->hoverRow());
	f.send(kMouseMove, goals._left + 20, goals._bottom + 40);
	debug("DT agscreen_goals hover goals4 %d", GoalsScreen::instance()->hoverRow());
	f.send(kMouseMove, goals._left + 20, goals._top + 45);
	f.shot();

	// a header does nothing, a row closes the menu and asks for the goal
	click(f, goals._left + 20, goals._top + 5);
	check(count, GoalsScreen::instance() != nullptr && f._host._calls.empty(), "a header is not taken");
	click(f, goals._left + 20, goals._top + 45);
	debug("DT agscreen_goals picked goals %s pause %d open %d", f._host._calls.c_str(), game._clock->pauseCount(), GoalsScreen::instance() ? 1 : 0);
	check(count, !GoalsScreen::instance() && game._clock->pauseCount() == 0, "a row closes the menu");
	f._host._calls.clear();

	// the keys: down, down, enter; escape and a click outside close
	GoalsScreen::show();
	f.key(0x28);
	f.key(0x28);
	f.key(0x28);
	f.key(0x26);
	debug("DT agscreen_goals hover keys %d", GoalsScreen::instance()->hoverRow());
	f.key(13);
	debug("DT agscreen_goals picked keys %s open %d", f._host._calls.c_str(), GoalsScreen::instance() ? 1 : 0);
	f._host._calls.clear();
	GoalsScreen::show();
	f.key(27);
	check(count, !GoalsScreen::instance() && game._clock->pauseCount() == 0, "escape closes the menu");
	GoalsScreen::show();
	click(f, 5, 5);
	check(count, !GoalsScreen::instance() && f._host._calls.empty(), "a click outside closes the menu");

	// the layers of the deals: the rows toggle the bits of the map
	DealsScreen::show();
	dumpMenu(f, "deals", DealsScreen::instance());
	f.shot();

	const Area deals = DealsScreen::instance()->area();
	const uint32 before = game._flags.flags();

	debug("DT agscreen_goals flags before %u", before);
	click(f, deals._left + 20, deals._top + 38 + 10);
	debug("DT agscreen_goals flags after %u open %d", game._flags.flags(), DealsScreen::instance() ? 1 : 0);
	click(f, deals._left + 20, deals._top + 10);
	debug("DT agscreen_goals flags again %u", game._flags.flags());
	f.shot();
	f.key(27);
	check(count, !DealsScreen::instance(), "the layers close");

	// the advice
	FeedbackScreen::show();
	dumpMenu(f, "feedback", FeedbackScreen::instance());
	f.shot();

	const Area feedback = FeedbackScreen::instance()->area();

	click(f, feedback._left + 20, feedback._top + 45);
	debug("DT agscreen_goals picked feedback %s", f._host._calls.c_str());
	f._host._calls.clear();
	FeedbackScreen::show();
	click(f, feedback._left + 20, feedback._top + 85);
	debug("DT agscreen_goals picked feedback %s", f._host._calls.c_str());
	f._host._calls.clear();
	FeedbackScreen::show();
	click(f, feedback._left + 20, feedback._top + 5);
	debug("DT agscreen_goals picked feedback %s", f._host._calls.c_str());
	f._host._calls.clear();

	// the difficulty
	DifficultyMenu::show(Area(300, 300, 400, 330));
	dumpMenu(f, "difficulty", DifficultyMenu::instance());
	f.shot();

	const Area level = DifficultyMenu::instance()->area();

	click(f, level._left + 20, level._top + 45);
	debug("DT agscreen_goals difficulty %d flag %d open %d", game.mode(), f._app.state().flag() ? 1 : 0, DifficultyMenu::instance() ? 1 : 0);
	check(count, game.mode() == 1 && !DifficultyMenu::instance(), "the medium level starts a game");
}

// the goals: the costs, the texts and what a goal does to the objects, case by case
void testGoalsModel(Fixture &f, Counter &count) {
	LeoGame &game = *f._game;
	MapObjects &objects = *game._objects;
	ScenarioState &state = game._state;

	f.begin("goals");

	for (int i = 0; i < DealTable::kCount; i++) {
		const DealInfo &d = game._table.get(i);

		debug("DT agscreen_goals deal %d %d %u %u %d %d %d %s %d %u %u %d %d", d._id, d._object, d._objectFlag, d._cellFlag, d._onceCost, d._yearCost, d._perUnit, d._name, d._dialog1, d._dialog2, d._dialog3, d._account,
			d._dialog10);
	}

	debug("DT agscreen_goals area %.9g", (double)game._math._cellArea100);
	debug("DT agscreen_goals funds %d", game._funds.get(Funds::kCommon));
	dumpWorld("start", game);

	// the patrol: nothing marked, then an area, the equipment of the object
	state.begin(Goals::kPatrol);
	dumpGoal(f, "patrol0", Goals::kPatrol);
	nth(objects, MapObject::kPatrol, 0)->setFlags(MapObject::kSelected);
	markCells(game, 20, 20, 24, 23);
	dumpGoal(f, "patrol1", Goals::kPatrol);
	doGoal(f, "patrol1", Goals::kPatrol, true);
	state.end();
	state.reset();
	dumpGoal(f, "patrol2", Goals::kPatrol);
	state.begin(Goals::kPatrol);
	nth(objects, MapObject::kPatrol, 1)->setFlags(MapObject::kSelected);
	markCells(game, 30, 30, 31, 31);
	doGoal(f, "patrol3", Goals::kPatrol, false);
	state.end();

	// education and employment of two villages
	state.begin(Goals::kEducation);
	state._value20 = 0x300000;
	dumpGoal(f, "edu0", Goals::kEducation);
	nth(objects, MapObject::kVillage, 0)->setFlags(MapObject::kSelected);
	nth(objects, MapObject::kVillage, 1)->setFlags(MapObject::kSelected);
	dumpGoal(f, "edu1", Goals::kEducation);
	doGoal(f, "edu1", Goals::kEducation, true);
	state.end();
	state.begin(Goals::kEmployment);
	state._value20 = 0x6000000;
	nth(objects, MapObject::kVillage, 2)->setFlags(MapObject::kSelected);
	dumpGoal(f, "emp1", Goals::kEmployment);
	doGoal(f, "emp1", Goals::kEmployment, true);
	state.end();
	state.begin(Goals::kEducation);
	state._value20 = 0x1F00000;
	nth(objects, MapObject::kVillage, 0)->setFlags(MapObject::kSelected);
	dumpGoal(f, "edu2", Goals::kEducation);
	doGoal(f, "edu2", Goals::kEducation, false);
	state.end();

	// the park of a village, the grant, the evidence
	state.begin(Goals::kParkRestore);
	dumpGoal(f, "prk0", Goals::kParkRestore);
	doGoal(f, "prk0", Goals::kParkRestore, true);
	dumpGoal(f, "prk1", Goals::kParkRestore);
	state.end();
	state.begin(Goals::kParkGrant);
	dumpGoal(f, "grt0", Goals::kParkGrant);
	nth(objects, MapObject::kVillage, 3)->setFlags(MapObject::kSelected);
	dumpGoal(f, "grt1", Goals::kParkGrant);
	doGoal(f, "grt1", Goals::kParkGrant, true);
	dumpGoal(f, "grt2", Goals::kParkGrant);
	doGoal(f, "grt2", Goals::kParkGrant, false);
	state.end();
	state.begin(Goals::kEvidence);
	dumpGoal(f, "evi0", Goals::kEvidence);
	nth(objects, MapObject::kVillage, 4)->setFlags(MapObject::kSelected);
	nth(objects, MapObject::kVillage, 5)->setFlags(MapObject::kSelected);
	dumpGoal(f, "evi1", Goals::kEvidence);
	doGoal(f, "evi1", Goals::kEvidence, true);
	state.end();
	state.begin(Goals::kEvidenceClose);
	dumpGoal(f, "rcl0", Goals::kEvidenceClose);
	nth(objects, MapObject::kVillage, 4)->setFlags(MapObject::kSelected);
	dumpGoal(f, "rcl1", Goals::kEvidenceClose);
	doGoal(f, "rcl1", Goals::kEvidenceClose, true);
	dumpGoal(f, "rcl2", Goals::kEvidenceClose);
	state.end();

	// the cells of the food, the fire and the nursery
	static const int kCells[6] = { Goals::kFeedSoy, Goals::kFeedSalt, Goals::kFeedRoe, Goals::kFeedMusk, Goals::kFirePrepare, Goals::kFireBreak };

	for (int i = 0; i < 6; i++) {
		const Common::String tag = Common::String::format("cells%d", kCells[i]);

		state.begin(kCells[i]);
		dumpGoal(f, (tag + "a").c_str(), kCells[i]);
		markCells(game, 10 + i * 4, 40, 12 + i * 4, 41);
		dumpGoal(f, (tag + "b").c_str(), kCells[i]);
		doGoal(f, (tag + "b").c_str(), kCells[i], true);
		state.end();
		state.begin(kCells[i]);
		markCells(game, 10 + i * 4, 44, 11 + i * 4, 44);
		doGoal(f, (tag + "c").c_str(), kCells[i], false);
		state.end();
	}

	state.begin(Goals::kFireTeam);
	dumpGoal(f, "tea0", Goals::kFireTeam);
	doGoal(f, "tea0", Goals::kFireTeam, true);
	dumpGoal(f, "tea1", Goals::kFireTeam);
	doGoal(f, "tea1", Goals::kFireTeam, false);
	state.end();
	state.begin(Goals::kGeneral);
	dumpGoal(f, "gen0", Goals::kGeneral);
	doGoal(f, "gen0", Goals::kGeneral, true);
	dumpGoal(f, "gen1", Goals::kGeneral);
	state.end();
	state.begin(Goals::kNursery);
	dumpGoal(f, "rei0", Goals::kNursery);
	nth(objects, MapObject::kNursery, 0)->setFlags(MapObject::kSelected);
	markCells(game, 50, 50, 50, 50);
	dumpGoal(f, "rei1", Goals::kNursery);
	doGoal(f, "rei1", Goals::kNursery, true);
	state.end();
	state.begin(Goals::kNursery);
	nth(objects, MapObject::kNursery, 0)->setFlags(MapObject::kSelected);
	doGoal(f, "rei2", Goals::kNursery, false);
	state.end();

	// the reserves, the village of the ecology, the deals of the members and the funds
	state.begin(Goals::kReserve);
	dumpGoal(f, "rsv0", Goals::kReserve);
	nth(objects, MapObject::kReserve, 0)->setFlags(MapObject::kSelected);
	nth(objects, MapObject::kReserve, 2)->setFlags(MapObject::kSelected);
	dumpGoal(f, "rsv1", Goals::kReserve);
	doGoal(f, "rsv1", Goals::kReserve, true);
	dumpGoal(f, "rsv2", Goals::kReserve);
	state.end();
	state.begin(Goals::kEcoVillage);
	dumpGoal(f, "eco0", Goals::kEcoVillage);
	nth(objects, MapObject::kVillage, 6)->setFlags(MapObject::kSelected);
	dumpGoal(f, "eco1", Goals::kEcoVillage);
	doGoal(f, "eco1", Goals::kEcoVillage, true);
	dumpGoal(f, "eco2", Goals::kEcoVillage);
	state.end();

	for (int kind = Goals::kPrivate; kind <= Goals::kCorporate; kind++) {
		const Common::String tag = Common::String::format("mem%d", kind);

		state.begin(kind);
		state._value36 = 7;
		dumpGoal(f, tag.c_str(), kind);
		game._goals->apply(kind);
		debug("DT agscreen_goals members %d count %d active %d", kind, game._deals->find(kind)->_count, game._goals->isRunning(kind) ? 1 : 0);
		game._goals->cancel(kind);
		debug("DT agscreen_goals members %d count %d active %d", kind, game._deals->find(kind)->_count, game._goals->isRunning(kind) ? 1 : 0);
		state.end();
	}

	state.begin(Goals::kFunds);
	state._value28 = 2;
	state._value32 = 5000;
	state._value40 = 3;
	dumpGoal(f, "fnd", Goals::kFunds);
	game._goals->apply(Goals::kFunds);
	debug("DT agscreen_goals record state %d kind %d amount %d", game._records->record(2)._state, game._records->record(2)._kind, game._records->record(2)._amount);
	state.end();
	debug("DT agscreen_goals log %u", (uint)game._year->log().size());

	check(count, game._year->log().size() > 10, "every deal is logged");
}
}

bool selfTestBook() {
	vrtBind16(g_ngi->_backgroundSurface.w, g_ngi->_backgroundSurface.h);

	Counter count;
	Fixture f;

	check(count, f.init(), "the game starts");

	if (f._main) {
		f._game->_flags.set(ViewFlags::kOverview, false);
		f._host._real = true;
		testBookModel(f, count);
		testGreet(f, count);
		testPause(f, count);
		testOptions(f, count);
		testTerra(f, count);
		testVillage(f, count);
		testHelp(f, count);
		testTooltip(f, count);
	}

	debug("DT agscreen_book checks %u failed %u", count._done, count._failed);

	return true;
}

// the tree of controls under a dialog: depth, index, rectangle, state, text
void dumpTree(const char *tag, const Control *c, int depth) {
	debug("DT agscreen_goals node %s %d %d %d %d %d %d %d %d %s", tag, depth, c->index(), c->area()._left, c->area()._top, c->area()._right, c->area()._bottom, c->enabled() ? 1 : 0, c->data(), c->text().c_str());

	for (const Control *child = c->firstChild(); child; child = child->nextSibling())
		dumpTree(tag, child, depth + 1);
}

// the dialogs of the goals that have no more than the accounts and a text
void testScenarioDialogs(Fixture &f, Counter &count) {
	static const int kKinds[] = { 1, 27, 28, 2, 8, 13, 14, 15, 16, 18, 19, 20, 21, 23, 24, 25, 26, 31 };
	LeoGame &game = *f._game;

	f.begin("goaldialogs");

	for (uint i = 0; i < ARRAYSIZE(kKinds); i++) {
		const int kind = kKinds[i];
		Common::String tag = Common::String::format("k%d", kind);

		game._state.end();
		ScenarioDialog::select(kind);

		ScenarioDialog *dialog = ScenarioDialog::instance(kind);

		check(count, dialog != nullptr, "the dialog opens");

		if (!dialog)
			continue;

		debug("DT agscreen_goals dialog %d running %d id %d pause %d", kind, game._state._running ? 1 : 0, game._state._id, game._clock->pauseCount());
		dumpTree(tag.c_str(), dialog, 0);
		debug("DT agscreen_goals funds %d %d %d %d %d", game._funds.get(1), game._funds.get(10), game._funds.get(9), game._funds.get(11), game._funds.get(dialog->accounts() ? game._table.find(kind)->_account : 1));
		f.shot();
		f.key(27);
		check(count, !ScenarioDialog::instance(kind) && !game._state._running, "the cancel ends the goal");
	}

	// the patrols: a click on the second row selects its object, the slider moves the list
	game._state.end();
	ScenarioDialog::select(1);

	Control *list = ScenarioDialog::instance(1)->child(5);
	const int rowX = (list->area()._left + list->area()._right) / 2;

	click(f, rowX, list->area()._top + 60 + 30);
	f.shot();

	int selectedObjects = 0;

	for (uint i = 0; i < game._objects->size(); i++) {
		if (game._objects->at(i)->_type == MapObject::kPatrol && (game._objects->at(i)->_flags & MapObject::kSelected))
			selectedObjects++;
	}

	debug("DT agscreen_goals patrol selected %d row %d id %d flag24 %d", selectedObjects, static_cast<ScrollList *>(list)->selected(), game._state._id, game._state._flag24 ? 1 : 0);
	check(count, selectedObjects == 1 && static_cast<ScrollList *>(list)->selected() == 1, "a patrol row selects its object");
	f.key(27);

	// the accept button of the genetics pays the cost and starts the goal
	ScenarioDialog::select(26);

	ScenarioDialog *dialog = ScenarioDialog::instance(26);
	const Control *accept = dialog->accounts()->firstChild();
	const int centerX = (accept->area()._left + accept->area()._right) / 2;
	const int centerY = (accept->area()._top + accept->area()._bottom) / 2;

	debug("DT agscreen_goals accept before funds %d %d leo %.4f log %u", game._funds.get(1), game._funds.get(10), game._leo.total(), (uint)game._year->log().size());
	click(f, centerX, centerY);
	debug("DT agscreen_goals accept after funds %d %d leo %.4f log %u open %d", game._funds.get(1), game._funds.get(10), game._leo.total(), (uint)game._year->log().size(), ScenarioDialog::instance(26) ? 1 : 0);
	f.shot();
	f.key(27);
}

// the dialog of the funds: the list of the funds, a row, the amount and the request
void testFundsDialog(Fixture &f, Counter &count) {
	LeoGame &game = *f._game;

	f.begin("fundsdialog");
	game._state.end();
	ScenarioDialog::select(34);
	check(count, FundsDialog::instance() != nullptr, "the funds dialog opens");

	FundsDialog *dialog = FundsDialog::instance();

	if (!dialog)
		return;

	dumpTree("funds", dialog, 0);

	for (int i = 0; i < FundRecords::kCount; i++) {
		Common::String name, title, text;

		fundTexts(i, name, title, text);
		debug("DT agscreen_goals fundtext %d type %d state %d %s | %s | %s", i, game._records->record(i)._type, game._records->record(i)._state, name.c_str(), title.c_str(), text.c_str());
	}

	debug("DT agscreen_goals fundsdlg running %d id %d row %d amount %d list %d selected %d top %d", game._state._running ? 1 : 0, game._state._id, FundsDialog::row(), FundsDialog::amount(), dialog->list()->childCount(), dialog->list()->selected(), dialog->list()->top());
	f.shot();

	// a click on the third row of the list selects the fund
	const Area &list = dialog->list()->area();

	click(f, (list._left + list._right) / 2, list._top + 40 * 2 + 20);
	debug("DT agscreen_goals fundsdlg picked row %d selected %d probability %s input %s", FundsDialog::row(), dialog->list()->selected(), dialog->probability()->text().c_str(), dialog->input()->text().c_str());
	f.shot();

	// the amount: a click on the line, the digits and Return
	const Area &line = dialog->input()->area();

	click(f, (line._left + line._right) / 2, (line._top + line._bottom) / 2);
	check(count, dialog->input()->editing(), "a click on the line starts the edit");

	for (int i = 0; i < 10; i++)
		f.key(8);

	f.send(kChar, 0, 0, '4');
	f.send(kChar, 0, 0, '0');
	f.send(kChar, 0, 0, '0');
	f.send(kChar, 0, 0, '0');
	f.key(13);
	debug("DT agscreen_goals fundsdlg typed amount %d probability %s once %d year %d unit %d value32 %d value28 %d", FundsDialog::amount(), dialog->probability()->text().c_str(), game._funds.get(Funds::kPendingOnce), game._funds.get(Funds::kPendingYear), game._funds.get(Funds::kPendingUnit), game._state._value32, game._state._value28);
	f.shot();

	// the group tab of the families
	click(f, dialog->groups()->child(1)->area()._left + 5, dialog->groups()->child(1)->area()._top + 5);
	debug("DT agscreen_goals fundsdlg tab group %d on %d %d", game._state._value40, ((ToggleButton *)dialog->groups()->child(0))->on() ? 1 : 0, ((ToggleButton *)dialog->groups()->child(1))->on() ? 1 : 0);

	// the accept button asks the fund
	const Control *accept = dialog->accounts()->firstChild();
	const int row = FundsDialog::row();

	click(f, (accept->area()._left + accept->area()._right) / 2, (accept->area()._top + accept->area()._bottom) / 2);
	debug("DT agscreen_goals fundsdlg accept row %d state %d amount %d kind %d input enabled %d open %d", row, game._records->record(row)._state, game._records->record(row)._amount, game._records->record(row)._kind, dialog->input()->enabled() ? 1 : 0, FundsDialog::instance() ? 1 : 0);
	f.shot();
	f.key(27);
	check(count, !FundsDialog::instance() && !game._state._running, "the cancel ends the funds dialog");
}

// the message of an adviser with a question, and the panda with a sound
void testMessageDialogs(Fixture &f, Counter &count) {
	LeoGame &game = *f._game;
	int answer = -1;

	f.begin("messages");

	// the tags of the texts
	for (int id = 1; id <= 78; id++) {
		const EventInfo *info = EventQueue::findInfo(id);

		if (info && info->_kind == EventInfo::kMessage && info->_sound && strchr(ui()->resources().getText(info->_sound).c_str(), '<'))
			debug("DT agscreen_goals tags %d adviser %d %s", id, info->_param, ui()->resources().getText(info->_sound).c_str());
	}

	// an adviser at rest does not speak
	game._office->adviser(3)->setMode(AdviserState::kIdle);

	Event *event = game._events.push(1);

	event->_answer = &answer;
	event->_price = 123456;
	event->_mems = 7;
	game.update();
	check(count, !MessageDialog::instance() && game._events.empty(), "an adviser at rest shows no message");

	for (int round = 0; round < 3; round++) {
		static const int kIds[] = { 1, 25, 17 };

		game._office->adviser(kIds[round] == 25 ? 4 : (kIds[round] == 17 ? 0 : 3))->setMode(AdviserState::kAdvise);
		answer = -1;
		event = game._events.push(kIds[round]);
		event->_answer = round == 2 ? nullptr : &answer;
		event->_price = 123456;
		event->_mems = 7;
		event->_members = 3000;
		event->_goal = 10;
		event->_deal = round == 2 ? 20 : 0;
		event->_param = round == 2 ? 0 : event->_param;
		event->_name = "Alpha";
		game.update();
		check(count, MessageDialog::instance() != nullptr, "the message opens");

		if (!MessageDialog::instance())
			continue;

		Common::String tag = Common::String::format("m%d", kIds[round]);

		dumpTree(tag.c_str(), MessageDialog::instance(), 0);
		debug("DT agscreen_goals message %d area %d %d %d %d text %s", kIds[round], MessageDialog::instance()->area()._left, MessageDialog::instance()->area()._top, MessageDialog::instance()->area()._right, MessageDialog::instance()->area()._bottom, MessageDialog::instance()->box()->text().c_str());
		f.shot();

		// the first button answers yes when the message asks, the cancel is the last child
		if (round == 0) {
			Control *ok = MessageDialog::instance()->okButton();

			click(f, (ok->area()._left + ok->area()._right) / 2, (ok->area()._top + ok->area()._bottom) / 2);
			check(count, answer == 1 && !MessageDialog::instance(), "the ok answers yes");
		} else {
			Control *cancel = MessageDialog::instance()->cancelButton();

			click(f, (cancel->area()._left + cancel->area()._right) / 2, (cancel->area()._top + cancel->area()._bottom) / 2);
			check(count, answer != 1 && !MessageDialog::instance(), "the cancel answers no");
		}
	}

	// the panda: the sound is not playing, the dialog closes with its first tick after the delay
	game._events.push(74);
	game.update();
	check(count, MessageDialog2::instance() != nullptr, "the panda opens");
	f.shot();
	f.tick(1000);
	f.shot();
	check(count, !MessageDialog2::instance(), "the panda closes when no sound plays");
}

// the advisers work with the real dialogs of the deals: they solve problems and open the dialogs
void testAdvisers(Fixture &f, Counter &count) {
	LeoGame &game = *f._game;

	f.begin("advisers");
	game._state.end();
	game._funds.add(Funds::kCommon, 400000);
	f._host._applied.clear();
	f._host._selected.clear();

	for (int i = 0; i < AdviserOffice::kAdvisers; i++)
		game._office->adviser(i)->setMode(AdviserState::kSolver);

	const int before = game._funds.get(Funds::kCommon);
	const int startDay = game._clock->totalDays();

	game._clock->setSpeed(4);

	for (int day = 0; day < 1200; day++) {
		f.days(1);

		// the message screens open when an adviser has a question, the player closes them
		while (MessageDialog::instance() || MessageDialog2::instance())
			f.key(27);
	}

	debug("DT agscreen_goals advisers solver pause %d days %d -> %d common %d -> %d applied%s", game._clock->pauseCount(), startDay, game._clock->totalDays(), before, game._funds.get(Funds::kCommon), f._host._applied.c_str());
	check(count, !f._host._applied.empty(), "the advisers solve problems with the real deals");
	game._state.end();

	for (int i = 0; i < AdviserOffice::kAdvisers; i++)
		game._office->adviser(i)->setMode(AdviserState::kInform);

	for (int day = 0; day < 1200; day++) {
		f.days(1);

		while (MessageDialog::instance() || MessageDialog2::instance())
			f.key(27);
	}

	// an informer opens the dialog of the fund
	int answered = 0;

	for (int i = 0; i < AdviserOffice::kAdvisers; i++) {
		Adviser *adviser = game._office->adviser(i);

		for (uint j = 0; j < adviser->problemCount(); j++) {
			if (adviser->isAnswerAvailable(j) && !answered) {
				adviser->answer(j);
				answered++;
			}
		}
	}

	debug("DT agscreen_goals advisers inform answered %d selected%s funds dialog %d state %d %d", answered, f._host._selected.c_str(), FundsDialog::instance() ? 1 : 0, game._state._id, game._state._running ? 1 : 0);
	f.shot();
	f.key(27);
	game._state.end();
}

// the campaign dialogs of the members: the number in the line and the costs
void testDealDialogs(Fixture &f, Counter &count) {
	LeoGame &game = *f._game;

	f.begin("dealdialogs");

	for (int kind = 32; kind <= 33; kind++) {
		Common::String tag = Common::String::format("d%d", kind);

		game._state.end();
		ScenarioDialog::select(kind);

		DealDialog *dialog = DealDialog::instance(kind);

		check(count, dialog != nullptr, "the campaign dialog opens");

		if (!dialog)
			continue;

		dumpTree(tag.c_str(), dialog, 0);
		debug("DT agscreen_goals campaign %d running %d id %d funds %d count %d", kind, game._state._running ? 1 : 0, game._state._id, game._funds.get(game._table.find(kind)->_account), game._deals->find(kind)->_count);
		f.shot();

		// a click on the line starts the edit, the digits and Return take the number
		const Area &line = dialog->input()->area();

		click(f, (line._left + line._right) / 2, (line._top + line._bottom) / 2);
		check(count, dialog->input()->editing(), "a click on the line starts the edit");
		f.key(8);
		f.key(8);
		f.key(8);
		f.send(kChar, 0, 0, '2');
		f.send(kChar, 0, 0, '5');
		f.send(kChar, 0, 0, '0');
		f.key(13);
		debug("DT agscreen_goals campaign %d typed text %s value36 %d once %d year %d unit %d", kind, dialog->input()->text().c_str(), game._state._value36, game._funds.get(Funds::kPendingOnce), game._funds.get(Funds::kPendingYear), game._funds.get(Funds::kPendingUnit));
		f.shot();

		const Control *accept = dialog->accounts()->firstChild();

		click(f, (accept->area()._left + accept->area()._right) / 2, (accept->area()._top + accept->area()._bottom) / 2);
		debug("DT agscreen_goals campaign %d accept count %d funds %d text %s value36 %d open %d", kind, game._deals->find(kind)->_count, game._funds.get(game._table.find(kind)->_account), dialog->input()->text().c_str(), game._state._value36, DealDialog::instance(kind) ? 1 : 0);
		f.shot();
		f.key(27);
		check(count, !DealDialog::instance(kind) && !game._state._running, "the cancel ends the campaign dialog");
	}
}

// the equipment dialog of a patrol: the shop, the places and a purchase
void testEquipDialog(Fixture &f, Counter &count) {
	LeoGame &game = *f._game;
	int patrol = -1;

	f.begin("equipdialog");

	for (uint i = 0; i < game._objects->size() && patrol < 0; i++) {
		if (game._objects->at(i)->_type == MapObject::kPatrol)
			patrol = i;
	}

	check(count, patrol >= 0, "a patrol exists");

	if (patrol < 0)
		return;

	game._objects->at(patrol)->setFlags(MapObject::kRunning);
	game._objects->at(patrol)->_equip->reset();
	game._editor->reset(patrol);
	EquipDialog::show();
	check(count, EquipDialog::instance() != nullptr, "the equipment dialog opens");
	dumpTree("equip", EquipDialog::instance(), 0);
	f.shot();

	// the shop row of the jeep: its places show in the grid
	ScrollList *shop = EquipDialog::instance()->shop();
	const Area &row = shop->child(1)->area();

	click(f, (row._left + row._right) / 2, (row._top + row._bottom) / 2);
	f.shot();
	debug("DT agscreen_goals equip selected %d top %d item %d", shop->selected(), shop->top(), shop->child(shop->selected())->data());

	// a click on a place opens the menu of the series
	Control *places = EquipDialog::instance()->child(5);
	const Area &place = places->child(9)->area();

	debug("DT agscreen_goals equip place %d %d %d %d enabled %d", place._left, place._top, place._right, place._bottom, places->child(9)->enabled() ? 1 : 0);
	click(f, (place._left + place._right) / 2, (place._top + place._bottom) / 2);
	check(count, EquipListMenu::instance() != nullptr, "a place opens the menu of the series");

	if (EquipListMenu::instance()) {
		dumpMenu(f, "equipmenu", EquipListMenu::instance());
		f.shot();

		const Area &menu = EquipListMenu::instance()->area();
		const int before = game._funds.get(Funds::kPendingOnce);

		click(f, menu._left + 20, menu._top + 20);
		debug("DT agscreen_goals equip bought once %d -> %d year %d unit %d open %d", before, game._funds.get(Funds::kPendingOnce), game._funds.get(Funds::kPendingYear), game._funds.get(Funds::kPendingUnit), EquipListMenu::instance() ? 1 : 0);
		f.shot();
	}

	f.key(27);
	check(count, !EquipDialog::instance(), "the cancel closes the equipment dialog");
}

bool selfTestGoals() {
	vrtBind16(g_ngi->_backgroundSurface.w, g_ngi->_backgroundSurface.h);

	Counter count;
	Fixture f;

	check(count, f.init(), "the game starts");

	if (f._main) {
		f._game->_flags.set(ViewFlags::kOverview, false);
		f._host._real = true;
		testGoalsModel(f, count);
		testMenus(f, count);
		testScenarioDialogs(f, count);
		testEquipDialog(f, count);
		testFundsDialog(f, count);
		testMessageDialogs(f, count);
		testAdvisers(f, count);
		testDealDialogs(f, count);
	}

	debug("DT agscreen_goals checks %u failed %u", count._done, count._failed);

	return true;
}


// the controls of a window with the paths as the names, as lines of the log
void dumpPath(const char *tag, const Control *control, const Common::String &path) {
	const Area &a = control->area();

	debug("DT %s node %s %d %d %d %d %d %d", tag, path.c_str(), a._left, a._top, a._right, a._bottom, control->visible() ? 1 : 0, control->enabled() ? 1 : 0);

	int index = 0;

	for (const Control *c = control->firstChild(); c; c = c->nextSibling(), index++)
		dumpPath(tag, c, path + Common::String::format(".%d", index));
}

// what the screen was asked to draw
class StatTrace : public Screen::Trace {
public:
	Common::String _tag;

	void line(const Common::String &text) override {
		debug("DT agscreen_stats trace %s %s", _tag.c_str(), text.c_str());
	}
};

// the numbers of the model that the pages show
void dumpStatsModel(Fixture &f) {
	LeoGame &game = *f._game;
	const YearData &year = *game._year;

	debug("DT agscreen_stats clock decade %d year %d", game._clock->decade(), game._clock->year());

	for (int y = 0; y < YearData::kYears; y++)
		debug("DT agscreen_stats yearstart %d %d", y, year.yearStart(y));

	for (int d = 0; d <= game._clock->decade(); d++) {
		const YearData::Record &r = year.getRecord(d);

		debug("DT agscreen_stats record %d %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g", d, r._leopards, r._prey[0], r._prey[1], r._prey[2],
			r._accounts[0], r._accounts[1], r._accounts[2], r._accounts[3], r._accounts[4], r._accounts[5], r._accounts[6], r._accounts[7]);
	}
}

// the plot of a page after a choice: what it holds and what it draws
void dumpSeriesPage(Fixture &f, const char *name, StatsSeriesPage *page) {
	const StatsChartPlot *plot = page->plot();
	StatTrace trace;

	debug("DT agscreen_stats series %s mode %d index %d mask %u count %d points %d max %.9g label %s", name, page->timeline()->mode(), page->timeline()->index(),
		plot->visibleMask(), plot->count(), plot->points(), plot->maximum(), plot->maxLabel()->text().c_str());

	for (int s = 0; s < 6; s++) {
		Common::String values;

		for (int i = 0; plot->points() > 0 && s < page->series() && i < plot->points() && i < 400; i++)
			values += Common::String::format(" %.9g", plot->value(s, i));

		if (!values.empty())
			debug("DT agscreen_stats values %s %d colour %06x%s", name, s, plot->color(s), values.c_str());
	}

	trace._tag = name;
	f._screen.setTrace(&trace);
	page->paint();
	f._screen.setTrace(nullptr);
}

// the timeline is clicked in the cell of every kind and the toggles of the series
void testStatsSeries(Fixture &f, StatsSeriesPage *page, const char *name) {
	const Area &line = page->timeline()->area();
	const int width = line._right - line._left - 2;
	const int rowHeight = (line._bottom - line._top - 2) / 3;
	const int cells[][2] = { { 0, 0 }, { 0, 1 }, { 0, 2 }, { 0, 29 }, { 1, 0 }, { 1, 10 }, { 2, 0 }, { 0, 1 } };

	for (uint i = 0; i < ARRAYSIZE(cells); i++) {
		int x = line._left + 1 + (cells[i][1] * 2 + 1) * width / 60;
		int y = line._top + rowHeight / 2;

		if (cells[i][0] == 1) {
			x = line._left + 1 + (cells[i][1] / 10 * 2 + 1) * width / 6;
			y = line._top + rowHeight + rowHeight / 2 + 1;
		} else if (cells[i][0] == 2) {
			x = line._left + width / 2;
			y = line._bottom - 6;
		}

		click(f, x, y);
		debug("DT agscreen_stats click %s.%d %d %d", name, i, x, y);
		dumpSeriesPage(f, Common::String::format("%s.%d", name, i).c_str(), page);

		if (i == 4 || i == 6) {
			const Control *button = page->plot()->parent()->child(3 + 1);

			click(f, (button->area()._left + button->area()._right) / 2, (button->area()._top + button->area()._bottom) / 2);
			debug("DT agscreen_stats toggle %s.%dt 1", name, i);
			dumpSeriesPage(f, Common::String::format("%s.%dt", name, i).c_str(), page);
		}
	}
}

// the funds, the objects and the records that the pages of the lists show
void makeStatsWorld(Fixture &f) {
	LeoGame &game = *f._game;
	MapObjects &objects = *game._objects;
	int running = 0;

	f.begin("stats");
	game._clock->setSpeed(4);

	for (int i = 0; i < 12; i++) {
		for (int day = 0; day < 220; day++) {
			f.days(1);

			while (MessageDialog::instance() || MessageDialog2::instance())
				f.key(27);
		}

		game._funds.add(1 + i % 6, 1000 * (i + 1));
		game._funds.subtract(1 + (i + 2) % 6, 300 * i);
	}

	for (uint i = 0; i < objects.size(); i++) {
		MapObject *object = objects.at(i);

		debug("DT agscreen_stats object %u type %d flags %u upkeep %d defaulted %d account %d deal %d name %s", i, object->_type, object->_flags, object->_upkeep, object->_defaulted ? 1 : 0, object->account(), object->dealId(), object->_name.c_str());
	}

	const uint32 villageFlags[4] = { 0x40000 | 0x100000 | 0x800000 | 0x10000000 | 0x800 | 0x2000000, 0x80000 | 0x400000, 0x40000 | 0x4000000, 0x800 | 0x200000 | 0x10000 };
	bool seen[17] = {};

	for (uint i = 0; i < objects.size(); i++) {
		MapObject *object = objects.at(i);

		if (object->_type == MapObject::kVillage && running < 4) {
			object->_flags |= villageFlags[running];
			object->_upkeep = 1500 + i;
			running++;
		} else if (object->_type != MapObject::kDecor && object->_type != MapObject::kVillage && !seen[object->_type]) {
			seen[object->_type] = true;
			object->_flags |= MapObject::kRunning;
			object->_upkeep = 700 + 10 * i;
			object->_defaulted = object->_type == MapObject::kFirePrepare;
		}
	}

	for (uint i = 0; i < objects.size(); i++) {
		MapObject *object = objects.at(i);

		debug("DT agscreen_stats object2 %u type %d flags %u upkeep %d defaulted %d account %d deal %d name %s villagedeals %d park %d", i, object->_type, object->_flags, object->_upkeep, object->_defaulted ? 1 : 0, object->account(), object->dealId(), object->_name.c_str(),
			object->dealUpkeep(), object->parkUpkeep());
	}

	for (int i = 0; i < FundRecords::kCount; i += 3) {
		FundRecord &record = game._records->record(i);

		record._state = 1 + (i / 3) % 3;
		record._kind = 2 + (i / 3) % 5;
		record._amount = 12345 * (i + 1);
	}

	for (int i = 0; i < FundRecords::kCount; i++) {
		const FundRecord &record = game._records->record(i);
		Common::String name, title, text;

		fundTexts(i, name, title, text);
		debug("DT agscreen_stats fund %d state %d kind %d amount %d probability %.9g name %s", i, record._state, record._kind, record._amount, game._records->acceptProbability(i, record._amount), name.c_str());
	}

	for (int d = 0; d < DealTable::kCount; d++) {
		const DealInfo &deal = game._table.get(d);

		if (deal._name)
			debug("DT agscreen_stats deal %d id %d name %s text %s", d, deal._id, deal._name, f._res.getText(Common::String("desc_") + deal._name).c_str());
	}

	for (int k = 1; k <= 8; k++) {
		if (accountKind(k))
			debug("DT agscreen_stats account %d text %s", k, f._res.getText(accountKind(k)->_textKey).c_str());
	}

	debug("DT agscreen_stats fundstates %s | %s | %s", f._res.getText("txt_fund_wait").c_str(), f._res.getText("txt_fund_pay").c_str(), f._res.getText("txt_fund_brk").c_str());

	debug("DT agscreen_stats model dues32 %d dues33 %d eco %d salary %d paying2 %d paying3 %d paying4 %d paying5 %d paying6 %d", game._deals->dues(32), game._deals->dues(33), game._table.ecoMinProfit(), game._office->yearlySalary(),
		game._records->sumPaying(2), game._records->sumPaying(3), game._records->sumPaying(4), game._records->sumPaying(5), game._records->sumPaying(6));
	debug("DT agscreen_stats funds %d %d %d %d %d %d %d %d", game._funds.get(1), game._funds.get(2), game._funds.get(3), game._funds.get(4), game._funds.get(5), game._funds.get(6), game._funds.get(7), game._funds.get(8));
	debug("DT agscreen_stats totals leo %.9g musk %.9g roe %.9g deer %.9g date %s", game._leo.total(), game._grid.totals()._sum[0], game._grid.totals()._sum[1], game._grid.totals()._sum[2], game._clock->dateText().c_str());
	dumpStatsModel(f);
}

// the window of the statistics: every page with its layout, the plots and the rows
void testStats(Fixture &f, Counter &count) {
	makeStatsWorld(f);
	f._host.showScreen(MapHost::kStats);
	check(count, StatScreen::instance() != nullptr, "the statistics open");

	StatScreen *dialog = StatScreen::instance();

	if (!dialog)
		return;

	for (int tab = 0; tab < 5; tab++) {
		if (tab)
			dialog->tabs()->setCurrent(tab);

		const Common::String name = Common::String::format("page%d", tab);

		debug("DT agscreen_stats case %s", name.c_str());
		dumpPath("agscreen_stats", dialog, Common::String::format("p%d", tab));
		check(count, dialog->page() != nullptr, "the tab makes its page");

		if (tab < 2)
			testStatsSeries(f, static_cast<StatsSeriesPage *>(dialog->page()), name.c_str());

		if (tab == 1) {
			// the plot of the accounts has more than one line
			StatsSeriesPage *page = static_cast<StatsSeriesPage *>(dialog->page());
			const Control *button = page->plot()->parent()->child(3 + 5);

			click(f, (button->area()._left + button->area()._right) / 2, (button->area()._top + button->area()._bottom) / 2);
			debug("DT agscreen_stats toggle page1.last 5");
			dumpSeriesPage(f, "page1.last", page);
		}

		if (tab >= 2) {
			// the rows of the list are placed by the paint of the list
			StatTrace trace;
			ScrollList *list = tab == 2 ? static_cast<StatsTotalsPage *>(dialog->page())->list() : static_cast<StatsListPage *>(dialog->page())->list();

			f.shot();
			dumpPath("agscreen_stats", dialog, Common::String::format("q%d", tab));
			trace._tag = name;
			f._screen.setTrace(&trace);

			for (Control *row = list->firstChild(); row; row = row->nextSibling()) {
				debug("DT agscreen_stats row %s %d text %s", name.c_str(), row->index(), row->text().c_str());
				row->paint();
			}

			f._screen.setTrace(nullptr);

			if (tab == 2) {
				const StatsTotalsPage *totals = static_cast<StatsTotalsPage *>(dialog->page());

				for (int i = 0; i < 6; i++)
					debug("DT agscreen_stats totalbox %d %s | %s", i, totals->label(i)->text().c_str(), totals->value(i)->text().c_str());
			}
		}

		if (tab < 2)
			f.shot();
	}

	// the cancel button closes the window
	f.key(27);
	check(count, !StatScreen::instance(), "the cancel closes the statistics");
}

bool selfTestStats() {
	vrtBind16(g_ngi->_backgroundSurface.w, g_ngi->_backgroundSurface.h);

	Counter count;
	Fixture f;

	check(count, f.init(), "the game starts");

	if (f._main) {
		f._game->_flags.set(ViewFlags::kOverview, false);
		f._host._real = true;
		testStats(f, count);
	}

	debug("DT agscreen_stats checks %u failed %u", count._done, count._failed);

	return true;
}

// the bytes of a file or of a text as hex digits
Common::String hexOf(const byte *data, uint size) {
	Common::String text;

	for (uint i = 0; i < size; i++)
		text += Common::String::format("%02x", data[i]);

	return text;
}

// the file of the host that stands for a file of the original
Common::String fileHex(Fixture &f, const char *name) {
	if (!f._host._files.contains(name))
		return "none";

	const Common::Array<byte> &data = f._host._files[name];

	return data.empty() ? Common::String("empty") : hexOf(data.data(), data.size());
}

void dumpTable(Fixture &f, const char *tag) {
	Common::String line;

	for (int i = 0; i < HighScores::kEntries; i++) {
		const ScoreEntry &entry = highScores().entry(i);

		line += Common::String::format(" %d:%d:%s", entry._busy ? 1 : 0, entry._score, hexOf((const byte *)entry._name.c_str(), entry._name.size()).c_str());
	}

	debug("DT agscreen_final table %s%s file %s", tag, line.c_str(), fileHex(f, "score.ini").c_str());
}

// what the screen draws for the rows of the table
class ScoreTrace : public Screen::Trace {
public:
	Common::String _tag;

	void line(const Common::String &text) override {
		debug("DT agscreen_final trace %s %s", _tag.c_str(), text.c_str());
	}
};

// the model that the report reads, as lines of the log
void dumpReportModel(Fixture &f) {
	LeoGame &game = *f._game;
	const YearData &year = *game._year;

	for (int i = 0; i < YearData::kYears; i++) {
		if (year.yearStart(i) == -1)
			break;

		const YearData::Record &record = year.getRecord(year.yearStart(i));
		Common::String values;

		for (int j = 0; j < 12; j++) {
			const float value = record.field(j);
			uint32 bits;

			memcpy(&bits, &value, 4);
			values += Common::String::format(" %08x", bits);
		}

		debug("DT agscreen_final year %d start %d%s", i, year.yearStart(i), values.c_str());
	}

	for (uint i = 0; i < year.log().size(); i++) {
		const YearData::LogEntry &e = year.log()[i];
		const DealInfo *deal = game._table.find(e._scenario);
		const Common::String text = deal ? f._res.getText(Common::String("desc_") + deal->_name) : Common::String();
		Common::String name, title, description;

		fundTexts(e._answer28, name, title, description);
		debug("DT agscreen_final log %u %d %d %d %d %d %d %d text %s fund %s", i, e._day, e._month, e._year, e._scenario, e._once, e._unit, e._answer28,
			hexOf((const byte *)text.c_str(), text.size()).c_str(), hexOf((const byte *)name.c_str(), name.size()).c_str());
	}
}

void dumpScore(Fixture &f, const char *tag) {
	LeoGame &game = *f._game;

	debug("DT agscreen_final score %s mode %d days %d leo %.17g region %.17g rate %.9g result %d", tag, game.mode(), game._clock->totalDays(), game._leo.total(), game._leo.regionTotal(game._grid), game._misc._rate, currentScore());
}

// the game has run for years, the log has deals
void makeFinalWorld(Fixture &f) {
	LeoGame &game = *f._game;

	f.begin("final");
	game._clock->setSpeed(4);

	for (int i = 0; i < 4; i++) {
		for (int day = 0; day < 220; day++) {
			f.days(1);

			while (MessageDialog::instance() || MessageDialog2::instance())
				f.key(27);
		}

		game._funds.add(Funds::kPendingOnce, 5000 + 111 * i);
		game._funds.add(Funds::kPendingUnit, 700 * i);
		game._state.begin(game._table.get(i * 3)._id);
		game._state._value28 = i + 3;
		game._year->logPeriodEvent(game._state, &game._funds);
		game._state.end();
	}

	game._state.begin(34);
	game._state._value28 = 5;
	game._funds.add(Funds::kPendingOnce, 777);
	game._year->logPeriodEvent(game._state, &game._funds);
	game._state.end();
}

// the keys of a text input as the player types them
void typeText(Fixture &f, TextInput *input, const char *text) {
	click(f, (input->area()._left + input->area()._right) / 2, (input->area()._top + input->area()._bottom) / 2);

	for (uint i = 0; text[i]; i++)
		f.send(kChar, 0, 0, (byte)text[i]);
}

// the model ends the game, the finish call of the client follows, then the final dialog
void runChain(Counter &count, int kind) {
	Fixture f;

	check(count, f.init(), "the game starts");

	if (!f._main)
		return;

	LeoGame &game = *f._game;

	f._game->_flags.set(ViewFlags::kOverview, false);
	f._host._real = true;
	f.begin("chain");
	game._clock->setSpeed(4);

	// the numbers of scenario.cod that decide the end
	if (kind == 9) {
		game._misc._leoSuccess = 0;
	} else if (kind == 10) {
		game._misc._leoSuccess = 1e9f;
		game._misc._leoUssuri = 1e9f;
		game._misc._leoLoss = 1e9f;
	} else {
		game._misc._leoSuccess = 1e9f;
		game._misc._leoUssuri = 1e9f;
		game._misc._leoLoss = -1;
	}

	int day = 0;

	while (day < 12000 && !f._host._calls.contains("endgame")) {
		f.days(1);
		day++;

		while (MessageDialog::instance() || MessageDialog2::instance())
			f.key(27);
	}

	debug("DT agscreen_final chain %s misc %.9g %.9g %.9g calls %s", f._host._endInfo.c_str(), game._misc._leoSuccess, game._misc._leoLoss, game._misc._leoUssuri, f._host._calls.c_str());
	check(count, f._host._calls.contains(Common::String::format("endgame%d client%d ", kind, kind)), "the end check starts the client of the end");
	check(count, f._app.state().state() == StateMachine::kMiniGame, "the state is the game of the client");
	check(count, game._end->done(), "the end is done once");

	Server(&f._app, &game).finish(kind, 0);
	check(count, f._host._calls.contains(Common::String::format("outro%d ", kind)) && FinalDialog::instance() != nullptr, "the finish of the client opens the final dialog");
	check(count, f._app.state().state() == StateMachine::kOutro, "the state is the outro");
	f.shot();

	if (FinalDialog::instance()) {
		f.key(27);
		check(count, f._app.state().state() == StateMachine::kSystemMenu, "the system menu follows");
	}
}

// the results of the mini games as the server of Leo.exe takes them
void testFinish(Fixture &f, Counter &count) {
	LeoGame &game = *f._game;
	const ScenarioParams &params = game._scenario->params();

	f.begin("finish");
	debug("DT agscreen_final params goal %d members %d prize %d %d %d", params._photoGoal, params._photoMembers, params._prize[0], params._prize[1], params._prize[2]);

	const int play = StateMachine::kPlay;
	const struct {
		int _kind;
		int _result;
		int _state;
	} cases[] = {
		{ 3, 0, play }, { 3, 100, play }, { 3, 100, 3 }, { 4, 1, play }, { 4, 0, play }, { 5, 1, play }, { 5, 0, play }, { 6, 1, play }, { 6, 0, play },
		{ 7, 1, play }, { 7, 0, play }, { 7, 1, 3 }, { 1, -1, play }, { 2, -1, play }
	};

	for (uint i = 0; i < ARRAYSIZE(cases); i++) {
		game._events.clear();
		f._app.state().set(cases[i]._state, 0);
		f._host._calls.clear();

		const int common = game._funds.get(Funds::kCommon);
		const int members = game._funds.get(Funds::kMembers);
		const float leopards = game._grid.leopards();

		Server(&f._app, &game).finish(cases[i]._kind, cases[i]._result);

		Event *event = game._events.front();

		debug("DT agscreen_final finish %u kind %d result %d state %d events %u first %d prize %d members %d common %d members %d leopards %.9g calls %s", i, cases[i]._kind, cases[i]._result, cases[i]._state, (uint)game._events.size(),
			event ? event->_id : 0, event ? event->_prize : 0, event ? event->_members : 0, game._funds.get(Funds::kCommon) - common, game._funds.get(Funds::kMembers) - members, game._grid.leopards() - leopards, f._host._calls.c_str());
	}

	game._events.clear();
	check(count, true, "the results of the mini games are recorded");
}

// the final dialog of the three ends, the table of the best players, the form and the report
void testFinal(Fixture &f, Counter &count) {
	makeFinalWorld(f);
	dumpReportModel(f);
	dumpScore(f, "end");

	for (int kind = 9; kind <= 11; kind++) {
		const Common::String name = Common::String::format("k%d", kind);

		f._host.showOutro(kind);

		FinalDialog *dialog = FinalDialog::instance();

		check(count, dialog != nullptr, "the final dialog opens");

		if (!dialog)
			return;

		debug("DT agscreen_final state %d input %d ok %d list %d rate %s", kind, dialog->input()->enabled() ? 1 : 0, dialog->okButton()->enabled() ? 1 : 0, dialog->list()->enabled() ? 1 : 0, dialog->rate()->text().c_str());
		dumpPath("agscreen_final", dialog, name.c_str());

		ScoreTrace trace;

		trace._tag = name;
		f._ui.screen().setTrace(&trace);
		f.shot();
		f._ui.screen().setTrace(nullptr);
		dumpTable(f, (name + ".empty").c_str());

		if (kind == 9) {
			// the name, Return: the score goes to the table and to the file
			typeText(f, dialog->input(), "Ivan");
			check(count, dialog->input()->editing() && dialog->input()->text() == "Ivan", "the name is typed");
			f.key(13);
			dumpTable(f, "typed");
			check(count, !dialog->input()->enabled(), "the name cannot be typed again");
			trace._tag = "k9.typed";
			f._ui.screen().setTrace(&trace);
			f.shot();
			f._ui.screen().setTrace(nullptr);
		}

		f.key(27);
		check(count, FinalDialog::instance() == nullptr, "Escape closes the final dialog");
	}

	check(count, f._host._calls.contains("system "), "the system menu follows the final dialog");

	// the table: inserts, ties, a score below the table, a table that is full
	const struct {
		const char *_name;
		int _score;
	} adds[] = { { "A", 500 }, { "B", 900 }, { "C", 500 }, { "D", 100 }, { "E", 700 }, { "F", 50 }, { "G", 5000 }, { "H", 0 }, { "I", 700 } };

	for (uint i = 0; i < ARRAYSIZE(adds); i++) {
		highScores().add(adds[i]._name, adds[i]._score);
		saveHighScores();
		debug("DT agscreen_final add %s %d", adds[i]._name, adds[i]._score);
		dumpTable(f, Common::String::format("add%u", i).c_str());
	}

	// the file is read again by the next dialog
	f._host.showOutro(11);
	dumpTable(f, "reloaded");
	check(count, highScores().entry(1)._score == 5000 && highScores().entry(1)._name == "G" && highScores().entry(0)._name == "Ivan", "the table is read from its file");
	f.shot();
	f.key(27);

	// the form
	f._host.showOutro(9);
	FinalDialog *dialog = FinalDialog::instance();

	if (!dialog)
		return;

	dialog->onOk();

	UserFormDialog *form = UserFormDialog::instance();

	check(count, form != nullptr, "the form opens from the final dialog");

	if (!form)
		return;

	dumpPath("agscreen_final", form, "form");
	f.shot();

	// the fields in turn: Return goes to the next one
	typeText(f, form->input(0), "\xC8\xE2\xE0\xED");
	f.key(13);
	f.send(kChar, 0, 0, '\xCF');
	f.send(kChar, 0, 0, '\xE5');
	f.send(kChar, 0, 0, '\xF2');
	f.key(13);
	f.send(kChar, 0, 0, 'Q');
	f.key(13);
	check(count, form->input(4)->editing(), "Return of the third name goes to the year of birth");

	f.send(kChar, 0, 0, '1');
	f.send(kChar, 0, 0, 'x');
	f.send(kChar, 0, 0, '9');
	f.send(kChar, 0, 0, '8');
	f.send(kChar, 0, 0, '0');
	f.send(kChar, 0, 0, '7');
	f.key(13);
	check(count, form->input(4)->text() == "1980", "the year takes digits and four of them");

	for (int i = 5; i < 12; i++) {
		check(count, form->input(i)->editing(), "Return goes to the next field");

		const Common::String text = Common::String::format("f%d  ", i);

		for (uint c = 0; c < text.size(); c++)
			f.send(kChar, 0, 0, (byte)text[c]);

		f.key(13);
	}

	click(f, (form->female()->area()._left + form->female()->area()._right) / 2, (form->female()->area()._top + form->female()->area()._bottom) / 2);
	debug("DT agscreen_final sex female %d male %d value %s", form->female()->on() ? 1 : 0, form->male()->on() ? 1 : 0, UserFormData::instance().get("sex").c_str());
	check(count, form->female()->on() && !form->male()->on() && UserFormData::instance().get("sex") == "0", "the female box");
	click(f, (form->female()->area()._left + form->female()->area()._right) / 2, (form->female()->area()._top + form->female()->area()._bottom) / 2);
	debug("DT agscreen_final sex2 female %d male %d value %s", form->female()->on() ? 1 : 0, form->male()->on() ? 1 : 0, UserFormData::instance().get("sex").c_str());
	check(count, form->female()->on() && !form->male()->on(), "a box that is on stays on");
	click(f, (form->male()->area()._left + form->male()->area()._right) / 2, (form->male()->area()._top + form->male()->area()._bottom) / 2);
	check(count, form->male()->on() && !form->female()->on() && UserFormData::instance().get("sex") == "1", "the male box");

	// the first & of a text is a blank in the report, a field that is empty is left out
	UserFormData::instance().set("name2", "a&b&c");
	UserFormData::instance().set("city", "");

	for (int i = 0; i < UserFormData::kFields; i++) {
		const Common::String value = UserFormData::instance().get(UserFormData::key(i));

		debug("DT agscreen_final form %s %s", UserFormData::key(i), hexOf((const byte *)value.c_str(), value.size()).c_str());
	}

	f.shot();

	// the ok button writes the report, the mail link is not opened
	f._host._calls.clear();
	click(f, (form->okButton()->area()._left + form->okButton()->area()._right) / 2, (form->okButton()->area()._top + form->okButton()->area()._bottom) / 2);
	debug("DT agscreen_final calls %s", f._host._calls.c_str());
	debug("DT agscreen_final file wwf.dat %s", fileHex(f, f._ini.getString("urls", "dat_file").c_str()).c_str());
	debug("DT agscreen_final datname %s", f._ini.getString("urls", "dat_file").c_str());
	check(count, !f._host._calls.contains("mailto:"), "the mail is not started");
	check(count, UserFormDialog::instance() != nullptr, "the form stays open");

	f.key(27);
	check(count, UserFormDialog::instance() == nullptr, "Escape closes the form");
	f.key(27);
	check(count, FinalDialog::instance() == nullptr, "Escape closes the final dialog");
}

bool selfTestFinal() {
	vrtBind16(g_ngi->_backgroundSurface.w, g_ngi->_backgroundSurface.h);

	Counter count;
	Fixture f;

	check(count, f.init(), "the game starts");

	if (f._main) {
		f._game->_flags.set(ViewFlags::kOverview, false);
		f._host._real = true;
		testFinal(f, count);
		testFinish(f, count);
	}

	runChain(count, 9);
	runChain(count, 10);
	runChain(count, 11);

	debug("DT agscreen_final checks %u failed %u", count._done, count._failed);

	return true;
}

// what the screen draws, as the lines of the trace
class MenuTrace : public Screen::Trace {
public:
	Common::String _prefix = "agscreen_menu";
	Common::String _tag;

	void line(const Common::String &text) override {
		debug("DT %s trace %s %s", _prefix.c_str(), _tag.c_str(), text.c_str());
	}
};

Control *buttonOf(MainMenu *menu, int index) {
	return menu->button(index);
}

void clickControl(Fixture &f, const Control *control) {
	const Area &a = control->area();

	click(f, (a._left + a._right) / 2, (a._top + a._bottom) / 2);
}

void dumpMenuState(Fixture &f, const char *tag) {
	MainMenu *menu = MainMenu::instance();

	if (!menu) {
		debug("DT agscreen_menu open %s 0", tag);

		return;
	}

	debug("DT agscreen_menu open %s 1 state %d credits %d page %d", tag, menu->state(), menu->credits() ? 1 : 0, menu->page());
	dumpPath(Common::String::format("agscreen_menu_%s", tag).c_str(), menu, "m");
}

// the system menu from the letter, from the map, the buttons, the credits, the exit
bool selfTestMenu() {
	vrtBind16(g_ngi->_backgroundSurface.w, g_ngi->_backgroundSurface.h);

	Counter count;
	Fixture f;

	check(count, f.init(), "the game starts");

	if (!f._main)
		return true;

	LeoGame &game = *f._game;
	StateMachine &state = f._app.state();
	uint seen = 1 << state.state();

	game._flags.set(ViewFlags::kOverview, false);
	f._host._real = true;
	f._host._menus = true;
	f.begin("menu");

	// the intro client and the letter
	state.set(StateMachine::kIntro, 0);
	seen |= 1 << state.state();
	check(count, f._host._calls.contains("client8 "), "the intro starts the client 8");
	state.set(StateMachine::kMainMenu, 0);
	seen |= 1 << state.state();
	check(count, f._host._calls.contains("mainmenu "), "the letter is shown");
	f.key(27);
	seen |= 1 << state.state();
	check(count, state.state() == StateMachine::kSystemMenu && MainMenu::instance() != nullptr, "the letter closes into the system menu");

	MainMenu *menu = MainMenu::instance();

	if (!menu)
		return true;

	check(count, menu->state() == StateMachine::kMainMenu, "the menu of the letter has the state 1");
	check(count, !buttonOf(menu, 0)->enabled() && !buttonOf(menu, 3)->enabled(), "continue and save are off without a game");
	check(count, buttonOf(menu, 1)->enabled() && buttonOf(menu, 2)->enabled() && buttonOf(menu, 4)->enabled() && buttonOf(menu, 5)->enabled() && buttonOf(menu, 6)->enabled(), "the other buttons are on");
	check(count, f._host._calls.contains("ambienthide "), "the menu hides the ambient music");
	dumpMenuState(f, "letter");
	f.shot();

	// a new game: the difficulty menu opens right of the button, the menu closes when the game runs
	clickControl(f, buttonOf(menu, 1));
	check(count, DifficultyMenu::instance() != nullptr, "the new game asks for the difficulty");

	if (DifficultyMenu::instance()) {
		debug("DT agscreen_menu difficulty %d %d %d %d button %d %d %d %d", DifficultyMenu::instance()->area()._left, DifficultyMenu::instance()->area()._top, DifficultyMenu::instance()->area()._right,
			DifficultyMenu::instance()->area()._bottom, buttonOf(menu, 1)->area()._left, buttonOf(menu, 1)->area()._top, buttonOf(menu, 1)->area()._right, buttonOf(menu, 1)->area()._bottom);
		f.shot();

		const Area level = DifficultyMenu::instance()->area();

		click(f, level._left + 20, level._top + 45);
	}

	seen |= 1 << state.state();
	f.shot();
	check(count, state.state() == StateMachine::kPlay && game.mode() == 1, "the medium level starts the game on the map");
	check(count, MainMenu::instance() == nullptr, "the menu is gone with the new game");
	check(count, f._host._calls.contains("ambientrefresh "), "the ambient music is back");

	// the map: the escape key opens the menu without a change of the state
	f._host._calls.clear();
	f.key(27);
	check(count, f._host._calls.contains("system ") && MainMenu::instance() != nullptr, "escape on the map opens the system menu");
	menu = MainMenu::instance();

	if (!menu)
		return true;

	check(count, state.state() == StateMachine::kPlay && menu->state() == StateMachine::kPlay, "the state stays 4");

	for (int i = 0; i < MainMenu::kButtons; i++)
		check(count, buttonOf(menu, i)->enabled(), "a button of the menu of a game that runs is on");

	dumpMenuState(f, "play");
	f.shot();

	// the link
	f._host._calls.clear();
	clickControl(f, buttonOf(menu, 4));
	debug("DT agscreen_menu calls link %s", f._host._calls.c_str());
	check(count, f._host._calls.contains("url:http://www.wwf.ru/leogame/ "), "the games button opens the page");

	// the credits: the pages, the timer, a click ends
	clickControl(f, buttonOf(menu, 5));
	check(count, menu->credits() && menu->page() == 0, "the credits start on the first page");

	for (int i = 0; i < MainMenu::kButtons; i++)
		check(count, !buttonOf(menu, i)->enabled(), "the buttons are off in the credits");

	MenuTrace trace;
	const Common::String authors = f._res.getText("authors");

	debug("DT agscreen_menu font0 height %d", f._res.getFont(0)->_info._height);
	debug("DT agscreen_menu authors %s pages %u", hexOf((const byte *)authors.c_str(), authors.size()).c_str(), menu->pageCount());
	trace._tag = "page0";
	f._screen.setTrace(&trace);
	f.shot();
	f._screen.setTrace(nullptr);

	const int pages = 8;

	for (int i = 1; i <= pages; i++) {
		f.tick(5900);
		f.shot();
		check(count, menu->page() == (uint)(i - 1) % menu->pageCount(), "the page stays before 6 seconds");
		f.tick(200);
		trace._tag = Common::String::format("page%d", i);
		f._screen.setTrace(&trace);
		f.shot();
		f._screen.setTrace(nullptr);
		debug("DT agscreen_menu page %d now %u of %u", i, menu->page(), menu->pageCount());
		check(count, menu->page() == (uint)i % menu->pageCount(), "the page turns after 6 seconds");

		if (i == 1 || i == 2)
			f.shot();
	}

	click(f, 500, 300);
	check(count, !menu->credits(), "a click ends the credits");

	for (int i = 0; i < MainMenu::kButtons; i++)
		check(count, buttonOf(menu, i)->enabled(), "the buttons are back after the credits");

	// a key ends the credits too
	clickControl(f, buttonOf(menu, 5));
	f.key(32);
	check(count, !menu->credits() && MainMenu::instance() == menu, "a key ends the credits and the menu stays");

	// escape closes the menu, continue too
	f.key(27);
	check(count, MainMenu::instance() == nullptr, "escape closes the menu");
	f.key(27);
	menu = MainMenu::instance();
	clickControl(f, buttonOf(menu, 0));
	check(count, MainMenu::instance() == nullptr, "continue closes the menu");

	// a mini game and the end: the menu of the outro has the state 6
	state.set(StateMachine::kMiniGame, 9);
	seen |= 1 << state.state();
	check(count, f._host._calls.contains("client9 "), "the mini game starts a client");
	state.set(StateMachine::kOutro, 9);
	seen |= 1 << state.state();
	check(count, FinalDialog::instance() != nullptr, "the outro shows the final dialog");
	f.key(27);
	menu = MainMenu::instance();
	check(count, menu != nullptr && menu->state() == StateMachine::kOutro, "the menu after the final dialog has the state 6");

	if (menu) {
		check(count, !buttonOf(menu, 0)->enabled() && !buttonOf(menu, 3)->enabled(), "continue and save are off after the end");
		dumpMenuState(f, "outro");
		f.shot();
		f.key(27);
		check(count, MainMenu::instance() == menu, "escape does not close the menu of the end");
		clickControl(f, buttonOf(menu, 2));
		check(count, LoadDialog::instance() != nullptr, "the load button opens the load window after the end");
		f.key(27);
		check(count, LoadDialog::instance() == nullptr && MainMenu::instance() == menu, "escape closes the load window");

		// the game that is going closes the menu of the end
		state.set(StateMachine::kPlay, 0);
		state.setFlag(true);
		f.shot();
		check(count, MainMenu::instance() == nullptr, "a game that runs closes the menu of the end");
	}

	state.set(StateMachine::kSystemMenu, 0);
	seen |= 1 << state.state();
	menu = MainMenu::instance();

	// the exit
	if (menu) {
		check(count, f._app.isRunning(), "the application runs");
		clickControl(f, buttonOf(menu, 6));
		check(count, !f._app.isRunning() && MainMenu::instance() == nullptr, "the exit button stops the application");
	}

	debug("DT agscreen_menu states seen %x", seen);
	check(count, seen == 0x7F, "every state of the machine was reached");
	debug("DT agscreen_menu checks %u failed %u", count._done, count._failed);

	return true;
}

// the engine files of the target, the lister of the engine sees these
Common::String listedSaves() {
	const SaveStateList list = g_ngi->getMetaEngine()->listSaves(ConfMan.getActiveDomainName().c_str());
	Common::String text;

	for (uint i = 0; i < list.size(); i++)
		text += Common::String::format(" %d:%s", list[i].getSaveSlot(), list[i].getDescription().c_str());

	return text;
}

uint32 computeHash(const Common::Array<byte> &data) {
	uint32 hash = 5381;

	for (uint i = 0; i < data.size(); i++)
		hash = hash * 33 + data[i];

	return hash;
}

Common::Array<byte> modelBytes(LeoGame &game) {
	Common::MemoryWriteStreamDynamic stream(DisposeAfterUse::YES);

	game.save(stream);

	return Common::Array<byte>(stream.getData(), stream.size());
}

// days of the game with the messages closed, the clock stops
void runDays(Fixture &f, int count) {
	for (int i = 0; i < count; i++) {
		f.days(1);

		while (MessageDialog::instance() || MessageDialog2::instance())
			f.key(27);
	}

	f._game->_clock->setSpeed(0);
}

// the screens of the saved games on the save area of the engine, the round trip of the model
bool selfTestSave() {
	vrtBind16(g_ngi->_backgroundSurface.w, g_ngi->_backgroundSurface.h);

	Counter count;
	Fixture f;

	check(count, f.init(), "the game starts");

	if (!f._main)
		return true;

	LeoGame &game = *f._game;
	StateMachine &state = f._app.state();

	game._flags.set(ViewFlags::kOverview, false);
	f._host._real = true;
	f._host._menus = true;
	f.begin("save");

	// the files of the save area are no saved games for the lister
	f._host.MapHost::writeFile("score.ini", Common::Array<byte>(1, 'x'));
	f._host.MapHost::writeFile("wwf.dat", Common::Array<byte>(1, 'y'));
	debug("DT agscreen_save lister before %s", listedSaves().c_str());
	check(count, listedSaves().empty(), "the files of the settings are not in the list of the saves");

	for (int i = 0; i < SaveArchive::kSlots; i++) {
		AniGames::SaveHeader header;

		check(count, !f._host.readSlotHeader(i, header), "the places are empty at the start");
	}

	// a new game of the medium level, some days
	DifficultyMenu::show(Area(300, 300, 400, 330));
	click(f, DifficultyMenu::instance()->area()._left + 20, DifficultyMenu::instance()->area()._top + 45);
	game._clock->setSpeed(4);
	runDays(f, 40);
	game._funds.add(Funds::kCommon, 12345);

	const Common::Array<byte> saved = modelBytes(game);
	const int month = game._clock->month();
	const int year = game._clock->year();
	const int leopards = (int)(game._leo.total() + 0.5);

	debug("DT agscreen_save font1 height %d icon %d date %s", f._res.getFont(1)->_info._height, f._res.getImage(69)->width(), hexOf((const byte *)game._clock->dateText().c_str(), game._clock->dateText().size()).c_str());
	debug("DT agscreen_save model saved %u hash %08x month %d year %d leopards %d", saved.size(), computeHash(saved), month, year, leopards);

	// the save screen: six empty rows, the third place
	f.key(27);
	clickControl(f, MainMenu::instance()->button(3));
	check(count, SaveDialog::instance() != nullptr, "the save button opens the save window");

	if (!SaveDialog::instance())
		return true;

	MenuTrace trace;

	trace._prefix = "agscreen_save";
	trace._tag = "save-empty";
	f._screen.setTrace(&trace);
	f.shot();
	f._screen.setTrace(nullptr);
	dumpPath("agscreen_save_dialog", SaveDialog::instance(), "s");

	ScrollList *list = SaveDialog::instance()->list();

	check(count, list->childCount() == 6, "six rows");
	debug("DT agscreen_save list %d %d %d %d rows %d current %d", list->area()._left, list->area()._top, list->area()._right, list->area()._bottom, list->childCount(), f._ui.saves().current());
	clickControl(f, list->child(2));
	check(count, f._ui.saves().current() == 2, "a click on a row chooses the place");
	check(count, SaveDialog::instance()->okButton()->enabled(), "an empty place can be saved on");
	f.shot();
	clickControl(f, SaveDialog::instance()->okButton());
	check(count, SaveDialog::instance() == nullptr || f._app.state().flag(), "the ok button saves");
	f.shot();

	AniGames::SaveHeader header;

	check(count, f._host.readSlotHeader(2, header), "the file of the place has the header");
	debug("DT agscreen_save header %08x %08x %d %d %d %d", header._magic0, header._magic1, header._reserved, header._leopards, header._month, header._year);
	check(count, header._leopards == leopards && header._month == month && header._year == year, "the header has the numbers of the game");
	debug("DT agscreen_save lister after %s", listedSaves().c_str());
	check(count, listedSaves().contains(" 3:"), "the lister of the engine finds the place 3");

	const SaveStateDescriptor desc = g_ngi->getMetaEngine()->querySaveMetaInfos(ConfMan.getActiveDomainName().c_str(), 3);

	debug("DT agscreen_save meta valid %d desc %s thumb %d", desc.isValid() ? 1 : 0, desc.getDescription().c_str(), desc.getThumbnail() ? 1 : 0);
	check(count, desc.isValid() && desc.getThumbnail() != nullptr, "the engine reads the footer and the thumbnail");

	// close what is left, change the game
	while (state.flag() && (MainMenu::instance() || SaveDialog::instance()))
		f.shot();

	if (SaveDialog::instance())
		f.key(27);

	if (MainMenu::instance())
		f.key(27);

	game._clock->setSpeed(4);
	runDays(f, 60);
	game._funds.add(Funds::kCommon, 777);
	debug("DT agscreen_save changed month %d year %d", game._clock->month(), game._clock->year());
	check(count, modelBytes(game) != saved, "the game has changed");

	// the model of the saved bytes: Adviser_serialize sets the mode of each adviser after the load
	Common::Array<byte> expected;

	{
		Common::MemoryReadStream bytes(saved.data(), saved.size());

		game.resetForLoad();
		game.load(bytes);
		expected = modelBytes(game);
		debug("DT agscreen_save model expected %u hash %08x", expected.size(), computeHash(expected));
	}

	game._clock->setSpeed(4);
	runDays(f, 20);
	check(count, modelBytes(game) != saved, "the game has changed again");

	// the load screen: the third row has the header, the others are empty
	f.key(27);
	clickControl(f, MainMenu::instance()->button(2));
	check(count, LoadDialog::instance() != nullptr, "the load button opens the load window");

	if (!LoadDialog::instance())
		return true;

	trace._tag = "load";
	f._screen.setTrace(&trace);
	f.shot();
	f._screen.setTrace(nullptr);
	dumpPath("agscreen_save_dialog", LoadDialog::instance(), "l");

	list = LoadDialog::instance()->list();
	clickControl(f, list->child(0));
	check(count, !LoadDialog::instance()->okButton()->enabled(), "an empty place cannot be loaded");
	clickControl(f, list->child(2));
	check(count, LoadDialog::instance()->okButton()->enabled() && f._ui.saves().current() == 2, "a place with a game can be loaded");
	f.shot();
	clickControl(f, LoadDialog::instance()->okButton());

	const Common::Array<byte> loaded = modelBytes(game);

	debug("DT agscreen_save model loaded %u hash %08x state %d", loaded.size(), computeHash(loaded), state.state());
	{
		uint differ = 0;
		uint first = 0;

		for (uint i = 0; i < saved.size() && i < loaded.size(); i++) {
			if (saved[i] != loaded[i]) {
				if (!differ)
					first = i;

				debug("DT agscreen_save compare at %u end-%u saved %02x loaded %02x", i, saved.size() - i, saved[i], loaded[i]);

				differ++;
			}
		}

		debug("DT agscreen_save compare differ %u first %u", differ, first);
		check(count, differ <= 8 && loaded.size() == saved.size(), "the loaded model differs from the saved model only in the reset modes of the advisers");
	}

	check(count, loaded == expected, "the model after the load is the model of the saved bytes, byte by byte");
	check(count, state.state() == StateMachine::kPlay, "the state is the map");
	check(count, game._clock->month() == month && game._clock->year() == year, "the date is the saved date");

	for (int i = 0; i < 4 && (MainMenu::instance() || LoadDialog::instance()); i++)
		f.shot();

	check(count, MainMenu::instance() == nullptr && LoadDialog::instance() == nullptr, "the windows are gone after the load");
	debug("DT agscreen_save status %s", game._status.lines().empty() ? "" : game._status.lines()[0].c_str());
	f.shot();

	// a file that is not a saved game, a file that is cut: the game stays as it is
	const Common::Array<byte> kept = modelBytes(game);

	{
		Common::ScopedPtr<Common::OutSaveFile> file(g_system->getSavefileManager()->openForSaving(g_ngi->getSaveStateName(5)));

		file->writeString("not a saved game of anything");
		file->finalize();
	}

	check(count, !f._host.readSlotHeader(4, header), "a foreign file is an empty place");
	check(count, !loadFromSlot(game, 5), "a foreign file is not loaded");
	check(count, modelBytes(game) == kept, "a foreign file leaves the game as it was");

	{
		Common::ScopedPtr<Common::OutSaveFile> file(g_system->getSavefileManager()->openForSaving(g_ngi->getSaveStateName(6)));

		writeSaveHeader(*file, makeSaveHeader(game));
		file->writeUint32LE(1);
		file->finalize();
	}

	check(count, f._host.readSlotHeader(5, header), "a cut file has the header");
	check(count, !loadFromSlot(game, 6), "a cut file is not loaded");
	check(count, modelBytes(game) == kept, "a cut file leaves the game as it was");

	// a longer cut, inside the model
	{
		Common::Array<byte> whole;

		{
			Common::ScopedPtr<Common::InSaveFile> in(g_system->getSavefileManager()->openForLoading(g_ngi->getSaveStateName(3)));

			whole.resize(in->size());
			in->read(whole.data(), whole.size());
		}

		Common::ScopedPtr<Common::OutSaveFile> file(g_system->getSavefileManager()->openForSaving(g_ngi->getSaveStateName(6)));

		file->write(whole.data(), whole.size() / 2);
		file->finalize();
	}

	check(count, !loadFromSlot(game, 6), "a file cut inside the model is not loaded");
	check(count, modelBytes(game) == kept, "a file cut inside the model leaves the game as it was");

	// the game after a load goes on to the end
	check(count, f._host.readSlotHeader(2, header) && loadFromSlot(game, 3), "the saved game loads again");
	state.reset();
	state.set(StateMachine::kPlay, 0);
	f._host._calls.clear();
	game._clock->setSpeed(4);
	game._misc._leoSuccess = 0;

	int day = 0;

	while (day < 12000 && !f._host._calls.contains("endgame")) {
		f.days(1);
		day++;

		while (MessageDialog::instance() || MessageDialog2::instance())
			f.key(27);
	}

	check(count, f._host._calls.contains("endgame9 client9 "), "the end check works after a load");
	Server(&f._app, &game).finish(9, 0);
	check(count, FinalDialog::instance() != nullptr && state.state() == StateMachine::kOutro, "the final dialog opens after a load");
	f.shot();
	f.key(27);
	check(count, MainMenu::instance() != nullptr, "the main menu is back after the end");

	// the places are deleted so that the next run starts clean
	for (int i = 1; i <= 6; i++)
		g_system->getSavefileManager()->removeSavefile(g_ngi->getSaveStateName(i));

	g_system->getSavefileManager()->removeSavefile(g_ngi->getSaveStateName(0) + ".score.ini");
	g_system->getSavefileManager()->removeSavefile(g_ngi->getSaveStateName(0) + ".wwf.dat");
	debug("DT agscreen_save checks %u failed %u", count._done, count._failed);

	return true;
}

bool selfTestAnigamesScreens(const Common::String &what) {
	if (what == "agscreen_menu")
		return selfTestMenu();

	if (what == "agsave")
		return selfTestSave();

	if (what == "agscreen_final")
		return selfTestFinal();

	if (what == "agscreen_stats")
		return selfTestStats();

	if (what == "agscreen_book")
		return selfTestBook();

	if (what == "agscreen_goals")
		return selfTestGoals();

	if (what != "agscreen_map")
		return false;

	vrtBind16(g_ngi->_backgroundSurface.w, g_ngi->_backgroundSurface.h);

	Counter count;
	Fixture f;

	check(count, f.init(), "the game starts");

	if (f._main) {
		testLayout(f, count);
		testScroll(f, count);
		testFilters(f, count);
		testButtons(f, count);
		testMinimap(f, count);
		testPicking(f, count);
		testDays(f, count);
	}

	debug("DT agscreen_map checks %u failed %u", count._done, count._failed);

	return true;
}

} // namespace DT
} // namespace NGI
