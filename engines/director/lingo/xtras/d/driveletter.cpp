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
#include "director/lingo/xtras/d/driveletter.h"
#include "director/lingo/xtras/f/fileio.h"

/**************************************************
 *
 * USED IN:
 * Starship Creator Warp II
 *
 **************************************************/

/*
-- xtra DriveLetter
new object me
-- DriveLetter Xtra --
FindDriveLetter object me, string volumeName, integer forCDROMOnly--Return drive letter of the specified volume
GetWindowVersion object me --
GetIEVersion object me --
IsDirectXInstalled object me --
 */

namespace Director {

const char *const DriveLetterXtra::xlibName = "DriveLetter";
const XlibFileDesc DriveLetterXtra::fileNames[] = {
	{ "drixtra",	nullptr },
	{ nullptr,		nullptr },
};

static const MethodProto xlibMethods[] = {
	{ "new",		DriveLetterXtra::m_new,	0, 0,	500 },
	{ "FindDriveLetter",		DriveLetterXtra::m_FindDriveLetter,	2, 2,	500 },
	{ "GetWindowVersion",		DriveLetterXtra::m_GetWindowVersion,	0, 0,	500 },
	{ "GetIEVersion",		DriveLetterXtra::m_GetIEVersion,	0, 0,	500 },
	{ "IsDirectXInstalled",		DriveLetterXtra::m_IsDirectXInstalled,	0, 0,	500 },
	{ nullptr, nullptr, 0, 0, 0 }
};

static const BuiltinProto xlibBuiltins[] = {
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

DriveLetterXtraObject::DriveLetterXtraObject(ObjectType objType) : Object<DriveLetterXtraObject>("DriveLetter") {
	_objType = objType;
}

bool DriveLetterXtraObject::hasProp(const Common::String &propName) {
	return propName == "name";
}

Datum DriveLetterXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(DriveLetterXtra::xlibName);
	warning("DriveLetterXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void DriveLetterXtra::open(ObjectType type, const Common::Path &path) {
	DriveLetterXtraObject::initMethods(xlibMethods);
	DriveLetterXtraObject *xobj = new DriveLetterXtraObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}

	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(xlibBuiltins);
}

void DriveLetterXtra::close(ObjectType type) {
	DriveLetterXtraObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();
}

void DriveLetterXtra::m_new(int nargs) {
	g_lingo->push(g_lingo->_state->me);
}

// The names of the disks are not known. A movie looks for its own CD, which is always there.
void DriveLetterXtra::m_FindDriveLetter(int nargs) {
	const Datum isCDOnly = g_lingo->pop();
	const Datum name = g_lingo->pop();
	if (name.type != STRING || isCDOnly.type != INT) {
		g_lingo->lingoError(name.type != STRING ? "String expected" : "Integer expected");
		g_lingo->pushVoid();
		return;
	}

	// The hard disk has no name
	const bool isHardDisk = name.asString().empty();
	Common::String result;
	for (char letter = 'A'; letter <= 'Z' && result.empty(); letter++) {
		const FileIOXtra::DriveType type = FileIOXtra::getDriveType(Common::String(letter));
		if (isHardDisk ? type == FileIOXtra::kDriveFixed && !isCDOnly.asInt() : type == FileIOXtra::kDriveCDROM)
			result = Common::String(letter);
	}

	g_lingo->push(result);
}

// "32" for Windows 3.1 and "NT" are the others
void DriveLetterXtra::m_GetWindowVersion(int nargs) {
	g_lingo->push(Common::String("95"));
}

// Internet Explorer is not there
void DriveLetterXtra::m_GetIEVersion(int nargs) {
	g_lingo->push(-1);
}

void DriveLetterXtra::m_IsDirectXInstalled(int nargs) {
	g_lingo->push(1);
}

} // End of namespace Director
