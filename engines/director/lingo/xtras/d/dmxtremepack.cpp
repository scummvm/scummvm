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
#include "director/lingo/xtras/d/dmxtremepack.h"

/**************************************************
 *
 * USED IN:
 * Missing: Since January
 *
 **************************************************/

/*
-- xtra DMXtremePack -- this Xtra provides Register for DmTools
new object me
-- MISC --
* DMXtremePackReg string SerialNumber --    Register for DmFade Tools
 */

namespace Director {

const char *DmXtremePackXtra::xlibName = "DMXtremePack";
const XlibFileDesc DmXtremePackXtra::fileNames[] = {
	{ "DmXtremePack",	nullptr },
	{ nullptr,	nullptr },
};

static MethodProto xlibMethods[] = {
	{ "new",				DmXtremePackXtra::m_new,		 0, 0,	500 },

	{ nullptr, nullptr, 0, 0, 0 }
};

static BuiltinProto xlibBuiltins[] = {
	{ "DMXtremePackReg", DmXtremePackXtra::m_DMXtremePackReg, 1, 1, 500, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

DmXtremePackXtraObject::DmXtremePackXtraObject(ObjectType objType) : Object<DmXtremePackXtraObject>("DmXtremePack") {
	_objType = objType;
}

bool DmXtremePackXtraObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum DmXtremePackXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(DmXtremePackXtra::xlibName);
	warning("DmXtremePackXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void DmXtremePackXtra::open(ObjectType type, const Common::Path &path) {
	DmXtremePackXtraObject::initMethods(xlibMethods);
	DmXtremePackXtraObject *xobj = new DmXtremePackXtraObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}

	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(xlibBuiltins);
}

void DmXtremePackXtra::close(ObjectType type) {
	DmXtremePackXtraObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();
}

void DmXtremePackXtra::m_new(int nargs) {
	g_lingo->printArgs("DmXtremePackXtra::m_new", nargs);
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

// Any string is fine, the transitions always play
void DmXtremePackXtra::m_DMXtremePackReg(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum());
}

} // End of namespace Director
