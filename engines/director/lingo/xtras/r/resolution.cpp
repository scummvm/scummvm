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
#include "director/window.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xtras/r/resolution.h"

/**************************************************
 *
 * USED IN:
 * tokimemotypegs-demo (its projector for Mac OS X)
 *
 **************************************************/

/*
 * It changes the resolution of the monitor. Ours stays as it is, the movie is
 * told that it got the mode it asked for.
 */

/*
-- xtra Resolution
new object me, * -- serial number
test_resolution object me, integer,integer,integer -- Test the resolution without changing the monitor.  
set_resolution object me,  integer,integer,integer, *, * -- Sets the monitors resolution. 
reset_resolution  object me  -- resets the screen to it's origional state 
set_auto_switching object me, integer OnOff -- When on(default) it will reset the resolution when switching apps.
get_display_modes object me  -- returns a list of available display modes 
get_current_display_mode object me -- returns a list of the current display mode 
center_stage object me -- centers the stage to the screen.
enable_task_switching object me --  Enables the 'ALT-TAB' key combination if it was disabled. 
disable_task_switching object me -- Disables the 'ALT-TAB' key combination. 
hide_desktop object me, integer r, integer g, integer b -- Hides the desktop by creating a backdrop window
show_desktop object me  -- Shows the desktop if it was hidden with hide_desktop() 
hide_control_strip object me -- MAC ONLY.  Only here to make cross platform work a little easier. 
show_control_strip object me -- MAC ONLY.  Only here to make cross platform work a little easier. 
show_taskbar object me       -- makes the taskbar window visbile if hidden
hide_taskbar object me       -- hides the taskbar window is visible
version object me -- Returns the version of the Xtra as a string.
get_error object me -- Returns the last error code if there was one.
 */

namespace Director {

const char *ResolutionXtra::xlibName = "Resolution";
const XlibFileDesc ResolutionXtra::fileNames[] = {
	{ "resolution", nullptr },
	{ nullptr, nullptr },
};

static MethodProto xlibMethods[] = {
	{ "new",				ResolutionXtra::m_new,		 -1, 0,	700 },
	{ "test_resolution",				ResolutionXtra::m_test_resolution,		 3, 3,	700 },
	{ "set_resolution",				ResolutionXtra::m_set_resolution,		 -1, 0,	700 },
	{ "reset_resolution",				ResolutionXtra::m_reset_resolution,		 0, 0,	700 },
	{ "set_auto_switching",				ResolutionXtra::m_set_auto_switching,		 1, 1,	700 },
	{ "get_display_modes",				ResolutionXtra::m_get_display_modes,		 0, 0,	700 },
	{ "get_current_display_mode",				ResolutionXtra::m_get_current_display_mode,		 0, 0,	700 },
	{ "center_stage",				ResolutionXtra::m_center_stage,		 0, 0,	700 },
	{ "enable_task_switching",				ResolutionXtra::m_enable_task_switching,		 0, 0,	700 },
	{ "disable_task_switching",				ResolutionXtra::m_disable_task_switching,		 0, 0,	700 },
	{ "hide_desktop",				ResolutionXtra::m_hide_desktop,		 3, 3,	700 },
	{ "show_desktop",				ResolutionXtra::m_show_desktop,		 0, 0,	700 },
	{ "hide_control_strip",				ResolutionXtra::m_hide_control_strip,		 0, 0,	700 },
	{ "show_control_strip",				ResolutionXtra::m_show_control_strip,		 0, 0,	700 },
	{ "show_taskbar",				ResolutionXtra::m_show_taskbar,		 0, 0,	700 },
	{ "hide_taskbar",				ResolutionXtra::m_hide_taskbar,		 0, 0,	700 },
	{ "version",				ResolutionXtra::m_version,		 0, 0,	700 },
	{ "get_error",				ResolutionXtra::m_get_error,		 0, 0,	700 },

	{ nullptr, nullptr, 0, 0, 0 }
};

static BuiltinProto xlibBuiltins[] = {

	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

ResolutionXtraObject::ResolutionXtraObject(ObjectType objType) : Object<ResolutionXtraObject>("Resolution") {
	_objType = objType;
}

bool ResolutionXtraObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum ResolutionXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(ResolutionXtra::xlibName);
	warning("ResolutionXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void ResolutionXtra::open(ObjectType type, const Common::Path &path) {
	ResolutionXtraObject::initMethods(xlibMethods);
	ResolutionXtraObject *xobj = new ResolutionXtraObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}

	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(xlibBuiltins);
}

void ResolutionXtra::close(ObjectType type) {
	ResolutionXtraObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();
}

void ResolutionXtra::m_new(int nargs) {
	g_lingo->dropStack(nargs);	// The serial number
	g_lingo->push(g_lingo->_state->me);
}

static const struct {
	int width, height;
} displaySizes[] = {
	{ 640, 480 }, { 800, 600 }, { 1024, 768 }, { 1280, 1024 }
};

static const int displayDepths[] = { 8, 16, 32 };

enum {
	kDisplayBadMode = -2
};

static ResolutionXtraObject *getMe() {
	return static_cast<ResolutionXtraObject *>(g_lingo->_state->me.u.obj);
}

static int testMode(int width, int height, int depth) {
	bool depthFound = false;
	for (int i : displayDepths)
		depthFound |= i == depth;
	if (!depthFound)
		return kDisplayBadMode;

	Graphics::MacWindowManager *wm = g_director->getMacWindowManager();
	if (width == wm->getWidth() && height == wm->getHeight())
		return 0;

	for (auto &i : displaySizes) {
		if (i.width == width && i.height == height)
			return 0;
	}

	return kDisplayBadMode;
}

static Datum makeMode(int width, int height, int depth) {
	Datum mode;
	mode.type = ARRAY;
	mode.u.farr = new FArray;
	mode.u.farr->arr.push_back(width);
	mode.u.farr->arr.push_back(height);
	mode.u.farr->arr.push_back(depth);
	return mode;
}

void ResolutionXtra::m_test_resolution(int nargs) {
	const int depth = g_lingo->pop().asInt();
	const int height = g_lingo->pop().asInt();
	const int width = g_lingo->pop().asInt();
	ResolutionXtraObject *me = getMe();
	me->_error = testMode(width, height, depth);
	g_lingo->push(Datum(me->_error ? 0 : 1));
}

void ResolutionXtra::m_set_resolution(int nargs) {
	if (nargs < 3) {
		warning("ResolutionXtra::m_set_resolution: expected 3 arguments, got %d", nargs);
		g_lingo->dropStack(nargs);
		g_lingo->push(Datum(0));
		return;
	}

	g_lingo->dropStack(nargs - 3);
	const int depth = g_lingo->pop().asInt();
	const int height = g_lingo->pop().asInt();
	const int width = g_lingo->pop().asInt();
	ResolutionXtraObject *me = getMe();
	if (me->_width) {
		// Only once until reset_resolution
		g_lingo->push(Datum(0));
		return;
	}

	me->_error = testMode(width, height, depth);

	if (!me->_error) {
		me->_width = width;
		me->_height = height;
		me->_depth = depth;
	}

	g_lingo->push(Datum(me->_error ? 0 : 1));
}

void ResolutionXtra::m_reset_resolution(int nargs) {
	ResolutionXtraObject *me = getMe();
	me->_width = me->_height = me->_depth = 0;
	me->_error = 0;
	g_lingo->push(Datum(1));
}

void ResolutionXtra::m_get_display_modes(int nargs) {
	Datum modes;
	modes.type = ARRAY;
	modes.u.farr = new FArray;
	for (int depth : displayDepths) {
		for (auto &i : displaySizes)
			modes.u.farr->arr.push_back(makeMode(i.width, i.height, depth));
	}

	getMe()->_error = 0;
	g_lingo->push(modes);
}

void ResolutionXtra::m_get_current_display_mode(int nargs) {
	ResolutionXtraObject *me = getMe();
	me->_error = 1;	// It keeps the result of the system call here, which is no error
	if (me->_width) {
		g_lingo->push(makeMode(me->_width, me->_height, me->_depth));
		return;
	}

	Graphics::MacWindowManager *wm = g_director->getMacWindowManager();
	g_lingo->push(makeMode(wm->getWidth(), wm->getHeight(), g_director->_colorDepth));
}

void ResolutionXtra::m_center_stage(int nargs) {
	g_director->getStage()->center(true);
	getMe()->_error = 1;	// As above
	g_lingo->push(Datum());
}

void ResolutionXtra::m_hide_desktop(int nargs) {
	const int b = g_lingo->pop().asInt();
	const int g = g_lingo->pop().asInt();
	const int r = g_lingo->pop().asInt();
	g_director->getMacWindowManager()->setDesktopColor(r, g, b);
	g_lingo->push(Datum());
}

void ResolutionXtra::m_version(int nargs) {
	g_lingo->push(Datum("1.3.5"));
}

void ResolutionXtra::m_get_error(int nargs) {
	g_lingo->push(Datum(getMe()->_error));
}

// The control strip is only on the Mac, Windows returns 0 as well
void ResolutionXtra::m_hide_control_strip(int nargs) {
	g_lingo->push(Datum(0));
}

void ResolutionXtra::m_show_control_strip(int nargs) {
	g_lingo->push(Datum(0));
}

// Behind the stage are no desktop, no taskbar and no other programs, there is nothing to do
void ResolutionXtra::m_show_desktop(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum());
}

void ResolutionXtra::m_show_taskbar(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum());
}

void ResolutionXtra::m_hide_taskbar(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum());
}

void ResolutionXtra::m_enable_task_switching(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum());
}

void ResolutionXtra::m_disable_task_switching(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum());
}

void ResolutionXtra::m_set_auto_switching(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum());
}

} // End of namespace Director
