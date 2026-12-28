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
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xtras/f/fileio.h"
#include "director/lingo/xtras/h/havasfile.h"

/**************************************************
 *
 * USED IN:
 * JumpStart Explorers
 * Barbie as The Princess and the Pauper (demo)
 *
 **************************************************/

/*
-- xtra HavasFileXtra
new object me
-- Template handlers --
* hiUnlock string filenm-- removes read-only flag
 */

namespace Director {

const char *HavasFileXtra::xlibName = "HavasFileXtra";
const XlibFileDesc HavasFileXtra::fileNames[] = {
	{ "havasfile",	nullptr },
	{ nullptr,		nullptr },
};

static const MethodProto xlibMethods[] = {
	{ nullptr, nullptr, 0, 0, 0 }
};

static const BuiltinProto xlibBuiltins[] = {
	{ "hiUnlock", HavasFileXtra::m_hiUnlock, 1, 1, 500, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

HavasFileXtraObject::HavasFileXtraObject(ObjectType objType) : Object<HavasFileXtraObject>("HavasFile") {
	_objType = objType;
}

bool HavasFileXtraObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum HavasFileXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(HavasFileXtra::xlibName);
	warning("HavasFileXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void HavasFileXtra::open(ObjectType type, const Common::Path &path) {
	HavasFileXtraObject::initMethods(xlibMethods);
	HavasFileXtraObject *xobj = new HavasFileXtraObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}

	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(xlibBuiltins);
}

void HavasFileXtra::close(ObjectType type) {
	HavasFileXtraObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();

}

// Returns 0, or -1 if there is no such file. Files are never read-only for the movies.
void HavasFileXtra::m_hiUnlock(int nargs) {
	const Common::String path = g_lingo->pop().asString();
	g_lingo->push(Datum(FileIOXtra::fileExists(path) ? 0 : -1));
}

} // End of namespace Director
