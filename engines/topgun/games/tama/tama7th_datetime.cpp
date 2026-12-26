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

#include "common/system.h"
#include "common/textconsole.h"

#include "topgun/games/tama/tama7th.h"

namespace Topgun {

static const int32 kTama7thMonthMinutes[kTama7thMonthsPerYear + 1] = {
	0, 44640, 40320, 44640, 43200, 44640, 43200, 44640, 44640, 43200, 44640, 43200, 44640
};

void Tama7thPlugin::getLocalTime(TamaDateTime &time) const {
	TimeDate date;
	g_system->getTimeAndDate(date);

	time.year = (uint16)(date.tm_year + kTama7thTimeDateFirstYear);
	time.month = (uint16)(date.tm_mon + 1);
	time.dayOfWeek = (uint16)date.tm_wday;
	time.day = (uint16)date.tm_mday;
	time.hour = (uint16)date.tm_hour;
	time.minute = (uint16)date.tm_min;
	time.second = (uint16)date.tm_sec;
	time.milliseconds = 0;
}

int32 Tama7thPlugin::getDateFormat(const TamaDateTime &time, int32 destination) {
	if (!_host->getString(destination))
		return 0;

	if (time.year < kTama7thFirstDateYear || time.month < 1 || time.month > kTama7thMonthsPerYear
			|| time.day < 1 || time.day > getDaysInMonth(time, time.month))
		return 0;

	Common::String date = Common::String::format("%u/%u/%u", time.month, time.day, time.year);
	_host->setString(destination, date.c_str());

	return date.size() + 1;
}

bool Tama7thPlugin::isTimeOfDayInRange(uint16 startHour, uint16 startMinute, uint16 endHour, uint16 endMinute, uint16 hour, uint16 minute) const {
	if (endHour > startHour)
		return (hour == startHour && minute >= startMinute) || (hour > startHour && hour < endHour) || (hour == endHour && minute < endMinute);

	if (endHour >= startHour)
		return minute >= startMinute && minute < endMinute;

	return (hour == startHour && minute >= startMinute) || hour > startHour || hour < endHour || (hour == endHour && minute < endMinute);
}

bool Tama7thPlugin::advanceDateTimeByMsDelta(TamaDateTime &time, int64 delta) const {
	int32 days = 0;
	int32 hours = 0;
	int32 minutes = 0;
	int32 seconds = 0;
	int32 milliseconds = 0;
	splitMsDeltaToDHMS(delta, days, hours, minutes, seconds, milliseconds);

	if (getDaysInMonth(time, time.month) < days + time.day) {
		do {
			int32 passed = getDaysInMonth(time, time.month) - time.day + 1;

			time.month++;
			if (time.month > kTama7thMonthsPerYear) {
				time.month = 1;
				time.year++;
			}

			time.day = 1;
			days -= passed;
		} while (getDaysInMonth(time, time.month) < days + 1);
	}

	time.day = (uint16)(time.day + days);

	if (hours + time.hour < kTama7thHoursPerDay) {
		time.hour = (uint16)(time.hour + hours);
	} else {
		time.hour = (uint16)(time.hour + hours - kTama7thHoursPerDay);
		time.day++;

		if (getDaysInMonth(time, time.month) < time.day) {
			time.month++;
			if (time.month > kTama7thMonthsPerYear) {
				time.month = 1;
				time.year++;
			}

			time.day = 1;
		}
	}

	if (minutes + time.minute < kTama7thMinutesPerHour) {
		time.minute = (uint16)(time.minute + minutes);
	} else {
		time.hour++;
		time.minute = (uint16)(time.minute + minutes - kTama7thMinutesPerHour);

		if (time.hour >= kTama7thHoursPerDay) {
			time.hour = 0;
			time.day++;

			if (getDaysInMonth(time, time.month) < time.day) {
				time.day = 1;

				time.month++;
				if (time.month > kTama7thMonthsPerYear) {
					time.month = 1;
					time.year++;
				}
			}
		}
	}

	if (seconds + time.second < kTama7thSecondsPerMinute) {
		time.second = (uint16)(time.second + seconds);
	} else {
		time.minute++;
		time.second = (uint16)(time.second + seconds - kTama7thSecondsPerMinute);

		if (time.minute >= kTama7thMinutesPerHour) {
			time.hour++;
			time.minute = (uint16)(time.minute - kTama7thMinutesPerHour);

			if (time.hour >= kTama7thHoursPerDay) {
				time.hour = 0;
				time.day++;

				if (getDaysInMonth(time, time.month) < time.day) {
					time.day = 1;

					time.month++;
					if (time.month > kTama7thMonthsPerYear) {
						time.month = 1;
						time.year++;
					}
				}
			}
		}
	}

	if (milliseconds + time.milliseconds < kTama7thMillisecondsPerSecond) {
		time.milliseconds = (uint16)(time.milliseconds + milliseconds);
	} else {
		time.second++;
		time.milliseconds = (uint16)(time.milliseconds + milliseconds - kTama7thMillisecondsPerSecond);

		if (time.second >= kTama7thSecondsPerMinute) {
			time.second = 0;
			time.minute++;

			if (time.minute >= kTama7thMinutesPerHour) {
				time.minute = 0;
				time.hour++;

				if (time.hour >= kTama7thHoursPerDay) {
					time.hour = 0;
					time.day++;

					if (getDaysInMonth(time, time.month) < time.day) {
						time.day = 1;

						time.month++;
						if (time.month > kTama7thMonthsPerYear) {
							time.month = 1;
							time.year++;
						}
					}
				}
			}
		}
	}

	return true;
}

int32 Tama7thPlugin::getDaysInMonth(const TamaDateTime &time, uint16 month) const {
	if (month > kTama7thMonthsPerYear) {
		warning("Tama7thPlugin::getDaysInMonth(): invalid month %d", month);
		return 0;
	}

	int32 days = kTama7thMonthMinutes[month] / kTama7thMinutesPerDay;

	if (month == 2 && isLeapYear(time.year))
		days++;

	return days;
}

bool Tama7thPlugin::isLeapYear(uint16 year) const {
	if ((year & 3) != 0)
		return false;

	if (year % 100 != 0)
		return true;

	return year % 200 == 0;
}

bool Tama7thPlugin::advanceDateTimeByMinutesDelta(TamaDateTime &time, uint32 delta) const {
	uint32 days = 0;
	uint32 hours = 0;
	uint32 minutes = 0;
	splitMinutesToDHM(delta, days, hours, minutes);

	if (getDaysInMonth(time, time.month) < (int32)(days + time.day)) {
		do {
			int32 passed = getDaysInMonth(time, time.month) - time.day + 1;

			time.month++;
			if (time.month > kTama7thMonthsPerYear) {
				time.month = 1;
				time.year++;
			}

			time.day = 1;
			days -= passed;
		} while (getDaysInMonth(time, time.month) < (int32)(days + 1));
	}

	time.day = (uint16)(time.day + days);

	if ((int32)(hours + time.hour) < kTama7thHoursPerDay) {
		time.hour = (uint16)(time.hour + hours);
	} else {
		time.hour = (uint16)(time.hour + hours - kTama7thHoursPerDay);
		time.day++;

		if (getDaysInMonth(time, time.month) < time.day) {
			time.month++;
			if (time.month > kTama7thMonthsPerYear) {
				time.month = 1;
				time.year++;
			}

			time.day = 1;
		}
	}

	if (minutes + time.minute < (uint32)kTama7thMinutesPerHour) {
		time.minute = (uint16)(time.minute + minutes);
	} else {
		time.hour++;
		time.minute = (uint16)(time.minute + minutes - kTama7thMinutesPerHour);

		if (time.hour >= kTama7thHoursPerDay) {
			time.hour = 0;
			time.day++;

			if (getDaysInMonth(time, time.month) < time.day) {
				time.day = 1;

				time.month++;
				if (time.month > kTama7thMonthsPerYear) {
					time.month = 1;
					time.year++;
				}
			}
		}
	}

	return true;
}

int32 Tama7thPlugin::compareDateTime(const TamaDateTime &first, const TamaDateTime &second, bool withMilliseconds) const {
	if (second.year != first.year)
		return first.year - second.year;

	if (second.month != first.month)
		return first.month - second.month;

	if (second.day != first.day)
		return first.day - second.day;

	if (second.hour != first.hour)
		return first.hour - second.hour;

	if (second.minute != first.minute)
		return first.minute - second.minute;

	if (withMilliseconds && second.second == first.second)
		return first.milliseconds - second.milliseconds;

	return first.second - second.second;
}

void Tama7thPlugin::splitMsDeltaToDHMS(int64 delta, int32 &days, int32 &hours, int32 &minutes, int32 &seconds, int32 &milliseconds) const {
	int32 wholeDays = (int32)(delta / kTama7thMillisecondsPerDay);
	delta -= (int64)kTama7thMillisecondsPerDay * wholeDays;

	int32 wholeHours = (int32)(delta / kTama7thMillisecondsPerHour);
	delta -= (int64)kTama7thMillisecondsPerHour * wholeHours;

	int32 wholeMinutes = (int32)(delta / kTama7thMillisecondsPerMinute);
	delta -= (int64)kTama7thMillisecondsPerMinute * wholeMinutes;

	days = wholeDays;
	hours = wholeHours;
	minutes = wholeMinutes;
	seconds = (int32)(delta / kTama7thMillisecondsPerSecond);
	milliseconds = (int32)(delta - (int64)kTama7thMillisecondsPerSecond * seconds);
}

void Tama7thPlugin::splitMinutesToDHM(uint32 total, uint32 &days, uint32 &hours, uint32 &minutes) const {
	days = total / kTama7thMinutesPerDay;
	hours = total % kTama7thMinutesPerDay / kTama7thMinutesPerHour;
	minutes = total % kTama7thMinutesPerDay % kTama7thMinutesPerHour;
}

bool Tama7thPlugin::computeDateTimeDeltaMs(const TamaDateTime &first, const TamaDateTime &second, int64 &delta) const {
	int32 order = compareDateTime(first, second, true);

	delta = 0;

	if (order < 0)
		return false;

	if (order == 0)
		return true;

	int32 milliseconds = first.milliseconds - second.milliseconds;
	int32 seconds = first.second - second.second;
	uint32 minutes = kTama7thMinutesPerHour * (first.hour + kTama7thHoursPerDay * (first.day - second.day) - second.hour)
			- second.minute + first.minute;

	if (second.year == first.year) {
		if (second.month < first.month) {
			uint16 month = second.month;

			do {
				minutes += getMonthMinutes(first.year, month);
				month++;
			} while (first.month > month);
		}
	} else {
		for (uint16 month = second.month; month <= kTama7thMonthsPerYear; month++)
			minutes += getMonthMinutes(second.year, month);

		for (uint16 year = (uint16)(second.year + 1); first.year > year; year++) {
			for (uint16 month = 1; month <= kTama7thMonthsPerYear; month++)
				minutes += getMonthMinutes(year, month);
		}

		for (uint16 month = 1; first.month > month; month++)
			minutes += getMonthMinutes(first.year, month);
	}

	delta = (int64)kTama7thMillisecondsPerMinute * (int32)minutes;
	delta += (int64)kTama7thMillisecondsPerSecond * seconds;
	delta += milliseconds;

	return true;
}

int32 Tama7thPlugin::getMonthMinutes(uint16 year, uint16 month) const {
	if (month > kTama7thMonthsPerYear) {
		warning("Tama7thPlugin::getMonthMinutes(): invalid month %d", month);
		return 0;
	}

	int32 minutes = kTama7thMonthMinutes[month];

	if (month == 2 && isLeapYear(year))
		minutes += kTama7thMinutesPerDay;

	return minutes;
}

bool Tama7thPlugin::computeDateTimeDeltaMinutes(const TamaDateTime &first, const TamaDateTime &second, int32 &delta) const {
	int32 order = compareDateTime(first, second, false);

	delta = 0;

	if (order < 0)
		return false;

	if (order == 0)
		return true;

	uint32 minutes = kTama7thMinutesPerHour * (first.hour + kTama7thHoursPerDay * (first.day - second.day) - second.hour)
			- second.minute + first.minute;

	if (second.year == first.year) {
		if (second.month < first.month) {
			uint16 month = second.month;

			do {
				minutes += getMonthMinutes(first.year, month);
				month++;
			} while (first.month > month);
		}
	} else {
		for (uint16 month = second.month; month <= kTama7thMonthsPerYear; month++)
			minutes += getMonthMinutes(second.year, month);

		for (uint16 year = (uint16)(second.year + 1); first.year > year; year++) {
			for (uint16 month = 1; month <= kTama7thMonthsPerYear; month++)
				minutes += getMonthMinutes(year, month);
		}

		for (uint16 month = 1; first.month > month; month++)
			minutes += getMonthMinutes(first.year, month);
	}

	delta = (int32)minutes;

	return true;
}

} // End of namespace Topgun
