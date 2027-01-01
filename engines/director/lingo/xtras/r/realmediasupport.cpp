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
#include "director/lingo/xtras/r/realmediasupport.h"

/**************************************************
 *
 * USED IN:
 * Standard Director Xtra
 *
 **************************************************/

/*
-- xtra RealMediaSupport
new object me
* realPlayerVersion -- returns the version of RealPlayer installed
* realPlayerPromptToInstall *
* realPlayerNativeAudio *

- realPlayerVersion() is a string like "6.0.9.584", empty without a player. Members need RealPlayer 8 or newer, "6.0.8.132".
- realPlayerPromptToInstall([integer]) is TRUE at the start: the first #realMedia member which plays without a player offers
  to download it.
- realPlayerNativeAudio([integer]) is FALSE at the start: the sound goes through the mixer of Director, so that the sound
  properties of the sprite work. With TRUE the player opens the sound device itself. Only useful before the first member
  plays.
- With an argument both return the setting before the change.
Not implemented: both settings are only remembered, as there is no player.

The properties and methods of the member #realMedia are in xtras-cast/assetxtra.cpp.
 */

namespace Director {

const char *RealMediaSupportXtra::xlibName = "RealMediaSupport";
const XlibFileDesc RealMediaSupportXtra::fileNames[] = {
	{ "realmediasupport",   nullptr },
	{ "RealMedia Asset",	nullptr },
	{ nullptr,        nullptr },
};

static MethodProto xlibMethods[] = {
	{ "new",	RealMediaSupportXtra::m_new,	0, 0,	850 },
	{ nullptr, nullptr, 0, 0, 0 }
};

const BuiltinProto RealMediaSupportXtra::builtins[] = {
	{ "realPlayerVersion",			RealMediaSupportXtra::m_realPlayerVersion,			0, 0,	850, HBLTIN },
	{ "realPlayerPromptToInstall",	RealMediaSupportXtra::m_realPlayerPromptToInstall,	-1, 0,	850, HBLTIN },
	{ "realPlayerNativeAudio",		RealMediaSupportXtra::m_realPlayerNativeAudio,		-1, 0,	850, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

static bool promptToInstall = true;
static bool nativeAudio = false;

RealMediaSupportXtraObject::RealMediaSupportXtraObject(ObjectType ObjectType) :Object<RealMediaSupportXtraObject>("RealMediaSupport") {
	_objType = ObjectType;
}

bool RealMediaSupportXtraObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum RealMediaSupportXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(RealMediaSupportXtra::xlibName);
	warning("RealMediaSupportXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void RealMediaSupportXtra::open(ObjectType type, const Common::Path &path) {
    promptToInstall = true;
    nativeAudio = false;
    RealMediaSupportXtraObject::initMethods(xlibMethods);
    RealMediaSupportXtraObject *xobj = new RealMediaSupportXtraObject(type);
    if (type == kXtraObj) {
        g_lingo->_openXtras.push_back(xlibName);
        g_lingo->_openXtraObjects.push_back(xobj);
    }
    g_lingo->exposeXObject(xlibName, xobj);
    g_lingo->initBuiltIns(builtins);
}

void RealMediaSupportXtra::close(ObjectType type) {
	g_lingo->cleanupBuiltIns(builtins);
    RealMediaSupportXtraObject::cleanupMethods();
    g_lingo->_globalvars[xlibName] = Datum();

}

void RealMediaSupportXtra::m_new(int nargs) {
	g_lingo->push(g_lingo->_state->me);
}

// Empty without a player. Titles which find none do without their videos.
void RealMediaSupportXtra::m_realPlayerVersion(int nargs) {
	g_lingo->push(Common::String());
}

// Returns the setting before the change
static void changeSetting(const char *handler, bool &setting, int nargs) {
	if (nargs > 1) {
		g_lingo->dropStack(nargs);
		if (g_director->getVersion() >= 1100)
			g_lingo->lingoError("Wrong number of parameters");
		else
			g_lingo->push(-2147483646);

		return;
	}

	const int old = setting;
	if (nargs == 1) {
		setting = g_lingo->pop().asInt();
		if (setting != (bool)old)
			warning("STUB: RealMediaSupportXtra::%s(): there is no player, so %d has no effect", handler, setting);
	}

	g_lingo->push(old);
}

void RealMediaSupportXtra::m_realPlayerPromptToInstall(int nargs) {
	changeSetting("m_realPlayerPromptToInstall", promptToInstall, nargs);
}

void RealMediaSupportXtra::m_realPlayerNativeAudio(int nargs) {
	changeSetting("m_realPlayerNativeAudio", nativeAudio, nargs);
}

} // End of namespace Director
