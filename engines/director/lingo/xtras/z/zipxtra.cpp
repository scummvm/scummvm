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

#include "common/crc.h"
#include "common/memstream.h"

#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xtras/f/fileio.h"
#include "director/lingo/xtras/z/zipxtra.h"

/**************************************************
 *
 * USED IN:
 * Standard Director Xtra
 *
 **************************************************/

/*
-- xtra ZipXtra
new object me -- create a new child instance
ZipFiles object me, string zipDirectory, string zipFileName, any fileList -- create zip file.
CabFiles object me, string zipDirectory, string zipFileName, any fileList -- create zip file.
JarFiles object me, string zipDirectory, string zipFileName, any fileList -- create zip file.

- Director 8 and later, which use it to publish movies.
- The handlers have no result and report no errors. The folder needs its separator at the end, the files are in the same folder.
- Files which cannot be read are left out. Without a list the archive is empty.
 */

namespace Director {

const char *ZipXtraXtra::xlibName = "ZipXtra";
const XlibFileDesc ZipXtraXtra::fileNames[] = {
	{ "zipxtra", nullptr },
	{ nullptr, nullptr },
};

static MethodProto xlibMethods[] = {
	{ "new",				ZipXtraXtra::m_new,		 0, 0,	800 },
	{ "ZipFiles",				ZipXtraXtra::m_ZipFiles,		 3, 3,	800 },
	{ "CabFiles",				ZipXtraXtra::m_CabFiles,		 3, 3,	800 },
	{ "JarFiles",				ZipXtraXtra::m_JarFiles,		 3, 3,	800 },
	{ nullptr, nullptr, 0, 0, 0 }
};

static BuiltinProto xlibBuiltins[] = {
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

ZipXtraXtraObject::ZipXtraXtraObject(ObjectType objType) : Object<ZipXtraXtraObject>("ZipXtra") {
	_objType = objType;
}

bool ZipXtraXtraObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum ZipXtraXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(ZipXtraXtra::xlibName);
	warning("ZipXtraXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void ZipXtraXtra::open(ObjectType type, const Common::Path &path) {
	ZipXtraXtraObject::initMethods(xlibMethods);
	ZipXtraXtraObject *xobj = new ZipXtraXtraObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}

	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(xlibBuiltins);
}

void ZipXtraXtra::close(ObjectType type) {
	ZipXtraXtraObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();
}

void ZipXtraXtra::m_new(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

// shortcut: nothing is compressed. The original does it for the JAR and CAB files, do the same when a movie looks at their size.
static void writeZip(Common::WriteStream &out, const Common::StringArray &names, const Common::Array<Common::Array<byte> > &files) {
	const uint16 date = 0x5c21, time = 0;	// 1 January 2026
	Common::MemoryWriteStreamDynamic directory(DisposeAfterUse::YES);

	for (uint i = 0; i < files.size(); i++) {
		const uint32 offset = out.pos();
		const uint32 crc = Common::CRC32().crcFast(files[i].data(), files[i].size());

		out.writeUint32BE(0x504b0304);
		directory.writeUint32BE(0x504b0102);
		directory.writeUint16LE(10);	// Made by version 1.0

		Common::WriteStream *const streams[] = { &out, &directory };
		for (uint j = 0; j < ARRAYSIZE(streams); j++) {
			streams[j]->writeUint16LE(10);	// Needs version 1.0
			streams[j]->writeUint16LE(0);
			streams[j]->writeUint16LE(0);	// Stored
			streams[j]->writeUint16LE(time);
			streams[j]->writeUint16LE(date);
			streams[j]->writeUint32LE(crc);
			streams[j]->writeUint32LE(files[i].size());
			streams[j]->writeUint32LE(files[i].size());
			streams[j]->writeUint16LE(names[i].size());
			streams[j]->writeUint16LE(0);	// Extra field
		}

		for (uint j = 0; j < 5; j++)	// Comment, disk, attributes
			directory.writeUint16LE(0);
		directory.writeUint32LE(offset);
		out.writeString(names[i]);
		directory.writeString(names[i]);
		out.write(files[i].data(), files[i].size());
	}

	const uint32 start = out.pos();
	out.write(directory.getData(), directory.size());
	out.writeUint32BE(0x504b0506);
	out.writeUint32LE(0);	// Disks
	out.writeUint16LE(files.size());
	out.writeUint16LE(files.size());
	out.writeUint32LE(directory.size());
	out.writeUint32LE(start);
	out.writeUint16LE(0);	// Comment
}

static void writeCab(Common::WriteStream &out, const Common::StringArray &names, const Common::Array<Common::Array<byte> > &files) {
	const uint16 date = 0x5c21, time = 0;
	const uint kBlockSize = 0x8000;
	Common::Array<byte> all;
	uint32 start = 36 + 8;
	for (uint i = 0; i < files.size(); i++) {
		all.push_back(files[i]);
		start += 16 + names[i].size() + 1;
	}

	const uint32 blocks = (all.size() + kBlockSize - 1) / kBlockSize;

	out.writeUint32BE(MKTAG('M', 'S', 'C', 'F'));
	out.writeUint32LE(0);
	out.writeUint32LE(start + blocks * 8 + all.size());
	out.writeUint32LE(0);
	out.writeUint32LE(36 + 8);	// First file
	out.writeUint32LE(0);
	out.writeUint16LE(0x0103);
	out.writeUint16LE(1);	// Folders
	out.writeUint16LE(files.size());
	out.writeUint16LE(0);
	out.writeUint32LE(0);

	out.writeUint32LE(start);
	out.writeUint16LE(blocks);
	out.writeUint16LE(0);	// Not compressed

	uint32 offset = 0;
	for (uint i = 0; i < files.size(); i++) {
		out.writeUint32LE(files[i].size());
		out.writeUint32LE(offset);
		out.writeUint16LE(0);
		out.writeUint16LE(date);
		out.writeUint16LE(time);
		out.writeUint16LE(0x20);
		out.writeString(names[i]);
		out.writeByte(0);
		offset += files[i].size();
	}

	for (uint32 pos = 0; pos < all.size(); pos += kBlockSize) {
		const uint size = MIN<uint>(kBlockSize, all.size() - pos);
		out.writeUint32LE(0);	// No checksum
		out.writeUint16LE(size);
		out.writeUint16LE(size);
		out.write(all.data() + pos, size);
	}
}

static void writeArchive(bool cab) {
	const Datum list = g_lingo->pop();
	const Datum archiveName = g_lingo->pop();
	const Datum folder = g_lingo->pop();
	if (folder.type != STRING || archiveName.type != STRING) {
		g_lingo->lingoError("String expected");
		return;
	}

	g_lingo->push(Datum());

	Common::StringArray names;
	Common::Array<Common::Array<byte> > files;
	for (uint i = 0; list.type == ARRAY && i < list.u.farr->arr.size(); i++) {
		const Common::String name = list.u.farr->arr[i].asString();
		Common::Array<byte> data;
		if (!FileIOXtra::readFile(*folder.u.s + name, data)) {
			warning("ZipXtra: Cannot read '%s'", name.c_str());
			continue;
		}

		names.push_back(name);
		files.push_back(data);
	}

	Common::MemoryWriteStreamDynamic out(DisposeAfterUse::YES);
	if (cab)
		writeCab(out, names, files);
	else
		writeZip(out, names, files);
	if (!FileIOXtra::writeFile(*folder.u.s + *archiveName.u.s, Common::Array<byte>(out.getData(), out.size())))
		warning("ZipXtra: Cannot write '%s'", archiveName.u.s->c_str());
}

void ZipXtraXtra::m_ZipFiles(int nargs) {
	writeArchive(false);
}

void ZipXtraXtra::m_CabFiles(int nargs) {
	writeArchive(true);
}

void ZipXtraXtra::m_JarFiles(int nargs) {
	writeArchive(false);
}

} // End of namespace Director
