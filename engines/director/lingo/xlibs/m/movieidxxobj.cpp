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

#include "common/macresman.h"
#include "common/system.h"

#include "director/director.h"
#include "director/archive.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xlibs/m/movieidxxobj.h"

/**************************************************
 *
 * USED IN:
 * Jewels of the Oracle - Win
 * Jewels of the Oracle - Mac
 *
 **************************************************/

/*
-- MovieIdx External Factory. 16/03/95 - AAF - New
MovieIdx
I     mNew --Creates a new instance of the XObject
X     mDispose --Disposes of XObject instance
SS    mMovieInfo, movieName --Returns movie information for a given name

-- MovieIdx, Movie Index XObject - aep 95.05.01
I mNew --  read map given file name
X mDispose --  dispose of map
SS mMovieInfo -- return info given name
 */

namespace Director {

const char *const MovieIdxXObj::xlibName = "MovieIdx";
const XlibFileDesc MovieIdxXObj::fileNames[] = {
	{ "MovieIdx",		nullptr },
	{ nullptr,			nullptr },
};

static const MethodProto xlibMethods[] = {
	{ "new",				MovieIdxXObj::m_new,		 0, 0,	400 },
	{ "dispose",				MovieIdxXObj::m_dispose,		 0, 0,	400 },
	{ "movieInfo",				MovieIdxXObj::m_movieInfo,		 1, 1,	400 },
	{ nullptr, nullptr, 0, 0, 0 }
};

MovieIdxXObject::MovieIdxXObject(ObjectType ObjectType) :Object<MovieIdxXObject>("MovieIdx") {
	_objType = ObjectType;
}

// The library contains the table of the movies, sorted by name:
// number of the file, name, offset, length and two flags (sound, show every frame)
static void readTable(const Common::Path &path, Common::HashMap<Common::String, Common::String> &infos) {
	static const char *const firstName = "00A_01";
	const bool isMac = g_director->getPlatform() == Common::kPlatformMacintosh;

	Common::ScopedPtr<Common::SeekableReadStream> stream;
	MacArchive archive;
	if (!isMac) {
		stream.reset(Common::MacResManager::openFileOrDataFork(path));
	} else if (archive.openFile(path)) {
		const Common::Array<uint32> ids = archive.getResourceIDList(MKTAG('X', 'C', 'O', 'D'));
		if (!ids.empty())
			stream.reset(archive.getResource(MKTAG('X', 'C', 'O', 'D'), ids[0]));
	}

	if (!stream)
		return;

	Common::Array<byte> data(stream->size());
	data.resize(stream->read(data.data(), data.size()));

	uint name = 0;
	while (name + 6 <= data.size() && memcmp(&data[name], firstName, 6))
		name++;
	if (name + 6 > data.size() || name < 3) {
		warning("MovieIdxXObj: The table is not in '%s'", path.toString().c_str());
		return;
	}

	if (isMac) {
		for (uint pos = name - 3; pos + 22 <= data.size() && READ_BE_UINT16(&data[pos]); pos += 22) {
			const byte *record = &data[pos];
			infos[Common::String((const char *)record + 3, MIN<uint>(record[2], 9))] = Common::String::format("%d,%d,%d,%d,%d",
				READ_BE_UINT16(record), READ_BE_UINT32(record + 12), READ_BE_UINT32(record + 16), record[20] != 0, record[21] != 0);
		}

		return;
	}

	// The names follow after the numbers, each with an extra letter in front
	uint count = 0;
	for (uint end = name - 1; end >= 18; end--) {
		// The last record is empty but for the pointer to its name
		if (READ_LE_UINT32(&data[end - 18 + 2]) == 0xffff && !READ_LE_UINT16(&data[end - 18])) {
			for (uint pos = end - 18; pos >= 18 && READ_LE_UINT32(&data[pos - 18 + 2]) == 0xffff; pos -= 18)
				count++;

			for (uint pos = end - 18 - count * 18; count; count--, pos += 18) {
				const byte *record = &data[pos];
				uint length = 0;
				while (name + length < data.size() && data[name + length])
					length++;

				infos[Common::String((const char *)&data[MIN<uint>(name, data.size() - 1)], length)] = Common::String::format("%d,%d,%d,%d,%d",
					READ_LE_UINT16(record), READ_LE_UINT32(record + 6), READ_LE_UINT32(record + 10), READ_LE_UINT16(record + 14) != 0, READ_LE_UINT16(record + 16) != 0);
				name += length + 2;
			}

			return;
		}
	}
}

void MovieIdxXObj::open(ObjectType type, const Common::Path &path) {
	if (type == kXObj) {
		MovieIdxXObject::initMethods(xlibMethods);
		MovieIdxXObject *xobj = new MovieIdxXObject(kXObj);
		readTable(path, xobj->_infos);
		g_lingo->exposeXObject(xlibName, xobj);
	}
}

void MovieIdxXObj::close(ObjectType type) {
	if (type == kXObj) {
		MovieIdxXObject::cleanupMethods();
		g_lingo->_globalvars[xlibName] = Datum();
	}
}

void MovieIdxXObj::m_new(int nargs) {
	g_lingo->push(g_lingo->_state->me);
}

void MovieIdxXObj::m_dispose(int nargs) {
}

void MovieIdxXObj::m_movieInfo(int nargs) {
	const MovieIdxXObject *me = static_cast<MovieIdxXObject *>(g_lingo->_state->me.u.obj);
	g_lingo->push(me->_infos.getValOrDefault(g_lingo->pop().asString()));
}

}
