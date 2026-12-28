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
#include "director/lingo/xlibs/g/getpreffolderpath.h"

/*************************************
 *
 * USED IN:
 * Star Trek: The Next Generation Interactive Technical Manual (Mac)
 *
 *************************************/

// GetPrefFolderPath() returns the path with a colon at the end

namespace Director {

const char *const GetPrefFolderPath::xlibName = "GetPrefFolderPath";
const XlibFileDesc GetPrefFolderPath::fileNames[] = {
	{ "GetPrefFolderPath",	nullptr },
	{ nullptr,	nullptr },
};

static const BuiltinProto builtins[] = {
	{ "GetPrefFolderPath",	GetPrefFolderPath::b_getPrefFolderPath, -1, 0, 300, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

void GetPrefFolderPath::open(ObjectType type, const Common::Path &path) {
	g_lingo->initBuiltIns(builtins);
}

void GetPrefFolderPath::close(ObjectType type) {
	g_lingo->cleanupBuiltIns(builtins);
}

void GetPrefFolderPath::b_getPrefFolderPath(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Common::String(nargs ? "Error: Too many parameters" : "Macintosh HD:System Folder:Preferences:"));
}

} // End of namespace Director
