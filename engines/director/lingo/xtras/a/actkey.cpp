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

#include "director/director.h"
#include "director/util.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xtras/a/actkey.h"

/**************************************************
 *
 * USED IN:
 * tokimemotypegs-demo-win
 *
 **************************************************/

/*
-- xtra ActKey
new object me
* ActKey integer number -- ActKey for Actmind
 */

namespace Director {

const char *ActKeyXtra::xlibName = "ActKey";
const XlibFileDesc ActKeyXtra::fileNames[] = {
	{ "actkey",   nullptr },
	{ nullptr,        nullptr },
};

static const MethodProto xlibMethods[] = {
	{ "new",				ActKeyXtra::m_new,		 0, 0,	500 },

	{ nullptr, nullptr, 0, 0, 0 }
};

static const BuiltinProto xlibBuiltins[] = {
	{ "ActKey", ActKeyXtra::m_ActKey, 1, 1, 500, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

ActKeyXtraObject::ActKeyXtraObject(ObjectType ObjectType) : Object<ActKeyXtraObject>("ActKey") {
	_objType = ObjectType;
}

bool ActKeyXtraObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum ActKeyXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(ActKeyXtra::xlibName);
	warning("ActKeyXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void ActKeyXtra::open(ObjectType type, const Common::Path &path) {
	ActKeyXtraObject::initMethods(xlibMethods);
	ActKeyXtraObject *xobj = new ActKeyXtraObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}

	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(xlibBuiltins);
}

void ActKeyXtra::close(ObjectType type) {
	ActKeyXtraObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();
}

void ActKeyXtra::m_new(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

// Only for one caller: tells if Shift and "0" are down, a way to skip things
void ActKeyXtra::m_ActKey(int nargs) {
	if (g_lingo->pop().asInt() == 72965601)
		g_lingo->push(isWindowsKeyDown(0x10) && isWindowsKeyDown('0') ? 1 : 0);
	else
		g_lingo->push(Datum());
}

} // End of namespace Director
