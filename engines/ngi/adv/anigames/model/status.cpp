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

#include "ngi/adv/anigames/inifile.h"
#include "ngi/adv/anigames/model/fpu.h"
#include "ngi/adv/anigames/model/mapobjects.h"
#include "ngi/adv/anigames/model/status.h"

namespace NGI {

namespace AniGames {

// Scenario_loadCod (4351A0)
void MiscConstants::load(const IniFile &scenario) {
	_eviAliveDays = 365 * scenario.getInt("misc", "evi_alive");
	_reiCloseDays = 365 * scenario.getInt("misc", "rei_close");
	_payDealsDays = 30 * scenario.getInt("misc", "pay_deals");
	_ecoWaitDays = 365 * scenario.getInt("misc", "eco_wait");
	_bonusWaitDays = scenario.getInt("misc", "bon_wait");
	_leoSuccess = scenario.getFloat("misc", "leo_suc");
	_leoLoss = scenario.getFloat("misc", "leo_los");
	_leoUssuri = scenario.getFloat("misc", "leo_ussur");
	_leoCritical = scenario.getFloat("misc", "leo_crtcl");
	_rate = scenario.getFloat("misc", "k_rate");
}

void LeoStatus::notify() {
	for (uint i = 0; i < _observers.size(); i++)
		_observers[i]->onLeoChanged(this);
}

// LeoStatus_add (422280)
void LeoStatus::add(int count) {
	_base = (float)((double)count + _base);

	if (_base < 0.0f)
		_base = 0;

	notify();
}

// LeoStatus_onGridChanged (4222D0)
void LeoStatus::onGridChanged(const Grid *grid) {
	if (grid->leopards() != _grid) {
		_grid = grid->leopards();
		notify();
	}
}

// LeoStatus_reset (422310)
void LeoStatus::reset(const Grid &grid) {
	_base = 4.0f;
	_stamp = 0;

	if (grid.leopards() != _grid) {
		_grid = grid.leopards();
		notify();
	}
}

// LeoStatus_ageTick (422390)
void LeoStatus::ageTick(int day, const MiscConstants &misc) {
	if (!(_grid < misc._leoCritical) || _base == 0.0f || day - _stamp <= misc._bonusWaitDays)
		return;

	_stamp = day;
	_base = (float)((double)_base - 1.0);

	if (_base < 0.0f)
		_base = 0;

	notify();
}

// LeoStatus_regionTotal (439AF0)
double LeoStatus::regionTotal(const Grid &grid) const {
	double sum = 0.0;

	for (int y = 6; y < 14; y++) {
		for (int x = 55; x < 63; x++)
			sum = sum + grid.cell(x, y)->_leo[0];
	}

	if (grid.leopards() == 0.0f)
		return sum + 0.0;

	const float whole = (float)sum;
	const float part = (float)((double)_base * ((double)whole / grid.leopards()));

	return (double)whole + part;
}

// LeoStatus_serialize (422360)
void LeoStatus::save(Common::WriteStream &stream) const {
	stream.writeFloatLE(_base);
	stream.writeSint32LE(_stamp);
}

void LeoStatus::load(Common::ReadStream &stream) {
	_base = stream.readFloatLE();
	_stamp = stream.readSint32LE();
	notify();
}

// EndCheck_onDay (44CF50)
void EndCheck::onDay(const GameClock &clock, const LeoStatus &leo, const Grid &grid, const MiscConstants &misc) {
	if (_done)
		return;

	if (clock.totalDays() - _lastDay <= 20 && clock.year() < GameClock::kYears)
		return;

	_lastDay = clock.totalDays();

	if (leo.total() < misc._leoSuccess && leo.regionTotal(grid) < misc._leoUssuri) {
		if (leo.total() > misc._leoLoss) {
			if (clock.year() >= GameClock::kYears) {
				_done = true;
				_host->endGame(kTimeOver);
			}
		} else {
			_done = true;
			_host->endGame(kLost);
		}
	} else {
		_done = true;
		_host->endGame(kSaved);
	}
}

// EndCheck_serialize (44D080)
void EndCheck::save(Common::WriteStream &stream) const {
	stream.writeSint32LE(_lastDay);
	stream.writeByte(_done);
}

void EndCheck::load(Common::ReadStream &stream) {
	_lastDay = stream.readSint32LE();
	_done = stream.readByte() != 0;
}

// Score_calc (44DC60)
int calcScore(int difficulty, double days, double leopards, double region, float rate) {
	float factor = 0.0f;

	if (difficulty == 0)
		factor = 1.0f;
	else if (difficulty == 1)
		factor = 2.0f;
	else if (difficulty == 2)
		factor = 3.0f;

	const float part = (float)(leopards * (double)0.25f);
	const float sum = (float)(region + part);

	if (days == 0.0)
		return 0;

	return roundToInt((double)factor / days * sum * rate);
}

// ScenarioState_begin (42CEF0)
void ScenarioState::begin(int id) {
	_id = id;
	_running = true;
	_flag24 = true;
	notify();
	clearSelection();
}

// ScenarioState_reset (42D010)
void ScenarioState::reset() {
	_id = -1;
	_running = false;
	_value20 = 0xFF00000;
	_flag24 = false;
	_value28 = 0;
	_value32 = 0;
	_value36 = 0;
	notify();
}

// ScenarioState_end (42CF30)
void ScenarioState::end() {
	_running = false;
	notify();

	if (_funds)
		_funds->resetPending();

	clearSelection();
}

// MapObjects_clearSelection (4392F0), Grid_clearMarks (437290)
void ScenarioState::clearSelection() {
	if (_objects) {
		for (uint i = 0; i < _objects->size(); i++)
			_objects->at(i)->clearFlags(MapObject::kSelected);
	}

	if (_grid)
		_grid->clearMarks();
}

// ScenarioState_serialize (42CF80)
void ScenarioState::save(Common::WriteStream &stream) const {
	stream.writeByte(_running);
	stream.writeSint32LE(_id);
	stream.writeSint32LE(_value20);
	stream.writeByte(_flag24);
	stream.writeSint32LE(_value28);
	stream.writeSint32LE(_value32);
	stream.writeSint32LE(_value36);
}

void ScenarioState::load(Common::ReadStream &stream) {
	_running = stream.readByte() != 0;
	_id = stream.readSint32LE();
	_value20 = stream.readSint32LE();
	_flag24 = stream.readByte() != 0;
	_value28 = stream.readSint32LE();
	_value32 = stream.readSint32LE();
	_value36 = stream.readSint32LE();
	notify();
}

void ScenarioState::notify() {
	for (uint i = 0; i < _observers.size(); i++)
		_observers[i]->onScenarioChanged(this);
}

} // End of namespace AniGames

} // End of namespace NGI
