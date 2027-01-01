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
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xtras/r/resx.h"

/**************************************************
 *
 * USED IN:
 * King Solomon's Trivia Challenge
 *
 **************************************************/

/*
-- xtra resX
new object me
* resx_getDisplayMode -- prints global handler message
* resx_setDisplayMode list listResolution -- prints parent handler message
* resx_getSupportDisplayMode -- prints child handler message, returns a number
 */

namespace Director {

const char *ResXXtra::xlibName = "ResX";
const XlibFileDesc ResXXtra::fileNames[] = {
	{ "resx",   nullptr },
	{ nullptr,        nullptr },
};

static MethodProto xlibMethods[] = {
	{ "new",				ResXXtra::m_new,		 0, 0,	700 },

	{ nullptr, nullptr, 0, 0, 0 }
};

static BuiltinProto xlibBuiltins[] = {
	{ "resx_getDisplayMode", ResXXtra::m_resx_getDisplayMode, 0, 0, 700, HBLTIN },
	{ "resx_setDisplayMode", ResXXtra::m_resx_setDisplayMode, 1, 1, 700, HBLTIN },
	{ "resx_getSupportDisplayMode", ResXXtra::m_resx_getSupportDisplayMode, 0, 0, 700, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

ResXXtraObject::ResXXtraObject(ObjectType ObjectType) :Object<ResXXtraObject>("ResX") {
	_objType = ObjectType;
}

bool ResXXtraObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum ResXXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(ResXXtra::xlibName);
	warning("ResXXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void ResXXtra::open(ObjectType type, const Common::Path &path) {
	ResXXtraObject::initMethods(xlibMethods);
	ResXXtraObject *xobj = new ResXXtraObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}

	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(xlibBuiltins);
}

void ResXXtra::close(ObjectType type) {
	ResXXtraObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();

}

void ResXXtra::m_new(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

// ScummVM shows a stage of any size, so nothing has to be switched. These are the
// common modes and the one of our screen, which always comes first.
static Common::Array<Common::Point> getModes() {
	const Common::Point sizes[] = {
		Common::Point(g_director->_wm->getWidth(), g_director->_wm->getHeight()),
		Common::Point(640, 480), Common::Point(800, 600), Common::Point(1024, 768)
	};

	Common::Array<Common::Point> modes;
	for (uint i = 0; i < ARRAYSIZE(sizes); i++) {
		if (!i || sizes[i] != sizes[0])
			modes.push_back(sizes[i]);
	}

	return modes;
}

static Datum makeMode(const Common::Point &size) {
	Datum mode;
	mode.type = PARRAY;
	mode.u.parr = new PArray;
	mode.u.parr->arr.push_back(PCell(Common::String("xResolution"), size.x));
	mode.u.parr->arr.push_back(PCell(Common::String("yResolution"), size.y));
	mode.u.parr->arr.push_back(PCell(Common::String("colorDepth"), 32));
	mode.u.parr->arr.push_back(PCell(Common::String("frequency"), 60));
	return mode;
}

// shortcut: always the mode of our screen, also after another one was set. Only matters for scripts which check it
void ResXXtra::m_resx_getDisplayMode(int nargs) {
	g_lingo->push(makeMode(getModes()[0]));
}

// 1 if the mode exists. The entries count by their places, not by their names
void ResXXtra::m_resx_setDisplayMode(int nargs) {
	const Datum list = g_lingo->pop();
	int result = 0;
	if (list.type == PARRAY && list.u.parr->arr.size() == 4) {
		const Common::Point size(list.u.parr->arr[0].v.asInt(), list.u.parr->arr[1].v.asInt());
		for (auto &it : getModes())
			result |= it == size;
	}

	g_lingo->push(result);
}

void ResXXtra::m_resx_getSupportDisplayMode(int nargs) {
	Datum list;
	list.type = ARRAY;
	list.u.farr = new FArray;
	for (auto &it : getModes())
		list.u.farr->arr.push_back(makeMode(it));
	g_lingo->push(list);
}

} // End of namespace Director
