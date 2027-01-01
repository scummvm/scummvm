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
#include "director/lingo/xtras/d/dmpack2.h"

/**************************************************
 *
 * USED IN:
 * DMTools demo
 *
 **************************************************/

/*
-- xtra DMPack2 -- this Xtra provides Register for DMPack2 Tools
new object me
-- MISC --
* DMPack2Reg string SerialNumber -- Register for DMPack2 Tools
 */

namespace Director {

const char *DmPack2Xtra::xlibName = "DMPack2";
const XlibFileDesc DmPack2Xtra::fileNames[] = {
	{ "DmPack2",	nullptr },
	{ nullptr,	nullptr },
};

static MethodProto xlibMethods[] = {
	{ "new",				DmPack2Xtra::m_new,		 0, 0,	500 },

	{ nullptr, nullptr, 0, 0, 0 }
};

static BuiltinProto xlibBuiltins[] = {
	{ "DMPack2Reg", DmPack2Xtra::m_DMPack2Reg, 1, 1, 500, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

DmPack2XtraObject::DmPack2XtraObject(ObjectType objType) : Object<DmPack2XtraObject>("DmPack2") {
	_objType = objType;
}

bool DmPack2XtraObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum DmPack2XtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(DmPack2Xtra::xlibName);
	warning("DmPack2Xtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void DmPack2Xtra::open(ObjectType type, const Common::Path &path) {
	DmPack2XtraObject::initMethods(xlibMethods);
	DmPack2XtraObject *xobj = new DmPack2XtraObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}

	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(xlibBuiltins);
}

void DmPack2Xtra::close(ObjectType type) {
	DmPack2XtraObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();
}

void DmPack2Xtra::m_new(int nargs) {
	g_lingo->printArgs("DmPack2Xtra::m_new", nargs);
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

// Any string is fine, the transitions always play
void DmPack2Xtra::m_DMPack2Reg(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum());
}

} // End of namespace Director
