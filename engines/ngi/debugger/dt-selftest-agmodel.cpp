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
#include "common/ptr.h"
#include "common/path.h"
#include "common/str.h"

#include "ngi/debugger/dt-internal.h"
#include "ngi/adv/anigames/inifile.h"
#include "ngi/adv/anigames/model/fire.h"
#include "ngi/adv/anigames/model/funds.h"
#include "ngi/adv/anigames/model/grid.h"
#include "ngi/adv/anigames/model/status.h"
#include "ngi/adv/anigames/model/yeardata.h"
#include "ngi/adv/anigames/model/gamemodel.h"
#include "ngi/adv/anigames/model/mapobjects.h"
#include "ngi/adv/anigames/model/office.h"
#include "ngi/adv/anigames/model/scenario.h"
#include "ngi/adv/anigames/model/score.h"
#include "ngi/adv/anigames/model/mathconst.h"
#include "ngi/adv/anigames/resources.h"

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
		debug("DT agmodel FAILED %s", what);
	}
}

uint32 bitsOf(float value) {
	uint32 bits;

	memcpy(&bits, &value, sizeof(bits));

	return bits;
}

// the .cod file of the data folder, decoded
bool loadCod(const Resources &res, const char *name, IniFile &ini) {
	Common::Path path;

	if (!res.folders().find(name, path) || !ini.load(path))
		return false;

	ini.setDecode(true);

	return true;
}

struct Game {
	Resources _res;
	MathConstants _math;

	bool load() {
		IniFile leo;
		IniFile cod;

		if (!leo.load("Leo.ini"))
			return false;

		_res.loadFolders(leo);

		if (!loadCod(_res, "math.cod", cod))
			return false;

		_math.load(cod);

		return true;
	}
};

void testMath(Counter &count, const char *test) {
	Game game;

	check(count, game.load(), "math.cod loads");

	const MathConstants &m = game._math;
	uint values = 0;

	// the 62 cells of the table off_470B18 in the order of the table
	const float *table[] = {
		&m._prey[0]._densityMin, &m._prey[0]._densityMax, &m._prey[0]._females, &m._prey[0]._young, &m._prey[0]._predation, &m._prey[0]._food, &m._prey[0]._survival,
		&m._prey[1]._densityMin, &m._prey[1]._densityMax, &m._prey[1]._females, &m._prey[1]._young, &m._prey[1]._predation, &m._prey[1]._food, &m._prey[1]._soy, &m._prey[1]._salt, &m._prey[1]._survival,
		&m._prey[2]._densityMin, &m._prey[2]._densityMax, &m._prey[2]._females, &m._prey[2]._young, &m._prey[2]._predation, &m._prey[2]._food, &m._prey[2]._soy, &m._prey[2]._salt, &m._prey[2]._survival,
		&m._leoFemales, &m._leoYoung, &m._leoRequired, &m._leoGainDown, &m._leoGainUp, &m._leoSurvival,
		&m._poachBase, &m._hunting, &m._reserve,
		&m._education[0], &m._education[1], &m._education[2], &m._education[3], &m._education[4],
		&m._employment[0], &m._employment[1], &m._employment[2], &m._patrolFull, &m._patrolNone,
		&m._winterSoy, &m._winterFood,
		&m._fireFood[0], &m._fireFood[1], &m._fireFood[2], &m._fireLeo[0], &m._fireLeo[1], &m._fireLeo[2],
		&m._defence,
		&m._prey[0]._epizootic[0], &m._prey[0]._epizootic[1], &m._prey[0]._epizootic[2],
		&m._prey[1]._epizootic[0], &m._prey[1]._epizootic[1], &m._prey[1]._epizootic[2],
		&m._prey[2]._epizootic[0], &m._prey[2]._epizootic[1], &m._prey[2]._epizootic[2]
	};
	static const char *const names[] = {
		"mus.k_dni", "mus.k_dnm", "mus.k_fem", "mus.k_chl", "mus.k_prd", "mus.k_fod", "mus.k_dth",
		"roe.k_dni", "roe.k_dnm", "roe.k_fem", "roe.k_chl", "roe.k_prd", "roe.k_fod", "roe.k_soy", "roe.k_sol", "roe.k_dth",
		"der.k_dni", "der.k_dnm", "der.k_fem", "der.k_chl", "der.k_prd", "der.k_fod", "der.k_soy", "der.k_sol", "der.k_dth",
		"leo.k_fem", "leo.k_chl", "leo.k_req", "leo.k_gnd", "leo.k_gnu", "leo.k_dth",
		"poa.k_poa", "poa.k_hun", "poa.k_rsv",
		"poa.k_edu_lec", "poa.k_edu_sch", "poa.k_edu_smi", "poa.k_edu_sep", "poa.k_edu_scr",
		"poa.k_emp_agr", "poa.k_emp_frs", "poa.k_emp_eco", "poa.k_eff_are", "poa.k_max_are",
		"win.k_wns", "win.k_wnf",
		"fir.k_fn1", "fir.k_fn2", "fir.k_fn3", "fir.k_fl1", "fir.k_fl2", "fir.k_fl3",
		"def.k_def",
		"epz.k_mus_ep1", "epz.k_mus_ep2", "epz.k_mus_sho", "epz.k_roe_ep1", "epz.k_roe_ep2", "epz.k_roe_sho",
		"epz.k_der_ep1", "epz.k_der_ep2", "epz.k_der_sho"
	};

	for (uint i = 0; i < ARRAYSIZE(table); i++, values++)
		debug("DT %s %s %08x", test, names[i], bitsOf(*table[i]));

	debug("DT %s leo.growth %08x", test, bitsOf(m._leoGrowth));
	debug("DT %s mus.growth %08x", test, bitsOf(m._prey[0]._growth));
	debug("DT %s roe.growth %08x", test, bitsOf(m._prey[1]._growth));
	debug("DT %s der.growth %08x", test, bitsOf(m._prey[2]._growth));
	debug("DT %s poa.total %08x", test, bitsOf(m._poachTotal));
	debug("DT %s poa.protect %08x", test, bitsOf(m._protectTotal));
	debug("DT %s cell.area %08x", test, bitsOf(m._cellArea));
	debug("DT %s cell.area100 %08x", test, bitsOf(m._cellArea100));
	debug("DT %s cell.scale %08x", test, bitsOf(m._densityScale));
	debug("DT %s def.factor %08x", test, bitsOf(m._defenceFactor));
	debug("DT %s leo.factor %08x", test, bitsOf(m._leoFactor));
	debug("DT %s values %u", test, values);
}

void dumpCell(const char *test, const char *stage, int index, const Cell &c) {
	Common::String line = Common::String::format("%08x %08x", c._flags, c._poachBits);

	for (int i = 0; i < 6; i++)
		line += Common::String::format(" %08x", bitsOf(c._musk[i]));

	for (int i = 0; i < 8; i++)
		line += Common::String::format(" %08x", bitsOf(c._roe[i]));

	for (int i = 0; i < 8; i++)
		line += Common::String::format(" %08x", bitsOf(c._deer[i]));

	for (int i = 0; i < 4; i++)
		line += Common::String::format(" %08x", bitsOf(c._leo[i]));

	const float tail[] = { c._poachBase, c._netPoach, c._fire, c._patrol, c._education, c._hunting, c._poachers, c._protection, c._food[0], c._food[1], c._food[2] };

	for (uint i = 0; i < ARRAYSIZE(tail); i++)
		line += Common::String::format(" %08x", bitsOf(tail[i]));

	debug("DT %s %s cell %d %s", test, stage, index, line.c_str());
}

void dumpStage(const char *test, const char *stage, const Grid &grid) {
	const GridTotals &t = grid.totals();
	uint valid = 0;

	debug("DT %s %s totals %08x %08x %08x %08x %08x %08x %08x %08x", test, stage, bitsOf(t._sum[0]), bitsOf(t._sum[1]), bitsOf(t._sum[2]), bitsOf(t._sum[3]),
		bitsOf(t._max[0]), bitsOf(t._max[1]), bitsOf(t._max[2]), bitsOf(t._max[3]));

	for (int i = 0; i < Grid::kCells; i++) {
		if (grid.cell(i % Grid::kSize, i / Grid::kSize)->_flags & kCellValid)
			valid++;
	}

	debug("DT %s %s valid %u", test, stage, valid);

	for (int i = 0; i < 24; i++) {
		const int index = (i * 171) % 4096;

		dumpCell(test, stage, index, *grid.cell(index % Grid::kSize, index / Grid::kSize));
	}
}

void testGrid(Counter &count, const char *test) {
	Game game;

	check(count, game.load(), "math.cod loads");

	ResourceMaps maps(&game._res);
	Grid grid(&game._math);

	check(count, grid.init(maps), "the maps load");
	dumpStage(test, "init", grid);

	for (int k = 1; k <= 108; k++) {
		grid.onClockEvent(nullptr, GameClock::kDecade);

		if (k == 1 || k == 2 || k == 36) {
			const Common::String stage = Common::String::format("d%d", k);

			dumpStage(test, stage.c_str(), grid);
		}
	}

	const MathConstants &math = game._math;

	for (int i = 0; i < Grid::kCells; i++) {
		const int x = i % Grid::kSize;
		const int y = i / Grid::kSize;
		Cell *c = grid.cell(x, y);

		if (!(c->_flags & kCellValid))
			continue;

		if (x >= 20 && x < 40 && y >= 10 && y < 30) {
			c->setFire(0.3f);
			c->setFoodMode(math, 1 + (x + y) % 3);
		}

		if (x >= 10 && x < 30 && y >= 25 && y < 45)
			c->setFoodFactor(math, 1);

		if (x >= 30 && x < 50 && y >= 20 && y < 40)
			c->setSpeciesFlagMods(math, 1, 0x2000000 | 0x4000000 | 0x8000000 | ((x + y) % 2 ? 0x400000 : 0));

		if (x >= 5 && x < 25 && y >= 5 && y < 25)
			c->setPoachFlags(math, 1u << ((x + y) % 4), 0x100000 | 0x2000000, 1.0f);

		if (x >= 15 && x < 35 && y >= 15 && y < 35)
			c->setAntiPoach(math, 0x10000);
	}

	dumpStage(test, "mods", grid);

	for (int k = 1; k <= 72; k++) {
		grid.onClockEvent(nullptr, GameClock::kDecade);

		if (k == 1) {
			for (int i = 0; i < Grid::kCells; i++) {
				Cell *c = grid.cell(i % Grid::kSize, i / Grid::kSize);

				if (c->_flags & kCellValid) {
					c->setSpeciesFlagMods(math, 2, 0x2000000 | 0x4000000 | 0x8000000);
					c->setPoachFlags(math, 1, 0x20000, 1.0f);
					c->setFoodMode(math, 0);
				}
			}
		}

		if (k == 1 || k == 72) {
			const Common::String stage = Common::String::format("m%d", k);

			dumpStage(test, stage.c_str(), grid);
		}
	}

	for (int i = 0; i < 5; i++)
		grid.removeOneLeopard();

	dumpStage(test, "rl", grid);

	// the save stream: 4096 cells of 152 bytes and the two factors
	Common::MemoryWriteStreamDynamic out(DisposeAfterUse::YES);

	grid.save(out);
	check(count, out.size() == 4096 * 152 + 8, "the size of the saved grid");

	// a game is loaded into a grid that is set up, the poaching map is not part of the save
	Grid again(&game._math);

	again.init(maps);

	Common::MemoryReadStream in(out.getData(), out.size());

	again.load(in);

	Common::MemoryWriteStreamDynamic out2(DisposeAfterUse::YES);

	again.save(out2);
	check(count, out2.size() == out.size(), "the size of the second save");

	for (uint i = 0; i < out.size() && i < out2.size(); i++) {
		if (out.getData()[i] != out2.getData()[i]) {
			debug("DT agmodel_grid first byte that differs: cell %u offset %u", i / 152, i % 152);
			check(count, false, "a saved grid loads and saves the same");

			break;
		}
	}
	check(count, in.eos() == false && in.pos() == in.size(), "the whole stream is read");
	debug("DT %s saved %u", test, (uint)out.size());
}


struct Sink : public EventSink {
	Common::Array<int> _ids;

	void pushEvent(int id) override {
		_ids.push_back(id);
	}
};

void printBalances(const char *test, const char *label, const Funds &funds) {
	Common::String line;

	for (int i = 1; i < Funds::kAccounts; i++)
		line += Common::String::format(" %d", funds.get(i));

	debug("DT %s %s%s spent %d once %d unit %d", test, label, line.c_str(), funds.spent(), funds.lastOnce(), funds.lastUnit());
}

void testFunds(Counter &count, const char *test) {
	Game game;
	IniFile finance;
	IniFile fundsCod;
	IniFile dealsCod;

	check(count, game.load(), "math.cod loads");
	check(count, loadCod(game._res, "finance.cod", finance) && loadCod(game._res, "funds.cod", fundsCod) && loadCod(game._res, "deals.cod", dealsCod), "the .cod files load");

	for (int d = 0; d < 3; d++) {
		Funds funds;
		const Common::String label = Common::String::format("init%d", d);

		funds.loadInitial(finance, d);
		printBalances(test, label.c_str(), funds);
	}

	Funds funds;

	funds.loadInitial(finance, 1);
	funds.add(Funds::kPendingOnce, 5000);
	funds.add(Funds::kPendingUnit, 2000);
	funds.add(Funds::kPendingYear, 700);
	printBalances(test, "pending", funds);

	const int accounts[3] = { 2, 3, 6 };
	const int kinds[3] = { 0, 1, 4 };

	for (int a = 0; a < 3; a++) {
		for (int k = 0; k < 3; k++) {
			for (int c = 0; c < 2; c++) {
				for (int round = 0; round < 3; round++) {
					Funds g = funds;
					Funds::PayRequest request;

					request._account = accounts[a];
					request._kind = kinds[k];
					request._fromCommon = c != 0;

					// the poor account and the poor common account
					if (round == 1)
						g.subtract(accounts[a], g.get(accounts[a]) - 1000);
					else if (round == 2)
						g.subtract(Funds::kCommon, g.get(Funds::kCommon) - 3000);

					const bool ok = g.canPay(request);

					debug("DT %s pay %d %d %d %d ok %d %d %d %d %d", test, accounts[a], kinds[k], c, round, ok, request._common, request._commonShort, request._own, request._ownShort);
					g.pay(request);
					printBalances(test, "paid", g);
				}
			}
		}
	}

	FundRecords records(&funds, nullptr, nullptr);

	records.load(fundsCod);

	// the acceptance of every fund for amounts around the limits
	for (int i = 0; i < FundRecords::kCount; i++) {
		FundRecord &r = records.record(i);
		const double factors[12] = { 0.5, 0.79, 0.81, 0.9, 1.0, 0.0, 0.9, 1.0, 1.1, 1.19, 1.21, 1.5 };
		Common::String line;

		for (int kind = 2; kind <= 6; kind++) {
			r._kind = kind;

			for (int f = 0; f < 12; f++) {
				int amount = (int)(r._amountMin * factors[f]);

				if (f == 5)
					amount = (r._amountMin + r._amountMax) / 2;
				else if (f >= 6)
					amount = (int)(r._amountMax * factors[f]);

				line += Common::String::format(" %.12f", records.acceptProbability(i, amount));
			}
		}

		debug("DT %s accept %d type %d min %d max %d%s", test, i, r._type, r._amountMin, r._amountMax, line.c_str());
		debug("DT %s cost %d %d", test, i, records.installmentCost(i, r._amountMin));
	}

	// the funds run for eleven years
	LcgRandom rng(12345);
	Sink sink;
	Funds money;
	FundRecords run(&money, &rng, &sink);

	money.loadInitial(finance, 1);
	run.load(fundsCod);

	for (int i = 0; i < FundRecords::kCount; i++)
		run.setState(FundRecord::kWaiting, i, run.record(i)._amountMin + i * 1000, 2 + i % 5, 0);

	for (int day = 1; day <= 4000; day++) {
		run.onDay(day);

		if (day == 100 || day == 400 || day == 1200 || day == 4000) {
			Common::String line;

			for (int i = 0; i < FundRecords::kCount; i++) {
				const FundRecord &r = run.record(i);

				line += Common::String::format(" %d,%d,%d,%d", r._state, r._installments, r._paidSum, r._nextDate);
			}

			debug("DT %s run %d%s", test, day, line.c_str());
			printBalances(test, "runmoney", money);
		}
	}

	Common::String ids;

	for (uint i = 0; i < sink._ids.size(); i++)
		ids += Common::String::format(" %d", sink._ids[i]);

	debug("DT %s events %u%s", test, sink._ids.size(), ids.c_str());

	Common::MemoryWriteStreamDynamic out(DisposeAfterUse::YES);

	run.save(out);
	money.save(out);
	check(count, out.size() == 23 * 40 + 4 + 44, "the size of the saved funds");

	// the membership campaigns
	LcgRandom rng2(777);
	Funds members;
	Deals deals(&members, &rng2);

	members.loadInitial(finance, 1);
	deals.load(dealsCod);
	deals.setCount(Deals::kPrivate, 600);
	deals.setCount(Deals::kCorporate, 40);
	check(count, deals.isActive(Deals::kPrivate) && deals.cost(Deals::kCorporate, 3) == 3 * deals.find(Deals::kCorporate)->_unitCost, "campaigns");
	debug("DT %s dues %d %d", test, deals.dues(Deals::kPrivate), deals.dues(Deals::kCorporate));

	for (int month = 0; month < 120; month++) {
		deals.onDay(30 * month);
		deals.onDay(30 * month + 1);

		if (month % 6 == 5) {
			const Deal &p = *deals.find(Deals::kPrivate);
			const Deal &c = *deals.find(Deals::kCorporate);

			debug("DT %s deals %d count %d %d paid %d %d month %d %d year %d %d", test, month, p._count, c._count, p._paid, c._paid, p._month, c._month, p._year, c._year);
			printBalances(test, "dealmoney", members);
		}

		if (month == 59) {
			deals.setCount(Deals::kPrivate, 900);
			deals.setCount(Deals::kCorporate, 25);
		}
	}

	Common::MemoryWriteStreamDynamic out2(DisposeAfterUse::YES);

	deals.save(out2);
	check(count, out2.size() == 32, "the size of the saved deals");
}

// the end of the game, the leopards of the region and the score
struct EndHost : public EndCheck::Host {
	Common::Array<int> _kinds;
	Common::Array<int> _days;
	const GameClock *_clock = nullptr;

	void endGame(int kind) override {
		_kinds.push_back(kind);
		_days.push_back(_clock->totalDays());
	}
};

// a day of the calendar at the fastest speed
void stepDay(HiResTimer &timer, GameClock &calendar) {
	timer.advanceManual(20);
	timer.update();
	calendar.tick();
}

// the end check on a calendar that runs for 30 years
void runEnd(const char *test, const char *label, Game &game, Grid &grid, LeoStatus &leo, const MiscConstants &misc) {
	HiResTimer timer;
	GameClock::Host clockHost;
	GameClock calendar(&timer, &game._res, &clockHost);
	EndHost host;
	EndCheck end(&host);

	host._clock = &calendar;
	timer.setManual(true);
	calendar.reset();
	calendar.setSpeed(4);

	for (int day = 0; day < 11000 && !end.done(); day++) {
		stepDay(timer, calendar);
		end.onDay(calendar, leo, grid, misc);
	}

	debug("DT %s %s %u %d %d", test, label, host._kinds.size(), host._kinds.empty() ? 0 : host._kinds[0], host._days.empty() ? 0 : host._days[0]);
}

void testEnd(Counter &count, const char *test) {
	Game game;
	IniFile scenario;

	check(count, game.load(), "math.cod loads");
	check(count, loadCod(game._res, "scenario.cod", scenario), "scenario.cod loads");

	MiscConstants misc;

	misc.load(scenario);
	debug("DT %s misc %d %d %d %d %d %08x %08x %08x %08x %08x", test, misc._eviAliveDays, misc._reiCloseDays, misc._payDealsDays, misc._ecoWaitDays, misc._bonusWaitDays,
		bitsOf(misc._leoSuccess), bitsOf(misc._leoLoss), bitsOf(misc._leoUssuri), bitsOf(misc._leoCritical), bitsOf(misc._rate));

	ResourceMaps maps(&game._res);
	Grid grid(&game._math);

	check(count, grid.init(maps), "the maps load");

	LeoStatus leo;

	grid.addObserver(&leo);
	leo.reset(grid);
	debug("DT %s leo %08x %08x %08x", test, bitsOf((float)leo.total()), bitsOf(leo.base()), bitsOf((float)leo.regionTotal(grid)));

	for (int d = 0; d < 3; d++)
		debug("DT %s score %d %d %d", test, d, calcScore(d, 3650, leo.total(), leo.regionTotal(grid), misc._rate), calcScore(d, 0, 1, 1, misc._rate));

	leo.add(3);
	debug("DT %s add %08x", test, bitsOf(leo.base()));
	leo.add(-100);
	debug("DT %s add %08x", test, bitsOf(leo.base()));
	leo.add(9);

	for (int i = 0; i < 4; i++)
		grid.removeOneLeopard();

	debug("DT %s total %08x %08x", test, bitsOf((float)leo.total()), bitsOf((float)leo.regionTotal(grid)));

	// the years run out
	runEnd(test, "end-years", game, grid, leo, misc);

	// the leopards are saved
	leo.add(1000);
	runEnd(test, "end-saved", game, grid, leo, misc);
	leo.add(-1000);

	// the leopards are lost
	leo.add(-100);

	for (int i = 0; i < Grid::kCells; i++)
		grid.cell(i % Grid::kSize, i / Grid::kSize)->_leo[0] = 0;

	grid.recount();
	grid.notify();
	runEnd(test, "end-lost", game, grid, leo, misc);

	// the bonus ends: a leopard goes after the days of the bonus
	leo.reset(grid);

	for (int day = 0; day < 400; day += 7) {
		leo.ageTick(day, misc);

		if (day % 56 == 0)
			debug("DT %s age %d %08x", test, day, bitsOf(leo.base()));
	}

	Common::MemoryWriteStreamDynamic out(DisposeAfterUse::YES);
	ScenarioState state;
	HiResTimer timer;
	GameClock::Host clockHost;
	GameClock calendar(&timer, &game._res, &clockHost);
	EndHost host;
	EndCheck end(&host);

	state.begin(5);
	state.save(out);
	leo.save(out);
	end.save(out);
	check(count, out.size() == 22 + 8 + 5, "the size of the saved state");

	// the records of the years
	Funds money;
	IniFile finance;

	check(count, loadCod(game._res, "finance.cod", finance), "finance.cod loads");
	money.loadInitial(finance, 0);

	Grid world(&game._math);

	check(count, world.init(maps), "the maps load again");
	leo.reset(world);
	world.addObserver(&leo);
	timer.setManual(true);
	calendar.reset();
	calendar.setSpeed(4);

	YearData years(&calendar, &world, &leo, &money);

	calendar.addListener(&world);
	calendar.addListener(&years);
	years.reset();

	for (int day = 0; day < 730; day++) {
		stepDay(timer, calendar);

		if (day % 100 == 50)
			money.add(Funds::kCommon, 1000 * day);

		if (day == 400)
			years.logPeriodEvent(state, &money);
	}

	for (int d = 0; d < 72; d += 9) {
		const YearData::Record &r = years.getRecord(d);

		debug("DT %s record %d %08x %08x %08x %08x %08x %08x %08x", test, d, bitsOf(r._leopards), bitsOf(r._prey[0]), bitsOf(r._prey[1]), bitsOf(r._prey[2]),
			bitsOf(r._accounts[0]), bitsOf(r._accounts[1]), bitsOf(r._accounts[7]));
	}

	debug("DT %s years %d %d %d sum %d %d log %u", test, years.yearStart(0), years.yearStart(1), years.yearStart(2), years.sumDecades(0, 1), years.sumDecades(0, 5), years.log().size());

	Common::MemoryWriteStreamDynamic out2(DisposeAfterUse::YES);

	years.save(out2);
	check(count, out2.size() == 1096 * 48 + 128 + 4 + 24, "the size of the saved years");

	Common::MemoryReadStream in(out2.getData(), out2.size());
	YearData again(&calendar, &world, &leo, &money);

	again.load(in);
	check(count, again.log().size() == 1 && again.yearStart(1) == years.yearStart(1) && in.pos() == in.size(), "the years load");
}

// the screens of the events: the answer is odd on every second message
struct EventHost : public EventQueue::Host {
	const char *_test = nullptr;
	const GameClock *_clock = nullptr;
	int _messages = 0;

	bool adviserActive(int adviser) override {
		return adviser != 5;
	}

	void showMessage(const Event &event, const EventInfo &info) override {
		debug("DT %s event %d %d %d %d %d '%s'", _test, _clock->totalDays(), event._id, event._param, event._deal, event._answer ? 1 : 0, event._name.c_str());

		if (event._answer)
			*event._answer = _messages++ & 1;
	}

	void showScreen(const Event &event, const EventInfo &info) override {
		debug("DT %s screen %d %d", _test, _clock->totalDays(), event._id);
	}

	void startClient(int game) override {
		debug("DT %s client %d", _test, game);
	}
};

uint32 cellsHash(const MapObject &object) {
	uint32 hash = 0;

	for (uint i = 0; i < object._cells.size(); i++)
		hash += (uint32)(object._cells[i]._x * 64 + object._cells[i]._y + 1) * (uint32)(i + 1);

	return hash;
}

void printObject(const char *test, const char *stage, int index, const MapObject &object) {
	debug("DT %s %s %d %d %08x %u %08x %d %d %d %d %d", test, stage, index, object._type, object._flags, object._cells.size(), cellsHash(object), object._upkeep,
		object._defaulted ? 1 : 0, object._warned, object._answer, object._dirty ? 1 : 0);
}

void blockCells(MapObject &object, Grid &grid, int x0, int y0, int size) {
	object._cells.clear();

	for (int y = y0; y < y0 + size; y++) {
		for (int x = x0; x < x0 + size; x++) {
			if (grid.cell(x, y)->_flags & kCellValid) {
				CellPos pos;

				pos._x = x;
				pos._y = y;
				object._cells.push_back(pos);
			}
		}
	}
}

void printFunds(const char *test, int day, const Funds &funds) {
	debug("DT %s funds %d %d %d %d %d %d %d %d %d", test, day, funds.get(1), funds.get(2), funds.get(3), funds.get(4), funds.get(5), funds.get(6), funds.get(7), funds.get(8));
}

// the game of the map objects: the data, the grid, the funds and the clock
struct World {
	Game _game;
	IniFile _geo;
	ResourceMaps _maps;
	Grid _grid;
	Funds _funds;
	DealTable _table;
	Equipment _equipment;
	MiscConstants _misc;
	HiResTimer _timer;
	GameClock::Host _clockHost;
	GameClock _calendar;
	EventQueue _events;
	LcgRandom _rng;
	Common::ScopedPtr<MapObjects> _objects;

	World(uint32 seed) : _maps(&_game._res), _grid(&_game._math), _calendar(&_timer, &_game._res, &_clockHost), _rng(seed) {
	}

	bool init(bool messages) {
		IniFile finance;
		IniFile dealsCod;
		IniFile equipCod;
		IniFile scenario;
		Common::Path geoPath;

		if (!_game.load() || !loadCod(_game._res, "finance.cod", finance) || !loadCod(_game._res, "deals.cod", dealsCod) || !loadCod(_game._res, "equip.cod", equipCod) ||
			!loadCod(_game._res, "scenario.cod", scenario) || !_game._res.folders().find("geo.ini", geoPath) || !_geo.load(geoPath))
			return false;

		if (!_grid.init(_maps))
			return false;

		_funds.loadInitial(finance, 1);
		_table.load(dealsCod);
		_equipment.load(equipCod, 1);
		_misc.load(scenario);
		_timer.setManual(true);
		_calendar.reset();
		_calendar.setSpeed(4);
		_calendar.addListener(&_grid);

		MapObjects::Env env;

		env._grid = &_grid;
		env._math = &_game._math;
		env._funds = &_funds;
		env._deals = &_table;
		env._equipment = &_equipment;
		env._clock = &_calendar;
		env._events = &_events;
		env._misc = &_misc;
		env._random = &_rng;
		env._maps = &_maps;
		env._messages = messages;
		_objects.reset(new MapObjects(env));
		_objects->load(_geo);

		return true;
	}

	// a day: the calendar, the grid on the decades, the objects
	void day() {
		_timer.advanceManual(20);
		_timer.update();
		_calendar.tick();
		_objects->tick();
	}
};

void runObjects(Counter &count, const char *test, bool messages) {
	World world(5);

	check(count, world.init(messages), "the game data loads");

	Grid &grid = world._grid;
	Funds &funds = world._funds;
	GameClock &calendar = world._calendar;
	EventQueue &events = world._events;
	MapObjects &objects = *world._objects;
	EventHost host;

	host._test = test;
	host._clock = &calendar;
	debug("DT %s count %u", test, objects.size());

	for (uint i = 0; i < objects.size(); i++)
		printObject(test, "obj", i, *objects.at(i));

	objects.tick();

	for (uint i = 0; i < objects.size(); i++)
		printObject(test, "t0", i, *objects.at(i));

	dumpStage(test, "t0", grid);

	objects.at(0)->setFlags(0x100000 | 0x2000000);
	objects.at(1)->setFlags(0x80000 | 0x200000 | 0x800);
	objects.at(2)->setFlags(0x10000000);
	objects.at(3)->setFlags(0x400000 | 0x4000000);
	objects.at(22)->setFlags(0x10000);
	objects.at(32)->setFlags(0x10000);
	objects.at(62)->setFlags(0x10000);
	blockCells(*objects.at(32), grid, 20, 10, 10);
	blockCells(*objects.at(62), grid, 30, 30, 5);
	objects.at(62)->setCellFlags(0x40);
	objects.at(62)->recalcUpkeep();

	for (int day = 1; day <= 1500; day++) {
		world.day();

		while (!events.empty())
			events.process(host);

		if (day % 250 == 0) {
			printFunds(test, day, funds);

			for (int i = 0; i < 4; i++)
				printObject(test, "v", i, *objects.at(i));

			printObject(test, "r", 22, *objects.at(22));
			printObject(test, "p", 32, *objects.at(32));
			printObject(test, "f", 62, *objects.at(62));
		}

		if (day == 700) {
			objects.at(1)->setFlags(0x10000);
			objects.at(1)->_profitDate = calendar.totalDays() - 400;
			objects.at(2)->setFlags(0x10000000);
			objects.at(2)->snapshotAliveDate();
			funds.subtract(Funds::kPoachers, funds.get(Funds::kPoachers) - 50);
			funds.subtract(Funds::kFodder, funds.get(Funds::kFodder) - 30);
			funds.subtract(Funds::kCommon, funds.get(Funds::kCommon) - 40);
		}
	}

	dumpStage(test, "end", grid);

	Common::MemoryWriteStreamDynamic out(DisposeAfterUse::YES);

	objects.save(out);
	debug("DT %s saved %u", test, (uint)out.size());
}

void printStart(const char *test, const char *label, bool result, const Fire::Start &event) {
	debug("DT %s %s %d %d %d %d %d %d", test, label, result ? 1 : 0, event._mode, event._x, event._y, event._chosen, event._stay);
}

void testFire(Counter &count, const char *test) {
	World world(11);

	check(count, world.init(false), "the game data loads");

	Grid &grid = world._grid;
	MapObjects &objects = *world._objects;
	Fire fire(&objects, &world._rng);

	world.day();

	for (int i = 0; i < Grid::kCells; i++) {
		Cell *c = grid.cell(i % Grid::kSize, i / Grid::kSize);

		if ((c->_flags & kCellValid) && (i % Grid::kSize + i / Grid::kSize) % 2 == 0)
			c->_flags |= kCellStatusA;
	}

	// the cells of the overflow zones
	for (int y = 20; y < 36; y++) {
		for (int x = 30; x < 46; x++) {
			Cell *c = grid.cell(x, y);

			if (!(c->_flags & kCellValid))
				continue;

			if ((x + y) % 3 == 0)
				c->_flags |= kCellOverflowMusk;

			if ((x * y) % 5 == 0)
				c->_flags |= kCellOverflowRoe;

			if ((x + 2 * y) % 7 == 0)
				c->_flags |= kCellOverflowDeer;
		}
	}

	debug("DT %s target %d", test, fire.hasTarget() ? 1 : 0);
	fire.findTarget();
	printObject(test, "e", 60, *objects.at(60));
	debug("DT %s param %08x", test, (uint32)objects.at(60)->_param);

	Fire::Start first;

	first._mode = 1;
	printStart(test, "s1", fire.start(first), first);
	fire.spread(first);
	printObject(test, "f", 52, *objects.at(52));

	for (int day = 1; day <= 320; day++) {
		world.day();

		if (day == 100) {
			fire.applyEpizootic();
			dumpStage(test, "ea", grid);
		}

		if (day == 1 || day == 151 || day == 301) {
			const Common::String stage = Common::String::format("d%d", day);

			printObject(test, "e", 60, *objects.at(60));
			printObject(test, "f", 52, *objects.at(52));
			dumpStage(test, stage.c_str(), grid);
		}
	}

	// a fire team stops the spread after a cell, a third fire stays on its cell
	objects.at(29)->setFlags(MapObject::kRunning);

	Fire::Start second;

	second._mode = 2;
	printStart(test, "s2", fire.start(second), second);
	printStart(test, "s2", fire.start(second), second);
	fire.spread(second);
	printObject(test, "f", 53, *objects.at(53));

	objects.at(29)->clearFlags(MapObject::kRunning);

	Fire::Start third;

	third._mode = 1;
	third._stay = 1;
	printStart(test, "s3", fire.start(third), third);
	fire.spread(third);
	printObject(test, "f", 54, *objects.at(54));

	Fire::Start fourth;

	fourth._mode = 2;
	printStart(test, "s4", fire.start(fourth), fourth);
	fire.spread(fourth);
	printObject(test, "f", 55, *objects.at(55));

	for (int day = 321; day <= 700; day++) {
		world.day();

		if (day == 322 || day == 475 || day == 640) {
			const Common::String stage = Common::String::format("d%d", day);

			for (int i = 52; i < 56; i++)
				printObject(test, "f", i, *objects.at(i));

			dumpStage(test, stage.c_str(), grid);
		}
	}
}

// the screens of the scenario events: every third answer is no
struct ScenarioHost : public EventQueue::Host {
	const char *_test = nullptr;
	const GameClock *_clock = nullptr;
	int _shown = 0;

	bool adviserActive(int adviser) override {
		return true;
	}

	void showMessage(const Event &event, const EventInfo &info) override {
		debug("DT %s event %d %d %d %d %d %d %d %d %d %d", _test, _clock->totalDays(), event._id, event._param, event._answer ? 1 : 0, event._price, event._mems,
			event._count, event._members, event._goal, event._deal);

		if (event._answer)
			*event._answer = _shown++ % 3 != 0 ? 1 : 0;
	}

	void showScreen(const Event &event, const EventInfo &info) override {
		debug("DT %s screen %d %d", _test, _clock->totalDays(), event._id);
	}

	void startClient(int game) override {
		debug("DT %s client %d %d", _test, _clock->totalDays(), game);
	}
};

void printScenario(const char *test, int day, const ScenarioEvents &scenario) {
	Common::MemoryWriteStreamDynamic out(DisposeAfterUse::YES);
	Common::String line;

	scenario.save(out);

	for (uint i = 0; i + 4 <= out.size(); i += 4)
		line += Common::String::format(" %d", (int32)READ_LE_UINT32(out.getData() + i));

	debug("DT %s state %d%s", test, day, line.c_str());
}

void testScenario(Counter &count, const char *test) {
	World world(3);
	IniFile scenarioCod;

	check(count, world.init(false), "the game data loads");
	check(count, loadCod(world._game._res, "scenario.cod", scenarioCod), "scenario.cod loads");

	Fire fire(world._objects.get(), &world._rng);
	LeoStatus leo;

	world._grid.addObserver(&leo);
	leo.reset(world._grid);

	ScenarioEvents::Env env;

	env._clock = &world._calendar;
	env._objects = world._objects.get();
	env._funds = &world._funds;
	env._events = &world._events;
	env._fire = &fire;
	env._leo = &leo;
	env._math = &world._game._math;
	env._grid = &world._grid;
	env._deals = &world._table;
	env._random = &world._rng;

	ScenarioEvents scenario(env);
	ScenarioHost host;

	scenario.load(scenarioCod);
	host._test = test;
	host._clock = &world._calendar;
	world._funds.add(Funds::kMembers, 50000);
	printScenario(test, 0, scenario);

	for (int day = 1; day <= 10950; day++) {
		world.day();
		scenario.tick();

		while (!world._events.empty())
			world._events.process(host);

		if (day == 2000)
			world._funds.subtract(Funds::kMembers, world._funds.get(Funds::kMembers) - 20000);

		if (day == 5000)
			world._funds.add(Funds::kMembers, 80000);

		if (day == 7000)
			world._funds.subtract(Funds::kMembers, world._funds.get(Funds::kMembers) - 10);

		if (day % 1000 == 0 || day == 10950) {
			printScenario(test, day, scenario);
			debug("DT %s funds %d %d %d", test, day, world._funds.get(Funds::kMembers), world._funds.get(Funds::kCommon));
		}
	}

	Common::MemoryWriteStreamDynamic saved(DisposeAfterUse::YES);
	Common::MemoryWriteStreamDynamic again(DisposeAfterUse::YES);

	scenario.save(saved);
	check(count, saved.size() == 140, "the scenario state is 140 bytes");

	Common::MemoryReadStream in(saved.getData(), saved.size());
	ScenarioEvents copy(env);

	copy.load(in);
	copy.save(again);
	check(count, again.size() == saved.size() && !memcmp(again.getData(), saved.getData(), saved.size()), "the scenario state loads back");

	dumpStage(test, "end", world._grid);
	debug("DT %s leo %08x", test, bitsOf(leo.base()));

	for (int i = 52; i < 60; i++)
		printObject(test, "f", i, *world._objects->at(i));

	for (int i = 60; i < 62; i++)
		printObject(test, "o", i, *world._objects->at(i));

	for (int i = 0; i < 13; i++)
		printObject(test, "v", i, *world._objects->at(i));

	printObject(test, "g", 30, *world._objects->at(30));
	printObject(test, "g", 31, *world._objects->at(31));
}

// the dialogs of the deals: the costs are the ones of the table, the deal is only written down
struct OfficeHost : public AdviserHost {
	const char *_test = nullptr;
	const GameClock *_clock = nullptr;
	Funds *_funds = nullptr;
	DealTable *_table = nullptr;

	void computeCosts(int deal) override {
		const DealInfo *info = _table->find(deal);

		_funds->add(Funds::kPendingOnce, info->_onceCost);
		_funds->add(Funds::kPendingUnit, 0);
		_funds->add(Funds::kPendingYear, info->_yearCost);
	}

	void applyDeal(int deal) override {
		debug("DT %s apply %d %d", _test, _clock->totalDays(), deal);
	}

	void selectDeal(int deal) override {
		debug("DT %s select %d %d", _test, _clock->totalDays(), deal);
	}
};

void printOffice(const char *test, int day, const AdviserOffice &office, const Funds &funds) {
	Common::MemoryWriteStreamDynamic out(DisposeAfterUse::YES);
	Common::String line;

	office.save(out);

	for (uint i = 0; i + 4 <= out.size(); i += 4)
		line += Common::String::format(" %d", (int32)READ_LE_UINT32(out.getData() + i));

	debug("DT %s state %d%s", test, day, line.c_str());
	debug("DT %s funds %d %d %d %d %d %d %d", test, day, funds.get(1), funds.get(2), funds.get(3), funds.get(4), funds.get(5), funds.get(6));
}

void testOffice(Counter &count, const char *test) {
	World world(7);
	IniFile fundsCod;
	IniFile dealsCod;
	IniFile officeCod;

	check(count, world.init(false), "the game data loads");
	check(count, loadCod(world._game._res, "funds.cod", fundsCod) && loadCod(world._game._res, "deals.cod", dealsCod) && loadCod(world._game._res, "office.cod", officeCod),
		"the cod files load");

	Sink sink;
	FundRecords records(&world._funds, &world._rng, &sink);
	Deals deals(&world._funds, &world._rng);
	ScenarioState scenario;

	records.load(fundsCod);
	deals.load(dealsCod);
	scenario.setEnv(&world._funds, world._objects.get(), &world._grid);

	OfficeHost host;
	AdviserOffice::Env env;

	host._test = test;
	host._clock = &world._calendar;
	host._funds = &world._funds;
	host._table = &world._table;
	env._clock = &world._calendar;
	env._funds = &world._funds;
	env._records = &records;
	env._deals = &deals;
	env._table = &world._table;
	env._events = &world._events;
	env._objects = world._objects.get();
	env._grid = &world._grid;
	env._scenario = &scenario;
	env._random = &world._rng;
	env._host = &host;
	env._messages = true;

	AdviserOffice office(env);
	ScenarioHost events;

	office.load(officeCod, 1);
	events._test = test;
	events._clock = &world._calendar;
	world._funds.add(Funds::kCommon, 300000);
	printOffice(test, 0, office, world._funds);

	for (int day = 1; day <= 10950; day++) {
		world.day();
		office.onDay();

		while (!world._events.empty())
			world._events.process(events);

		const int phase = day == 3650 ? AdviserState::kSolver : (day == 5000 ? AdviserState::kAdvise : (day == 7300 ? AdviserState::kInform : (day == 9000 ? AdviserState::kIdle : -1)));

		if (phase >= 0) {
			for (int i = 0; i < AdviserOffice::kAdvisers; i++)
				office.adviser(i)->setMode((AdviserState::Mode)phase);
		}

		if (day == 5200 || day == 7500) {
			for (int i = 0; i < AdviserOffice::kAdvisers; i++) {
				Adviser *adviser = office.adviser(i);

				adviser->textKey();

				for (uint j = 0; j < adviser->problemCount(); j++) {
					if (adviser->isAnswerAvailable(j)) {
						adviser->answer(j);
						debug("DT %s scenario %d %d %d %d %d %d %d", test, day, i, scenario._id, scenario._value28, scenario._value32, scenario._value36, scenario._value40);
					}
				}
			}
		}

		if (day % 500 == 0 || day == 10950)
			printOffice(test, day, office, world._funds);
	}

	debug("DT %s salary %d", test, office.yearlySalary());

	for (int i = 0; i < AdviserOffice::kAdvisers; i++) {
		Adviser *adviser = office.adviser(i);
		Common::String line = Common::String::format("DT %s adviser %d %d %d %d", test, i, adviser->mode(), adviser->salary(), adviser->problemCount());

		for (uint j = 0; j < adviser->problemCount(); j++)
			line += Common::String::format(" %s", adviser->problem(j)._key.c_str());

		debug("%s", line.c_str());
	}

	check(count, true, "the office runs");
}

void testScore(Counter &count, const char *test) {
	static const double kDays[4] = { 0.0, 365.0, 3650.0, 10950.0 };
	static const double kLeopards[3] = { 0.0, 10.0, 500.0 };
	static const double kRegions[3] = { 0.0, 12.5, 300.0 };
	static const float kRates[3] = { 0.5f, 1.0f, 2.5f };

	for (int difficulty = 0; difficulty < 4; difficulty++) {
		for (int d = 0; d < 4; d++) {
			for (int l = 0; l < 3; l++) {
				for (int r = 0; r < 3; r++) {
					for (int k = 0; k < 3; k++)
						debug("DT %s calc %d %d %d %d %d %d", test, difficulty, d, l, r, k, calcScore(difficulty, kDays[d], kLeopards[l], kRegions[r], kRates[k]));
				}
			}
		}
	}

	static const struct {
		const char *_name;
		int _score;
	} adds[] = {
		{ "Anna", 100 }, { "Boris", 50 }, { "Vera", 300 }, { "Gleb", 50 }, { "Dina", 400 }, { "Egor", 20 }, { "Zoya", 500 }, { "Ivan", 500 }, { "Kate", 0 }, { "Lev", 450 },
		{ "Mila", 100 }, { "Nina", 1 }
	};

	HighScores scores;
	IniFile ini;
	Common::String saved;

	for (uint i = 0; i < ARRAYSIZE(adds); i++) {
		scores.add(adds[i]._name, adds[i]._score);

		Common::String line;

		for (int j = 0; j < HighScores::kEntries; j++)
			line += Common::String::format(" %d:%s:%d", scores.entry(j)._busy ? 1 : 0, scores.entry(j)._name.c_str(), scores.entry(j)._score);

		debug("DT %s add %d%s", test, i, line.c_str());
		saved = scores.text();
	}

	debug("DT %s text %u", test, saved.size());

	ini.setText(saved);

	HighScores again;

	again.load(ini);
	check(count, again.text() == saved, "the table loads back");
	check(count, saved.size() > 0, "the table has a text");
}

// the screens of the model show nothing, the saved game keeps a marker for each part
struct ModelHost : public GameModel::Host, public EndCheck::Host, public AdviserHost {
	int _ended = 0;
	int _shown = 0;

	bool adviserActive(int adviser) override {
		return true;
	}

	void showMessage(const Event &event, const EventInfo &info) override {
		_shown++;

		if (event._answer)
			*event._answer = _shown % 3 != 0 ? 1 : 0;
	}

	void showScreen(const Event &event, const EventInfo &info) override {
		_shown++;
	}

	void startClient(int game) override {
		_shown++;
	}

	void endGame(int kind) override {
		_ended = kind;
	}

	void updateMapView() override {
	}

	void savePart(Part part, Common::WriteStream &stream) override {
		stream.writeSint32LE(100 + part);
	}

	void loadPart(Part part, Common::ReadStream &stream) override {
		if (stream.readSint32LE() != 100 + part)
			warning("agmodel_game: the part %d of the saved game is wrong", part);
	}

	void computeCosts(int deal) override {
	}

	void applyDeal(int deal) override {
	}

	void selectDeal(int deal) override {
	}
};

uint32 runGame(Counter &count, const char *test, uint &size) {
	World world(11);
	IniFile fundsCod;
	IniFile dealsCod;
	IniFile officeCod;
	IniFile scenarioCod;

	check(count, world.init(false), "the game data loads");
	check(count, loadCod(world._game._res, "funds.cod", fundsCod) && loadCod(world._game._res, "deals.cod", dealsCod) && loadCod(world._game._res, "office.cod", officeCod) &&
		loadCod(world._game._res, "scenario.cod", scenarioCod), "the cod files load");

	ModelHost host;
	LeoStatus leo;
	YearData year(&world._calendar, &world._grid, &leo, &world._funds);
	FundRecords records(&world._funds, &world._rng, nullptr);
	Deals deals(&world._funds, &world._rng);
	ScenarioState state;
	EndCheck end(&host);

	world._grid.addObserver(&leo);
	world._calendar.addListener(&year);
	leo.reset(world._grid);
	records.load(fundsCod);
	deals.load(dealsCod);
	state.setEnv(&world._funds, world._objects.get(), &world._grid);

	AdviserOffice::Env officeEnv;

	officeEnv._clock = &world._calendar;
	officeEnv._funds = &world._funds;
	officeEnv._records = &records;
	officeEnv._deals = &deals;
	officeEnv._table = &world._table;
	officeEnv._events = &world._events;
	officeEnv._objects = world._objects.get();
	officeEnv._grid = &world._grid;
	officeEnv._scenario = &state;
	officeEnv._random = &world._rng;
	officeEnv._host = &host;
	officeEnv._messages = true;

	AdviserOffice office(officeEnv);

	office.load(officeCod, 1);

	Fire fire(world._objects.get(), &world._rng);
	ScenarioEvents::Env scenarioEnv;

	scenarioEnv._clock = &world._calendar;
	scenarioEnv._objects = world._objects.get();
	scenarioEnv._funds = &world._funds;
	scenarioEnv._events = &world._events;
	scenarioEnv._fire = &fire;
	scenarioEnv._leo = &leo;
	scenarioEnv._math = &world._game._math;
	scenarioEnv._grid = &world._grid;
	scenarioEnv._deals = &world._table;
	scenarioEnv._random = &world._rng;

	ScenarioEvents scenario(scenarioEnv);

	scenario.load(scenarioCod);

	GameModel::Parts parts;

	parts._clock = &world._calendar;
	parts._grid = &world._grid;
	parts._leo = &leo;
	parts._objects = world._objects.get();
	parts._funds = &world._funds;
	parts._year = &year;
	parts._office = &office;
	parts._state = &state;
	parts._scenario = &scenario;
	parts._records = &records;
	parts._deals = &deals;
	parts._end = &end;
	parts._events = &world._events;
	parts._misc = &world._misc;

	GameModel model(parts, &host);

	world._funds.add(Funds::kCommon, 100000);

	for (int day = 0; day < 2000; day++) {
		world._timer.advanceManual(20);
		world._timer.update();
		model.update();
	}

	Common::MemoryWriteStreamDynamic out(DisposeAfterUse::YES);

	model.save(out);

	Common::MemoryReadStream in(out.getData(), out.size());

	model.load(in);
	check(count, in.pos() == (int64)in.size(), "the saved game is read to its end");

	// loading sets the clock speed and the days of the advisers: a second round changes nothing
	Common::MemoryWriteStreamDynamic again(DisposeAfterUse::YES);

	model.save(again);

	Common::MemoryReadStream in2(again.getData(), again.size());

	model.load(in2);

	Common::MemoryWriteStreamDynamic third(DisposeAfterUse::YES);

	model.save(third);
	check(count, again.size() == out.size(), "the saved game keeps its size");
	check(count, third.size() == again.size() && !memcmp(third.getData(), again.getData(), again.size()), "the saved game loads back");

	uint32 hash = 5381;

	for (uint i = 0; i < out.size(); i++)
		hash = hash * 33 + out.getData()[i];

	size = out.size();
	debug("DT %s saved %u hash %08x events %d ended %d", test, size, hash, host._shown, host._ended);
	return hash;
}

void testGame(Counter &count, const char *test) {
	uint first = 0;
	uint second = 0;
	const uint32 a = runGame(count, test, first);
	const uint32 b = runGame(count, test, second);

	check(count, a == b && first == second, "the game is repeatable");
}

void testObjects(Counter &count, const char *test) {
	runObjects(count, test, false);
	runObjects(count, test, true);
}

} // namespace

bool selfTestAnigamesModel(const Common::String &what) {
	Counter count;

	if (what == "agmodel_math")
		testMath(count, "agmodel_math");
	else if (what == "agmodel_grid")
		testGrid(count, "agmodel_grid");
	else if (what == "agmodel_funds")
		testFunds(count, "agmodel_funds");
	else if (what == "agmodel_end")
		testEnd(count, "agmodel_end");
	else if (what == "agmodel_scenario")
		testScenario(count, "agmodel_scenario");
	else if (what == "agmodel_office")
		testOffice(count, "agmodel_office");
	else if (what == "agmodel_score")
		testScore(count, "agmodel_score");
	else if (what == "agmodel_game")
		testGame(count, "agmodel_game");
	else if (what == "agmodel_fire")
		testFire(count, "agmodel_fire");
	else if (what == "agmodel_objects")
		testObjects(count, "agmodel_objects");
	else
		return false;

	debug("DT %s checks %u failed %u", what.c_str(), count._done, count._failed);

	return true;
}

} // namespace DT
} // namespace NGI
