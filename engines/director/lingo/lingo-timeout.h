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


#ifndef DIRECTOR_LINGO_LINGO_TIMEOUT_H
#define DIRECTOR_LINGO_LINGO_TIMEOUT_H

#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"

namespace Director {

// timeout("name") of Director 8 and later: a timer which calls a handler
// again and again. Those which run are in the timeoutList of the window.
class TimeoutObject : public Object<TimeoutObject> {
public:
	TimeoutObject(const Common::String &timeoutName);

	Common::String asString() override { return Common::String::format("timeOut(\"%s\")", _timeoutName.c_str()); }
	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;
	void setProp(const Common::String &propName, const Datum &value, bool force = false) override;

	Common::String _timeoutName;
	int _period = 0;		// In milliseconds
	int _time = 0;			// When it is due
	Datum _persistent;		// Whether it stays when another movie starts
	Datum _target;
	Datum _handler;
};

// What window() and timeout() return in Director 10 and later, only for
// window().new("name")
class ConstructorObject : public Object<ConstructorObject> {
public:
	ConstructorObject(const Common::String &type);

	Common::String asString() override { return "<new>"; }

	Common::String _type;
};

namespace LingoTimeout {

void initMethods();
void cleanupMethods();

// Calls the handlers of the timers which are due
void checkTimeouts();
// Sends a system event to the targets of all timers
void sendEvent(const Common::String &event);
// Removes the timers which end with the movie
void clearTimeouts();

void b_timeout(int nargs);

} // End of namespace LingoTimeout

} // End of namespace Director

#endif
