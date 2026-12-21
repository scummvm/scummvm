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

#ifndef NGI_ANIGAMES_MODEL_STATUS_H
#define NGI_ANIGAMES_MODEL_STATUS_H

#include "common/array.h"
#include "common/stream.h"

#include "ngi/adv/anigames/model/funds.h"
#include "ngi/adv/anigames/model/gameclock.h"
#include "ngi/adv/anigames/model/grid.h"

namespace NGI {

namespace AniGames {

class IniFile;
class MapObjects;

// The numbers of scenario.cod [misc] (Scenario_loadCod 4351A0, table off_46FD9C)
struct MiscConstants {
	int _eviAliveDays = 0;
	int _reiCloseDays = 0;
	int _payDealsDays = 0;
	int _ecoWaitDays = 0;
	int _bonusWaitDays = 0;
	float _leoSuccess = 0;
	float _leoLoss = 0;
	float _leoUssuri = 0;
	float _leoCritical = 0;
	float _rate = 0;

	void load(const IniFile &scenario);
};

// The leopards of the game (LeoStatus 482CD8): the ones the player holds and the ones of the map
class LeoStatus : public Grid::Observer {
public:
	class Observer {
	public:
		virtual ~Observer() {}

		virtual void onLeoChanged(const LeoStatus *status) = 0;
	};

	LeoStatus() {}

	void addObserver(Observer *observer) { _observers.push_back(observer); }

	// LeoStatus_getTotal (422260), LeoStatus_getBase (422270)
	double total() const { return (double)_grid + _base; }
	float base() const { return _base; }
	// LeoStatus_add (422280)
	void add(int count);
	// LeoStatus_onGridChanged (4222D0)
	void onGridChanged(const Grid *grid) override;
	// LeoStatus_reset (422310)
	void reset(const Grid &grid);
	// LeoStatus_ageTick (422390)
	void ageTick(int day, const MiscConstants &misc);
	// LeoStatus_regionTotal (439AF0): the cells of the Ussuri region
	double regionTotal(const Grid &grid) const;
	// LeoStatus_serialize (422360)
	void save(Common::WriteStream &stream) const;
	void load(Common::ReadStream &stream);

private:
	void notify();

	float _base = 4.0f;
	float _grid = 0;
	int _stamp = 0;
	Common::Array<Observer *> _observers;
};

// The check of the end of the game (EndCheck 482C80, ctor 44CEF0)
class EndCheck {
public:
	class Host {
	public:
		virtual ~Host() {}

		// StateMachine_set (5, kind): 9 the leopards are saved, 10 lost, 11 the years are over
		virtual void endGame(int kind) = 0;
	};

	enum Kind {
		kSaved = 9,
		kLost = 10,
		kTimeOver = 11
	};

	explicit EndCheck(Host *host) : _host(host) {}

	// EndCheck_reset (44CF40)
	void reset() {
		_lastDay = 0;
		_done = false;
	}

	// EndCheck_onDay (44CF50)
	void onDay(const GameClock &clock, const LeoStatus &leo, const Grid &grid, const MiscConstants &misc);
	// EndCheck_serialize (44D080)
	void save(Common::WriteStream &stream) const;
	void load(Common::ReadStream &stream);

	bool done() const { return _done; }

private:
	Host *_host;
	int _lastDay = 0;
	bool _done = false;
};

// Score_calc (44DC60): difficulty is the mode of the game, 0 to 2
int calcScore(int difficulty, double days, double leopards, double region, float rate);

// The state of the scenario that runs (ScenarioState 482CA4, ctor 42CDA0)
class ScenarioState {
public:
	class Observer {
	public:
		virtual ~Observer() {}

		virtual void onScenarioChanged(const ScenarioState *state) = 0;
	};

	void addObserver(Observer *observer) { _observers.push_back(observer); }

	// begin and end clear the selection, the marks and the pending costs
	void setEnv(Funds *funds, MapObjects *objects, Grid *grid) {
		_funds = funds;
		_objects = objects;
		_grid = grid;
	}

	// ScenarioState_reset (42D010)
	void reset();
	// ScenarioState_begin (42CEF0), ScenarioState_end (42CF30)
	void begin(int id);
	void end();
	// ScenarioState_serialize (42CF80)
	void save(Common::WriteStream &stream) const;
	void load(Common::ReadStream &stream);

	// the byte +12: a scenario event holds the clock
	bool _running = false;
	// +16: the scenario that runs, -1 none
	int _id = -1;
	// +20, +28, +32, +36 and the byte +24: the answers of the dialogs
	int _value20 = 0;
	bool _flag24 = false;
	int _value28 = 0;
	int _value32 = 0;
	int _value36 = 0;
	// +40: the account of the fund that a deal of the funds uses, it is not saved
	int _value40 = 0;

private:
	void clearSelection();
	void notify();

	Common::Array<Observer *> _observers;
	Funds *_funds = nullptr;
	MapObjects *_objects = nullptr;
	Grid *_grid = nullptr;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
