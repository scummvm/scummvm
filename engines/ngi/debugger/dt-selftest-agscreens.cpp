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
#include "common/str.h"
#include "common/system.h"

#include "graphics/managed_surface.h"

#include "ngi/determinism.h"
#include "ngi/ngi.h"
#include "ngi/ngi32.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/adv/anigames/app.h"
#include "ngi/adv/anigames/inifile.h"
#include "ngi/adv/anigames/model/leogame.h"
#include "ngi/adv/anigames/resources.h"
#include "ngi/adv/anigames/ui/mapcontext.h"
#include "ngi/adv/anigames/ui/mapscreen.h"
#include "ngi/adv/anigames/ui/ui.h"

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

	void showSystemMenu() override { _calls += "system "; }
	void startClient(int kind) override { _calls += Common::String::format("client%d ", kind); }
	bool adviserActive(int adviser) override { return true; }
	void showMessage(const Event &event, const EventInfo &info) override {}
	void showScreen(const Event &event, const EventInfo &info) override {}
	void endGame(int kind) override {}
	void computeCosts(int deal) override {}
	void applyDeal(int deal) override {}
	void selectDeal(int deal) override {}
	void selectGoal(int goal) override { _calls += Common::String::format("goal%d ", goal); }
	void showScreen(int screen) override { _calls += Common::String::format("screen%d ", screen); }
	void showHelp(const char *name) override { _calls += Common::String::format("help%s ", name ? name : ""); }
	void showTerra() override { _calls += "terra "; }
	void showVillage(MapObject *village) override { _calls += "village "; }
	void openUrl(const Common::String &url) override { _calls += "url:" + url + " "; }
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

	Fixture() : _app(&_res, &_host), _screen(&g_ngi->_backgroundSurface), _ui(&_app, &_res, &_screen), _old(ui()) {
		_ini.load("Leo.ini");
		_res.loadFolders(_ini);
		_app.timer().setManual(true);
		_app.timer().advanceManual(1000);
		_app.timer().update();
		setUi(&_ui);
	}

	~Fixture() {
		_main.reset();
		setUi(_old);
	}

	bool init() {
		_game.reset(new LeoGame(&_res, &_app.timer(), &_host, _ini));

		if (!_game->initNew())
			return false;

		LeoGame &game = *_game;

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
		_ui.setMap(&_map);
		_main.reset(new StrategyScreen());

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
void dumpTree(const Control *control, const Common::String &path) {
	const Area &a = control->area();

	debug("DT agscreen_map node %s %d %d %d %d %d %d %s", path.c_str(), a._left, a._top, a._right, a._bottom, control->visible() ? 1 : 0, control->enabled() ? 1 : 0, control->tooltipText().c_str());

	int index = 0;

	for (const Control *c = control->firstChild(); c; c = c->nextSibling(), index++)
		dumpTree(c, path + Common::String::format(".%d", index));
}

void testLayout(Fixture &f, Counter &count) {
	f.begin("overview");
	check(count, f._game->_flags.flags() == 47779553 && f._game->_flags.overview(), "the new game starts in the overview with the default layers");
	dumpTree(f._main.get(), "0");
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

}

bool selfTestAnigamesScreens(const Common::String &what) {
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
