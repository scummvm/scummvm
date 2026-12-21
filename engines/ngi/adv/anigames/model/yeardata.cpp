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

#include "ngi/adv/anigames/model/yeardata.h"

namespace NGI {

namespace AniGames {

YearData::YearData(const GameClock *clock, const Grid *grid, const LeoStatus *leo, const Funds *funds) : _clock(clock), _grid(grid), _leo(leo), _funds(funds) {
	_records.resize(kRecords);
	clear();
}

// YearData_clear (4202E0)
void YearData::clear() {
	for (uint i = 0; i < _records.size(); i++)
		_records[i] = Record();

	for (int i = 0; i < kYears; i++)
		_yearStart[i] = -1;

	_log.clear();
}

// YearData_reset (4205E0)
void YearData::reset() {
	clear();
	_yearStart[_clock->year()] = _clock->decade();
	record();
}

// YearData_record (420370)
void YearData::record() {
	Record &r = _records[_clock->decade()];
	const GridTotals &totals = _grid->totals();

	r._leopards = (float)_leo->total();
	r._prey[0] = totals._sum[0];
	r._prey[1] = totals._sum[1];
	r._prey[2] = totals._sum[2];

	for (int i = 0; i < 8; i++)
		r._accounts[i] = (float)_funds->get(i + 1);
}

// YearData_onClockEvent (4204F0)
void YearData::onClockEvent(GameClock *clock, int events) {
	if (events & GameClock::kYear)
		_yearStart[clock->year()] = clock->decade();

	if (events & GameClock::kDecade)
		record();
}

// YearData_sumDecades (420570)
int YearData::sumDecades(int first, int last) const {
	int sum = 0;

	for (int year = first; year <= last; year++) {
		if (_yearStart[year] == -1)
			break;

		int next = year + 1 < kYears ? _yearStart[year + 1] : -1;

		if (next == -1)
			next = _clock->decade() + 1;

		sum += next - _yearStart[year];
	}

	return sum;
}

// YearData_logPeriodEvent (420790)
void YearData::logPeriodEvent(const ScenarioState &scenario, Funds *funds) {
	LogEntry entry;

	entry._day = (byte)_clock->day();
	entry._month = (byte)_clock->month();
	entry._year = (byte)_clock->year();
	entry._scenario = (byte)scenario._id;
	entry._once = funds->lastOnce();
	entry._unit = funds->lastUnit();
	entry._answer28 = (byte)scenario._value28;
	entry._answer32 = scenario._value32;
	entry._answer36 = scenario._value36;
	_log.push_back(entry);
	funds->resetLast();
}

// YearData_serialize (420640)
void YearData::save(Common::WriteStream &stream) const {
	for (uint i = 0; i < _records.size(); i++) {
		const Record &r = _records[i];

		stream.writeFloatLE(r._leopards);

		for (int j = 0; j < 3; j++)
			stream.writeFloatLE(r._prey[j]);

		for (int j = 0; j < 8; j++)
			stream.writeFloatLE(r._accounts[j]);
	}

	for (int i = 0; i < kYears; i++)
		stream.writeSint32LE(_yearStart[i]);

	stream.writeSint32LE(_log.size());

	for (uint i = 0; i < _log.size(); i++) {
		const LogEntry &e = _log[i];

		stream.writeByte(e._day);
		stream.writeByte(e._month);
		stream.writeByte(e._year);
		stream.writeByte(e._scenario);
		stream.writeSint32LE(e._once);
		stream.writeSint32LE(e._unit);
		stream.writeByte(e._answer28);
		stream.writeByte(0);
		stream.writeByte(0);
		stream.writeByte(0);
		stream.writeSint32LE(e._answer32);
		stream.writeSint32LE(e._answer36);
	}
}

void YearData::load(Common::ReadStream &stream) {
	for (uint i = 0; i < _records.size(); i++) {
		Record &r = _records[i];

		r._leopards = stream.readFloatLE();

		for (int j = 0; j < 3; j++)
			r._prey[j] = stream.readFloatLE();

		for (int j = 0; j < 8; j++)
			r._accounts[j] = stream.readFloatLE();
	}

	for (int i = 0; i < kYears; i++)
		_yearStart[i] = stream.readSint32LE();

	const int count = stream.readSint32LE();

	_log.clear();

	for (int i = 0; i < count; i++) {
		LogEntry e;

		e._day = stream.readByte();
		e._month = stream.readByte();
		e._year = stream.readByte();
		e._scenario = stream.readByte();
		e._once = stream.readSint32LE();
		e._unit = stream.readSint32LE();
		e._answer28 = stream.readByte();
		stream.readByte();
		stream.readByte();
		stream.readByte();
		e._answer32 = stream.readSint32LE();
		e._answer36 = stream.readSint32LE();
		_log.push_back(e);
	}
}

} // End of namespace AniGames

} // End of namespace NGI
