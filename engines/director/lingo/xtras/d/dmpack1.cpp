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
#include "director/lingo/xtras/d/dmpack1.h"

/**************************************************
 *
 * USED IN:
 * Tokimeki Memorial Typing
 *
 **************************************************/

/*
-- xtra DmFadePack -- this Xtra provides Register for DmFade Tools
new object me
-- MISC --
* DmFadePackReg string SerialNumber -- Register function for DMPack1 transitions
* DMPack1Reg string SerialNumber    -- Register function for DMPack1 transitions
* DMFadeReg string SerialNumber     -- Register function only for DMFade transition
 */

namespace Director {

const char *DmPack1Xtra::xlibName = "DmFadePack";
const XlibFileDesc DmPack1Xtra::fileNames[] = {
	{ "DmPack1",	nullptr },
	{ nullptr,	nullptr },
};

static MethodProto xlibMethods[] = {
	{ "new",				DmPack1Xtra::m_new,		 0, 0,	500 },

	{ nullptr, nullptr, 0, 0, 0 }
};

static BuiltinProto xlibBuiltins[] = {
	{ "DmFadePackReg", DmPack1Xtra::m_DmFadePackReg, 1, 1, 500, HBLTIN },
	{ "DMPack1Reg", DmPack1Xtra::m_DMPack1Reg, 1, 1, 500, HBLTIN },
	{ "DMFadeReg", DmPack1Xtra::m_DMFadeReg, 1, 1, 500, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

DmPack1XtraObject::DmPack1XtraObject(ObjectType objType) : Object<DmPack1XtraObject>("DmPack1") {
	_objType = objType;
}

bool DmPack1XtraObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum DmPack1XtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(DmPack1Xtra::xlibName);
	warning("DmPack1Xtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void DmPack1Xtra::open(ObjectType type, const Common::Path &path) {
	DmPack1XtraObject::initMethods(xlibMethods);
	DmPack1XtraObject *xobj = new DmPack1XtraObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}

	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(xlibBuiltins);
}

void DmPack1Xtra::close(ObjectType type) {
	DmPack1XtraObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();
}

void DmPack1Xtra::m_new(int nargs) {
	g_lingo->printArgs("DmPack1Xtra::m_new", nargs);
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

// Any string is fine, the transitions always play
void DmPack1Xtra::m_DmFadePackReg(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum());
}

void DmPack1Xtra::m_DMPack1Reg(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum());
}

void DmPack1Xtra::m_DMFadeReg(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum());
}

} // End of namespace Director
