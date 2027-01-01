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
#include "director/lingo/xtras/d/dmstars.h"

/**************************************************
 *
 * USED IN:
 * DMTools demo
 *
 **************************************************/

/*
-- xtra DMStars
new object me
*  DMStarsReg string SerialNumber -- 

STUB: The members only have a type, their sprites show nothing. A flight through a field of stars,
320 x 240, 400 stars. Not implemented:
member properties:	regPoint (point(160, 120)), animate (1), speed (3, from 0 to 10)
sprite properties:	animate, speed
 */

namespace Director {

const char *DmStarsXtra::xlibName = "DMStars";
const XlibFileDesc DmStarsXtra::fileNames[] = {
	{ "DMStars",	nullptr },
	{ nullptr,	nullptr },
};

static MethodProto xlibMethods[] = {
	{ "new",				DmStarsXtra::m_new,		 0, 0,	500 },

	{ nullptr, nullptr, 0, 0, 0 }
};

static BuiltinProto xlibBuiltins[] = {
	{ "DMStarsReg", DmStarsXtra::m_DMStarsReg, 1, 1, 500, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

DmStarsXtraObject::DmStarsXtraObject(ObjectType objType) : Object<DmStarsXtraObject>("DmStars") {
	_objType = objType;
}

bool DmStarsXtraObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum DmStarsXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(DmStarsXtra::xlibName);
	warning("DmStarsXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void DmStarsXtra::open(ObjectType type, const Common::Path &path) {
	DmStarsXtraObject::initMethods(xlibMethods);
	DmStarsXtraObject *xobj = new DmStarsXtraObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}

	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(xlibBuiltins);
}

void DmStarsXtra::close(ObjectType type) {
	DmStarsXtraObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();
}

void DmStarsXtra::m_new(int nargs) {
	g_lingo->printArgs("DmStarsXtra::m_new", nargs);
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

void DmStarsXtra::m_DMStarsReg(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum());
}

} // End of namespace Director
