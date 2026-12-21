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

#ifndef NGI_ANIGAMES_MODEL_YEARDATA_H
#define NGI_ANIGAMES_MODEL_YEARDATA_H

#include "common/array.h"
#include "common/stream.h"

#include "ngi/adv/anigames/model/funds.h"
#include "ngi/adv/anigames/model/gameclock.h"
#include "ngi/adv/anigames/model/grid.h"
#include "ngi/adv/anigames/model/status.h"

namespace NGI {

namespace AniGames {

// The statistics for the report: a record of every decade, the decade of each year, the event log
class YearData : public GameClock::Listener {
public:
	enum {
		kRecords = 1096,
		kYears = 32
	};

	// the numbers of a decade (48 bytes): the leopards, the three prey, the eight accounts
	struct Record {
		float _leopards = 0;
		float _prey[3] = { 0, 0, 0 };
		float _accounts[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };

		// the numbers in the order of the record: the leopards, the three prey, the eight accounts
		float field(int index) const {
			if (index == 0)
				return _leopards;

			return index < 4 ? _prey[index - 1] : _accounts[index - 4];
		}
	};

	// an event that changed the budget (24 bytes, YearData_logPeriodEvent 420790)
	struct LogEntry {
		byte _day = 0;
		byte _month = 0;
		byte _year = 0;
		byte _scenario = 0;
		int _once = 0;
		int _unit = 0;
		byte _answer28 = 0;
		int _answer32 = 0;
		int _answer36 = 0;
	};

	YearData(const GameClock *clock, const Grid *grid, const LeoStatus *leo, const Funds *funds);

	// YearData_clear (4202E0), YearData_reset (4205E0)
	void clear();
	void reset();
	// YearData_record (420370)
	void record();
	// YearData_onClockEvent (4204F0)
	void onClockEvent(GameClock *clock, int events) override;
	// YearData_getRecord (420550), YearData_getYearStart (4205D0), YearData_sumDecades (420570)
	const Record &getRecord(int decade) const { return _records[decade]; }
	int yearStart(int year) const { return _yearStart[year]; }
	int sumDecades(int first, int last) const;
	// YearData_logPeriodEvent (420790)
	void logPeriodEvent(const ScenarioState &scenario, Funds *funds);
	const Common::Array<LogEntry> &log() const { return _log; }
	// YearData_serialize (420640)
	void save(Common::WriteStream &stream) const;
	void load(Common::ReadStream &stream);

private:
	const GameClock *_clock;
	const Grid *_grid;
	const LeoStatus *_leo;
	const Funds *_funds;
	Common::Array<Record> _records;
	int _yearStart[kYears];
	Common::Array<LogEntry> _log;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
