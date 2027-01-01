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
#include "director/lingo/xtras/d/dmwaves.h"

/**************************************************
 *
 * USED IN:
 * DMTools demo
 *
 **************************************************/

/*
-- xtra DMWaves
new object me
*  DMWavesReg string SerialNumber -- 

STUB: The members only have a type, their sprites show nothing. The picture of a bitmap or text member,
as if it was reflected in water. Not implemented:
member properties:	regPoint (point(0, 0)), animate (1), frames (12), wave (14)
sprite properties:	animate, frames, wave
 */

namespace Director {

const char *DmWavesXtra::xlibName = "DMWaves";
const XlibFileDesc DmWavesXtra::fileNames[] = {
	{ "DMWaves",	nullptr },
	{ nullptr,	nullptr },
};

static MethodProto xlibMethods[] = {
	{ "new",				DmWavesXtra::m_new,		 0, 0,	500 },

	{ nullptr, nullptr, 0, 0, 0 }
};

static BuiltinProto xlibBuiltins[] = {
	{ "DMWavesReg", DmWavesXtra::m_DMWavesReg, 1, 1, 500, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

DmWavesXtraObject::DmWavesXtraObject(ObjectType objType) : Object<DmWavesXtraObject>("DmWaves") {
	_objType = objType;
}

bool DmWavesXtraObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum DmWavesXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(DmWavesXtra::xlibName);
	warning("DmWavesXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void DmWavesXtra::open(ObjectType type, const Common::Path &path) {
	DmWavesXtraObject::initMethods(xlibMethods);
	DmWavesXtraObject *xobj = new DmWavesXtraObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}

	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(xlibBuiltins);
}

void DmWavesXtra::close(ObjectType type) {
	DmWavesXtraObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();
}

void DmWavesXtra::m_new(int nargs) {
	g_lingo->printArgs("DmWavesXtra::m_new", nargs);
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

void DmWavesXtra::m_DMWavesReg(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum());
}

} // End of namespace Director
