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

#include "director/director.h"
#include "director/movie.h"
#include "director/score.h"
#include "director/window.h"
#include "director/lingo/lingo-builtins.h"
#include "director/lingo/lingo-code.h"
#include "director/lingo/lingo-timeout.h"

namespace Director {

static Common::Array<Datum> &getTimeouts() {
	return g_director->getCurrentWindow()->_timeoutList.u.farr->arr;
}

static TimeoutObject *getTimeout(const Datum &d) {
	return d.type == OBJECT ? dynamic_cast<TimeoutObject *>(d.u.obj) : nullptr;
}

static int findTimeout(const Common::String &name) {
	const Common::Array<Datum> &timeouts = getTimeouts();
	for (uint i = 0; i < timeouts.size(); i++) {
		const TimeoutObject *timeout = getTimeout(timeouts[i]);
		if (timeout && timeout->_timeoutName.equalsIgnoreCase(name))
			return i;
	}
	return -1;
}

TimeoutObject::TimeoutObject(const Common::String &timeoutName) : Object("timeout"), _timeoutName(timeoutName), _persistent(0) {
	_objType = kValueObj;
}

bool TimeoutObject::hasProp(const Common::String &propName) {
	return propName.equalsIgnoreCase("name") || propName.equalsIgnoreCase("period") || propName.equalsIgnoreCase("time") ||
		propName.equalsIgnoreCase("persistent") || propName.equalsIgnoreCase("target") || propName.equalsIgnoreCase("timeOutHandler");
}

Datum TimeoutObject::getProp(const Common::String &propName) {
	if (propName.equalsIgnoreCase("name"))
		return Datum(_timeoutName);
	if (propName.equalsIgnoreCase("period"))
		return Datum(_period);
	if (propName.equalsIgnoreCase("time"))
		return Datum(_time);
	if (propName.equalsIgnoreCase("persistent"))
		return _persistent;
	if (propName.equalsIgnoreCase("target"))
		return _target;
	if (propName.equalsIgnoreCase("timeOutHandler"))
		return _handler;

	g_lingo->lingoError("timeout: Property '%s' not found", propName.c_str());
	return Datum();
}

void TimeoutObject::setProp(const Common::String &propName, const Datum &value, bool force) {
	if (propName.equalsIgnoreCase("name")) {
		_timeoutName = value.asString();
	} else if (propName.equalsIgnoreCase("period")) {
		_period = value.asInt();
		_time = g_system->getMillis() + _period;
	} else if (propName.equalsIgnoreCase("time")) {
		_time = value.asInt();
	} else if (propName.equalsIgnoreCase("persistent")) {
		_persistent = value;
	} else if (propName.equalsIgnoreCase("target")) {
		_target = value;
	} else if (propName.equalsIgnoreCase("timeOutHandler")) {
		_handler = value;
	} else {
		g_lingo->lingoError("timeout: Property '%s' not found", propName.c_str());
	}
}

ConstructorObject::ConstructorObject(const Common::String &type) : Object("new"), _type(type) {
	_objType = kValueObj;
}

namespace LingoTimeout {

static void m_new(int nargs) {
	const Datum res = g_lingo->_state->me;
	TimeoutObject *timeout = static_cast<TimeoutObject *>(res.u.obj);
	if (nargs < 2) {
		g_lingo->dropStack(nargs);
		g_lingo->lingoError("timeout: Period and handler expected");
		g_lingo->pushVoid();
		return;
	}

	g_lingo->dropStack(MAX(nargs - 3, 0));

	// A timer which runs already keeps its target if there is no other
	const Datum target = nargs > 2 ? g_lingo->pop() : timeout->_target;
	const Datum handler = g_lingo->pop();
	const Datum period = g_lingo->pop();
	if ((period.type != INT && period.type != FLOAT) || handler.type != SYMBOL) {
		g_lingo->lingoError("timeout: %s expected", handler.type != SYMBOL ? "Symbol" : "Integer");
		g_lingo->pushVoid();
		return;
	}

	timeout->_handler = handler;
	timeout->_target = target;
	timeout->setProp("period", Datum(period.asInt()));

	const int index = findTimeout(timeout->_timeoutName);
	if (index >= 0)
		getTimeouts()[index] = res;
	else
		getTimeouts().push_back(res);
	g_lingo->push(res);
}

static void m_forget(int nargs) {
	Common::Array<Datum> &timeouts = getTimeouts();
	for (uint i = 0; i < timeouts.size(); i++) {
		if (timeouts[i].type == OBJECT && timeouts[i].u.obj == g_lingo->_state->me.u.obj) {
			timeouts.remove_at(i);
			break;
		}
	}

	g_lingo->pushVoid();
}

// The arguments are those of the function, and for a timer then those of its new()
static void m_construct(int nargs) {
	const Common::String type = static_cast<ConstructorObject *>(g_lingo->_state->me.u.obj)->_type;
	LC::cb_construct(type, nargs);
}

static const MethodProto timeoutMethods[] = {
	{ "forget",	m_forget,	0, 0, 800 },
	{ "new",	m_new,		-1, 0, 800 },
	{ nullptr, nullptr, 0, 0, 0 }
};

static const MethodProto constructorMethods[] = {
	{ "new",	m_construct,	-1, 0, 1000 },
	{ nullptr, nullptr, 0, 0, 0 }
};

void initMethods() {
	TimeoutObject::initMethods(timeoutMethods);
	ConstructorObject::initMethods(constructorMethods);
}

void cleanupMethods() {
	TimeoutObject::cleanupMethods();
	ConstructorObject::cleanupMethods();
}

static void callTarget(const Symbol &method, const Datum &target, const Datum &timeout) {
	g_lingo->push(target);
	g_lingo->push(timeout);
	LC::call(method, 2, false);
	g_lingo->execute();
}

// A sprite stands for its behaviors
static bool callBehaviors(const Common::String &handler, const Datum &target, const Datum &timeout) {
	g_lingo->push(target);
	g_lingo->push(timeout);
	if (LB::callBehaviors(handler, 2, false))
		return true;
	g_lingo->dropStack(2);
	return false;
}

void checkTimeouts() {
	// The last one goes first, the handlers may add and remove timers
	for (int i = (int)getTimeouts().size() - 1; i >= 0; i--) {
		if (i >= (int)getTimeouts().size())
			continue;

		const Datum d = getTimeouts()[i];
		TimeoutObject *timeout = getTimeout(d);
		if (!timeout || timeout->_period <= 0 || (int)(g_system->getMillis() - timeout->_time) < 0)
			continue;

		const Common::String handler = timeout->_handler.asString();
		const Datum target = timeout->_target;
		Symbol method;
		if (target.type == OBJECT)
			method = target.u.obj->getMethod(handler);
		if (method.type == VOIDSYM)
			method = g_lingo->getHandler(handler);

		if (target.type == SPRITEREF && callBehaviors(handler, target, d)) {
			debugC(3, kDebugLingoExec, "LingoTimeout::checkTimeouts(): %s calls %s of sprite %d", timeout->asString().c_str(), handler.c_str(), target.u.i);
		} else if (method.type != VOIDSYM) {
			debugC(3, kDebugLingoExec, "LingoTimeout::checkTimeouts(): %s calls %s", timeout->asString().c_str(), handler.c_str());
			callTarget(method, target, d);
		} else {
			warning("LingoTimeout::checkTimeouts(): No handler '%s' for %s", handler.c_str(), timeout->asString().c_str());
		}

		// Those missed while Lingo was busy are not made up for
		timeout->_time = g_system->getMillis() + timeout->_period;
	}
}

void sendEvent(const Common::String &event) {
	for (int i = (int)getTimeouts().size() - 1; i >= 0; i--) {
		if (i >= (int)getTimeouts().size())
			continue;

		const Datum d = getTimeouts()[i];
		const TimeoutObject *timeout = getTimeout(d);
		if (!timeout || timeout->_target.type != OBJECT)
			continue;

		Symbol method = timeout->_target.u.obj->getMethod(event);
		if (method.type == VOIDSYM)
			method = g_lingo->getHandler(event);
		if (method.type == VOIDSYM)
			continue;

		Window *window = g_director->getCurrentWindow();
		const uint32 frozenCount = window->frozenLingoStateCount();
		callTarget(method, timeout->_target, d);
		if (event == "exitFrame")
			window->getCurrentMovie()->getScore()->finishJump(frozenCount);
	}
}

void clearTimeouts() {
	Common::Array<Datum> &timeouts = getTimeouts();
	for (int i = (int)timeouts.size() - 1; i >= 0; i--) {
		const TimeoutObject *timeout = getTimeout(timeouts[i]);
		if (!timeout || !timeout->_persistent.asInt())
			timeouts.remove_at(i);
	}
}

void b_timeout(int nargs) {
	if (!nargs && g_director->getVersion() >= 1000) {
		g_lingo->push(Datum(new ConstructorObject("timeout")));
		return;
	}

	if (nargs != 1) {
		g_lingo->dropStack(nargs);
		g_lingo->lingoError("timeout: One parameter expected");
		g_lingo->pushVoid();
		return;
	}

	const Datum d = g_lingo->pop();
	int index = -1;
	if (d.type == INT) {
		index = d.asInt() - 1;
	} else if (d.type == STRING) {
		index = findTimeout(d.asString());

		if (index < 0 && g_director->getCurrentMovie()->_executionStyle10) {
			g_lingo->pushVoid();
			return;
		}

		if (index < 0) {
			g_lingo->push(Datum(new TimeoutObject(d.asString())));
			return;
		}
	}

	if (index < 0 || index >= (int)getTimeouts().size()) {
		g_lingo->lingoError("timeout: String expected");
		g_lingo->pushVoid();
		return;
	}

	g_lingo->push(getTimeouts()[index]);
}

} // End of namespace LingoTimeout

} // End of namespace Director
