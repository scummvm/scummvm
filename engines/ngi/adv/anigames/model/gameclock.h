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

#ifndef NGI_ANIGAMES_MODEL_GAMECLOCK_H
#define NGI_ANIGAMES_MODEL_GAMECLOCK_H

#include "common/array.h"
#include "common/stream.h"
#include "common/str.h"

#include "ngi/adv/anigames/timer.h"

namespace NGI {

namespace AniGames {

class Resources;

// A day of the 30 years of the game
struct GameDate {
	int _year = 0;
	int _month = 0;
	int _day = 0;
};

// The calendar of the game (GameClock_ctor 41ED80): a day takes 2, 1, 0.5 or 0.02 seconds
class GameClock : public Ticker {
public:
	// the bits of the events that the listeners get
	enum Event {
		kDay = 1,
		kDecade = 2,
		kMonth = 4,
		kYear = 8,
		kSpeed = 16
	};

	enum {
		kYears = 30,
		kMonths = 12,
		kMaxSpeed = 4
	};

	class Listener {
	public:
		virtual ~Listener() {}

		virtual void onClockEvent(GameClock *clock, int events) = 0;
	};

	// what the clock asks of the rest of the game
	class Host {
	public:
		virtual ~Host() {}

		// the byte +12 of the scenario object (482CA4): the clock waits while an event runs
		virtual bool eventRunning() const { return false; }
		// the mode of the game object (482C78 +8), 3 until a game is going
		virtual int gameMode() const { return 3; }
		// the status line (StatusText_set 422FC0)
		virtual void setStatus(const Common::String &text) {}
	};

	GameClock(HiResTimer *timer, Resources *resources, Host *host);

	void addListener(Listener *listener) { _listeners.push_back(listener); }

	// GameClock_reset (41F470)
	void reset();
	// GameClock_setSpeed (41EFF0)
	void setSpeed(int speed);
	// GameClock_tick (41F080), the slot 0 of the frame list
	void tick() override;
	// the pause of a modal window (the counter at +40) and GameClock_resume (41F2A0)
	void pause() { _pauseCount++; }
	void resume();
	// GameClock_isDate (41F640)
	bool isDate(const GameDate &date) const;
	// GameClock_serialize (41F5B0): eight dwords, the clock stands after a load
	void save(Common::WriteStream &stream) const;
	void load(Common::ReadStream &stream);

	// GameClock_getDateText (41F5A0)
	const Common::String &dateText() const { return _dateText; }
	// formatDate (41F490): the text of a month and a year, the rows of the saved games show it
	Common::String formatDate(int month, int year) const;
	int speed() const { return _speed; }
	int year() const { return _year; }
	int month() const { return _month; }
	int day() const { return _day; }
	int decade() const { return _decade; }
	int dayOfYear() const { return _dayOfYear; }
	int totalDays() const { return _totalDays; }
	int totalMonths() const { return _totalMonths; }
	int pauseCount() const { return _pauseCount; }

private:
	// GameClock_setDate (41F2C0)
	void update(int speed);
	// GameClock_advanceDay (41F100)
	void advanceDay();
	void notify(int events);

	HiResTimer *_timer;
	Resources *_resources;
	Host *_host;
	Common::Array<Listener *> _listeners;
	Common::String _dateText;
	uint64 _base = 0;
	float _interval = 0;
	int _pauseCount = 0;
	int _speed = -1;
	int _year = 0;
	int _month = 0;
	int _decade = 0;
	int _day = 0;
	int _dayOfYear = 0;
	int _totalDays = 0;
	int _totalMonths = 0;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
