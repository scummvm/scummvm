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

/*
ByteArray([size [, value]]) or ByteArray(string), Director 11.5: bytes with a position. ilk is #byteArray.

Properties: length, bytesRemaining (read only), position (from 1 to length + 1), endian (#littleEndian, #bigEndian)
a[i] is a number from 0 to 255; the one after the last can be set, too.
Methods, all at the position, which moves on; writing goes over the end:
readBoolean(), readInt8(), readInt16(), readInt32(), readFloat32(), readFloat64(), and write... with a value
writeByteArray(byte array [, start [, size]]), readByteArray(size [, byte array [, start]])
writeString(text [, charset]) and readString([charset]): the size as 32 bit before it
writeRawString(text, size [, charset]), readRawString(size [, charset])
toHexString(start, size)
compress(), uncompress(): all of it, as zlib
*/

#include "common/compression/deflate.h"
#include "common/memstream.h"

#include "director/director.h"
#include "director/lingo/lingo-bytearray.h"

namespace Director {

static bool isNumber(const Datum &d) {
	return d.type == INT || d.type == FLOAT;
}

static ByteArrayObject *getMe() {
	return static_cast<ByteArrayObject *>(g_lingo->_state->me.u.obj);
}

Common::String ByteArrayObject::asString() {
	Common::String text;
	for (uint i = 0; i < _data.size() && i < 10; i++)
		text += Common::String::format("%s0x%x", i ? ", " : "", _data[i]);
	return Common::String::format("<ByteArrayObject length = %d ByteArray = %s> ", _data.size(), text.empty() ? "<Void>" : (text + " ").c_str());
}

static const char *const byteArrayProps[] = { "bytesRemaining", "endian", "length", "position", nullptr };

bool ByteArrayObject::hasProp(const Common::String &propName) {
	for (const char *const *name = byteArrayProps; *name; name++)
		if (propName.equalsIgnoreCase(*name))
			return true;
	return false;
}

Datum ByteArrayObject::getProp(const Common::String &propName) {
	if (propName.equalsIgnoreCase("endian")) {
		Datum endian(Common::String(_isBigEndian ? "BigEndian" : "LittleEndian"));
		endian.type = SYMBOL;
		return endian;
	}

	if (propName.equalsIgnoreCase("position"))
		return Datum((int)_pos + 1);

	return Datum((int)(propName.equalsIgnoreCase("length") ? _data.size() : _data.size() - _pos));
}

// VOID counts as 0
static bool getInt(const Datum &d, int &number) {
	if (!isNumber(d) && !d.isVoid()) {
		g_lingo->lingoError("Integer expected");
		return false;
	}
	number = d.type == FLOAT ? (int)floor(d.u.f + 0.5) : d.type == INT ? d.u.i : 0;
	return true;
}

void ByteArrayObject::setProp(const Common::String &propName, const Datum &value, bool force) {
	int number;
	if (propName.equalsIgnoreCase("position")) {
		if (!getInt(value, number))
			return;

		if (number < 1 || (uint)number > _data.size() + 1)
			g_lingo->lingoError("Value out of range");
		else
			_pos = number - 1;
	} else if (propName.equalsIgnoreCase("endian")) {
		if (value.type != SYMBOL)
			g_lingo->lingoError("Symbol expected");
		else if (value.u.s->equalsIgnoreCase("bigEndian") || value.u.s->equalsIgnoreCase("littleEndian"))
			_isBigEndian = value.u.s->equalsIgnoreCase("bigEndian");
		else
			g_lingo->lingoError("Invalid parameter");
	} else {
		g_lingo->lingoError("Cannot set this property");
	}
}

void ByteArrayObject::write(const byte *data, uint size) {
	if (_pos + size > _data.size())
		_data.resize(_pos + size);
	if (size)
		memcpy(&_data[_pos], data, size);
	_pos += size;
}

const byte *ByteArrayObject::read(uint size) {
	if (size > _data.size() - _pos) {
		g_lingo->lingoError("End of ByteArray reached");
		return nullptr;
	}
	_pos += size;
	return _data.data() + _pos - size;
}

namespace LingoByteArray {

ByteArrayObject *toByteArray(const Datum &d) {
	return d.type == OBJECT && d.u.obj->getObjType() == kValueObj ? dynamic_cast<ByteArrayObject *>(d.u.obj) : nullptr;
}

// Values count from 1
static bool getStart(const Common::Array<Datum> &args, uint index, int &start) {
	start = 1;
	return args.size() <= index || getInt(args[index], start);
}

bool getPart(const Common::Array<Datum> &args, uint first, const byte *&data, uint &size) {
	const ByteArrayObject *source = args.size() > first ? toByteArray(args[first]) : nullptr;
	if (!source) {
		g_lingo->lingoError("Wrong type");
		return false;
	}

	const int length = source->_data.size();
	int start, count = length;
	if (!getStart(args, first + 1, start) || (args.size() > first + 2 && !getInt(args[first + 2], count)))
		return false;

	const bool isInside = start >= 1 && start <= length;
	if (args.size() > first + 2 && (count < 0 || (count && !isInside))) {
		g_lingo->lingoError("Invalid parameter");
		return false;
	}

	start = CLIP(start, 1, length + 1);
	size = MIN(count, length - start + 1);
	data = source->_data.data() + start - 1;

	return true;
}

bool putPart(const Common::Array<Datum> &args, uint first, const byte *data, uint size, Datum &result) {
	ByteArrayObject *target = args.size() > first ? toByteArray(args[first]) : nullptr;
	int start;
	if (args.size() > first && !target) {
		g_lingo->lingoError("Wrong type");
		return false;
	}

	if (!getStart(args, first + 1, start))
		return false;

	if (start < 1 || start > 0x10000000) {
		g_lingo->lingoError("Invalid parameter");
		return false;
	}

	if (!target)
		target = new ByteArrayObject();
	result = Datum(target);
	target->_data.resize(start - 1 + size);
	target->_pos = start - 1;
	target->write(data, size);

	return true;
}

// Methods

static void fail(const char *text) {
	g_lingo->lingoError("%s", text);
	g_lingo->pushVoid();
}

// Of two, four and eight bytes
static void writeSwapped(ByteArrayObject &me, byte *bytes, int size) {
	if (me._isBigEndian)
		for (int i = 0; i < size / 2; i++)
			SWAP(bytes[i], bytes[size - 1 - i]);
	me.write(bytes, size);
}

static bool readSwapped(ByteArrayObject &me, byte *bytes, int size) {
	const byte *data = me.read(size);
	for (int i = 0; data && i < size; i++)
		bytes[i] = data[me._isBigEndian ? size - 1 - i : i];
	return data;
}

enum Format {
	kBoolean,
	kInt8,
	kInt16,
	kInt32,
	kFloat32,
	kFloat64
};

static const int formatSizes[] = { 1, 1, 2, 4, 4, 8 };

template<int format>
static void m_read(int nargs) {
	g_lingo->dropStack(nargs);
	if (nargs) {
		fail("Zero parameters expected");
		return;
	}

	byte bytes[8];
	if (!readSwapped(*getMe(), bytes, formatSizes[format])) {
		g_lingo->pushVoid();
		return;
	}

	switch (format) {
	case kBoolean:
		g_lingo->push(Datum(bytes[0] ? 1 : 0));
		break;
	case kInt8:
		g_lingo->push(Datum((int)(int8)bytes[0]));
		break;
	case kInt16:
		g_lingo->push(Datum((int)(int16)READ_LE_UINT16(bytes)));
		break;
	case kInt32:
		g_lingo->push(Datum((int)READ_LE_UINT32(bytes)));
		break;
	case kFloat32:
		g_lingo->push(Datum((double)READ_LE_FLOAT32(bytes)));
		break;
	default:
		g_lingo->push(Datum(READ_LE_FLOAT64(bytes)));
		break;
	}
}

template<int format>
static void m_write(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	if (nargs != 1) {
		fail("One parameter expected");
		return;
	}

	const Datum &value = args[0];
	byte bytes[8];
	int number = 0;
	if (format == kFloat32 || format == kFloat64) {
		if (!isNumber(value) && !value.isVoid()) {
			fail("Floating point number expected");
			return;
		}
	} else if (format == kBoolean && value.type == SYMBOL) {
		number = value.u.s->equalsIgnoreCase("true");
		if (!number && !value.u.s->equalsIgnoreCase("false")) {
			fail("Invalid parameter");
			return;
		}
	} else if (format == kBoolean && value.type != INT) {
		fail("Invalid parameter");
		return;
	} else if (!getInt(value, number)) {
		g_lingo->pushVoid();
		return;
	}

	const double real = value.isVoid() || !isNumber(value) ? 0.0 : value.asFloat();
	if (format == kFloat32)
		WRITE_LE_FLOAT32(bytes, real);
	else if (format == kFloat64)
		WRITE_LE_FLOAT64(bytes, real);
	else
		WRITE_LE_UINT32(bytes, format == kBoolean ? number != 0 : number);

	writeSwapped(*getMe(), bytes, formatSizes[format]);
	g_lingo->pushVoid();
}

static void m_getAt(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	int index;
	Datum result;
	if (nargs == 1 && getInt(args[0], index)) {
		if (index < 1 || (uint)index > getMe()->_data.size())
			g_lingo->lingoError("Index out of range");
		else
			result = Datum(getMe()->_data[index - 1]);
	}

	g_lingo->push(result);
}

static void m_setAt(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	int index, number;
	ByteArrayObject *me = getMe();
	if (nargs == 2 && getInt(args[0], index)) {
		if (index < 1 || (uint)index > me->_data.size() + 1) {
			g_lingo->lingoError("Index out of range");
		} else if (getInt(args[1], number)) {
			if ((uint)index > me->_data.size())
				me->_data.push_back(0);
			me->_data[index - 1] = number;
		}
	}

	g_lingo->pushVoid();
}

static void m_writeByteArray(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	const byte *data;
	uint size;
	if (nargs < 1 || nargs > 3) {
		fail("Wrong number of parameters");
		return;
	}

	if (getPart(args, 0, data, size)) {
		const Common::Array<byte> copy(data, size);	// It can be the same byte array
		getMe()->write(copy.data(), size);
	}

	g_lingo->pushVoid();
}

static void m_readByteArray(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	int size;
	Datum result;
	if (nargs < 1 || nargs > 3) {
		fail("Wrong number of parameters");
		return;
	}

	if (getInt(args[0], size)) {
		if (size < 0)
			g_lingo->lingoError("Invalid parameter");
		else if (const byte *data = getMe()->read(size))
			putPart(args, 1, Common::Array<byte>(data, size).data(), size, result);
	}

	g_lingo->push(result);
}

// The character sets of Windows. Invalid: we cannot convert it, or it is handled separately
static const struct {
	const char *name;
	Common::CodePage encoding;
} charsets[] = {
	{ "asmo-708",			Common::kCodePageInvalid },
	{ "big5",				Common::kWindows950 },
	{ "cp1026",				Common::kCodePageInvalid },
	{ "cp866",				Common::kDos866 },
	{ "dos-720",				Common::kCodePageInvalid },
	{ "dos-862",				Common::kDos862 },
	{ "ebcdic-cp-us",		Common::kCodePageInvalid },
	{ "gb2312",				Common::kWindows936 },
	{ "ibm437",				Common::kCodePageInvalid },
	{ "ibm737",				Common::kCodePageInvalid },
	{ "ibm775",				Common::kCodePageInvalid },
	{ "ibm850",				Common::kDos850 },
	{ "ibm852",				Common::kDos852 },
	{ "ibm857",				Common::kCodePageInvalid },
	{ "ibm861",				Common::kCodePageInvalid },
	{ "ibm869",				Common::kCodePageInvalid },
	{ "iso-8859-1",			Common::kISO8859_1 },
	{ "iso-8859-15",			Common::kCodePageInvalid },
	{ "iso-8859-2",			Common::kISO8859_2 },
	{ "iso-8859-3",			Common::kCodePageInvalid },
	{ "iso-8859-4",			Common::kCodePageInvalid },
	{ "iso-8859-5",			Common::kISO8859_5 },
	{ "iso-8859-6",			Common::kCodePageInvalid },
	{ "iso-8859-7",			Common::kCodePageInvalid },
	{ "iso-8859-8",			Common::kCodePageInvalid },
	{ "iso-8859-9",			Common::kCodePageInvalid },
	{ "johab",				Common::kJohab },
	{ "koi8-r",				Common::kCodePageInvalid },
	{ "koi8-u",				Common::kCodePageInvalid },
	{ "ks_c_5601-1987",		Common::kWindows949 },
	{ "macintosh",			Common::kMacRoman },
	{ "shift_jis",			Common::kWindows932 },
	{ "us-ascii",			Common::kASCII },
	{ "utf-16",				Common::kCodePageInvalid },
	{ "utf-16be",			Common::kCodePageInvalid },
	{ "utf-7",				Common::kCodePageInvalid },
	{ "utf-8",				Common::kUtf8 },
	{ "windows-1250",		Common::kWindows1250 },
	{ "windows-1251",		Common::kWindows1251 },
	{ "windows-1252",		Common::kWindows1252 },
	{ "windows-1253",		Common::kWindows1253 },
	{ "windows-1254",		Common::kWindows1254 },
	{ "windows-1255",		Common::kWindows1255 },
	{ "windows-1256",		Common::kWindows1256 },
	{ "windows-1257",		Common::kWindows1257 },
	{ "windows-1258",		Common::kCodePageInvalid },
	{ "windows-874",			Common::kCodePageInvalid },
	{ "x-ebcdic-greekmodern",	Common::kCodePageInvalid },
	{ "x-mac-arabic",		Common::kCodePageInvalid },
	{ "x-mac-ce",			Common::kMacCentralEurope },
	{ "x-mac-chinesesimp",	Common::kCodePageInvalid },
	{ "x-mac-chinesetrad",	Common::kCodePageInvalid },
	{ "x-mac-cyrillic",		Common::kCodePageInvalid },
	{ "x-mac-greek",			Common::kCodePageInvalid },
	{ "x-mac-hebrew",		Common::kCodePageInvalid },
	{ "x-mac-icelandic",		Common::kCodePageInvalid },
	{ "x-mac-japanese",		Common::kCodePageInvalid },
	{ "x-mac-korean",		Common::kCodePageInvalid },
	{ "x-mac-turkish",		Common::kCodePageInvalid }
};

// Text is in UTF-8, as in all strings. Returns false after an error.
static bool convertText(Common::String &text, const Datum &charset, bool isFromCharset) {
	if (charset.type != STRING) {
		g_lingo->lingoError("String expected");
		return false;
	}

	const Common::String &name = *charset.u.s;
	for (auto &it : charsets) {
		if (it.encoding != Common::kCodePageInvalid && name.equalsIgnoreCase(it.name)) {
			if (it.encoding != Common::kUtf8)
				text = isFromCharset ? text.decode(it.encoding).encode() : text.decode().encode(it.encoding);
			return true;
		}
	}

	const bool isBigEndian = name.equalsIgnoreCase("utf-16be") || name.equalsIgnoreCase("unicodeFFFE");
	if (!isBigEndian && !name.equalsIgnoreCase("utf-16le") && !name.equalsIgnoreCase("utf-16") && !name.equalsIgnoreCase("unicode")) {
		warning("LingoByteArray::convertText(): Unknown character set %s", name.c_str());
		g_lingo->lingoError("Error");
		return false;
	}

	if (isFromCharset) {
		Common::Array<uint16> units(text.size() / 2);
		if (!units.empty())
			memcpy(units.data(), text.c_str(), units.size() * 2);
		text = (isBigEndian ? Common::U32String::decodeUTF16BE(units.data(), units.size()) : Common::U32String::decodeUTF16LE(units.data(), units.size())).encode();
	} else {
		uint count = 0;
		uint16 *units = isBigEndian ? text.decode().encodeUTF16BE(&count) : text.decode().encodeUTF16LE(&count);
		text = Common::String((const char *)units, count * 2);
		delete[] units;
	}

	return true;
}

void b_getInstalledCharSets(int nargs) {
	Datum list;
	list.type = ARRAY;
	list.u.farr = new FArray;
	for (auto &it : charsets)
		list.u.farr->arr.push_back(Datum(Common::String(it.name)));
	g_lingo->push(list);
}

void b_getSystemCharSet(int nargs) {
	const Common::CodePage encoding = g_director->getPlatformEncoding();
	Common::String name;
	for (auto &it : charsets)
		if (it.encoding == encoding)
			name = it.name;
	g_lingo->push(Datum(name));
}

void b_isCharSetInstalled(int nargs) {
	const Datum name = g_lingo->pop();
	if (name.type != STRING) {
		g_lingo->lingoError("String expected");
		g_lingo->pushVoid();
		return;
	}

	bool isInstalled = false;
	for (auto &it : charsets)
		isInstalled |= name.u.s->equalsIgnoreCase(it.name);
	g_lingo->push(Datum((int)isInstalled));
}

// A string ends with the first 0
static void pushText(const byte *data, uint size, const Common::Array<Datum> &args, uint charset) {
	Common::String text;
	if (data)
		text = Common::String((const char *)data, size);
	if (args.size() > charset && !convertText(text, args[charset], true)) {
		g_lingo->pushVoid();
		return;
	}

	g_lingo->push(Datum(Common::String(text.c_str())));
}

static void m_writeString(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	if (nargs < 1 || nargs > 2) {
		fail("Wrong number of parameters");
		return;
	}

	if (args[0].type != STRING) {
		fail("String expected");
		return;
	}

	Common::String text = *args[0].u.s;
	if (nargs < 2 || convertText(text, args[1], false)) {
		byte size[4];
		WRITE_LE_UINT32(size, text.size());
		writeSwapped(*getMe(), size, 4);
		getMe()->write((const byte *)text.c_str(), text.size());
	}

	g_lingo->pushVoid();
}

static void m_readString(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	byte bytes[4];
	if (nargs > 1) {
		fail("Wrong number of parameters");
		return;
	}

	ByteArrayObject *me = getMe();
	if (!readSwapped(*me, bytes, 4)) {
		g_lingo->pushVoid();
		return;
	}

	const uint size = MIN<uint>(READ_LE_UINT32(bytes), me->_data.size() - me->_pos);
	pushText(me->read(size), size, args, 0);
}

// A shorter text is followed by 0
static void m_writeRawString(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	int size;
	if (nargs < 2 || nargs > 3) {
		fail("Wrong number of parameters");
		return;
	}

	if (args[0].type != STRING) {
		fail("String expected");
		return;
	}

	Common::String text = *args[0].u.s;
	if (getInt(args[1], size) && (nargs < 3 || convertText(text, args[2], false))) {
		if (size < 0 || size > 0x1000000) {
			g_lingo->lingoError("Invalid parameter");
		} else {
			Common::Array<byte> bytes(size, 0);
			if (size)
				memcpy(bytes.data(), text.c_str(), MIN<uint>(size, text.size()));
			getMe()->write(bytes.data(), size);
		}
	}

	g_lingo->pushVoid();
}

static void m_readRawString(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	int size;
	if (nargs < 1 || nargs > 2) {
		fail("Wrong number of parameters");
		return;
	}

	if (!getInt(args[0], size)) {
		g_lingo->pushVoid();
		return;
	}

	if (size < 0) {
		fail("Invalid parameter");
		return;
	}

	const byte *data = getMe()->read(size);
	if (data || !size)
		pushText(data, size, args, 1);
	else
		g_lingo->pushVoid();
}

static void m_toHexString(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	const Common::Array<byte> &data = getMe()->_data;
	int start, size;
	if (nargs != 2) {
		fail("Two parameters expected");
		return;
	}

	if (!getInt(args[0], start) || !getInt(args[1], size)) {
		g_lingo->pushVoid();
		return;
	}

	if (start < 1 || (uint)start > MAX<uint>(data.size(), 1) || size < 0) {
		fail("Invalid parameter");
		return;
	}

	Common::String text;
	for (int i = start - 1; i < (int)data.size() && i - start + 1 < size; i++)
		text += Common::String::format(text.empty() ? "%02x" : " %02x", data[i]);
	g_lingo->push(Datum(text));
}

// The position is at the end after both
static void m_compress(int nargs) {
	g_lingo->dropStack(nargs);
	if (nargs) {
		fail("Zero parameters expected");
		return;
	}

	ByteArrayObject *me = getMe();
	if (me->_data.empty()) {
		fail("Handler not found in object");
		return;
	}

	// The same data as gzip has another header and another checksum
	Common::MemoryWriteStreamDynamic *gzip = new Common::MemoryWriteStreamDynamic(DisposeAfterUse::YES);
	Common::ScopedPtr<Common::WriteStream> stream(Common::wrapCompressedWriteStream(gzip));
	stream->write(me->_data.data(), me->_data.size());
	stream->finalize();

	const byte *data = gzip->getData();
	if (stream->err() || gzip->size() < 18 || data[0] != 0x1f || data[1] != 0x8b) {
		fail("Error");
		return;
	}

	uint32 a = 1, b = 0;
	for (const byte value : me->_data) {
		a = (a + value) % 65521;
		b = (b + a) % 65521;
	}

	byte checksum[4];
	WRITE_BE_UINT32(checksum, b << 16 | a);
	me->_data.clear();
	me->_pos = 0;
	me->write((const byte *)"\x78\xda", 2);
	me->write(data + 10, gzip->size() - 18);
	me->write(checksum, 4);
	g_lingo->pushVoid();
}

static void m_uncompress(int nargs) {
	g_lingo->dropStack(nargs);
	if (nargs) {
		fail("Zero parameters expected");
		return;
	}

	ByteArrayObject *me = getMe();
	Common::MemoryReadStream *source = new Common::MemoryReadStream(me->_data.data(), me->_data.size());
	Common::ScopedPtr<Common::SeekableReadStream> stream(Common::wrapCompressedReadStream(source));
	if (!stream || stream.get() == source) {
		fail("Error");
		return;
	}

	Common::Array<byte> data;
	byte buffer[4096];
	while (!stream->eos() && !stream->err())
		data.push_back(Common::Array<byte>(buffer, stream->read(buffer, sizeof(buffer))));
	if (stream->err()) {
		fail("Error");
		return;
	}

	me->_data.clear();
	me->_pos = 0;
	me->write(data.data(), data.size());
	g_lingo->pushVoid();
}

static const MethodProto byteArrayMethods[] = {
	{ "compress",			m_compress,					-1, 0, 1150 },
	{ "getAt",				m_getAt,					1, 1, 1150 },
	{ "readBoolean",		m_read<kBoolean>,			-1, 0, 1150 },
	{ "readByteArray",		m_readByteArray,			-1, 0, 1150 },
	{ "readFloat32",		m_read<kFloat32>,			-1, 0, 1150 },
	{ "readFloat64",		m_read<kFloat64>,			-1, 0, 1150 },
	{ "readInt16",			m_read<kInt16>,				-1, 0, 1150 },
	{ "readInt32",			m_read<kInt32>,				-1, 0, 1150 },
	{ "readInt8",			m_read<kInt8>,				-1, 0, 1150 },
	{ "readRawString",		m_readRawString,			-1, 0, 1150 },
	{ "readString",			m_readString,				-1, 0, 1150 },
	{ "setAt",				m_setAt,					2, 2, 1150 },
	{ "toHexString",		m_toHexString,				-1, 0, 1150 },
	{ "uncompress",			m_uncompress,				-1, 0, 1150 },
	{ "writeBoolean",		m_write<kBoolean>,			-1, 0, 1150 },
	{ "writeByteArray",		m_writeByteArray,			-1, 0, 1150 },
	{ "writeFloat32",		m_write<kFloat32>,			-1, 0, 1150 },
	{ "writeFloat64",		m_write<kFloat64>,			-1, 0, 1150 },
	{ "writeInt16",			m_write<kInt16>,			-1, 0, 1150 },
	{ "writeInt32",			m_write<kInt32>,			-1, 0, 1150 },
	{ "writeInt8",			m_write<kInt8>,				-1, 0, 1150 },
	{ "writeRawString",		m_writeRawString,			-1, 0, 1150 },
	{ "writeString",		m_writeString,				-1, 0, 1150 },
	{ nullptr, nullptr, 0, 0, 0 }
};

void initMethods() {
	ByteArrayObject::initMethods(byteArrayMethods);
}

void cleanupMethods() {
	ByteArrayObject::cleanupMethods();
}

void b_byteArray(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	Datum result;
	if (nargs > 2)
		g_lingo->lingoError("Wrong number of parameters");
	else if (!nargs)
		result = Datum(new ByteArrayObject());
	else if (nargs == 1 && args[0].type == STRING)
		result = Datum(new ByteArrayObject((const byte *)args[0].u.s->c_str(), args[0].u.s->size()));
	else if (args[0].type != INT || args[0].u.i < 0 || args[0].u.i > 0x10000000 || (nargs == 2 && args[1].type != INT))
		g_lingo->lingoError("Invalid parameter");
	else
		result = Datum(new ByteArrayObject(args[0].u.i, nargs == 2 ? args[1].u.i : 0));

	g_lingo->push(result);
}

} // End of namespace LingoByteArray

} // End of namespace Director
