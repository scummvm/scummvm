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

#include "common/memstream.h"

#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/lingo-values.h"
#include "director/lingo/xtras/f/fileio.h"
#include "director/lingo/xtras/p/propsave.h"

/**************************************************
 *
 * USED IN:
 * Missing: Since January
 *
 **************************************************/

/*
-- xtra propSave
* savePropsToDisk string fileName, any value, * -- optional propList with the following entries:
--                #type: fileType       Mac filetype (Mac-only)
--                #creator: creator     Mac file creator (Mac-only)
--                #prefsFolder: true    save the file to the OS prefs folder
* loadPropsFromDisk string fileName, * --
* propSaveGetError integer error --
 --returns error description
 */

/*
 * The files are big endian:
 *
 *   0  1, the version (16 bits)
 *   2  4 (16 bits)
 *   4  offset of the symbols
 *   8  number of symbols
 *  12  the value
 *
 * Symbols are texts with the length in 16 bits before them. All texts end with 0, and
 * have the characters of the Mac.
 */

namespace Director {

enum PropSaveError {
	kPropSaveReadError = 5004,
	kPropSaveNotCreated = 6001,
	kPropSaveWrongVersion = 7000,
	kPropSaveWrongHeader = 7001,
	kPropSaveWrongPath = 9001,
	kPropSaveNotFound = 9002
};

enum PropSaveType {
	kPropSaveVoid = 0,
	kPropSaveInt = 1,
	kPropSaveSymbol = 2,
	kPropSaveString = 3,
	kPropSavePicture = 5,
	kPropSaveFloat = 6,
	kPropSaveList = 7,
	kPropSavePoint = 8,
	kPropSaveRect = 9,
	kPropSavePropList = 10,
	kPropSaveMember = 11,
	kPropSaveCastLib = 12,
	kPropSaveSprite = 16,
	kPropSaveSound = 17,
	kPropSaveColor = 18,
	kPropSaveDate = 19,
	kPropSaveMedia = 20,
	kPropSaveOther = 21		// These and all others are the symbol #unknown
};

static const int kPropSaveMaxDepth = 1000;	// Safety limit

const char *PropSaveXtra::xlibName = "PropSave";
const XlibFileDesc PropSaveXtra::fileNames[] = {
	{ "propsave",	nullptr },
	{ nullptr,		nullptr },
};

static const MethodProto xlibMethods[] = {
	{ nullptr, nullptr, 0, 0, 0 }
};

static const BuiltinProto xlibBuiltins[] = {
	{ "savePropsToDisk", PropSaveXtra::m_savePropsToDisk, 2, 3, 500, HBLTIN },
	{ "loadPropsFromDisk", PropSaveXtra::m_loadPropsFromDisk, 1, 2, 500, HBLTIN },
	{ "propSaveGetError", PropSaveXtra::m_propSaveGetError, 1, 1, 500, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

PropSaveXtraObject::PropSaveXtraObject(ObjectType ObjectType) : Object<PropSaveXtraObject>("PropSave") {
	_objType = ObjectType;
}

bool PropSaveXtraObject::hasProp(const Common::String &propName) {
	return propName == "name";
}

Datum PropSaveXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(PropSaveXtra::xlibName);
	warning("PropSaveXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void PropSaveXtra::open(ObjectType type, const Common::Path &path) {
	PropSaveXtraObject::initMethods(xlibMethods);
	PropSaveXtraObject *xobj = new PropSaveXtraObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}

	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(xlibBuiltins);
}

void PropSaveXtra::close(ObjectType type) {
	PropSaveXtraObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();
}

static Common::CodePage getFileEncoding() {
	const Common::CodePage encoding = g_director->getPlatformEncoding();
	return encoding == Common::kWindows1252 ? Common::kMacRoman : encoding;
}

static Datum makeSymbol(const Common::String &name) {
	Datum symbol(name);
	symbol.type = SYMBOL;
	return symbol;
}

class PropSaveWriter {
public:
	Common::Array<byte> write(const Datum &value);

private:
	void writeValue(const Datum &value, int depth);
	void writeSymbol(uint32 type, const Common::String &name);

	Common::MemoryWriteStreamDynamic _values{DisposeAfterUse::YES};
	Common::StringArray _symbols;
};

void PropSaveWriter::writeSymbol(uint32 type, const Common::String &name) {
	uint index = 0;
	while (index < _symbols.size() && !_symbols[index].equalsIgnoreCase(name))
		index++;
	if (index == _symbols.size())
		_symbols.push_back(name);
	_values.writeUint32BE(type);
	_values.writeUint16BE(index);
}

void PropSaveWriter::writeValue(const Datum &value, int depth) {
	switch (value.type) {
	case VOID:
		_values.writeUint32BE(kPropSaveVoid);
		return;

	case INT:
		_values.writeUint32BE(kPropSaveInt);
		_values.writeSint32BE(value.u.i);
		return;

	case FLOAT:
		_values.writeUint32BE(kPropSaveFloat);
		_values.writeDoubleBE(value.u.f);
		return;

	case STRING: {
		const Common::String text = value.u.s->decode(Common::kUtf8).encode(getFileEncoding());
		_values.writeUint32BE(kPropSaveString);
		_values.writeUint32BE(text.size() + 1);
		_values.writeString(text);
		_values.writeByte(0);
		return;
	}

	case SYMBOL:
		writeSymbol(kPropSaveSymbol, *value.u.s);
		return;

	case ARRAY:
	case PARRAY: {
		const bool isArray = value.type == ARRAY;
		if (depth > kPropSaveMaxDepth)
			break;

		const uint count = MIN<uint>(isArray ? value.u.farr->arr.size() : value.u.parr->arr.size(), 0xffff);
		_values.writeUint32BE(isArray ? kPropSaveList : kPropSavePropList);
		_values.writeUint16BE(count);

		for (uint i = 0; i < count; i++) {
			if (!isArray)
				writeValue(value.u.parr->arr[i].p, depth + 1);
			writeValue(isArray ? value.u.farr->arr[i] : value.u.parr->arr[i].v, depth + 1);
		}

		return;
	}

	case POINT:
	case RECT:	// The vertical number comes first
		_values.writeUint32BE(value.type == POINT ? kPropSavePoint : kPropSaveRect);
		for (uint i = 0; i < value.u.farr->arr.size(); i++)
			_values.writeSint32BE(value.u.farr->arr[i ^ 1].asInt());
		return;

	case CASTREF:
		_values.writeUint32BE(kPropSaveMember);
		_values.writeSint32BE(value.u.cast->castLib);
		_values.writeSint32BE(value.u.cast->member);
		return;

	case CASTLIBREF:
	case SPRITEREF:
		_values.writeUint32BE(value.type == SPRITEREF ? kPropSaveSprite : kPropSaveCastLib);
		_values.writeUint16BE(value.u.i);
		return;

	case OBJECT:
		if (const ColorObject *color = LingoValues::toColor(value)) {
			byte rgb[4] = { 0, 0, 0, 1 };
			if (color->getPaletteIndex() >= 0) {
				rgb[0] = color->getPaletteIndex();
				rgb[3] = 0;
			} else {
				color->getRGB(rgb[0], rgb[1], rgb[2]);
			}

			_values.writeUint32BE(kPropSaveColor);
			_values.write(rgb, 4);
			return;
		}

		if (DateObject *date = LingoValues::toDate(value)) {
			const int64 days = date->getDay() - LingoValues::toDate(LingoValues::getDate(0))->getDay();
			_values.writeUint32BE(kPropSaveDate);
			_values.writeSint64BE(days * 86400 + date->getProp("seconds").asInt());
			return;
		}
		break;

	case MEDIA:
	case PICTUREREF:
		warning("STUB: PropSaveWriter::writeValue(): Media and pictures are written as #unknown");
		break;

	default:
		break;
	}

	writeSymbol(kPropSaveOther, "unknown");
}

Common::Array<byte> PropSaveWriter::write(const Datum &value) {
	writeValue(value, 1);
	Common::MemoryWriteStreamDynamic out(DisposeAfterUse::YES);
	out.writeUint16BE(1);
	out.writeUint16BE(4);
	out.writeUint32BE(12 + _values.size());
	out.writeUint32BE(_symbols.size());
	out.write(_values.getData(), _values.size());

	for (auto &it : _symbols) {
		const Common::String name = it.decode(Common::kUtf8).encode(getFileEncoding());
		out.writeUint16BE(name.size() + 1);
		out.writeString(name);
		out.writeByte(0);
	}

	return Common::Array<byte>(out.getData(), out.size());
}

class PropSaveReader {
public:
	PropSaveReader(const Common::Array<byte> &data) : _in(data.data(), data.size()) {}

	// Returns an error code or 0
	int read(Datum &value);

private:
	Datum readValue(int depth);
	Common::String readText(uint32 size);

	Common::MemoryReadStream _in;
	Common::StringArray _symbols;
	bool _isDamaged = false;
};

Common::String PropSaveReader::readText(uint32 size) {
	if (size > _in.size() - _in.pos()) {
		_isDamaged = true;
		return "";
	}
	const Common::String text = _in.readString(0, size);
	return text.decode(getFileEncoding()).encode(Common::kUtf8);
}

Datum PropSaveReader::readValue(int depth) {
	const uint32 type = _in.readUint32BE();
	_isDamaged |= _in.eos() || depth > kPropSaveMaxDepth;
	if (_isDamaged)
		return Datum();

	switch (type) {
	case kPropSaveVoid:
		return Datum();

	case kPropSaveInt:
		return Datum((int)_in.readSint32BE());

	case kPropSaveString:
		return Datum(readText(_in.readUint32BE()));

	case kPropSaveFloat:
		return Datum(_in.readDoubleBE());

	case kPropSaveList:
	case kPropSavePropList: {
		const uint count = _in.readUint16BE();
		Datum list;
		list.type = type == kPropSaveList ? ARRAY : PARRAY;

		if (type == kPropSaveList)
			list.u.farr = new FArray();
		else
			list.u.parr = new PArray();

		for (uint i = 0; i < count && !_isDamaged; i++) {
			const Datum value = readValue(depth + 1);
			if (type == kPropSaveList)
				list.u.farr->arr.push_back(value);
			else
				list.u.parr->arr.push_back(PCell(value, readValue(depth + 1)));
		}

		return list;
	}

	case kPropSavePoint:
	case kPropSaveRect: {
		Datum value;
		value.type = type == kPropSavePoint ? POINT : RECT;
		value.u.farr = new FArray();

		for (int i = type == kPropSavePoint ? 1 : 2; i; i--) {
			const int y = _in.readSint32BE(), x = _in.readSint32BE();
			value.u.farr->arr.push_back(Datum(x));
			value.u.farr->arr.push_back(Datum(y));
		}

		return value;
	}

	case kPropSaveMember: {
		const int castLib = _in.readSint32BE();
		return Datum(CastMemberID(_in.readSint32BE(), castLib));
	}

	case kPropSaveCastLib:
	case kPropSaveSprite: {
		Datum value((int)_in.readUint16BE());
		value.type = type == kPropSaveSprite ? SPRITEREF : CASTLIBREF;
		return value;
	}

	case kPropSaveSound:
		warning("STUB: PropSaveReader::readValue(): Sound channels are read as numbers");
		return Datum((int)_in.readUint16BE());

	case kPropSaveColor: {
		const byte r = _in.readByte(), g = _in.readByte(), b = _in.readByte();
		return Datum(_in.readByte() ? new ColorObject(r, g, b) : new ColorObject(r));
	}

	case kPropSaveDate: {
		const int64 time = _in.readSint64BE();
		const int64 days = (time >= 0 ? time : time - 86399) / 86400;
		const int64 epoch = LingoValues::toDate(LingoValues::getDate(0))->getDay();
		return Datum(new DateObject((int)CLIP<int64>(epoch + days, 0, 700000000), (int)(time - days * 86400)));
	}

	case kPropSavePicture:
	case kPropSaveMedia: {
		warning("STUB: PropSaveReader::readValue(): Media and pictures are read as VOID");
		const uint32 size = _in.readUint32BE();
		_isDamaged |= size > _in.size() - _in.pos();
		if (!_isDamaged)
			_in.skip(size);
		return Datum();
	}

	default: {
		const uint index = _in.readUint16BE();
		return index < _symbols.size() ? makeSymbol(_symbols[index]) : Datum();
	}
	}
}

int PropSaveReader::read(Datum &value) {
	const uint16 version = _in.readUint16BE(), headerSize = _in.readUint16BE();
	const uint32 symbolsPos = _in.readUint32BE(), count = _in.readUint32BE();
	if (_in.size() < 4)
		return kPropSaveReadError;
	if (version != 1)
		return kPropSaveWrongVersion;
	if (headerSize != 4)
		return kPropSaveWrongHeader;
	if (_in.eos() || symbolsPos > _in.size())
		return kPropSaveReadError;

	_in.seek(symbolsPos);
	for (uint32 i = 0; i < count && !_isDamaged; i++)
		_symbols.push_back(readText(_in.readUint16BE()));
	_in.seek(12);
	value = readValue(1);
	return _isDamaged || _in.eos() ? kPropSaveReadError : 0;
}

// Empty if the folder does not exist. The names of preferences have none.
static Common::String getFilePath(const Datum &path, const Datum &options) {
	const Common::String name = path.asString();
	if (options.type == PARRAY)
		for (auto &it : options.u.parr->arr)
			if (it.p.asString().equalsIgnoreCase("prefsFolder") && it.v.asInt())
				return name;
	const size_t folderEnd = name.findLastOf(g_director->_dirSeparator);
	return folderEnd != Common::String::npos && FileIOXtra::folderExists(name.substr(0, folderEnd + 1)) ? name : "";
}

// The original does not take other values for the name
static bool hasFileName(int nargs) {
	if (g_lingo->peek(nargs - 1).type == STRING)
		return true;
	g_lingo->lingoError("String expected");
	g_lingo->dropStack(nargs);
	g_lingo->pushVoid();
	return false;
}

// VOID if it worked, or an error code
void PropSaveXtra::m_savePropsToDisk(int nargs) {
	if (!hasFileName(nargs))
		return;

	const Datum options = nargs > 2 ? g_lingo->pop() : Datum();
	const Common::Array<byte> data = PropSaveWriter().write(g_lingo->pop());
	const Common::String path = getFilePath(g_lingo->pop(), options);
	if (path.empty())
		g_lingo->push(Datum(kPropSaveWrongPath));
	else if (!FileIOXtra::writeFile(path, data))
		g_lingo->push(Datum(kPropSaveNotCreated));
	else
		g_lingo->pushVoid();
}

// The value or an error code
void PropSaveXtra::m_loadPropsFromDisk(int nargs) {
	if (!hasFileName(nargs))
		return;

	const Datum options = nargs > 1 ? g_lingo->pop() : Datum();
	const Common::String path = getFilePath(g_lingo->pop(), options);
	Common::Array<byte> data;
	Datum value;
	int error = kPropSaveWrongPath;
	if (!path.empty())
		error = FileIOXtra::readFile(path, data) ? PropSaveReader(data).read(value) : kPropSaveNotFound;
	g_lingo->push(error ? Datum(error) : value);
}

void PropSaveXtra::m_propSaveGetError(int nargs) {
	static const struct {
		int code;
		const char *text;
	} errors[] = {
		{ 5000, "list access error" },
		{ 5001, "problem appending to list" },
		{ 5002, "could not convert from Lingo value" },
		{ 5003, "could not convert to Lingo value" },
		{ kPropSaveReadError, "read error" },
		{ 6000, "could not delete existing file (in use?)" },
		{ kPropSaveNotCreated, "could not create file" },
		{ 6002, "could not set pathname spec" },
		{ 6003, "problem opening stream" },
		{ 6004, "problem writing to stream" },
		{ 6005, "problem positioning stream" },
		{ 6006, "problem getting stream position" },
		{ 6007, "write error" },
		{ kPropSaveWrongVersion, "wrong file version" },
		{ kPropSaveWrongHeader, "header size incorrect" },
		{ 8000, "failed to create file2 interface" },
		{ 8001, "failed to create pathname interface" },
		{ 8002, "failed to create file interface" },
		{ 8003, "failed to create stream interface" },
		{ kPropSaveWrongPath, "could not resolve path" },
		{ kPropSaveNotFound, "file not found" }
	};

	const int code = g_lingo->pop().asInt();
	for (auto &it : errors) {
		if (it.code == code) {
			g_lingo->push(Datum(Common::String(it.text)));
			return;
		}
	}

	g_lingo->push(Datum(Common::String("unknown error")));
}

} // End of namespace Director
