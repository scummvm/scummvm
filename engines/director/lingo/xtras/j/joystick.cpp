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
#include "director/lingo/xtras/j/joystick.h"

/**************************************************
 *
 * USED IN:
 * Burnin' Rubber
 * GoKartGo! Nitro
 *
 **************************************************/

/*
-- xtra Joystick
new object me
-- Template handlers --
+ useJoy object me, integer joystickID -- boolean result
+ axeCount object me -- integer result
+ button object me, integer buttonID -- boolean result
+ buttonCount object me -- integer result
+ numberOfJoy object me -- integer result
+ xPos object me -- integer result
+ yPos object me -- integer result
+ zPos object me -- integer result
+ rPos object me -- integer result
+ uPos object me -- integer result
+ vPos object me -- integer result
 */

namespace Director {

const char *JoystickXtra::xlibName = "Joystick";
const XlibFileDesc JoystickXtra::fileNames[] = {
	{ "joystick",   nullptr },
	{ nullptr,        nullptr },
};

static MethodProto xlibMethods[] = {
	{ "new",				JoystickXtra::m_new,		 0, 0,	500 },
	{ "useJoy",				JoystickXtra::m_useJoy,		 1, 1,	500 },
	{ "axeCount",				JoystickXtra::m_axeCount,		 0, 0,	500 },
	{ "button",				JoystickXtra::m_button,		 1, 1,	500 },
	{ "buttonCount",				JoystickXtra::m_buttonCount,		 0, 0,	500 },
	{ "numberOfJoy",				JoystickXtra::m_numberOfJoy,		 0, 0,	500 },
	{ "xPos",				JoystickXtra::m_xPos,		 0, 0,	500 },
	{ "yPos",				JoystickXtra::m_yPos,		 0, 0,	500 },
	{ "zPos",				JoystickXtra::m_zPos,		 0, 0,	500 },
	{ "rPos",				JoystickXtra::m_rPos,		 0, 0,	500 },
	{ "uPos",				JoystickXtra::m_uPos,		 0, 0,	500 },
	{ "vPos",				JoystickXtra::m_vPos,		 0, 0,	500 },
	{ nullptr, nullptr, 0, 0, 0 }
};

static BuiltinProto xlibBuiltins[] = {

	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

JoystickXtraObject::JoystickXtraObject(ObjectType ObjectType) :Object<JoystickXtraObject>("Joystick") {
	_objType = ObjectType;
}

bool JoystickXtraObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum JoystickXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(JoystickXtra::xlibName);
	warning("JoystickXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void JoystickXtra::open(ObjectType type, const Common::Path &path) {
	JoystickXtraObject::initMethods(xlibMethods);
	JoystickXtraObject *xobj = new JoystickXtraObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}

	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(xlibBuiltins);
}

void JoystickXtra::close(ObjectType type) {
	JoystickXtraObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();
}

void JoystickXtra::m_new(int nargs) {
	// Not in numberOfJoy(), games ask for that in each frame
	warning("STUB: JoystickXtra: game pads are not supported");
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

// STUB: Game pads are not passed on. Scripts see a computer without one, as numberOfJoy() is 0
#define NOJOYSTICK(methodName) void JoystickXtra::methodName(int nargs) { g_lingo->dropStack(nargs); g_lingo->push(0); }

NOJOYSTICK(m_useJoy)
NOJOYSTICK(m_axeCount)
NOJOYSTICK(m_button)
NOJOYSTICK(m_buttonCount)
NOJOYSTICK(m_xPos)	// 0 to 65535, the middle is 32768
NOJOYSTICK(m_yPos)
NOJOYSTICK(m_zPos)
NOJOYSTICK(m_rPos)
NOJOYSTICK(m_uPos)
NOJOYSTICK(m_vPos)

void JoystickXtra::m_numberOfJoy(int nargs) {
	g_lingo->push(0);
}

} // End of namespace Director
