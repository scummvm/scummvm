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

#include "common/endian.h"
#include "common/system.h"

#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xtras/f/fileio.h"
#include "director/lingo/xtras/v/v12dbe.h"

/**************************************************
 *
 * USED IN:
 * Missing: Since January
 * Titanic Explorer
 *
 **************************************************/

/*
-- xtra V12dbe
new object me, string databasename, string openmode, *
mBuild object me, *
mCloneDatabase object me, string databasename
mCreateField object me, string tablename, string fieldname, *
mCreateFullIndex object me, string tablename, string fieldname, *
mCreateIndex object me, string tablename, string indexname, string isunique, string fieldname, string order, *
mCreateTable object me, string tablename
mCustom object me, *
mDeleteTable object me, string tablename
mDumpStructure object me, *
mEditDBStructure object me
mFlushToDisk object me
mGetPropertyNames object me, *
mGetProperty object me, string property
mGetRef object me
mPackDatabase object me, string newdatabasename
mReadDBStructure object me, string inputtype, string source, *
mRenameField object me, string tablename, string oldfieldname, string newfieldname
mSetPassword object me, string oldpassword, string newpassword
mSetProperty object me, string property, string value
mUpdateDBStructure object me
* V12Download string url, string dest, string password, string completion_callback_handler, string status_callback_handler, any ref
* V12DownloadInfo string url, any info, string callback_handler, any ref
* V12Error *
* V12ErrorReset
* V12Status

-- xtra V12table
new object me, integer db_object_ref, string tableName
mAddRecord object me
mAutoBinding object me, any Cast, *
mBindField object me, string fieldname, long castmember, *
mCustom object me, *
mDataFormat object me, string fieldname, *
mDeleteRecord object me
mEditRecord object me
mExportSelection object me, string outputtype, string destination, *
mFind object me, string direction, *
mGenerateMembers object me, *
mGetField object me, string fieldname, *
mGetMedia object me, string fieldname, *
mGetPosition object me
mGetProperty object me, string property
mGetSelection object me, *
mGetUnique object me, string outputtype
mGo object me, integer position
mGoFirst object me
mGoLast object me
mGoNext object me
mGoPrevious object me
mImport object me, *
mImportFile object me, string inputtype, string source, *
mNeedSelect object me
mOrderBy object me, string fieldname, *
mRefreshBoundFields object me, *
mSelDelete object me
mSelect object me, *
mSelectAll object me
mSelectCount object me
mSetCriteria object me, *
mSetField object me, string fieldname, *
mSetIndex object me, string indexname
mSetMedia object me, string fieldname, *
mSetProperty object me, string property, string value
mUnbindField object me, *
mUpdateBoundFields object me, *
mUpdateRecord object me
 */

/*
 * The file is big endian and has pages of 1024 bytes. The first one has the
 * number of the root node of each index, five bytes for each.
 *
 * A node:
 *   0  u16  number of the index
 *   2  s16  level, 0 for a leaf, -1 for the rest of a long record
 *   4  s32  next node
 *   8  s32  previous node
 *  12  u16  number of entries
 *  14  u32  length of the data
 *  18  u32  size of the node, a multiple of 1024
 *  22  s32  first child, or the number of the record for a long one
 *  26       entries
 *
 * An entry of a leaf: flags, u16 size of the entry, u32 number of the record,
 * u16 (u32 with kV12LongLength) size of the data, data. The following parts of
 * a split record have the flags, the size and the data only.
 *
 * All records are in index 3: u16 type of the record, u32 checksum, number of
 * fields, fields. The type is the sum of the types of the fields, so several
 * tables can have the same one. The rows of a table are found by its index.
 */

namespace Director {

enum V12Constants {
	kV12PageSize = 1024,
	kV12Roots = 0x76,
	kV12NodeHeader = 26,
	kV12DataIndex = 3,
	kV12FirstUserIndex = 9,
	kV12DefaultWordLength = 4
};

enum V12EntryFlags {
	kV12Main = 0x01,		// Not the rest of a split record
	kV12Split = 0x02,
	kV12Overflow = 0x04,	// The data ends with the number of the node which has the rest
	kV12LongLength = 0x80
};

enum V12RecordType {
	kV12RecordField = 0x1b,
	kV12RecordWord = 0x1f,
	kV12RecordIndex = 0x26,
	kV12RecordProperty = 0x27
};

enum V12FieldType {
	kV12Integer = 0x04,
	kV12Float = 0x07,
	kV12Media = 0x0d,
	kV12Date = 0x0e,
	kV12String = 0x10,
	kV12FullIndexed = 0x80	// Added to the others
};

enum V12ErrorCode {
	kV12NoError = 0,
	kV12ErrorHeader = -7,
	kV12ErrorValue = -1050,
	kV12ErrorOpenMode = -1841,
	kV12ErrorNoFile = -1910,
	kV12ErrorNoTable = -6190,
	kV12ErrorEmpty = 7210,
	kV12ErrorAtEnd = 7610,
	kV12ErrorAtStart = 7810,
	kV12ErrorNoIndex = -8410,
	kV12ErrorBoolean = -8650,
	kV12ErrorOperator = -8660,
	kV12ErrorOperatorType = -8700,
	kV12ErrorNotFullIndexed = -8710,
	kV12ErrorCriteriaField = -8720,
	kV12ErrorShortWord = -8730,
	kV12ErrorFirstBoolean = -8740,
	kV12ErrorOrderParameters = -9010,
	kV12ErrorOrderField = -9020,
	kV12ErrorOrder = -9030,
	kV12ErrorPosition = -9430,
	kV12ErrorFieldEmpty = 10050,
	kV12ErrorNotEditing = -10460,
	kV12ErrorGetField = -10840,
	kV12ErrorEditMode = -11710,
	kV12ErrorAddMode = -15230,
	kV12ErrorSelectionField = -16810,
	kV12ErrorSelectionFormat = -16820,
	kV12ErrorSelectionStart = -16830,
	kV12ErrorSelectionCount = 16840,
	kV12ErrorSelectionMedia = 16890,
	kV12ErrorUniqueFormat = -17410
};

// %s is the name or value which caused the error
static const struct {
	int code;
	const char *text;
} v12Errors[] = {
	{ kV12ErrorHeader,			"Header Read Error" },
	{ kV12ErrorValue,			"Invalid object" },
	{ kV12ErrorOpenMode,		"'%s' is an invalid open mode. Please consult the manual to get a description of the different open mode" },
	{ kV12ErrorNoFile,			"File does not exist or is already open" },
	{ kV12ErrorNoTable,			"Table not found" },
	{ kV12ErrorEmpty,			"Selection empty. No current record" },
	{ kV12ErrorAtEnd,			"Unable to select records beyond end of selection. %s record(s) in selection" },
	{ kV12ErrorAtStart,			"Unable to select records preceding first record of selection" },
	{ kV12ErrorNoIndex,			"Index '%s' does not exist" },
	{ kV12ErrorBoolean,			"Invalid operator" },
	{ kV12ErrorOperator,		"Invalid operator" },
	{ kV12ErrorOperatorType,	"Operator not allowed for this type of field" },
	{ kV12ErrorNotFullIndexed,	"Field '%s' is not full-indexed" },
	{ kV12ErrorCriteriaField,	"Field '%s' does not exist" },
	{ kV12ErrorShortWord,		"Word length is smaller than the minimum of indexed words (%s)" },
	{ kV12ErrorFirstBoolean,	"Cannot specify boolean operator in first criteria" },
	{ kV12ErrorOrderParameters,	"Wrong number of parameters" },
	{ kV12ErrorOrderField,		"Field '%s' does not exist" },
	{ kV12ErrorOrder,			"Invalid index order" },
	{ kV12ErrorPosition,		"Outside of selection range" },
	{ kV12ErrorFieldEmpty,		"Cannot get field when selection is empty" },
	{ kV12ErrorNotEditing,		"Unable to modify data. Call mEditRecord first" },
	{ kV12ErrorGetField,		"Field '%s' does not exist" },
	{ kV12ErrorEditMode,		"Unable to edit record. Database must be opened in ReadWrite mode" },
	{ kV12ErrorAddMode,			"Unable to add record. Database must be opened in ReadWrite mode" },
	{ kV12ErrorSelectionField,	"Field '%s' does not exist" },
	{ kV12ErrorSelectionFormat,	"Invalid output format. Please consult the manual to get a description of the different output formats" },
	{ kV12ErrorSelectionStart,	"Invalid start position. Must be a number greater than zero (0) and smaller than the number of records in the selection" },
	{ kV12ErrorSelectionCount,	"Invalid number of records to read. Must be a number greater than zero and smaller than the number of records in the selection" },
	{ kV12ErrorSelectionMedia,	"Field '%s' of type Media cannot be retrieved with mGetSelection" },
	{ kV12ErrorUniqueFormat,	"Invalid output format. Check manual for possible output formats" }
};

// The result of the last call, for both Xtras
static int v12Status = kV12NoError;
static char v12ErrorDetail[256];

static void setV12Status(int status, const Common::String &detail = "") {
	v12Status = status;
	Common::strlcpy(v12ErrorDetail, detail.c_str(), sizeof(v12ErrorDetail));
}

// Characters which count as the same have the same number. The unknown ones are
// the last ones.
static const byte v12Order[256] = {
	0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
	78, 78, 78, 78, 78, 78, 78, 78, 78, 78, 78, 78, 78, 78, 78, 78,
	1, 4, 3, 11, 12, 16, 34, 2, 22, 22, 24, 25, 7, 26, 6, 27,
	39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 8, 9, 23, 29, 23, 5,
	35, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63,
	64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 20, 28, 20, 78, 78,
	78, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63,
	64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 21, 18, 21, 30, 1,
	78, 78, 78, 37, 78, 10, 19, 19, 78, 16, 78, 78, 78, 78, 78, 78,
	78, 2, 2, 3, 3, 78, 31, 31, 78, 78, 78, 78, 78, 78, 78, 73,
	78, 4, 13, 14, 78, 15, 78, 32, 78, 36, 78, 3, 31, 31, 38, 78,
	17, 78, 78, 78, 78, 33, 78, 78, 78, 78, 78, 3, 78, 78, 78, 5,
	49, 49, 49, 49, 49, 77, 75, 51, 53, 53, 53, 53, 57, 57, 57, 57,
	78, 62, 63, 63, 63, 63, 63, 78, 76, 69, 69, 69, 69, 78, 78, 67,
	49, 49, 49, 49, 49, 77, 75, 51, 53, 53, 53, 53, 57, 57, 57, 57,
	78, 62, 63, 63, 63, 63, 63, 78, 76, 69, 69, 69, 69, 78, 78, 73,
};
static const byte kV12OrderDigit = 39;	// All before are no parts of words
static const byte kV12OrderUnknown = 78;

static int compareV12Text(const Common::String &a, const Common::String &b) {
	for (uint i = 0; i < a.size() && i < b.size(); i++) {
		const int difference = v12Order[(byte)a[i]] - v12Order[(byte)b[i]];
		if (difference)
			return difference;
	}
	return (int)a.size() - (int)b.size();
}

static bool isV12TextAt(const Common::String &text, uint position, const Common::String &part) {
	if (part.size() > text.size() || position > text.size() - part.size())
		return false;
	for (uint i = 0; i < part.size(); i++) {
		if (v12Order[(byte)text[position + i]] != v12Order[(byte)part[i]])
			return false;
	}
	return true;
}

static Common::String fromV12Text(const Common::String &text) {
	return text.decode(Common::kWindows1252).encode(Common::kUtf8);
}

static Common::String toV12Text(const Datum &value) {
	return value.asString().decode(Common::kUtf8).encode(Common::kWindows1252);
}

struct V12Field {
	Common::String name;
	int type;
	bool isFullIndexed;
};

struct V12Index {
	Common::String name;
	uint number;
	Common::Array<uint> fields;
};

struct V12Value {
	Common::String text;
	double number = 0;	// A date is year * 10000 + month * 100 + day
};

struct V12Row {
	uint32 record;
	Common::Array<V12Value> values;
};

// The rows by their place in V12Table::rows
typedef Common::Array<uint> V12RowList;

struct V12Word {
	Common::String text;
	uint field;
	uint row;
};

struct V12Table {
	Common::String name;
	Common::Array<V12Field> fields;
	Common::Array<V12Index> indexes;		// The first one is the default
	Common::Array<V12RowList> orders;		// One for each index
	Common::Array<V12Row> rows;				// By the number of the record
	Common::Array<V12Word> words;

	int findField(const Common::String &field) const;
	int findIndex(const Common::String &index) const;
};

int V12Table::findField(const Common::String &field) const {
	for (uint i = 0; i < fields.size(); i++) {
		if (fields[i].name.equalsIgnoreCase(field))
			return i;
	}
	return -1;
}

int V12Table::findIndex(const Common::String &index) const {
	for (uint i = 0; i < indexes.size(); i++) {
		if (indexes[i].name.equalsIgnoreCase(index))
			return i;
	}
	return -1;
}

// Reads the values of a record
class V12Reader {
public:
	V12Reader(const Common::Array<byte> &data, uint position) : _data(data), _position(position) {}

	uint32 readNumber(uint size) {
		uint32 number = 0;
		while (size--)
			number = number << 8 | readByte();
		return number;
	}
	byte readByte() { return _position < _data.size() ? _data[_position++] : 0; }
	double readFloat() {
		byte bytes[8];
		for (byte &b : bytes)
			b = readByte();
		return READ_BE_FLOAT64(bytes);
	}
	Common::String readText() {
		Common::String text;
		while (const byte c = readByte())
			text += (char)c;
		return text;
	}
	void skip(uint32 size) { _position += MIN<uint32>(size, _data.size() - _position); }

private:
	const Common::Array<byte> &_data;
	uint _position;
};

class V12Database {
public:
	V12Database(const Common::Array<byte> &data) : _data(data) {}

	bool load();

	Common::Array<V12Table> _tables;
	Common::Array<Common::Pair<Common::String, Common::String> > _properties;

	V12Table *findTable(const Common::String &name);
	Common::String getProperty(const Common::String &name, const char *defaultValue = "") const;

private:
	struct Entry {
		uint32 record;
		Common::Array<byte> data;
	};

	const byte *getNode(int32 node) const;
	Common::Array<Entry> readIndex(uint index) const;
	void readRow(const Entry &entry, V12Table &table) const;

	Common::Array<byte> _data;	// Empty after load()
};

const byte *V12Database::getNode(int32 node) const {
	const uint32 pages = _data.size() / kV12PageSize;
	if (node < 0 || (uint32)node + 1 >= pages)
		return nullptr;
	const byte *data = &_data[(node + 1) * kV12PageSize];
	const uint32 size = READ_BE_UINT32(data + 18);
	return size >= kV12PageSize && size <= (pages - node - 1) * kV12PageSize ? data : nullptr;
}

// All entries of the leaves, in their order
Common::Array<V12Database::Entry> V12Database::readIndex(uint index) const {
	Common::Array<Entry> entries;
	if (kV12Roots + index * 5 + 4 > kV12PageSize)
		return entries;

	const uint32 pages = _data.size() / kV12PageSize;
	const byte *node = getNode((int32)READ_BE_UINT32(&_data[kV12Roots + index * 5]));
	uint32 visited = 0;	// Damaged files could have circles
	while (node && READ_BE_INT16(node + 2) > 0 && visited++ < pages)
		node = getNode((int32)READ_BE_UINT32(node + 22));

	for (; node && READ_BE_INT16(node + 2) == 0 && visited++ < 2 * pages; node = getNode((int32)READ_BE_UINT32(node + 4))) {
		const uint count = READ_BE_UINT16(node + 12);
		const byte *data = node + kV12NodeHeader, *end = node + READ_BE_UINT32(node + 18);
		for (uint i = 0; i < count && end - data >= 3; i++) {
			const byte flags = data[0];
			const uint size = READ_BE_UINT16(data + 1);
			const uint header = !(flags & kV12Main) ? 3 : flags & kV12LongLength ? 11 : 9;
			if (size < header || size > (uint)(end - data))
				break;

			if (flags & kV12Main) {
				entries.push_back(Entry());
				entries.back().record = READ_BE_UINT32(data + 3);
			}

			if (entries.empty())
				break;

			Common::Array<byte> &record = entries.back().data;

			// Of a record which is split as well the last part has the number of the node
			const bool isOverflow = (flags & kV12Overflow) && (flags & (kV12Main | kV12Split)) != (kV12Main | kV12Split) && size >= header + 4;
			record.push_back(Common::Array<byte>(data + header, size - header - (isOverflow ? 4 : 0)));

			if (isOverflow) {
				const byte *rest = getNode((int32)READ_BE_UINT32(data + size - 4));
				for (uint32 n = 0; rest && READ_BE_INT16(rest + 2) == -1 && n < pages; n++, rest = getNode((int32)READ_BE_UINT32(rest + 4)))
					record.push_back(Common::Array<byte>(rest + kV12NodeHeader, MIN<uint32>(READ_BE_UINT32(rest + 14), READ_BE_UINT32(rest + 18) - kV12NodeHeader)));
			}

			data += size;
		}
	}

	return entries;
}

void V12Database::readRow(const Entry &entry, V12Table &table) const {
	V12Row row;
	row.record = entry.record;
	V12Reader reader(entry.data, 7);
	for (const V12Field &field : table.fields) {
		V12Value value;
		switch (field.type) {
		case kV12String:
			reader.readByte();
			value.text = reader.readText();
			break;
		case kV12Integer:
			value.number = (int32)reader.readNumber(4);
			break;
		case kV12Float:
			value.number = reader.readFloat();
			break;
		case kV12Date: {
			const int day = reader.readByte(), month = reader.readByte();
			value.number = reader.readNumber(2) * 10000 + month * 100 + day;
			break;
		}
		case kV12Media:
			reader.skip(reader.readNumber(4));
			break;
		default:
			break;
		}

		row.values.push_back(value);
	}

	table.rows.push_back(row);
}

V12Table *V12Database::findTable(const Common::String &name) {
	for (V12Table &table : _tables) {
		if (table.name.equalsIgnoreCase(name))
			return &table;
	}
	return nullptr;
}

Common::String V12Database::getProperty(const Common::String &name, const char *defaultValue) const {
	for (const auto &property : _properties) {
		if (property.first.equalsIgnoreCase(name))
			return property.second;
	}
	return defaultValue;
}

bool V12Database::load() {
	if (_data.size() < 2 * kV12PageSize || _data[0] != 'v' || _data[1] != 1)
		return false;

	const Common::Array<Entry> records = readIndex(kV12DataIndex);
	Common::HashMap<uint32, uint> places;
	for (uint i = 0; i < records.size(); i++) {
		const Common::Array<byte> &data = records[i].data;
		places[records[i].record] = i;
		if (data.size() < 7)
			continue;

		V12Reader reader(data, 7);
		const uint type = READ_BE_UINT16(data.data());
		if (type == kV12RecordProperty) {
			const Common::String name = reader.readText();
			if (!name.hasPrefix("2n@"))	// These are the passwords
				_properties.push_back(Common::Pair<Common::String, Common::String>(name, reader.readText()));
		} else if (type == kV12RecordField) {
			const Common::String name = reader.readText();
			V12Field field;
			field.name = reader.readText();

			const byte fieldType = reader.readByte();
			field.type = fieldType & ~kV12FullIndexed;
			field.isFullIndexed = fieldType & kV12FullIndexed;
			reader.readNumber(4);	// The size
			const uint position = reader.readNumber(2);
			if (field.type != kV12String && field.type != kV12Integer && field.type != kV12Float && field.type != kV12Date && field.type != kV12Media)
				warning("STUB: V12Database::load(): Unknown type %d of field '%s'", field.type, field.name.c_str());

			V12Table *table = findTable(name);
			if (!table) {
				_tables.push_back(V12Table());
				table = &_tables.back();
				table->name = name;
			}

			if (position <= table->fields.size())
				table->fields.insert_at(position, field);
		}
	}

	// The fields have to be known for these
	for (const Entry &record : records) {
		if (record.data.size() < 7 || READ_BE_UINT16(record.data.data()) != kV12RecordIndex)
			continue;

		V12Reader reader(record.data, 7);
		const uint number = reader.readNumber(2), place = reader.readNumber(2);
		V12Table *table = findTable(reader.readText());
		const Common::String name = reader.readText();
		reader.readByte();	// D or U: whether values can be there twice

		const int field = table ? table->findField(reader.readText()) : -1;
		reader.readByte();	// Descending
		const uint position = reader.readNumber(2);
		if (field < 0 || place >= 256 || position >= 256)
			continue;
		if (place >= table->indexes.size())
			table->indexes.resize(place + 1);

		V12Index &index = table->indexes[place];
		index.name = name;
		index.number = number;
		if (position >= index.fields.size())
			index.fields.resize(position + 1);
		index.fields[position] = field;
	}

	for (V12Table &table : _tables) {
		bool isComplete = !table.indexes.empty();
		for (const V12Index &index : table.indexes)
			isComplete = isComplete && !index.fields.empty();
		if (!isComplete) {
			warning("V12Database::load(): Table '%s' has no usable index", table.name.c_str());
			continue;
		}

		Common::HashMap<uint32, uint> rows;
		Common::Array<uint32> numbers;
		for (const Entry &entry : readIndex(table.indexes[0].number))
			numbers.push_back(entry.record);
		Common::sort(numbers.begin(), numbers.end());

		for (uint32 number : numbers) {
			if (places.contains(number) && !rows.contains(number)) {
				rows[number] = table.rows.size();
				readRow(records[places[number]], table);
			}
		}

		for (const V12Index &index : table.indexes) {
			V12RowList order;
			for (const Entry &entry : readIndex(index.number)) {
				if (rows.contains(entry.record))
					order.push_back(rows[entry.record]);
			}

			table.orders.push_back(order);
		}

		for (const Entry &record : records) {
			if (record.data.size() < 7 || READ_BE_UINT16(record.data.data()) != kV12RecordWord)
				continue;

			V12Reader reader(record.data, 7);
			V12Word word;
			reader.readByte();
			word.text = reader.readText();
			word.field = reader.readNumber(2);

			const uint32 number = reader.readNumber(4);
			if (rows.contains(number) && reader.readText().equalsIgnoreCase(table.name)) {
				word.row = rows[number];
				table.words.push_back(word);
			}
		}
	}

	_data.clear();

	return true;
}

enum V12Operator {
	kV12Equal,
	kV12NotEqual,
	kV12Less,
	kV12LessOrEqual,
	kV12Greater,
	kV12GreaterOrEqual,
	kV12Starts,			// From here on for texts only
	kV12Contains,
	kV12WordEquals,		// From here on only with the index of words
	kV12WordStarts
};

static const char *const v12Operators[] = { "=", "<>", "<", "<=", ">", ">=", "starts", "contains", "wordEquals", "wordStarts" };

struct V12Criterion {
	bool isOr;
	uint field;
	int op;
	V12Value value;
};

static V12Value toV12Value(const Datum &datum, int type) {
	V12Value value;
	if (type == kV12String) {
		value.text = toV12Text(datum);
	} else if (type == kV12Date) {
		int year = 0, month = 0, day = 0;
		if (sscanf(datum.asString().c_str(), "%d/%d/%d", &year, &month, &day) == 3)
			value.number = year * 10000. + month * 100 + day;
	} else {
		value.number = datum.type == STRING ? atof(datum.u.s->c_str()) : datum.asFloat();
		if (type == kV12Integer)
			value.number = (int)CLIP<double>(value.number, -2147483647., 2147483647.);
	}

	return value;
}

static Datum fromV12Value(const V12Value &value, int type) {
	switch (type) {
	case kV12Integer:
		return Datum((int)value.number);
	case kV12Float:
		return Datum(value.number);
	case kV12Date: {
		const int date = (int)value.number;
		return Datum(Common::String::format("%04d/%02d/%02d", date / 10000, date / 100 % 100, date % 100));
	}
	default:
		return Datum(fromV12Text(value.text));
	}
}

static int compareV12Values(const V12Value &a, const V12Value &b, int type) {
	if (type == kV12String)
		return compareV12Text(a.text, b.text);
	return a.number < b.number ? -1 : a.number > b.number;
}

// What a table object has chosen
struct V12Selection {
	V12Selection(V12Database &database, V12Table &table) : _database(database), _table(table) {
		selectAll();
	}

	void select();
	void selectAll();
	int addCriterion(bool isOr, const Common::String &field, const Common::String &op, const Datum &value);

	V12Database &_database;
	V12Table &_table;
	V12RowList _rows;
	uint _position = 0;		// From 1 on, 0 if nothing is selected
	uint _index = 0;		// As set by mSetIndex
	int _sortField = -1;	// The one the rows are sorted by now

	// For the next mSelect
	Common::Array<V12Criterion> _criteria;
	int _orderField = -1;
	bool _isDescending = false;

private:
	bool matches(const V12Row &row, const V12Criterion &criterion) const;
	V12RowList findWord(const V12Criterion &criterion) const;
	const V12RowList &getOrder(uint index) const { return _table.orders[index]; }
};

void V12Selection::selectAll() {
	_criteria.clear();
	_orderField = -1;
	select();
}

// Returns the first word
static Common::String getV12Word(const V12Database &database, const Common::String &text) {
	const Common::String delimiters = database.getProperty("String.Delimiters");
	Common::String word;
	for (const char c : text) {
		const byte order = v12Order[(byte)c];
		const bool isDelimiter = delimiters.empty() ? order < kV12OrderDigit || order == kV12OrderUnknown : delimiters.contains(c);
		if (!isDelimiter)
			word += c;
		else if (!word.empty())
			break;
	}

	return word;
}

int V12Selection::addCriterion(bool isOr, const Common::String &fieldName, const Common::String &opName, const Datum &value) {
	const int field = _table.findField(fieldName);
	if (field < 0) {
		setV12Status(kV12ErrorCriteriaField, fieldName);
		return v12Status;
	}

	V12Criterion criterion;
	criterion.isOr = isOr;
	criterion.field = field;
	criterion.op = -1;
	for (int i = 0; i < ARRAYSIZE(v12Operators); i++) {
		if (opName.equalsIgnoreCase(v12Operators[i]))
			criterion.op = i;
	}

	const V12Field &info = _table.fields[field];
	if (criterion.op < 0) {
		setV12Status(kV12ErrorOperator);
	} else if (value.type != STRING && value.type != INT && value.type != FLOAT) {
		setV12Status(kV12ErrorValue);
	} else if (info.type == kV12Media || (criterion.op >= kV12Starts && info.type != kV12String)) {
		setV12Status(kV12ErrorOperatorType);
	} else if (criterion.op >= kV12WordEquals && !info.isFullIndexed) {
		setV12Status(kV12ErrorNotFullIndexed, info.name);
	} else {
		criterion.value = toV12Value(value, info.type);

		if (criterion.op >= kV12WordEquals) {
			criterion.value.text = getV12Word(_database, criterion.value.text);
			const Common::String length = _database.getProperty("String.MinWordLength");
			const uint minimum = length.empty() ? (uint)kV12DefaultWordLength : (uint)atoi(length.c_str());
			if (criterion.op == kV12WordEquals && criterion.value.text.size() < minimum) {
				setV12Status(kV12ErrorShortWord, Common::String::format("%u", minimum));
				return v12Status;
			}
		}

		_criteria.push_back(criterion);
	}

	return v12Status;
}

bool V12Selection::matches(const V12Row &row, const V12Criterion &criterion) const {
	const V12Value &value = row.values[criterion.field];
	if (criterion.op == kV12Starts)
		return isV12TextAt(value.text, 0, criterion.value.text);

	if (criterion.op == kV12Contains) {
		for (uint i = 0; i + criterion.value.text.size() <= value.text.size(); i++) {
			if (isV12TextAt(value.text, i, criterion.value.text))
				return true;
		}

		return false;
	}

	const int difference = compareV12Values(value, criterion.value, _table.fields[criterion.field].type);
	switch (criterion.op) {
	case kV12Equal:
		return difference == 0;
	case kV12NotEqual:
		return difference != 0;
	case kV12Less:
		return difference < 0;
	case kV12LessOrEqual:
		return difference <= 0;
	case kV12Greater:
		return difference > 0;
	default:
		return difference >= 0;
	}
}

// The rows by their record
V12RowList V12Selection::findWord(const V12Criterion &criterion) const {
	V12RowList rows;
	for (const V12Word &word : _table.words) {
		if (word.field == criterion.field && isV12TextAt(word.text, 0, criterion.value.text) &&
				(criterion.op == kV12WordStarts || word.text.size() == criterion.value.text.size()))
			rows.push_back(word.row);
	}

	Common::sort(rows.begin(), rows.end());
	return rows;
}

// Criteria for fields go through all rows in the order of an index. The words
// are looked up instead: OR adds the new rows behind the others.
void V12Selection::select() {
	// The first index which begins with one of the fields. Without OR one with
	// several of them is better.
	Common::Array<bool> isAsked(_table.fields.size(), false);
	bool hasOr = false;
	for (const V12Criterion &criterion : _criteria) {
		if (criterion.op < kV12WordEquals)
			isAsked[criterion.field] = true;
		hasOr = hasOr || criterion.isOr;
	}

	uint index = _index, most = 0;
	for (uint i = 0; i < _table.indexes.size(); i++) {
		const Common::Array<uint> &fields = _table.indexes[i].fields;
		uint count = 0;
		while (count < fields.size() && isAsked[fields[count]])
			count++;
		if (hasOr)
			count = MIN<uint>(count, 1);
		if (count > most) {
			most = count;
			index = i;
		}
	}

	const V12RowList &order = getOrder(index);
	_sortField = _table.indexes[index].fields[0];

	Common::Array<bool> chosen(_table.rows.size(), _criteria.empty());
	_rows.clear();
	bool hasWords = false;

	for (uint i = 0; i < _criteria.size(); i++) {
		const V12Criterion &criterion = _criteria[i];
		const bool isWord = criterion.op >= kV12WordEquals;
		const bool isOr = i == 0 || criterion.isOr;
		Common::Array<bool> found(_table.rows.size(), false);
		const V12RowList words = isWord ? findWord(criterion) : V12RowList();
		for (uint row : words)
			found[row] = true;
		for (uint row = 0; row < _table.rows.size() && !isWord; row++)
			found[row] = matches(_table.rows[row], criterion);

		if (isWord && !hasWords) {
			for (uint row : order) {
				if (chosen[row])
					_rows.push_back(row);
			}

			hasWords = true;
		}

		if (isOr && hasWords) {
			for (uint row : isWord ? words : order) {
				if (found[row] && !chosen[row]) {
					_rows.push_back(row);
					chosen[row] = true;
				}
			}
		}

		for (uint row = 0; row < _table.rows.size(); row++)
			chosen[row] = isOr ? chosen[row] || found[row] : chosen[row] && found[row];
	}

	V12RowList rows;
	for (uint row : hasWords ? _rows : order) {
		if (chosen[row])
			rows.push_back(row);
	}

	if (_orderField >= 0) {
		const int type = _table.fields[_orderField].type;
		const uint field = _orderField;

		// Rows with the same value stay in their order. The original mixes them.
		Common::Array<uint> places(_table.rows.size());
		for (uint i = 0; i < rows.size(); i++)
			places[rows[i]] = i;
		Common::sort(rows.begin(), rows.end(), [&](uint a, uint b) {
			const int difference = compareV12Values(_table.rows[a].values[field], _table.rows[b].values[field], type);
			return difference ? (_isDescending ? difference > 0 : difference < 0) : places[a] < places[b];
		});

		_sortField = _orderField;
	}

	_rows = rows;
	_position = _rows.empty() ? 0 : 1;
	_criteria.clear();
	_orderField = -1;
	_isDescending = false;
}

static V12DbeXtraObject *v12FirstObject = nullptr;
static int v12LastRef = 0;

const char *const V12DbeXtra::xlibName = "V12dbe";
const char *const V12DbeXtra::tableName = "V12table";
const XlibFileDesc V12DbeXtra::fileNames[] = {
	{ "V12-DBE for Director",	nullptr },
	{ "V12DBE",					nullptr },
	{ nullptr,					nullptr },
};

static const MethodProto databaseMethods[] = {
	{ "new",		V12DbeXtra::m_db_new,		3, 4,	500 },
	{ "mBuild",		V12DbeXtra::m_db_Build,		0, -1,	500 },
	{ "mCloneDatabase",		V12DbeXtra::m_db_CloneDatabase,		0, -1,	500 },
	{ "mCreateField",		V12DbeXtra::m_db_CreateField,		0, -1,	500 },
	{ "mCreateFullIndex",		V12DbeXtra::m_db_CreateFullIndex,		0, -1,	500 },
	{ "mCreateIndex",		V12DbeXtra::m_db_CreateIndex,		0, -1,	500 },
	{ "mCreateTable",		V12DbeXtra::m_db_CreateTable,		0, -1,	500 },
	{ "mCustom",		V12DbeXtra::m_db_Custom,		0, -1,	500 },
	{ "mDeleteTable",		V12DbeXtra::m_db_DeleteTable,		0, -1,	500 },
	{ "mDumpStructure",		V12DbeXtra::m_db_DumpStructure,		0, -1,	500 },
	{ "mEditDBStructure",		V12DbeXtra::m_db_EditDBStructure,		0, -1,	500 },
	{ "mFlushToDisk",		V12DbeXtra::m_db_FlushToDisk,		0, -1,	500 },
	{ "mGetPropertyNames",		V12DbeXtra::m_db_GetPropertyNames,		0, 0,	500 },
	{ "mGetProperty",		V12DbeXtra::m_db_GetProperty,		1, 1,	500 },
	{ "mGetRef",		V12DbeXtra::m_db_GetRef,		0, 0,	500 },
	{ "mPackDatabase",		V12DbeXtra::m_db_PackDatabase,		0, -1,	500 },
	{ "mReadDBStructure",		V12DbeXtra::m_db_ReadDBStructure,		0, -1,	500 },
	{ "mRenameField",		V12DbeXtra::m_db_RenameField,		0, -1,	500 },
	{ "mSetPassword",		V12DbeXtra::m_db_SetPassword,		0, -1,	500 },
	{ "mSetProperty",		V12DbeXtra::m_db_SetProperty,		0, -1,	500 },
	{ "mUpdateDBStructure",		V12DbeXtra::m_db_UpdateDBStructure,		0, -1,	500 },
	{ nullptr, nullptr, 0, 0, 0 }
};

static const MethodProto tableMethods[] = {
	{ "new",		V12DbeXtra::m_table_new,		2, 2,	500 },
	{ "mAddRecord",		V12DbeXtra::m_table_AddRecord,		0, -1,	500 },
	{ "mAutoBinding",		V12DbeXtra::m_table_AutoBinding,		0, -1,	500 },
	{ "mBindField",		V12DbeXtra::m_table_BindField,		0, -1,	500 },
	{ "mCustom",		V12DbeXtra::m_table_Custom,		0, -1,	500 },
	{ "mDataFormat",		V12DbeXtra::m_table_DataFormat,		0, -1,	500 },
	{ "mDeleteRecord",		V12DbeXtra::m_table_DeleteRecord,		0, -1,	500 },
	{ "mEditRecord",		V12DbeXtra::m_table_EditRecord,		0, -1,	500 },
	{ "mExportSelection",		V12DbeXtra::m_table_ExportSelection,		0, -1,	500 },
	{ "mFind",		V12DbeXtra::m_table_Find,		0, -1,	500 },
	{ "mGenerateMembers",		V12DbeXtra::m_table_GenerateMembers,		0, -1,	500 },
	{ "mGetField",		V12DbeXtra::m_table_GetField,		1, 2,	500 },
	{ "mGetMedia",		V12DbeXtra::m_table_GetMedia,		0, -1,	500 },
	{ "mGetPosition",		V12DbeXtra::m_table_GetPosition,		0, 0,	500 },
	{ "mGetProperty",		V12DbeXtra::m_table_GetProperty,		1, 1,	500 },
	{ "mGetSelection",		V12DbeXtra::m_table_GetSelection,		1, -1,	500 },
	{ "mGetUnique",		V12DbeXtra::m_table_GetUnique,		1, 1,	500 },
	{ "mGo",		V12DbeXtra::m_table_Go,		1, 1,	500 },
	{ "mGoFirst",		V12DbeXtra::m_table_GoFirst,		0, 0,	500 },
	{ "mGoLast",		V12DbeXtra::m_table_GoLast,		0, 0,	500 },
	{ "mGoNext",		V12DbeXtra::m_table_GoNext,		0, 0,	500 },
	{ "mGoPrevious",		V12DbeXtra::m_table_GoPrevious,		0, 0,	500 },
	{ "mImport",		V12DbeXtra::m_table_Import,		0, -1,	500 },
	{ "mImportFile",		V12DbeXtra::m_table_ImportFile,		0, -1,	500 },
	{ "mNeedSelect",		V12DbeXtra::m_table_NeedSelect,		0, 0,	500 },
	{ "mOrderBy",		V12DbeXtra::m_table_OrderBy,		1, -1,	500 },
	{ "mRefreshBoundFields",		V12DbeXtra::m_table_RefreshBoundFields,		0, -1,	500 },
	{ "mSelDelete",		V12DbeXtra::m_table_SelDelete,		0, -1,	500 },
	{ "mSelect",		V12DbeXtra::m_table_Select,		0, 0,	500 },
	{ "mSelectAll",		V12DbeXtra::m_table_SelectAll,		0, 0,	500 },
	{ "mSelectCount",		V12DbeXtra::m_table_SelectCount,		0, 0,	500 },
	{ "mSetCriteria",		V12DbeXtra::m_table_SetCriteria,		3, 4,	500 },
	{ "mSetField",		V12DbeXtra::m_table_SetField,		0, -1,	500 },
	{ "mSetIndex",		V12DbeXtra::m_table_SetIndex,		1, 1,	500 },
	{ "mSetMedia",		V12DbeXtra::m_table_SetMedia,		0, -1,	500 },
	{ "mSetProperty",		V12DbeXtra::m_table_SetProperty,		0, -1,	500 },
	{ "mUnbindField",		V12DbeXtra::m_table_UnbindField,		0, -1,	500 },
	{ "mUpdateBoundFields",		V12DbeXtra::m_table_UpdateBoundFields,		0, -1,	500 },
	{ "mUpdateRecord",		V12DbeXtra::m_table_UpdateRecord,		0, -1,	500 },
	{ nullptr, nullptr, 0, 0, 0 }
};

static const BuiltinProto xlibBuiltins[] = {
	{ "V12Download",		V12DbeXtra::m_V12Download,		0, -1,	500, HBLTIN },
	{ "V12DownloadInfo",	V12DbeXtra::m_V12DownloadInfo,	0, -1,	500, HBLTIN },
	{ "V12Error",			V12DbeXtra::m_V12Error,			0, 1,	500, HBLTIN },
	{ "V12ErrorReset",		V12DbeXtra::m_V12ErrorReset,	0, 0,	500, HBLTIN },
	{ "V12Status",			V12DbeXtra::m_V12Status,		0, 0,	500, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

V12DbeXtraObject::V12DbeXtraObject(ObjectType objType) : Object<V12DbeXtraObject>("V12dbe"), _ref(++v12LastRef) {
	_objType = objType;
	link();
}

V12DbeXtraObject::V12DbeXtraObject(const V12DbeXtraObject &obj) : Object<V12DbeXtraObject>(obj), _ref(++v12LastRef), _database(obj._database) {
	link();
}

V12DbeXtraObject::~V12DbeXtraObject() {
	V12DbeXtraObject **object = &v12FirstObject;
	while (*object != this)
		object = &(*object)->_next;
	*object = _next;
}

void V12DbeXtraObject::link() {
	_next = v12FirstObject;
	v12FirstObject = this;
}

V12DbeXtraObject *V12DbeXtraObject::find(int ref) {
	V12DbeXtraObject *object = v12FirstObject;
	while (object && object->_ref != ref)
		object = object->_next;
	return object;
}

bool V12DbeXtraObject::hasProp(const Common::String &propName) {
	return propName == "name";
}

Datum V12DbeXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(V12DbeXtra::xlibName);
	warning("V12DbeXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

V12TableXtraObject::V12TableXtraObject(ObjectType objType) : Object<V12TableXtraObject>("V12table") {
	_objType = objType;
}

bool V12TableXtraObject::hasProp(const Common::String &propName) {
	return propName == "name";
}

Datum V12TableXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(V12DbeXtra::tableName);
	warning("V12TableXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

template<class T>
static void openV12Xtra(ObjectType type, const char *name, const MethodProto *methods) {
	T::initMethods(methods);
	T *xobj = new T(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(name);
		g_lingo->_openXtraObjects.push_back(xobj);
	}
	g_lingo->exposeXObject(name, xobj);
}

void V12DbeXtra::open(ObjectType type, const Common::Path &path) {
	openV12Xtra<V12DbeXtraObject>(type, xlibName, databaseMethods);
	openV12Xtra<V12TableXtraObject>(type, tableName, tableMethods);
	g_lingo->initBuiltIns(xlibBuiltins);
	setV12Status(kV12NoError);
}

void V12DbeXtra::close(ObjectType type) {
	V12DbeXtraObject::cleanupMethods();
	V12TableXtraObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();
	g_lingo->_globalvars[tableName] = Datum();
}

void V12DbeXtra::m_V12Status(int nargs) {
	g_lingo->push(Datum(v12Status));
}

void V12DbeXtra::m_V12ErrorReset(int nargs) {
	setV12Status(kV12NoError);
	g_lingo->push(Datum(0));
}

// With a number: the message of this error, without the name of the field
void V12DbeXtra::m_V12Error(int nargs) {
	const int code = nargs ? g_lingo->pop().asInt() : v12Status;
	Common::String message;
	for (const auto &error : v12Errors) {
		if (error.code == code) {
			message = error.text;
			if (!nargs)
				Common::replace(message, "%s", v12ErrorDetail);
			message = Common::String::format("%d: ", code) + message;
		}
	}

	g_lingo->push(Datum(message));
}

XOBJSTUB(V12DbeXtra::m_V12Download, 0)
XOBJSTUB(V12DbeXtra::m_V12DownloadInfo, 0)

// The database

static V12DbeXtraObject *getV12Database() {
	return static_cast<V12DbeXtraObject *>(g_lingo->_state->me.u.obj);
}

void V12DbeXtra::m_db_new(int nargs) {
	// shortcut: the password is not checked, every one opens the file
	g_lingo->dropStack(nargs - 2);
	const Common::String mode = g_lingo->pop().asString(), path = g_lingo->pop().asString();
	const Datum me = g_lingo->_state->me;
	setV12Status(kV12NoError);

	if (mode.equalsIgnoreCase("create")) {
		warning("STUB: V12DbeXtra::m_db_new(): Cannot create the database '%s'", path.c_str());
		g_lingo->pushVoid();
		return;
	}

	if (mode.equalsIgnoreCase("readWrite") || mode.equalsIgnoreCase("shared readWrite")) {
		warning("STUB: V12DbeXtra::m_db_new(): The database '%s' cannot be changed", path.c_str());
	} else if (!mode.equalsIgnoreCase("readOnly")) {
		setV12Status(kV12ErrorOpenMode, mode);
		g_lingo->pushVoid();
		return;
	}

	Common::Array<byte> data;
	if (!FileIOXtra::readFile(path, data)) {
		setV12Status(kV12ErrorNoFile);
		g_lingo->pushVoid();
		return;
	}

	Common::SharedPtr<V12Database> database(new V12Database(data));
	if (!database->load()) {
		setV12Status(kV12ErrorHeader);
		g_lingo->pushVoid();
		return;
	}

	getV12Database()->_database = database;
	g_lingo->push(me);
}

void V12DbeXtra::m_db_GetRef(int nargs) {
	g_lingo->push(Datum(getV12Database()->_ref));
}

void V12DbeXtra::m_db_GetProperty(int nargs) {
	const Common::String name = g_lingo->pop().asString();
	const Common::SharedPtr<V12Database> &database = getV12Database()->_database;
	setV12Status(kV12NoError);

	Common::String value = database ? database->getProperty(name) : "";
	if (name.equalsIgnoreCase("currentDate")) {
		TimeDate date;
		g_system->getTimeAndDate(date);
		value = Common::String::format("%04d/%02d/%02d", date.tm_year + 1900, date.tm_mon + 1, date.tm_mday);
	} else if (name.equalsIgnoreCase("CharacterSet") && value.empty()) {
		value = "windows-ansi";
	}

	if (value.empty())
		g_lingo->pushVoid();
	else
		g_lingo->push(Datum(fromV12Text(value)));
}

void V12DbeXtra::m_db_GetPropertyNames(int nargs) {
	g_lingo->dropStack(nargs);
	setV12Status(kV12NoError);
	Common::StringArray names;
	if (getV12Database()->_database) {
		for (const auto &property : getV12Database()->_database->_properties)
			names.push_back(property.first);
	}

	Common::sort(names.begin(), names.end(), [](const Common::String &a, const Common::String &b) { return compareV12Text(a, b) < 0; });
	Common::String text;
	for (uint i = 0; i < names.size(); i++)
		text += (i ? "\r" : "") + names[i];
	g_lingo->push(Datum(fromV12Text(text)));
}

XOBJSTUB(V12DbeXtra::m_db_Build, 0)
XOBJSTUB(V12DbeXtra::m_db_CloneDatabase, 0)
XOBJSTUB(V12DbeXtra::m_db_CreateField, 0)
XOBJSTUB(V12DbeXtra::m_db_CreateFullIndex, 0)
XOBJSTUB(V12DbeXtra::m_db_CreateIndex, 0)
XOBJSTUB(V12DbeXtra::m_db_CreateTable, 0)
XOBJSTUB(V12DbeXtra::m_db_Custom, 0)
XOBJSTUB(V12DbeXtra::m_db_DeleteTable, 0)
XOBJSTUB(V12DbeXtra::m_db_DumpStructure, 0)
XOBJSTUB(V12DbeXtra::m_db_EditDBStructure, 0)
XOBJSTUB(V12DbeXtra::m_db_FlushToDisk, 0)
XOBJSTUB(V12DbeXtra::m_db_PackDatabase, 0)
XOBJSTUB(V12DbeXtra::m_db_ReadDBStructure, 0)
XOBJSTUB(V12DbeXtra::m_db_RenameField, 0)
XOBJSTUB(V12DbeXtra::m_db_SetPassword, 0)
XOBJSTUB(V12DbeXtra::m_db_SetProperty, 0)
XOBJSTUB(V12DbeXtra::m_db_UpdateDBStructure, 0)

// The table

static V12Selection *getV12Selection() {
	return static_cast<V12TableXtraObject *>(g_lingo->_state->me.u.obj)->_selection.get();
}

void V12DbeXtra::m_table_new(int nargs) {
	const Common::String name = g_lingo->pop().asString();
	const V12DbeXtraObject *database = V12DbeXtraObject::find(g_lingo->pop().asInt());
	const Datum me = g_lingo->_state->me;
	V12Table *table = database && database->_database ? database->_database->findTable(name) : nullptr;
	if (!table || table->orders.empty()) {
		setV12Status(kV12ErrorNoTable);
		g_lingo->pushVoid();
		return;
	}

	setV12Status(kV12NoError);
	V12TableXtraObject *object = static_cast<V12TableXtraObject *>(me.u.obj);
	object->_database = database->_database;
	object->_selection = Common::SharedPtr<V12Selection>(new V12Selection(*database->_database, *table));
	g_lingo->push(me);
}

// Takes the arguments from the stack. Returns null, with a result on the
// stack, for the Xtra itself instead of a table.
static V12Selection *beginV12Call(int nargs, Common::Array<Datum> &args) {
	args.resize(nargs);
	for (int i = nargs - 1; i >= 0; i--)
		args[i] = g_lingo->pop();
	setV12Status(kV12NoError);
	V12Selection *selection = getV12Selection();
	if (!selection)
		g_lingo->pushVoid();
	return selection;
}

void V12DbeXtra::m_table_SetCriteria(int nargs) {
	Common::Array<Datum> args;
	V12Selection *selection = beginV12Call(nargs, args);
	if (!selection)
		return;

	g_lingo->pushVoid();
	bool isOr = false;
	if (nargs == 3) {
		selection->_criteria.clear();
	} else {
		const Common::String name = args[0].asString();
		isOr = name.equalsIgnoreCase("or");

		if (!isOr && !name.equalsIgnoreCase("and")) {
			setV12Status(kV12ErrorBoolean);
			return;
		}

		if (selection->_criteria.empty()) {
			setV12Status(kV12ErrorFirstBoolean);
			return;
		}
	}

	selection->addCriterion(isOr, args[nargs - 3].asString(), args[nargs - 2].asString(), args[nargs - 1]);
}

void V12DbeXtra::m_table_OrderBy(int nargs) {
	Common::Array<Datum> args;
	V12Selection *selection = beginV12Call(nargs, args);
	if (!selection)
		return;

	g_lingo->pushVoid();
	const Common::String name = args[0].asString(), order = nargs > 1 ? args[1].asString() : "ascending";
	const int field = selection->_table.findField(name);
	if (nargs > 2) {
		setV12Status(kV12ErrorOrderParameters);
	} else if (field < 0) {
		setV12Status(kV12ErrorOrderField, name);
	} else if (!order.equalsIgnoreCase("ascending") && !order.equalsIgnoreCase("descending")) {
		setV12Status(kV12ErrorOrder);
	} else {
		selection->_orderField = field;
		selection->_isDescending = order.equalsIgnoreCase("descending");
	}
}

void V12DbeXtra::m_table_SetIndex(int nargs) {
	Common::Array<Datum> args;
	V12Selection *selection = beginV12Call(nargs, args);
	if (!selection)
		return;

	g_lingo->pushVoid();
	const int index = selection->_table.findIndex(args[0].asString());
	if (index < 0)
		setV12Status(kV12ErrorNoIndex, args[0].asString());
	else
		selection->_index = index;
}

void V12DbeXtra::m_table_Select(int nargs) {
	Common::Array<Datum> args;
	if (V12Selection *selection = beginV12Call(nargs, args)) {
		selection->select();
		g_lingo->pushVoid();
	}
}

void V12DbeXtra::m_table_SelectAll(int nargs) {
	Common::Array<Datum> args;
	if (V12Selection *selection = beginV12Call(nargs, args)) {
		selection->selectAll();
		g_lingo->pushVoid();
	}
}

void V12DbeXtra::m_table_SelectCount(int nargs) {
	Common::Array<Datum> args;
	if (const V12Selection *selection = beginV12Call(nargs, args))
		g_lingo->push(Datum((int)selection->_rows.size()));
}

// Only after changes of the table, which do not exist yet
void V12DbeXtra::m_table_NeedSelect(int nargs) {
	Common::Array<Datum> args;
	if (beginV12Call(nargs, args))
		g_lingo->push(Datum(0));
}

void V12DbeXtra::m_table_GetPosition(int nargs) {
	Common::Array<Datum> args;
	if (const V12Selection *selection = beginV12Call(nargs, args))
		g_lingo->push(Datum((int)selection->_position));
}

void V12DbeXtra::m_table_Go(int nargs) {
	Common::Array<Datum> args;
	V12Selection *selection = beginV12Call(nargs, args);
	if (!selection)
		return;

	g_lingo->pushVoid();
	const int position = args[0].asInt();
	if (selection->_rows.empty())
		setV12Status(kV12ErrorEmpty);
	else if (position < 1 || position > (int)selection->_rows.size())
		setV12Status(kV12ErrorPosition);
	else
		selection->_position = position;
}

static void goInV12Selection(int nargs, bool isAbsolute, bool isForward) {
	Common::Array<Datum> args;
	V12Selection *selection = beginV12Call(nargs, args);
	if (!selection)
		return;

	g_lingo->pushVoid();
	const uint count = selection->_rows.size();
	if (!count)
		setV12Status(kV12ErrorEmpty);
	else if (isAbsolute)
		selection->_position = isForward ? count : 1;
	else if (isForward && selection->_position == count)
		setV12Status(kV12ErrorAtEnd, Common::String::format("%u", count));
	else if (!isForward && selection->_position == 1)
		setV12Status(kV12ErrorAtStart);
	else
		selection->_position += isForward ? 1 : -1;
}

void V12DbeXtra::m_table_GoFirst(int nargs) {
	goInV12Selection(nargs, true, false);
}

void V12DbeXtra::m_table_GoLast(int nargs) {
	goInV12Selection(nargs, true, true);
}

void V12DbeXtra::m_table_GoNext(int nargs) {
	goInV12Selection(nargs, false, true);
}

void V12DbeXtra::m_table_GoPrevious(int nargs) {
	goInV12Selection(nargs, false, false);
}

void V12DbeXtra::m_table_GetField(int nargs) {
	Common::Array<Datum> args;
	const V12Selection *selection = beginV12Call(nargs, args);
	if (!selection)
		return;

	const Common::String name = args[0].asString();
	const int field = selection->_table.findField(name);
	if (nargs > 1)
		warning("STUB: V12DbeXtra::m_table_GetField(): Format '%s'", args[1].asString().c_str());

	if (field < 0) {
		setV12Status(kV12ErrorGetField, name);
		g_lingo->pushVoid();
	} else if (!selection->_position) {
		setV12Status(kV12ErrorFieldEmpty);
		g_lingo->pushVoid();
	} else if (selection->_table.fields[field].type == kV12Media) {
		g_lingo->pushVoid();
	} else {
		g_lingo->push(fromV12Value(selection->_table.rows[selection->_rows[selection->_position - 1]].values[field], selection->_table.fields[field].type));
	}
}

enum V12Output {
	kV12Literal,
	kV12List,
	kV12PropList
};

static int getV12Output(const Common::String &name) {
	return name.equalsIgnoreCase("literal") ? kV12Literal : name.equalsIgnoreCase("list") ? kV12List : name.equalsIgnoreCase("propertyList") ? kV12PropList : -1;
}

// The fields of these rows. The delimiters are for texts only.
static Datum getV12Values(const V12Table &table, const V12RowList &rows, const Common::Array<uint> &fields, int output,
		const Common::String &fieldDelimiter, const Common::String &rowDelimiter) {
	Common::String text;
	Datum result;
	if (output != kV12Literal) {
		result.type = ARRAY;
		result.u.farr = new FArray();
	}

	for (uint i = 0; i < rows.size() && !fields.empty(); i++) {
		Datum record;
		record.type = output == kV12PropList ? PARRAY : ARRAY;
		if (output == kV12PropList)
			record.u.parr = new PArray();
		else
			record.u.farr = new FArray();

		for (uint j = 0; j < fields.size(); j++) {
			const V12Field &field = table.fields[fields[j]];
			const Datum value = fromV12Value(table.rows[rows[i]].values[fields[j]], field.type);
			if (output == kV12PropList) {
				Datum name{fromV12Text(field.name)};
				name.type = SYMBOL;
				record.u.parr->arr.push_back(PCell(name, value));
			} else if (output == kV12List) {
				record.u.farr->arr.push_back(value);
			} else {
				text += (j ? fieldDelimiter : "") + value.asString();
			}
		}

		if (output != kV12Literal)
			result.u.farr->arr.push_back(record);
		else
			text += rowDelimiter;
	}

	if (output != kV12Literal)
		return result;

	// Only one character of the last delimiter goes
	if (!text.empty() && !rowDelimiter.empty())
		text.deleteLastChar();

	return Datum(text);
}

// format, first record, number of records, delimiters of fields and records (for a text), fields
void V12DbeXtra::m_table_GetSelection(int nargs) {
	Common::Array<Datum> args;
	const V12Selection *selection = beginV12Call(nargs, args);
	if (!selection)
		return;

	const int output = getV12Output(args[0].asString());
	if (output < 0) {
		setV12Status(kV12ErrorSelectionFormat);
		g_lingo->pushVoid();
		return;
	}

	V12RowList rows;
	const int size = selection->_rows.size();
	if (size) {
		int first = nargs > 1 ? args[1].asInt() : 1;
		if (first < 1 || first > size) {
			setV12Status(kV12ErrorSelectionStart);
			first = 1;
		}

		int count = nargs > 2 ? args[2].asInt() : size - first + 1;
		if (count < 1 || count > size - first + 1) {
			if (!v12Status)
				setV12Status(kV12ErrorSelectionCount);
			count = count < 1 ? 1 : size - first + 1;
		}

		for (int i = 0; i < count; i++)
			rows.push_back(selection->_rows[first - 1 + i]);
	}

	int next = 3;
	Common::String delimiters[] = { "\t", "\r" };
	for (Common::String &delimiter : delimiters) {
		if (output == kV12Literal && next < nargs)
			delimiter = args[next++].asString();
	}

	const V12Table &table = selection->_table;
	Common::Array<uint> fields;
	for (; next < nargs; next++) {
		const int field = table.findField(args[next].asString());
		if (field < 0) {
			setV12Status(kV12ErrorSelectionField, args[next].asString());
			fields.clear();
			break;
		}

		fields.push_back(field);
	}

	for (uint i = 0; i < table.fields.size() && (nargs <= 3 || v12Status == kV12ErrorSelectionField || (output == kV12Literal && nargs <= 5)); i++)
		fields.push_back(i);

	for (uint i = 0; i < fields.size(); i++) {
		if (table.fields[fields[i]].type == kV12Media) {
			setV12Status(kV12ErrorSelectionMedia, table.fields[fields[i]].name);
			fields.remove_at(i--);
		}
	}

	g_lingo->push(getV12Values(table, rows, fields, output, delimiters[0], delimiters[1]));
}

// The different values of the field the selection is sorted by
void V12DbeXtra::m_table_GetUnique(int nargs) {
	Common::Array<Datum> args;
	const V12Selection *selection = beginV12Call(nargs, args);
	if (!selection)
		return;

	const int output = getV12Output(args[0].asString());
	if (output < 0) {
		setV12Status(kV12ErrorUniqueFormat);
		g_lingo->pushVoid();
		return;
	}

	const V12Table &table = selection->_table;
	const uint field = selection->_sortField;
	V12RowList rows;
	for (uint row : selection->_rows) {
		if (rows.empty() || compareV12Values(table.rows[row].values[field], table.rows[rows.back()].values[field], table.fields[field].type))
			rows.push_back(row);
	}

	g_lingo->push(getV12Values(table, rows, Common::Array<uint>(1, field), output, "\t", "\r"));
}

void V12DbeXtra::m_table_GetProperty(int nargs) {
	g_lingo->dropStack(nargs);
	setV12Status(kV12NoError);
	g_lingo->pushVoid();
}

static void failV12Change(int nargs, int error) {
	Common::Array<Datum> args;
	if (beginV12Call(nargs, args)) {
		setV12Status(error);
		g_lingo->pushVoid();
	}
}

// All databases are read only
void V12DbeXtra::m_table_AddRecord(int nargs) {
	failV12Change(nargs, kV12ErrorAddMode);
}

void V12DbeXtra::m_table_EditRecord(int nargs) {
	failV12Change(nargs, kV12ErrorEditMode);
}

void V12DbeXtra::m_table_SetField(int nargs) {
	failV12Change(nargs, kV12ErrorNotEditing);
}

XOBJSTUB(V12DbeXtra::m_table_AutoBinding, 0)
XOBJSTUB(V12DbeXtra::m_table_BindField, 0)
XOBJSTUB(V12DbeXtra::m_table_Custom, 0)
XOBJSTUB(V12DbeXtra::m_table_DataFormat, 0)
XOBJSTUB(V12DbeXtra::m_table_DeleteRecord, 0)
XOBJSTUB(V12DbeXtra::m_table_ExportSelection, 0)
XOBJSTUB(V12DbeXtra::m_table_Find, 0)
XOBJSTUB(V12DbeXtra::m_table_GenerateMembers, 0)
XOBJSTUB(V12DbeXtra::m_table_GetMedia, 0)
XOBJSTUB(V12DbeXtra::m_table_Import, 0)
XOBJSTUB(V12DbeXtra::m_table_ImportFile, 0)
XOBJSTUB(V12DbeXtra::m_table_RefreshBoundFields, 0)
XOBJSTUB(V12DbeXtra::m_table_SelDelete, 0)
XOBJSTUB(V12DbeXtra::m_table_SetMedia, 0)
XOBJSTUB(V12DbeXtra::m_table_SetProperty, 0)
XOBJSTUB(V12DbeXtra::m_table_UnbindField, 0)
XOBJSTUB(V12DbeXtra::m_table_UpdateBoundFields, 0)
XOBJSTUB(V12DbeXtra::m_table_UpdateRecord, 0)

} // End of namespace Director
