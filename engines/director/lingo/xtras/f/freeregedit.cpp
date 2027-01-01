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

#include "common/formats/ini-file.h"
#include "common/tokenizer.h"

#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xtras/b/budapi.h"
#include "director/lingo/xtras/f/fileio.h"
#include "director/lingo/xtras/f/freeregedit.h"

/**************************************************
 *
 * USED IN:
 * Burnin' Rubber
 * GoKartGo! Nitro
 *
 **************************************************/

/*
-- xtra FreeRegEdit
new object me

* freeReadRegString string KeyName, string ValueName, string Default, string RootKey -- Returns the value (string ) associated with the Keyname. 
* freeReadRegNum string KeyName, string ValueName, integer Default, string RootKey -- Returns the  value (number) associated with the Keyname. 
* freeWriteRegString string KeyName, string ValueName, string Data, string RootKey -- freeWriteRegString writes a string into the  Registry
* freeWriteRegNum string KeyName, string ValueName, integer Data, string RootKey -- freeWriteRegNum writes a number  into the Windows Registry.
* freeCreateRegKey string KeyName, string RootKey -- freeCreateRegKey creates a new key  into the Registry
* freeDeleteRegKey string KeyName, string RootKey -- freeDeleteRegKey deletes key from  the  Registry.
* freeEnumRegKey string KeyName, string RootKey -- freeEnumRegKey enumerates subkeys.
* freeEnumRegValue string KeyName, string RootKey -- feeEnumRegValue enumerates values.
* freeReadINI string Section, string KeyName, string Default, string IniFile -- freeReadINI gets a string from a Windows ini file.
* freeWriteINI string Section, string KeyName, string NewValue, string IniFile -- freeWriteINI writes a string into a Windows ini file.
* freeIsNT -- Returns 1 if NT runs.
* freeDeleteRegValue string KeyName, string ValueName, string RootKey -- freeDeleteRegValue deletes value from  the  Registry.
* freeReadINISection string Section, string IniFile -- Retrieves all of the keys and values for the specified sect
* freeDeleteINISection string Section, string IniFile -- Function deleteses the keys and values under section.
* freeReadINISectionNames string IniFile -- Retrieves the names of all sections in an initialization fi

-- FreeRegedit 1.1.1
-- 
-- (c) 2001 FreeXtras, András Kenéz
-- Freeware
-- http://freextras.freeweb.hu/
 */

namespace Director {

const char *FreeRegEditXtra::xlibName = "FreeRegEdit";
const XlibFileDesc FreeRegEditXtra::fileNames[] = {
	{ "freeregedit",   nullptr },
	{ nullptr,        nullptr },
};

static MethodProto xlibMethods[] = {
	{ "new",				FreeRegEditXtra::m_new,		 0, 0,	500 },

	{ nullptr, nullptr, 0, 0, 0 }
};

static BuiltinProto xlibBuiltins[] = {
	{ "freeReadRegString", FreeRegEditXtra::m_freeReadRegString, 4, 4, 500, HBLTIN },
	{ "freeReadRegNum", FreeRegEditXtra::m_freeReadRegNum, 4, 4, 500, HBLTIN },
	{ "freeWriteRegString", FreeRegEditXtra::m_freeWriteRegString, 4, 4, 500, HBLTIN },
	{ "freeWriteRegNum", FreeRegEditXtra::m_freeWriteRegNum, 4, 4, 500, HBLTIN },
	{ "freeCreateRegKey", FreeRegEditXtra::m_freeCreateRegKey, 2, 2, 500, HBLTIN },
	{ "freeDeleteRegKey", FreeRegEditXtra::m_freeDeleteRegKey, 2, 2, 500, HBLTIN },
	{ "freeEnumRegKey", FreeRegEditXtra::m_freeEnumRegKey, 2, 2, 500, HBLTIN },
	{ "freeEnumRegValue", FreeRegEditXtra::m_freeEnumRegValue, 2, 2, 500, HBLTIN },
	{ "freeReadINI", FreeRegEditXtra::m_freeReadINI, 4, 4, 500, HBLTIN },
	{ "freeWriteINI", FreeRegEditXtra::m_freeWriteINI, 4, 4, 500, HBLTIN },
	{ "freeIsNT", FreeRegEditXtra::m_freeIsNT, 0, 0, 500, HBLTIN },
	{ "freeDeleteRegValue", FreeRegEditXtra::m_freeDeleteRegValue, 3, 3, 500, HBLTIN },
	{ "freeReadINISection", FreeRegEditXtra::m_freeReadINISection, 2, 2, 500, HBLTIN },
	{ "freeDeleteINISection", FreeRegEditXtra::m_freeDeleteINISection, 2, 2, 500, HBLTIN },
	{ "freeReadINISectionNames", FreeRegEditXtra::m_freeReadINISectionNames, 1, 1, 500, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

FreeRegEditXtraObject::FreeRegEditXtraObject(ObjectType ObjectType) :Object<FreeRegEditXtraObject>("FreeRegEdit") {
	_objType = ObjectType;
}

bool FreeRegEditXtraObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum FreeRegEditXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(FreeRegEditXtra::xlibName);
	warning("FreeRegEditXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void FreeRegEditXtra::open(ObjectType type, const Common::Path &path) {
	FreeRegEditXtraObject::initMethods(xlibMethods);
	FreeRegEditXtraObject *xobj = new FreeRegEditXtraObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}

	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(xlibBuiltins);
}

void FreeRegEditXtra::close(ObjectType type) {
	FreeRegEditXtraObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();
}

void FreeRegEditXtra::m_new(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

// The registry is empty, so there are only the default values
static void readRegistry() {
	g_lingo->pop();	// The root
	const Datum defaultValue = g_lingo->pop();
	const Common::String name = g_lingo->pop().asString();
	const Common::String key = g_lingo->pop().asString();
	debugC(5, kDebugLingoExec, "FreeRegEditXtra: no value \"%s\" of the registry key \"%s\"", name.c_str(), key.c_str());
	g_lingo->push(defaultValue);
}

void FreeRegEditXtra::m_freeReadRegString(int nargs) {
	readRegistry();
}

void FreeRegEditXtra::m_freeReadRegNum(int nargs) {
	readRegistry();
}

// The registry is not written
XOBJSTUB(FreeRegEditXtra::m_freeWriteRegString, 0)
XOBJSTUB(FreeRegEditXtra::m_freeWriteRegNum, 0)
XOBJSTUB(FreeRegEditXtra::m_freeCreateRegKey, Common::String("UNABE_TO_CREATE_KEY"))	// Not our typo
XOBJSTUB(FreeRegEditXtra::m_freeDeleteRegKey, 0)
XOBJSTUB(FreeRegEditXtra::m_freeDeleteRegValue, 0)

static void listRegistry(int nargs) {
	g_lingo->dropStack(nargs);
	Datum list = newList();
	list.u.farr->arr.push_back(Common::String("UNKNOWN_KEY"));
	g_lingo->push(list);
}

void FreeRegEditXtra::m_freeEnumRegKey(int nargs) {
	listRegistry(nargs);
}

void FreeRegEditXtra::m_freeEnumRegValue(int nargs) {
	listRegistry(nargs);
}

void FreeRegEditXtra::m_freeReadINI(int nargs) {
	BudAPIXtra::m_baReadIni(nargs);
}

void FreeRegEditXtra::m_freeWriteINI(int nargs) {
	BudAPIXtra::m_baWriteIni(nargs);
}

void FreeRegEditXtra::m_freeIsNT(int nargs) {
	g_lingo->push(1);
}

// The original joins the lines with semicolons and splits them again
static void addLine(Datum &list, const Common::String &line) {
	Common::StringTokenizer parts(line, ";");
	while (!parts.empty())
		list.u.farr->arr.push_back(parts.nextToken());
}

void FreeRegEditXtra::m_freeReadINISection(int nargs) {
	Common::INIFile ini;
	BudAPIXtra::loadIni(ini, BudAPIXtra::popPath());
	const Common::String section = g_lingo->pop().asString();
	Datum list = newList();
	if (ini.hasSection(section)) {
		for (auto &it : ini.getKeys(section))
			addLine(list, it.key + "=" + it.value);
	}

	g_lingo->push(list);
}

// 1 if there is such a file, with or without the section
void FreeRegEditXtra::m_freeDeleteINISection(int nargs) {
	const Common::String path = BudAPIXtra::popPath();
	const Common::String section = g_lingo->pop().asString();
	Common::Array<byte> data;
	const bool exists = FileIOXtra::readFile(path, data);
	Common::INIFile ini;
	BudAPIXtra::loadIni(ini, path);

	if (ini.hasSection(section)) {
		ini.removeSection(section);
		BudAPIXtra::saveIni(ini, path);
	}

	g_lingo->push(exists ? 1 : 0);
}

void FreeRegEditXtra::m_freeReadINISectionNames(int nargs) {
	Common::INIFile ini;
	BudAPIXtra::loadIni(ini, BudAPIXtra::popPath());
	Datum list = newList();
	for (auto &it : ini.getSections())
		addLine(list, it.name);
	g_lingo->push(list);
}

} // End of namespace Director
