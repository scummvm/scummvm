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
#include "director/lingo/xtras/a/activex.h"

/**************************************************
 *
 * USED IN:
 * Standard Director Xtra
 *
 **************************************************/

/*
-- xtra ActiveX
new object me
-- ActiveX Xtra --
* ActiveXInstalled -- Returns -1 if ActiveX support is installed, otherwise 0.
* ActiveXSecurityDialog -- Displays a dialog box for the user to set ActiveX security settings.
* ActiveXSecuritySetting -- Returns ActiveX security setting: 'High', 'Medium', or 'None'.
* ActiveXDownloadSetting -- Returns ActiveX download setting: 'Enabled' or 'Disabled'.
* ActiveXControlQuery string CLASSID -- Returns -1 if the ActiveX control is installed, otherwise 0.
* ActiveXControlDownload string CLASSID, string URL, integer ver1, integer ver2, integer ver3, integer ver4 -- Downloads a particular version of the specified ActiveX control from a URL. Returns -1 if the download succeeded, otherwise 0.
* ActiveXControlRegister string FILENAME -- Locates the specified control file on the application path and calls the DllRegisterServer entry point.  Typically, this will install an ActiveX control that is self registering.  Returns -1 if the install succeeded, otherwise 0.
* ActiveXControlUnregister string FILENAME -- Locates the specified control file on the application path and calls the DllUnregisterServer entry point.  Typically, this will uninstall an ActiveX control that is self registering.  Returns -1 if the install succeeded, otherwise 0.

The two dialogs belong to the handlers above:
- ActiveXSecurityDialog: a check box which allows downloads and one of High, Medium and None. These are settings of
  Internet Explorer, ActiveXSecuritySetting and ActiveXDownloadSetting read them.
- ActiveXControlDownload: progress and a button Cancel.
ActiveXControlDownload returns -1 or 0 like ActiveXControlQuery. The versions 0, 0, 0, 0 accept any version.

Nothing below is implemented, controls are programs for Windows. castmember/xtra.cpp loads the member and keeps its data.

Cast member #ActiveX (menu Insert > Control > ActiveX...)
- The member has no properties and methods of its own, asking for one is the error "Property not found" or "Handler not
  defined". It saves the class of the control, the values of its properties and its rectangle.
- new(#ActiveX) makes a member without a control. Only the author can choose one, in a list of all registered controls.
- The dialog of its properties is for authors only. It has the tabs Properties, Methods and Events and since D10 also
  CallString and Constants, the page of properties which the control itself brings, the address and version from which the
  control is downloaded, and information about the control.
- The registration point is the center. A sprite without a control is a white rectangle with a black cross.

Sprite of an #ActiveX member
- Everything belongs to the control. Names are not case sensitive.
- Properties: sprite(n).name, and also set the name of sprite n to value. Integers and decimal numbers (also currencies)
  arrive as numbers, all others as strings. Only integers, decimal numbers and strings can be set. Properties which the
  control hides or makes read only are errors.
- Methods: sprite(n).name(arguments), or name(sprite n, arguments). Arguments and results are of the same types.
- Which names there are depends on the control. Most have some of the usual ones:
  properties BackColor, ForeColor, BackStyle, BorderStyle, Caption, Text, Enabled, Font, hWnd, ReadyState,
  methods AboutBox, DoClick, Refresh,
  events Click, DblClick, Error, KeyDown, KeyPress, KeyUp, MouseDown, MouseMove, MouseUp, ReadyStateChange.
- CallString (method, since D10): one string with calls which are connected by dots, for properties and methods which
  return objects: sprite(n).CallString("Nodes.Add(,,,'Node 1',,)"). Strings stand in single quotes, a backslash is
  doubled, arguments can be left out, and an argument can itself be such a chain, one level deep. Errors are shown in
  an alert.
- Events: each is a message to the scripts of the sprite with the name of the event and its arguments:
  on click me, or on mouseDown me, button, shift, x, y. Values which a handler changes do not go back to the control.
- Constants of the control are no Lingo names. The dialog lists them, scripts need their numbers.
- The control is told: BackColor, ForeColor, Font, TextAlign, ScaleUnits, LocaleID, DisplayName ("Sprite n"), and
  UserMode, which is TRUE while the movie plays.

Cast member #JavaApplet (menu Java Applet...): the names are there, but no released version has it. Its only property would
be javaTag, the text of the tag for the applet.
 */

namespace Director {

const char *ActiveXXtra::xlibName = "ActiveX";
const XlibFileDesc ActiveXXtra::fileNames[] = {
	{ "activex",   nullptr },
	{ nullptr,        nullptr },
};

static MethodProto xlibMethods[] = {
	{ "new",	ActiveXXtra::m_new,	0, 0,	600 },
	{ nullptr, nullptr, 0, 0, 0 }
};

const BuiltinProto ActiveXXtra::builtins[] = {
	{ "ActiveXInstalled",			ActiveXXtra::m_ActiveXInstalled,			0, 0,	600, HBLTIN },
	{ "ActiveXSecurityDialog",		ActiveXXtra::m_ActiveXSecurityDialog,		0, 0,	600, HBLTIN },
	{ "ActiveXSecuritySetting",		ActiveXXtra::m_ActiveXSecuritySetting,		0, 0,	600, HBLTIN },
	{ "ActiveXDownloadSetting",		ActiveXXtra::m_ActiveXDownloadSetting,		0, 0,	600, HBLTIN },
	{ "ActiveXControlQuery",		ActiveXXtra::m_ActiveXControlQuery,			1, 1,	600, HBLTIN },
	{ "ActiveXControlDownload",		ActiveXXtra::m_ActiveXControlDownload,		6, 6,	600, HBLTIN },
	{ "ActiveXControlRegister",		ActiveXXtra::m_ActiveXControlRegister,		1, 1,	600, HBLTIN },
	{ "ActiveXControlUnregister",	ActiveXXtra::m_ActiveXControlUnregister,	1, 1,	600, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

ActiveXXtraObject::ActiveXXtraObject(ObjectType ObjectType) :Object<ActiveXXtraObject>("ActiveX") {
	_objType = ObjectType;
}

bool ActiveXXtraObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum ActiveXXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(ActiveXXtra::xlibName);
	warning("ActiveXXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void ActiveXXtra::open(ObjectType type, const Common::Path &path) {
    ActiveXXtraObject::initMethods(xlibMethods);
    ActiveXXtraObject *xobj = new ActiveXXtraObject(type);
    if (type == kXtraObj) {
        g_lingo->_openXtras.push_back(xlibName);
        g_lingo->_openXtraObjects.push_back(xobj);
    }
    g_lingo->exposeXObject(xlibName, xobj);
    g_lingo->initBuiltIns(builtins);
}

void ActiveXXtra::close(ObjectType type) {
	g_lingo->cleanupBuiltIns(builtins);
    ActiveXXtraObject::cleanupMethods();
    g_lingo->_globalvars[xlibName] = Datum();

}

void ActiveXXtra::m_new(int nargs) {
	g_lingo->push(g_lingo->_state->me);
}

// Controls are programs for Windows and never run here, this is the answer of a system without them
void ActiveXXtra::m_ActiveXInstalled(int nargs) {
	g_lingo->push(0);
}

XOBJSTUBV(ActiveXXtra::m_ActiveXSecurityDialog)

void ActiveXXtra::m_ActiveXSecuritySetting(int nargs) {
	g_lingo->push(Common::String("High"));
}

void ActiveXXtra::m_ActiveXDownloadSetting(int nargs) {
	g_lingo->push(Common::String("Disabled"));
}

static void failWithName(const char *handler, int nargs, bool needsFile = false) {
	const Datum name = g_lingo->peek(nargs - 1);
	g_lingo->dropStack(nargs);
	if (name.type != STRING) {
		g_lingo->lingoError("String expected");
		return;
	}

	warning("STUB: ActiveXXtra::%s(): there are no ActiveX controls, '%s'", handler, name.u.s->c_str());

	if (!needsFile)
		g_lingo->push(0);
	else if (g_director->getVersion() >= 1100)
		g_lingo->lingoError("File not found");
	else
		g_lingo->push(-2147483647);
}

void ActiveXXtra::m_ActiveXControlQuery(int nargs) {
	failWithName("m_ActiveXControlQuery", nargs);
}

void ActiveXXtra::m_ActiveXControlDownload(int nargs) {
	failWithName("m_ActiveXControlDownload", nargs);
}

void ActiveXXtra::m_ActiveXControlRegister(int nargs) {
	failWithName("m_ActiveXControlRegister", nargs, true);
}

void ActiveXXtra::m_ActiveXControlUnregister(int nargs) {
	failWithName("m_ActiveXControlUnregister", nargs, true);
}

} // End of namespace Director
