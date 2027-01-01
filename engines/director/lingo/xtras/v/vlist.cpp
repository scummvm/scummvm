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
#include "common/memstream.h"
#include "common/savefile.h"
#include "common/system.h"

#include "director/director.h"
#include "director/archive.h"
#include "director/util.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/lingo-values.h"
#include "director/lingo/xtras/v/vlist.h"

/**************************************************
 *
 * USED IN:
 * Kaptein Sabeltann (D10.1)
 *
 **************************************************/

/*
-- xtra vList
new object me, string fileName, * relativePathOrDirectoryType -- integer 0/err
compression object me, integer type
binarymode object me, integer type
write object me, any value, * encryptKeyList -- integer 0/err
read object me, * encryptKeyList -- any value
fileExist object me, * encryptKeyList -- integer true/false/err
fileSpace object me -- integer >=0/err
fileDialogOpen object me, * relativePathOrDirectoryType -- string/integer err
fileDialogSave object me, * relativePathOrDirectoryType -- string/integer err
writeBinary object me, string value, * nullChar -- integer 0/err
readBinary object me, * nullChar -- string/integer err
deleteFile object me -- integer 0/err
sorted, count, contentType, size, sizeOnDisk, platform, dirVersion, encrypted, fileName,
compressed, compressionRatio, binaryContent object me
* vList_register, vList_version, vList_error, vList_errorString, vList_checkMedia, vList_readFromMedia
* setFileName, vList_to_sf, b64_encode_compress, b64_encode, b64_decode
* sortP, concatenate, newList, newPropList, isSame, fpReset, numRef, lengthBinary, vList_size, vList_sizeOnDisk
* duplicateSort, setPropAt, insertAt, insertPropAt, appendProp, changeProp, unsort
* float32P, float32
 */

/*
 * The files are big endian. Offsets are from the start of the file.
 *
 *   0  3, the version of the format
 *   4  version of Director, e.g. 1010
 *   8  0x3ade68b1
 *  12  number of values in the list. Other values are written as a list with one value.
 *  16  size in memory
 *  20  size of the file, 124 + a multiple of 16
 *  24  7: list, 10: property list
 *  28  sorted (byte), 2 (byte), type of a value which is not a list (16 bits)
 *  32  0, 0x01000000, 0, 0
 *  48  offsets of the symbols (92) and of the values, 0, offset of the GUID (76)
 *  64  0x1b0c07ea, 0, 0
 *  76  GUID
 *  92  7, number of symbols, 1, then the symbols as strings
 *
 * Values start with their type. Lists have the number of values and the depth, from 1,
 * after it, and 0x100 is added to the type if they are sorted.
 */

namespace Director {

enum {
	kVListMagic = 0x3ade68b1,
	kVListMinSize = 124,
	kVListMaxDepth = 1000,	// Safety limit

	kVListNotFound = -2147221498,
	kVListPastEnd = -2147221420,
	kVListWrongFileType = -2147211492,
	kVListWrongFileName = -2147211485
};

enum VListType {
	kVListVoid = 0,
	kVListInt = 1,
	kVListSymbol = 2,
	kVListDouble = 6,
	kVListList = 7,
	kVListPropList = 10,
	kVListMember = 11,
	kVListCastLib = 12,
	kVListSprite = 16,
	kVListColor = 18,
	kVListDate = 19,
	kVListTransform = 23,
	kVListFloat = 39,
	kVListRect = 61,
	kVListPoint = 62,
	kVListVector = 64,
	kVListSorted = 0x100,
	kVListString = 0x103
};

static const byte vListGUID[] = { 0x82, 0x3b, 0x9e, 0x92, 0xa5, 0xd6, 0x11, 0xd4, 0xbf, 0x88, 0x00, 0x50, 0xe4, 0x90, 0x32, 0x1a };

static int vListLastError = 0;

const char *const VListXtra::xlibName = "vList";
const XlibFileDesc VListXtra::fileNames[] = {
	{ "vList",	nullptr },
	{ nullptr,	nullptr },
};

static const MethodProto xlibMethods[] = {
	{ "new",                 VListXtra::m_new,                   1, 2,	700 },
	{ "write",               VListXtra::m_write,                 1, 2,	700 },
	{ "read",                VListXtra::m_read,                  0, 1,	700 },
	{ "compression",         VListXtra::m_compression,           1, 1,	700 },
	{ "binarymode",          VListXtra::m_binarymode,            1, 1,	700 },
	{ "fileExist",           VListXtra::m_fileExist,             0, -1,	700 },
	{ "fileSpace",           VListXtra::m_fileSpace,             0, 0,	700 },
	{ "fileDialogOpen",      VListXtra::m_fileDialogOpen,        0, -1,	700 },
	{ "fileDialogSave",      VListXtra::m_fileDialogSave,        0, -1,	700 },
	{ "writeBinary",         VListXtra::m_writeBinary,           1, -1,	700 },
	{ "readBinary",          VListXtra::m_readBinary,            0, -1,	700 },
	{ "deleteFile",          VListXtra::m_deleteFile,            0, 0,	700 },
	{ "sorted",              VListXtra::m_sorted,                0, 0,	700 },
	{ "count",               VListXtra::m_count,                 0, 0,	700 },
	{ "contentType",         VListXtra::m_contentType,           0, 0,	700 },
	{ "size",                VListXtra::m_size,                  0, 0,	700 },
	{ "sizeOnDisk",          VListXtra::m_sizeOnDisk,            0, 0,	700 },
	{ "platform",            VListXtra::m_platform,              0, 0,	700 },
	{ "dirVersion",          VListXtra::m_dirVersion,            0, 0,	700 },
	{ "encrypted",           VListXtra::m_encrypted,             0, 0,	700 },
	{ "fileName",            VListXtra::m_fileName,              0, 0,	700 },
	{ "compressed",          VListXtra::m_compressed,            0, 0,	700 },
	{ "compressionRatio",    VListXtra::m_compressionRatio,      0, 0,	700 },
	{ "binaryContent",       VListXtra::m_binaryContent,         0, 0,	700 },
	{ nullptr, nullptr, 0, 0, 0 }
};

static const BuiltinProto xlibBuiltins[] = {
	{ "vList_register",      VListXtra::m_vList_register,        2, 2,	700, HBLTIN },
	{ "vList_version",       VListXtra::m_vList_version,         0, 0,	700, HBLTIN },
	{ "vList_error",         VListXtra::m_vList_error,           0, 0,	700, HBLTIN },
	{ "vList_errorString",   VListXtra::m_vList_errorString,     0, 1,	700, HBLTIN },
	{ "isSame",              VListXtra::m_isSame,                2, 2,	700, HBLTIN },
	{ "fpReset",             VListXtra::m_fpReset,               0, 0,	700, HBLTIN },
	{ "numRef",              VListXtra::m_numRef,                1, 1,	700, HBLTIN },
	{ "float32P",            VListXtra::m_float32P,              0, 1,	700, HBLTIN },
	{ "float32",             VListXtra::m_float32,               1, 1,	700, HBLTIN },
	{ "vList_checkMedia",    VListXtra::m_vList_checkMedia,      1, -1,	700, HBLTIN },
	{ "vList_readFromMedia", VListXtra::m_vList_readFromMedia,   1, -1,	700, HBLTIN },
	{ "setFileName",         VListXtra::m_setFileName,           2, 2,	700, HBLTIN },
	{ "vList_to_sf",         VListXtra::m_vList_to_sf,           1, -1,	700, HBLTIN },
	{ "b64_encode_compress", VListXtra::m_b64_encode_compress,   2, -1,	700, HBLTIN },
	{ "b64_encode",          VListXtra::m_b64_encode,            2, -1,	700, HBLTIN },
	{ "b64_decode",          VListXtra::m_b64_decode,            1, -1,	700, HBLTIN },
	{ "sortP",               VListXtra::m_sortP,                 1, 1,	700, HBLTIN },
	{ "concatenate",         VListXtra::m_concatenate,           2, -1,	700, HBLTIN },
	{ "newList",             VListXtra::m_newList,               1, 2,	700, HBLTIN },
	{ "newPropList",         VListXtra::m_newPropList,           1, 3,	700, HBLTIN },
	{ "lengthBinary",        VListXtra::m_lengthBinary,          1, 1,	700, HBLTIN },
	{ "vList_size",          VListXtra::m_vList_size,            1, 1,	700, HBLTIN },
	{ "vList_sizeOnDisk",    VListXtra::m_vList_sizeOnDisk,      1, 1,	700, HBLTIN },
	{ "duplicateSort",       VListXtra::m_duplicateSort,         1, 1,	700, HBLTIN },
	{ "setPropAt",           VListXtra::m_setPropAt,             3, 3,	700, HBLTIN },
	{ "insertAt",            VListXtra::m_insertAt,              3, 3,	700, HBLTIN },
	{ "insertPropAt",        VListXtra::m_insertPropAt,          4, 4,	700, HBLTIN },
	{ "appendProp",          VListXtra::m_appendProp,            3, 3,	700, HBLTIN },
	{ "changeProp",          VListXtra::m_changeProp,            4, 4,	700, HBLTIN },
	{ "unsort",              VListXtra::m_unsort,                1, 1,	700, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

VListXtraObject::VListXtraObject(ObjectType ObjectType) : Object<VListXtraObject>("vList") {
	_objType = ObjectType;
}

bool VListXtraObject::hasProp(const Common::String &propName) {
	return propName == "name";
}

Datum VListXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(VListXtra::xlibName);
	warning("VListXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void VListXtra::open(ObjectType type, const Common::Path &path) {
	VListXtraObject::initMethods(xlibMethods);
	VListXtraObject *xobj = new VListXtraObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}

	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(xlibBuiltins);
	vListLastError = 0;
}

void VListXtra::close(ObjectType type) {
	VListXtraObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();
}

static Common::CodePage getTextEncoding() {
	return g_director->getVersion() >= 1100 ? Common::kUtf8 : g_director->getPlatformEncoding();
}

static bool isList(const Datum &value) {
	return value.type == ARRAY || value.type == PARRAY;
}

class VListWriter {
public:
	VListWriter() : _values(DisposeAfterUse::YES) {}

	Common::Array<byte> write(const Datum &value);

private:
	void writeValue(Common::WriteStream &out, const Datum &value, uint depth);
	void writeString(Common::WriteStream &out, const Common::String &text);
	uint getSymbol(const Common::String &name);
	void add(uint type, uint size) {
		_lastType = type;
		_size += size;
	}

	Common::MemoryWriteStreamDynamic _values;
	Common::StringArray _symbols;
	uint _size = 0;		// In memory
	uint _lastType = 0;	// As in the header, these are not the types of the values
};

uint VListWriter::getSymbol(const Common::String &name) {
	for (uint i = 0; i < _symbols.size(); i++) {
		if (_symbols[i].equalsIgnoreCase(name))
			return i + 1;
	}
	_symbols.push_back(name);
	return _symbols.size();
}

void VListWriter::writeString(Common::WriteStream &out, const Common::String &text) {
	out.writeUint32BE(kVListString);
	out.writeUint32BE(text.size() + 1);
	out.writeString(text);
	out.writeByte(0);
}

void VListWriter::writeValue(Common::WriteStream &out, const Datum &value, uint depth) {
	switch (value.type) {
	case ARRAY:
	case PARRAY: {
		const bool isArray = value.type == ARRAY;
		if (depth > kVListMaxDepth) {
			warning("VListWriter::writeValue(): Too many lists in lists");
			break;
		}

		const uint count = isArray ? value.u.farr->arr.size() : value.u.parr->arr.size();
		const bool sorted = isArray ? value.u.farr->_sorted : value.u.parr->_sorted;
		add(0, 48 + count * (isArray ? 8 : 16));
		out.writeUint32BE((isArray ? kVListList : kVListPropList) | (sorted ? kVListSorted : 0));
		out.writeUint32BE(count);
		out.writeUint32BE(depth);

		for (uint i = 0; i < count; i++) {
			if (isArray) {
				writeValue(out, value.u.farr->arr[i], depth + 1);
			} else {
				writeValue(out, value.u.parr->arr[i].p, depth + 1);
				writeValue(out, value.u.parr->arr[i].v, depth + 1);
			}
		}

		return;
	}

	case INT:
		add(1, 0);
		out.writeUint32BE(kVListInt);
		out.writeSint32BE(value.u.i);
		return;

	case FLOAT:
		// In 4 bytes if nothing gets lost
		if ((double)(float)value.u.f == value.u.f) {
			add(39, 0);
			out.writeUint32BE(kVListFloat);
			out.writeFloatBE((float)value.u.f);
		} else {
			add(6, 24);
			out.writeUint32BE(kVListDouble);
			out.writeDoubleBE(value.u.f);
		}

		return;

	case STRING: {
		const Common::String text = value.u.s->decode(Common::kUtf8).encode(getTextEncoding());
		add(3, 16 + text.size() + 1);
		writeString(out, text);
		return;
	}

	case SYMBOL:
		add(2, 0);
		out.writeUint32BE(kVListSymbol);
		out.writeUint32BE(getSymbol(*value.u.s));
		return;

	case POINT:
	case RECT: {
		const Common::Array<Datum> &numbers = value.u.farr->arr;
		out.writeUint32BE(value.type == POINT ? kVListPoint : kVListRect);
		const uint size = _size;
		for (uint i = 0; i < numbers.size(); i++)
			writeValue(out, numbers[i], depth);

		_size = size;
		add(value.type == POINT ? 8 : 9, 48 + numbers.size() * 8);
		return;
	}

	case CASTREF:
		add(11, 20);
		out.writeUint32BE(kVListMember);
		out.writeUint32BE(value.u.cast->castLib);
		out.writeUint32BE(value.u.cast->member);
		return;

	case CASTLIBREF:
		add(12, 20);
		out.writeUint32BE(kVListCastLib);
		out.writeUint16BE(value.u.i);
		return;

	case SPRITEREF:
		add(16, 20);
		out.writeUint32BE(kVListSprite);
		out.writeUint16BE(value.u.i);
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

			add(18, 20);
			out.writeUint32BE(kVListColor);
			out.write(rgb, 4);
			return;
		}

		if (DateObject *date = LingoValues::toDate(value)) {
			// shortcut: the original writes and reads dates before 1970 one day off,
			// change it once files with such dates are found
			const int64 days = date->getDay() - LingoValues::toDate(LingoValues::getDate(0))->getDay();

			add(19, 24);
			out.writeUint32BE(kVListDate);
			out.writeSint64BE(days * 86400 + date->getProp("seconds").asInt());
			return;
		}

		if (const VectorObject *vector = LingoValues::toVector(value)) {
			add(22, 32);
			out.writeUint32BE(kVListVector);
			for (int i = 0; i < 3; i++)
				out.writeFloatBE(vector->_vector.getValue(i));
			out.writeFloatBE(1);
			return;
		}

		if (const TransformObject *transform = LingoValues::toTransform(value)) {
			add(23, 132);
			out.writeUint32BE(kVListTransform);
			for (int column = 0; column < 4; column++) {
				for (int row = 0; row < 4; row++)
					out.writeFloatBE(transform->matrix().getValue(row, column));
			}

			return;
		}

		if (LingoValues::toImage(value))
			warning("STUB: VListWriter::writeValue(): Images are written as VOID");
		break;	// Objects are VOID in the original, too

	case VOID:
		break;

	default:
		warning("STUB: VListWriter::writeValue(): Values of type %s are written as VOID", value.type2str());
		break;
	}

	add(255, 0);
	out.writeUint32BE(kVListVoid);
}

Common::Array<byte> VListWriter::write(const Datum &value) {
	Datum list = value;
	if (!isList(value)) {
		list.type = ARRAY;
		list.u.farr = new FArray();
		list.u.farr->arr.push_back(value);
	}

	const bool isArray = list.type == ARRAY;
	const bool sorted = isArray ? list.u.farr->_sorted : list.u.parr->_sorted;
	writeValue(_values, list, 1);

	Common::MemoryWriteStreamDynamic symbols(DisposeAfterUse::YES);
	for (auto &it : _symbols)
		writeString(symbols, it.decode(Common::kUtf8).encode(getTextEncoding()));

	const uint valueOffset = 104 + symbols.size();
	uint fileSize = MAX<uint>(valueOffset + _values.size(), kVListMinSize);
	fileSize = kVListMinSize + (fileSize - kVListMinSize + 15) / 16 * 16;

	Common::Array<byte> data(fileSize);	// Filled with 0
	Common::MemoryWriteStream out(data.data(), fileSize);
	out.writeUint32BE(3);
	out.writeUint32BE(g_director->getVersion());
	out.writeUint32BE(kVListMagic);
	out.writeUint32BE(isArray ? list.u.farr->arr.size() : list.u.parr->arr.size());
	out.writeUint32BE(_size);
	out.writeUint32BE(fileSize);
	out.writeUint32BE(isArray ? 7 : 10);
	out.writeByte(sorted);
	out.writeByte(2);
	out.writeUint16BE(isList(value) ? 0 : _lastType);
	out.writeUint32BE(0);
	out.writeUint32BE(0x01000000);
	out.writeUint64BE(0);
	out.writeUint32BE(92);
	out.writeUint32BE(valueOffset);
	out.writeUint32BE(0);
	out.writeUint32BE(76);
	out.writeUint32BE(0x1b0c07ea);
	out.writeUint64BE(0);
	out.write(vListGUID, sizeof(vListGUID));
	out.writeUint32BE(7);
	out.writeUint32BE(_symbols.size());
	out.writeUint32BE(1);
	out.write(symbols.getData(), symbols.size());
	out.write(_values.getData(), _values.size());

	return data;
}

class VListReader {
public:
	VListReader(Common::SeekableReadStream &in) : _in(in) {}

	// Returns an error code or 0
	int read(Datum &value);

private:
	Datum readValue(uint depth);
	Datum readNumbers(DatumType type, uint count, uint depth);
	Common::String readString();

	Common::SeekableReadStream &_in;
	Common::StringArray _symbols;
};

Common::String VListReader::readString() {
	const uint32 size = _in.readUint32BE();
	if (size > _in.size() - _in.pos()) {
		_in.seek(0, SEEK_END);
		_in.readByte();	// Past the end
		return "";
	}

	Common::String text;
	for (uint32 i = 0; i < size; i++) {
		const byte c = _in.readByte();
		if (c)	// shortcut: strings cannot hold a character 0
			text += (char)c;
	}

	return text.decode(getTextEncoding()).encode(Common::kUtf8);
}

Datum VListReader::readNumbers(DatumType type, uint count, uint depth) {
	Datum value;
	value.type = type;
	value.u.farr = new FArray();
	for (uint i = 0; i < count; i++)
		value.u.farr->arr.push_back(readValue(depth + 1));
	return value;
}

Datum VListReader::readValue(uint depth) {
	const uint32 type = _in.readUint32BE();
	if (_in.eos() || depth > kVListMaxDepth)
		return Datum();

	switch (type) {
	case kVListVoid:
		return Datum();

	case kVListInt:
		return Datum((int)_in.readSint32BE());

	case kVListFloat:
		return Datum((double)_in.readFloatBE());

	case kVListDouble:
		return Datum(_in.readDoubleBE());

	case kVListString:
		return Datum(readString());

	case kVListSymbol: {
		const uint32 index = _in.readUint32BE();
		if (index < 1 || index > _symbols.size())
			return Datum();

		Datum symbol(_symbols[index - 1]);
		symbol.type = SYMBOL;
		return symbol;
	}

	case kVListList:
	case kVListList | kVListSorted:
	case kVListPropList:
	case kVListPropList | kVListSorted: {
		const bool isArray = (type & ~kVListSorted) == kVListList;
		const uint32 count = _in.readUint32BE();
		_in.readUint32BE();	// Depth

		Datum list;
		if (isArray) {
			list.type = ARRAY;
			list.u.farr = new FArray();
			list.u.farr->_sorted = type & kVListSorted;
			for (uint32 i = 0; i < count && !_in.eos(); i++)
				list.u.farr->arr.push_back(readValue(depth + 1));
		} else {
			list.type = PARRAY;
			list.u.parr = new PArray();
			list.u.parr->_sorted = type & kVListSorted;

			for (uint32 i = 0; i < count && !_in.eos(); i++) {
				const Datum prop = readValue(depth + 1);
				list.u.parr->arr.push_back(PCell(prop, readValue(depth + 1)));
			}
		}

		return list;
	}

	case kVListPoint:
		return readNumbers(POINT, 2, depth);

	case kVListRect:
		return readNumbers(RECT, 4, depth);

	case kVListMember: {
		const int castLib = _in.readSint32BE();
		return Datum(CastMemberID(_in.readSint32BE(), castLib));
	}

	case kVListCastLib:
	case kVListSprite: {
		Datum value((int)_in.readUint16BE());
		value.type = type == kVListSprite ? SPRITEREF : CASTLIBREF;
		return value;
	}

	case kVListColor: {
		const byte r = _in.readByte(), g = _in.readByte(), b = _in.readByte();
		return Datum(_in.readByte() ? new ColorObject(r, g, b) : new ColorObject(r));
	}

	case kVListDate: {
		const int64 time = _in.readSint64BE();
		const int64 days = (time >= 0 ? time : time - 86399) / 86400;
		const int64 epoch = LingoValues::toDate(LingoValues::getDate(0))->getDay();
		return Datum(new DateObject((int)CLIP<int64>(epoch + days, 0, 700000000), (int)(time - days * 86400)));
	}

	case kVListVector: {
		const float x = _in.readFloatBE(), y = _in.readFloatBE(), z = _in.readFloatBE();
		_in.readFloatBE();
		return Datum(new VectorObject(Math::Vector3d(x, y, z)));
	}

	case kVListTransform: {
		Math::Matrix4 matrix;
		for (int column = 0; column < 4; column++) {
			for (int row = 0; row < 4; row++)
				matrix.setValue(row, column, _in.readFloatBE());
		}

		return Datum(new TransformObject(matrix));
	}

	default:
		warning("STUB: VListReader::readValue(): Unknown type %d", type);
		_in.seek(0, SEEK_END);	// Its size is not known either
		_in.readByte();
		return Datum();
	}
}

int VListReader::read(Datum &value) {
	if (_in.size() < kVListMinSize)
		return kVListPastEnd;

	_in.seek(8);
	if (_in.readUint32BE() != kVListMagic)
		return kVListWrongFileType;

	_in.seek(20);
	if (_in.readUint32BE() > _in.size())
		return kVListPastEnd;

	_in.seek(28);
	_in.readUint16BE();
	const bool isWrapped = _in.readUint16BE() != 0;
	_in.seek(48);
	const uint32 symbolOffset = _in.readUint32BE();
	const uint32 valueOffset = _in.readUint32BE();

	// shortcut: encrypted and compressed files are not known, add them once a movie has one
	if (!_in.seek(symbolOffset) || _in.readUint32BE() != kVListList)
		warning("STUB: VListReader::read(): The file could be encrypted or compressed");
	const uint32 count = _in.readUint32BE();
	_in.readUint32BE();

	for (uint32 i = 0; i < count && !_in.eos(); i++) {
		if (_in.readUint32BE() != kVListString)
			break;

		_symbols.push_back(readString());
	}

	if (!_in.seek(valueOffset))
		return kVListPastEnd;
	value = readValue(1);
	if (isWrapped)
		value = value.type == ARRAY && !value.u.farr->arr.empty() ? value.u.farr->arr[0] : Datum();
	return 0;
}

static void pushError(int err) {
	vListLastError = err;
	g_lingo->push(Datum(err));
}

static bool dropKeys(int nargs, int expected) {
	if (nargs <= expected)
		return false;
	warning("STUB: vList: Encryption is not supported");
	g_lingo->dropStack(nargs - expected);
	return true;
}

void VListXtra::m_new(int nargs) {
	VListXtraObject *me = static_cast<VListXtraObject *>(g_lingo->_state->me.u.obj);
	const Datum result = g_lingo->_state->me;
	if (nargs > 1) {
		warning("STUB: VListXtra::m_new(): The folder is ignored");
		g_lingo->dropStack(nargs - 1);
	}

	const Datum name = g_lingo->pop();
	if (name.type != STRING || name.u.s->empty()) {
		if (name.type != STRING)
			g_lingo->lingoError("String expected");
		pushError(kVListWrongFileName);
		return;
	}

	// An extension has up to 6 characters. Short names never have one.
	Common::String fileName = *name.u.s;
	bool hasExtension = fileName.lastChar() == '.';
	for (uint i = fileName.size() - 1; fileName.size() >= 7 && !hasExtension; i--) {
		if (fileName[i] == '.')
			hasExtension = true;
		else if (fileName[i] == g_director->_dirSeparator || i == fileName.size() - 7)
			break;
	}

	if (!hasExtension)
		fileName += ".LST";
	me->_fileName = fileName;
	vListLastError = 0;
	g_lingo->push(result);
}

static Common::String getSaveName(const Common::String &fileName) {
	return savePrefix() + getSavedFileName(fileName);
}

void VListXtra::m_write(int nargs) {
	const VListXtraObject *me = static_cast<VListXtraObject *>(g_lingo->_state->me.u.obj);
	dropKeys(nargs, 1);
	const Common::Array<byte> data = VListWriter().write(g_lingo->pop());
	const Common::String saveName = getSaveName(me->_fileName);
	Common::ScopedPtr<Common::OutSaveFile> file(g_system->getSavefileManager()->openForSaving(saveName, false));
	if (file)
		file->write(data.data(), data.size());

	if (!file || !file->flush() || file->err()) {
		warning("VListXtra::m_write(): Could not write '%s'", saveName.c_str());
		pushError(kVListNotFound);
		return;
	}

	((SavedArchive *)SearchMan.getArchive(kSavedFilesArchive))->_addFile(saveName);
	pushError(0);
}

void VListXtra::m_read(int nargs) {
	const VListXtraObject *me = static_cast<VListXtraObject *>(g_lingo->_state->me.u.obj);
	dropKeys(nargs, 0);
	Common::ScopedPtr<Common::SeekableReadStream> file(g_system->getSavefileManager()->openForLoading(getSaveName(me->_fileName)));
	if (!file)	// It can be one of the files of the game
		file.reset(Common::MacResManager::openFileOrDataFork(findPath(me->_fileName)));
	if (!file) {
		pushError(kVListNotFound);
		return;
	}

	Datum value;
	const int err = VListReader(*file).read(value);
	pushError(err);
	if (!err) {
		g_lingo->pop();
		g_lingo->push(value);
	}
}

XOBJSTUB(VListXtra::m_compression, 0)
XOBJSTUB(VListXtra::m_binarymode, 0)
XOBJSTUB(VListXtra::m_fileExist, 0)
XOBJSTUB(VListXtra::m_fileSpace, 0x7fffffff)
XOBJSTUB(VListXtra::m_fileDialogOpen, "")
XOBJSTUB(VListXtra::m_fileDialogSave, "")
XOBJSTUB(VListXtra::m_writeBinary, 0)
XOBJSTUB(VListXtra::m_readBinary, "")
XOBJSTUB(VListXtra::m_deleteFile, 0)
XOBJSTUB(VListXtra::m_sorted, 0)
XOBJSTUB(VListXtra::m_count, 0)
XOBJSTUB(VListXtra::m_contentType, 0)
XOBJSTUB(VListXtra::m_size, 0)
XOBJSTUB(VListXtra::m_sizeOnDisk, 0)
XOBJSTUB(VListXtra::m_platform, "")
XOBJSTUB(VListXtra::m_dirVersion, "")
XOBJSTUB(VListXtra::m_encrypted, 0)
XOBJSTUB(VListXtra::m_fileName, "")
XOBJSTUB(VListXtra::m_compressed, 0)
XOBJSTUB(VListXtra::m_compressionRatio, 0)
XOBJSTUB(VListXtra::m_binaryContent, 0)

void VListXtra::m_vList_register(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(0));
}

void VListXtra::m_vList_version(int nargs) {
	g_lingo->push(Datum("1.8.2"));
}

void VListXtra::m_vList_error(int nargs) {
	g_lingo->push(Datum(vListLastError));
	vListLastError = 0;
}

void VListXtra::m_vList_errorString(int nargs) {
	int err = vListLastError;
	if (nargs)
		err = g_lingo->pop().asInt();
	else
		vListLastError = 0;

	const char *text = "Unknown or System specific error";
	switch (err) {
	case 0:
		text = " kMoaErr_NoErr:";
		break;
	case kVListNotFound:
		text = "File not found";
		break;
	case kVListPastEnd:
		text = "MOA stream error: Attempted to read past end";
		break;
	case kVListWrongFileType:
		text = " kLstErr_WrongFileType";
		break;
	case kVListWrongFileName:
		text = " kLstErr_WrongFileName";
		break;
	default:
		break;
	}

	g_lingo->push(Datum(Common::String::format("%s (%d)", text, err)));
}

// Whether both are the same list or object, or equal simple values
void VListXtra::m_isSame(int nargs) {
	const Datum b = g_lingo->pop();
	const Datum a = g_lingo->pop();
	bool same = a.type == b.type;
	if (same) {
		switch (a.type) {
		case VOID:
			break;
		case INT:
			same = a.u.i == b.u.i;
			break;
		case FLOAT:
			same = a.u.f == b.u.f;
			break;
		case STRING:
			same = *a.u.s == *b.u.s;
			break;
		case SYMBOL:
			same = a.u.s->equalsIgnoreCase(*b.u.s);
			break;
		case SPRITEREF:
		case CASTLIBREF:
			same = false;	// Each one is a value of its own
			break;
		default:
			same = a.u.obj == b.u.obj;
			break;
		}
	}

	g_lingo->push(Datum((int)same));
}

void VListXtra::m_fpReset(int nargs) {
	g_lingo->push(Datum());
}

// How many variables and lists have the value
void VListXtra::m_numRef(int nargs) {
	const Datum value = g_lingo->pop();
	const bool isSimple = value.type == VOID || value.type == INT || value.type == FLOAT || value.type == SYMBOL;
	g_lingo->push(Datum(isSimple || !value.refCount ? 0 : *value.refCount));
}

void VListXtra::m_float32P(int nargs) {
	g_lingo->printSTUBWithArglist("VListXtra::m_float32P", nargs);
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(0));
}

void VListXtra::m_float32(int nargs) {
	g_lingo->push(Datum((double)(float)g_lingo->pop().asFloat()));
}

XOBJSTUB(VListXtra::m_vList_checkMedia, 0)
XOBJSTUBV(VListXtra::m_vList_readFromMedia)
XOBJSTUB(VListXtra::m_setFileName, 0)
XOBJSTUB(VListXtra::m_vList_to_sf, 0)
XOBJSTUB(VListXtra::m_b64_encode_compress, 0)
XOBJSTUB(VListXtra::m_b64_encode, 0)
XOBJSTUBV(VListXtra::m_b64_decode)
XOBJSTUB(VListXtra::m_sortP, 0)
XOBJSTUBV(VListXtra::m_concatenate)
XOBJSTUBV(VListXtra::m_newList)
XOBJSTUBV(VListXtra::m_newPropList)
XOBJSTUB(VListXtra::m_lengthBinary, 0)
XOBJSTUB(VListXtra::m_vList_size, 0)
XOBJSTUB(VListXtra::m_vList_sizeOnDisk, 0)
XOBJSTUBV(VListXtra::m_duplicateSort)
XOBJSTUBV(VListXtra::m_setPropAt)
XOBJSTUBV(VListXtra::m_insertAt)
XOBJSTUBV(VListXtra::m_insertPropAt)
XOBJSTUBV(VListXtra::m_appendProp)
XOBJSTUB(VListXtra::m_changeProp, 0)
XOBJSTUBV(VListXtra::m_unsort)

} // End of namespace Director
