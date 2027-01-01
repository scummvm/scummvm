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

#include "common/file.h"
#include "common/formats/winexe.h"

#include "graphics/wincursor.h"

#include "director/director.h"
#include "director/movie.h"
#include "director/score.h"
#include "director/util.h"
#include "director/window.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xlibs/c/cursorxobj.h"

/**************************************************
 *
 * USED IN:
 * Jewels of the Oracle - Win
 *
 **************************************************/

/*
-- Cursor External Factory. 16/03/95 - AAF - Changed to play concatenated movies
Cursor
I   mNew --Creates a new instance of the XObject
X   mDispose --Disposes of XObject instance
XSS mSetCursor, cursorName, windowName --Sets the window cursor
 */

namespace Director {

const char *const CursorXObj::xlibName = "Cursor";
const XlibFileDesc CursorXObj::fileNames[] = {
	{ "CURSOR",	nullptr },
	{ nullptr,	nullptr },
};

static const MethodProto xlibMethods[] = {
	{ "new",				CursorXObj::m_new,		 0, 0,	400 },
	{ "dispose",			CursorXObj::m_dispose,		 0, 0,	400 },
	{ "setCursor",			CursorXObj::m_setCursor,		 2, 2,	400 },
	{ nullptr, nullptr, 0, 0, 0 }
};

CursorXObject::CursorXObject(ObjectType ObjectType) :Object<CursorXObject>("Cursor") {
	_objType = ObjectType;
}

void CursorXObj::open(ObjectType type, const Common::Path &path) {
	if (type == kXObj) {
		CursorXObject::initMethods(xlibMethods);
		CursorXObject *xobj = new CursorXObject(kXObj);
		xobj->_path = path;
		g_lingo->exposeXObject(xlibName, xobj);
	}
}

void CursorXObj::close(ObjectType type) {
	if (type == kXObj) {
		CursorXObject::cleanupMethods();
		g_lingo->_globalvars[xlibName] = Datum();
	}
}

void CursorXObj::m_new(int nargs) {
	g_lingo->push(g_lingo->_state->me);
}

void CursorXObj::m_dispose(int nargs) {
}

// The library has the cursors of the game
void CursorXObj::m_setCursor(int nargs) {
	static const struct {
		const char *name;
		int builtin;
		const char *resource;
	} cursors[] = {
		{ "SYSTEMARROW",	-1,		nullptr },
		{ "SYSTEMWAIT",		4,		nullptr },
		{ "HIDDEN",			200,	nullptr },
		{ "NORMAL",			0,		"UPCURSOR" },
		{ "HOTSPOT",		0,		"HOTCURSOR" },
		{ "LEFT",			0,		"LEFTCURSOR" },
		{ "RIGHT",			0,		"RIGHTCURSOR" }
	};

	const CursorXObject *me = static_cast<CursorXObject *>(g_lingo->_state->me.u.obj);
	const Common::String windowName = g_lingo->pop().asString();
	const Common::String name = g_lingo->pop().asString();
	Window *window = g_director->findWindow(windowName);
	if (!window || !window->getCurrentMovie()) {
		warning("CursorXObj::m_setCursor(): No window '%s'", windowName.c_str());
		return;
	}

	Score *score = window->getCurrentMovie()->getScore();

	for (uint i = 0; i < ARRAYSIZE(cursors); i++) {
		if (!name.equalsIgnoreCase(cursors[i].name))
			continue;

		if (!cursors[i].resource) {
			score->_defaultCursor.readBuiltinType(cursors[i].builtin);
		} else {
			Common::File file;
			Common::ScopedPtr<Common::WinResources> library(file.open(me->_path) ? Common::WinResources::createFromEXE(&file) : nullptr);
			Common::ScopedPtr<Graphics::WinCursorGroup> group(library ? Graphics::WinCursorGroup::createCursorGroup(library.get(), Common::String(cursors[i].resource)) : nullptr);
			if (!group || group->cursors.empty()) {
				warning("CursorXObj::m_setCursor(): No cursor '%s' in '%s'", cursors[i].resource, me->_path.toString().c_str());
				return;
			}

			score->_defaultCursor.readFromCursor(*group->cursors[0].cursor, Common::String(cursors[i].resource));
		}

		score->renderCursor(window->getMousePos());
		return;
	}

	warning("CursorXObj::m_setCursor(): Unknown cursor '%s'", name.c_str());
}

}
