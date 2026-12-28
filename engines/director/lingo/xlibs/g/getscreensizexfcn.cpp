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
#include "director/lingo/xlibs/g/getscreensizexfcn.h"

/**************************************************
 *
 * USED IN:
 * the7colors
 * Rodney's Funscreen
 *
 **************************************************/

/*
 * GetScreenSize(left, top, right, bottom): "left,top,right,bottom" of
 * the screen which the rect of the stage is on
 */

namespace Director {

const char *const GetScreenSizeXFCN::xlibName = "GetScreenSize";
const XlibFileDesc GetScreenSizeXFCN::fileNames[] = {
	{ "GetScreenSize",	nullptr },
	{ nullptr,			nullptr },
};

static const BuiltinProto builtins[] = {
	{ "GetScreenSize", GetScreenSizeXFCN::m_GetScreenSize, 4, 4, 300, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

void GetScreenSizeXFCN::open(ObjectType type, const Common::Path &path) {
	g_lingo->initBuiltIns(builtins);
}

void GetScreenSizeXFCN::close(ObjectType type) {
	g_lingo->cleanupBuiltIns(builtins);
}

void GetScreenSizeXFCN::m_GetScreenSize(int nargs) {
	g_lingo->dropStack(nargs);
	Graphics::MacWindowManager *wm = g_director->getMacWindowManager();
	g_lingo->push(Common::String::format("0,0,%d,%d", wm->getWidth(), wm->getHeight()));
}

}
