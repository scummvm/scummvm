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

#include "common/archive.h"
#include "common/compression/unzip.h"

#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xtras/f/fileio.h"
#include "director/lingo/xtras/u/unzipxtra.h"

/**************************************************
 *
 * USED IN:
 * Standard Director Xtra
 *
 **************************************************/

/*
-- xtra UnzipXtra
new object me -- create a new child instance
UnzipFiles object me, string zipFileName, string destinationDirectory -- unzip a file.

- Director 10 and later, which use it for the packages of Xtras to download.
- UnzipFiles has no result and reports no errors. The names are full paths. Folders in the archive are kept, and files which
  exist are replaced. There are no other handlers, properties or callbacks.
Not implemented: real folders. The files go to the saved games, where only FileIO finds them. Archives with a password.
 */

namespace Director {

const char *UnzipXtraXtra::xlibName = "UnzipXtra";
const XlibFileDesc UnzipXtraXtra::fileNames[] = {
	{ "unzipxtra",   nullptr },
	{ nullptr,        nullptr },
};

static MethodProto xlibMethods[] = {
	{ "new",		UnzipXtraXtra::m_new,			0, 0,	1000 },
	{ "UnzipFiles",	UnzipXtraXtra::m_UnzipFiles,	2, 2,	1000 },
	{ nullptr, nullptr, 0, 0, 0 }
};

static BuiltinProto xlibBuiltins[] = {

	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

UnzipXtraXtraObject::UnzipXtraXtraObject(ObjectType ObjectType) :Object<UnzipXtraXtraObject>("UnzipXtra") {
	_objType = ObjectType;
}

bool UnzipXtraXtraObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum UnzipXtraXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(UnzipXtraXtra::xlibName);
	warning("UnzipXtraXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void UnzipXtraXtra::open(ObjectType type, const Common::Path &path) {
    UnzipXtraXtraObject::initMethods(xlibMethods);
    UnzipXtraXtraObject *xobj = new UnzipXtraXtraObject(type);
    if (type == kXtraObj) {
        g_lingo->_openXtras.push_back(xlibName);
        g_lingo->_openXtraObjects.push_back(xobj);
    }
    g_lingo->exposeXObject(xlibName, xobj);
    g_lingo->initBuiltIns(xlibBuiltins);
}

void UnzipXtraXtra::close(ObjectType type) {
    UnzipXtraXtraObject::cleanupMethods();
    g_lingo->_globalvars[xlibName] = Datum();

}

void UnzipXtraXtra::m_new(int nargs) {
	g_lingo->push(g_lingo->_state->me);
}

void UnzipXtraXtra::m_UnzipFiles(int nargs) {
	const Datum folder = g_lingo->pop();
	const Datum zipName = g_lingo->pop();
	if (folder.type != STRING || zipName.type != STRING) {
		g_lingo->lingoError("String expected");
		return;
	}

	g_lingo->push(Datum());

	// Problems with the archive are not reported to the movie
	Common::SeekableReadStream *file = FileIOXtra::openFile(*zipName.u.s);
	Common::Archive *zip = file ? Common::makeZipArchive(file) : nullptr;
	if (!zip) {
		warning("UnzipXtraXtra::m_UnzipFiles(): Cannot open '%s'", zipName.u.s->c_str());
		return;
	}

	Common::ArchiveMemberList members;
	zip->listMembers(members);
	Common::HashMap<Common::String, bool, Common::IgnoreCase_Hash, Common::IgnoreCase_EqualTo> names;
	for (auto &it : members) {
		if (it->isDirectory())
			continue;

		const Common::Path path = it->getPathInArchive();
		Common::SeekableReadStream *stream = it->createReadStream();
		if (!stream) {
			warning("UnzipXtraXtra::m_UnzipFiles(): Cannot read '%s'", path.toString().c_str());
			continue;
		}

		Common::Array<byte> data(stream->size());
		if (!data.empty())
			stream->read(data.data(), data.size());
		const bool failed = stream->err();
		delete stream;

		Common::String name = *folder.u.s;
		if (!name.hasSuffix(Common::String(g_director->_dirSeparator)))
			name += g_director->_dirSeparator;
		name += path.toString(g_director->_dirSeparator);

		// The saved games have no folders
		const Common::String savedName = getSavedFileName(name);
		if (names.contains(savedName))
			warning("STUB: UnzipXtraXtra::m_UnzipFiles(): '%s' replaces another file of the same name", name.c_str());
		names[savedName] = true;
		if (failed || !FileIOXtra::writeFile(name, data))
			warning("UnzipXtraXtra::m_UnzipFiles(): Cannot write '%s'", name.c_str());
	}

	delete zip;
	warning("STUB: UnzipXtraXtra::m_UnzipFiles(): the files are in the saved games, only FileIO finds them");
}

} // End of namespace Director
