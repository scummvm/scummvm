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

#include "common/events.h"
#include "common/system.h"

#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xtras/c/capslock.h"

/**************************************************
 *
 * USED IN:
 * JumpStart Explorers
 *
 **************************************************/

/*
-- xtra CapsLockXtra			   -- Version 1.0
-- --------------------------------------------------------------------
-- this Xtra returns the state of the CapsLock key
-- --------------------------------------------------------------------

* GetCapsLockState				 -- returns the state of CapsLock
 */

namespace Director {

const char *CapsLockXtra::xlibName = "CapsLock";
const XlibFileDesc CapsLockXtra::fileNames[] = {
	{ "clxtra",	nullptr },
	{ nullptr,	nullptr },
};

static const MethodProto xlibMethods[] = {
	{ nullptr, nullptr, 0, 0, 0 }
};

static const BuiltinProto xlibBuiltins[] = {
	{ "GetCapsLockState", CapsLockXtra::m_GetCapsLockState, 0, 0, 500, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

CapsLockXtraObject::CapsLockXtraObject(ObjectType ObjectType) : Object<CapsLockXtraObject>("CapsLock") {
	_objType = ObjectType;
}

bool CapsLockXtraObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum CapsLockXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(CapsLockXtra::xlibName);
	warning("CapsLockXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void CapsLockXtra::open(ObjectType type, const Common::Path &path) {
	CapsLockXtraObject::initMethods(xlibMethods);
	CapsLockXtraObject *xobj = new CapsLockXtraObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}

	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(xlibBuiltins);
}

void CapsLockXtra::close(ObjectType type) {
	CapsLockXtraObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();
}

void CapsLockXtra::m_GetCapsLockState(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(g_system->getEventManager()->getModifierState() & Common::KBD_CAPS ? 1 : 0));
}

} // End of namespace Director
