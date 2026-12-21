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

#include "ngi/adv/anigames/model/gameclock.h"
#include "ngi/adv/anigames/resources.h"

namespace NGI {

namespace AniGames {

// the seconds of a day for the speeds 0 to 4 (flt_46E338) and the days of the months (dword_46E360)
static const float kDayIntervals[] = { 0.0f, 2.0f, 1.0f, 0.5f, 0.02f };
static const int kMonthDays[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

GameClock::GameClock(HiResTimer *timer, Resources *resources, Host *host)
	: _timer(timer), _resources(resources), _host(host) {
}

void GameClock::notify(int events) {
	for (uint i = 0; i < _listeners.size(); i++)
		_listeners[i]->onClockEvent(this, events);
}

// formatDate (41F490)
Common::String GameClock::formatDate(int month, int year) const {
	static const char *const kMonthKeys[] = {
		"month_jan", "month_feb", "month_mar", "month_apr", "month_may", "month_jun",
		"month_jul", "month_aug", "month_sep", "month_oct", "month_nov", "month_dec"
	};

	if (month < 0 || month >= kMonths)
		return Common::String();

	Common::String name = _resources->getText(kMonthKeys[month]);

	return Common::String::format(_resources->getText("date_format").c_str(), year + 1, name.c_str());
}

// GameClock_setSpeed (41EFF0)
void GameClock::setSpeed(int speed) {
	if (_speed == speed || speed < 0 || speed > kMaxSpeed)
		return;

	_base = _timer->ticks();

	if (speed)
		_interval = kDayIntervals[speed];

	_speed = speed;
	_host->setStatus(_resources->getText(Common::String::format("txt_speed_%d", speed)));
	notify(kSpeed);
}

// GameClock_setDate (41F2C0)
void GameClock::update(int speed) {
	_dateText = formatDate(_month, _year);
	_base = _timer->ticks();

	setSpeed(_host->gameMode() ? speed : (int)kMaxSpeed);
	notify(kDay | kDecade | kMonth | kYear);
}

// GameClock_reset (41F470)
void GameClock::reset() {
	_year = _month = _decade = _day = _dayOfYear = _totalDays = _totalMonths = 0;
	update(0);
}

// GameClock_resume (41F2A0)
void GameClock::resume() {
	if (_pauseCount-- == 1)
		_base = _timer->ticks();
}

// GameClock_advanceDay (41F100)
void GameClock::advanceDay() {
	int events = kDay;

	_day++;
	_dayOfYear++;
	_totalDays++;

	if (_day >= kMonthDays[_month]) {
		_day -= kMonthDays[_month];
		_totalMonths++;
		_month++;
		events |= kMonth;
	}

	if (_month >= kMonths) {
		_year++;
		_dayOfYear = _day;
		_month = 0;

		if (_year >= kYears) {
			_day = 0;
			_month = 0;
			_year = kYears;
		}

		events |= kYear;
	}

	if (_totalDays % 10 == 0) {
		_decade++;
		events |= kDecade;
	}

	if (events & kMonth)
		_dateText = formatDate(_month, _year);

	notify(events);
}

// GameClock_tick (41F080)
void GameClock::tick() {
	if (_speed <= 0 || _speed > kMaxSpeed || _pauseCount > 0 || _year >= kYears)
		return;

	if ((double)(int64)(_timer->ticks() - _base) * _timer->scale() < _interval)
		return;

	if (_host->eventRunning())
		return;

	advanceDay();
	_base = _timer->ticks();
}

// GameClock_isDate (41F640)
bool GameClock::isDate(const GameDate &date) const {
	return date._year == _year && date._month == _month && date._day == _day;
}

// GameClock_serialize (41F5B0)
void GameClock::save(Common::WriteStream &stream) const {
	stream.writeSint32LE(_speed);
	stream.writeSint32LE(_year);
	stream.writeSint32LE(_month);
	stream.writeSint32LE(_decade);
	stream.writeSint32LE(_day);
	stream.writeSint32LE(_dayOfYear);
	stream.writeSint32LE(_totalDays);
	stream.writeSint32LE(_totalMonths);
}

void GameClock::load(Common::ReadStream &stream) {
	_speed = stream.readSint32LE();
	_year = stream.readSint32LE();
	_month = stream.readSint32LE();
	_decade = stream.readSint32LE();
	_day = stream.readSint32LE();
	_dayOfYear = stream.readSint32LE();
	_totalDays = stream.readSint32LE();
	_totalMonths = stream.readSint32LE();

	update(0);
}

} // End of namespace AniGames

} // End of namespace NGI
