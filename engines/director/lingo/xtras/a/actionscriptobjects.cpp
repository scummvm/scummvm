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
#include "director/lingo/lingo-builtins.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xtras/a/actionscriptobjects.h"

/**************************************************
 *
 * USED IN:
 * thefool
 * tokimemotypegs
 *
 **************************************************/

/*
-- xtra ActionScriptObjects
* newObject string objectType, * --
* setCallback object asObject, string asfunction, symbol lingohandler, * lingoScriptObject --
* clearASObjects --
* commonPlayerOptions symbol type, symbol setting --
 */

/*
Since D9, a part of the Flash Asset. They work without a sprite, with an invisible player. All are stubs, there is no player.
- newObject(class, ...): an object of ActionScript, like "Array", "XML", "LocalConnection" or "NetConnection". Its properties
  and methods are then used like those of Lingo objects. The result is VOID here
- setCallback(object, event, #handler, scriptObject): the handler gets the object and then the arguments of the event.
  With 0 instead of the handler it ends. With two arguments it is the old command for XCMDs
- clearASObjects(): forgets all objects of the invisible player
- commonPlayerOptions(#name, #setting): for the players which members share by the property commonPlayer
The methods with the same names are in xtras-cast/flashxtra.cpp.
*/

namespace Director {

const char *ActionScriptObjectsXtra::xlibName = "ActionScriptObjects";
const XlibFileDesc ActionScriptObjectsXtra::fileNames[] = {
	{ "ActionScriptObjects",	nullptr },
	{ "Flash Asset",			nullptr },
	{ nullptr,					nullptr },
};

static MethodProto xlibMethods[] = {
	{ nullptr, nullptr, 0, 0, 0 }
};

const BuiltinProto ActionScriptObjectsXtra::builtins[] = {
	{ "newObject",				ActionScriptObjectsXtra::m_newObject,			-1, 0,  900, HBLTIN },
	{ "setCallback",			ActionScriptObjectsXtra::m_setCallback,			-1, 0,  900, HBLTIN },
	{ "clearASObjects",			ActionScriptObjectsXtra::m_clearASObjects,		0, 0,  900, HBLTIN },
	{ "commonPlayerOptions",	ActionScriptObjectsXtra::m_commonPlayerOptions,	2, 2,  900, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

ActionScriptObjectsXtraObject::ActionScriptObjectsXtraObject(ObjectType objectType) : Object<ActionScriptObjectsXtraObject>("ActionScriptObjects") {
	_objType = objectType;
}

bool ActionScriptObjectsXtraObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum ActionScriptObjectsXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(ActionScriptObjectsXtra::xlibName);
	warning("ActionScriptObjectsXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void ActionScriptObjectsXtra::open(ObjectType type, const Common::Path &path) {
	ActionScriptObjectsXtraObject::initMethods(xlibMethods);
	ActionScriptObjectsXtraObject *xobj = new ActionScriptObjectsXtraObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}

	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(builtins);
}

void ActionScriptObjectsXtra::close(ObjectType type) {
	ActionScriptObjectsXtraObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();
}

// All of them need a player with ActionScript
XOBJSTUBV(ActionScriptObjectsXtra::m_newObject)

void ActionScriptObjectsXtra::m_setCallback(int nargs) {
	// There is an old command with the same name
	if (nargs == 2) {
		LB::b_setCallBack(nargs);
		return;
	}

	g_lingo->printSTUBWithArglist("ActionScriptObjectsXtra::m_setCallback", nargs);
	g_lingo->dropStack(nargs);
	g_lingo->pushVoid();
}

XOBJSTUBV(ActionScriptObjectsXtra::m_clearASObjects)
XOBJSTUBV(ActionScriptObjectsXtra::m_commonPlayerOptions)

} // End of namespace Director
