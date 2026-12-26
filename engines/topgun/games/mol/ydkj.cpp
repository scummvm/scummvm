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
#include "common/textconsole.h"
#include "common/translation.h"
#include "common/ustr.h"
#include "common/util.h"
#include "gui/message.h"

#include "topgun/games/mol/ydkj.h"

namespace Topgun {

static const char *const kYdkjFunctionNames[kYdkjFunctionCount] = {
	"YDKJ_Init",
	"YDKJ_Term",
	"YDKJ_CreateList",
	"YDKJ_DeleteList",
	"YDKJ_EmptyList",
	"YDKJ_RandomizeList",
	"YDKJ_Query",
	"YDKJ_GetListEntry",
	"YDKJ_GetListAnswer",
	"YDKJ_GetReplyEntry",
	"YDKJ_GetReplyAnswer"
};

YdkjPlugin::YdkjPlugin(PluginServices32 *host) : _host(host) {
}

YdkjPlugin::~YdkjPlugin() {
	delete _context;
}

bool YdkjPlugin::init() {
	_context = new YdkjContext();

	return true;
}

void YdkjPlugin::free() {
	freeContext();
}

int YdkjPlugin::findFunction(const Common::String &name) const {
	for (int i = 0; i < kYdkjFunctionCount; i++) {
		if (name == kYdkjFunctionNames[i])
			return i;
	}

	return -1;
}

int32 YdkjPlugin::callFunction(int function, const int32 *arguments, uint32 count) {
	if (function < 0 || function >= kYdkjFunctionCount) {
		warning("YdkjPlugin::callFunction(): invalid function %d", function);
		return 0;
	}

	if (!_context) {
		warning("YdkjPlugin::callFunction(): the function '%s' is called without a context", kYdkjFunctionNames[function]);
		return 0;
	}

	uint32 expected = 0;

	switch (function) {
	case kYdkjFunctionCreateList:
	case kYdkjFunctionDeleteList:
	case kYdkjFunctionEmptyList:
	case kYdkjFunctionRandomizeList:
	case kYdkjFunctionQuery:
		expected = 1;
		break;
	case kYdkjFunctionGetReplyEntry:
		expected = 2;
		break;
	case kYdkjFunctionGetListEntry:
		expected = 3;
		break;
	case kYdkjFunctionGetListAnswer:
	case kYdkjFunctionGetReplyAnswer:
		expected = 4;
		break;
	}

	if (count < expected)
		warning("YdkjPlugin::callFunction(): the function '%s' expects %u arguments, got %u", kYdkjFunctionNames[function], expected, count);

	int32 values[kYdkjMaxArguments];
	for (uint32 i = 0; i < kYdkjMaxArguments; i++)
		values[i] = (i < count) ? arguments[i] : 0;

	switch (function) {
	case kYdkjFunctionInit:
		return scriptInit();
	case kYdkjFunctionTerm:
		return scriptTerm();
	case kYdkjFunctionCreateList:
		return scriptCreateList(values[0]);
	case kYdkjFunctionDeleteList:
		return scriptDeleteList(values[0]);
	case kYdkjFunctionEmptyList:
		return scriptEmptyList(values[0]);
	case kYdkjFunctionRandomizeList:
		return scriptRandomizeList(values[0]);
	case kYdkjFunctionQuery:
		return scriptQuery(values[0]);
	case kYdkjFunctionGetListEntry:
		return scriptGetListEntry(values[0], values[1], values[2]);
	case kYdkjFunctionGetListAnswer:
		return scriptGetListAnswer(values[0], values[1], values[2], values[3]);
	case kYdkjFunctionGetReplyEntry:
		return scriptGetReplyEntry(values[0], values[1]);
	case kYdkjFunctionGetReplyAnswer:
		return scriptGetReplyAnswer(values[0], values[1], values[2], values[3]);
	}

	return 0;
}

void YdkjPlugin::freeContext() {
	if (!_context)
		return;

	termDatabase();

	delete _context;
	_context = nullptr;
}

bool YdkjPlugin::termDatabase() {
	if (!_context->initialized)
		return false;

	for (uint32 i = 0; i < _context->listCount; i++)
		scriptDeleteList((int32)(i + 1));

	_context->lists.clear();
	_context->records.clear();
	_context->strings.clear();
	_context->initialized = false;

	return true;
}

int32 YdkjPlugin::showDatabaseError() {
	Common::U32String message = Common::U32String::format(_("Unable to load the quiz database '%s'."), _context->databasePath.c_str());
	GUI::MessageDialog dialog(message, _("OK"));
	_host->runModalDialog(dialog);

	return 0;
}

bool YdkjPlugin::isValidList(int32 list) const {
	if (!_context->initialized || list <= 0 || _context->listCount < (uint32)list)
		return false;

	if ((uint32)list > _context->lists.size()) {
		warning("YdkjPlugin::isValidList(): the header of the list %d lies outside the list array", list);
		return false;
	}

	return _context->lists[list - 1].used;
}

bool YdkjPlugin::recordMatchesList(const YdkjList &list, uint32 record) const {
	return _context->records[record] == list.category;
}

void YdkjPlugin::addRecordToList(YdkjList &list, uint32 record) {
	for (uint32 i = 0; i < list.entries.size(); i++) {
		if (list.entries[i] == record)
			return;
	}

	list.entries.push_back(record);
}

void YdkjPlugin::setDatabaseString(int32 stringId, uint32 offset) {
	uint32 end = offset;

	while (end < _context->strings.size() && _context->strings[end] != 0)
		end++;

	if (end >= _context->strings.size()) {
		warning("YdkjPlugin::setDatabaseString(): the string at offset %u does not end inside the string block", offset);
		return;
	}

	_host->setString(stringId, (const char *)_context->strings.data() + offset);
}

int32 YdkjPlugin::scriptInit() {
	Common::String fileName("YDKJ.DB");

	_context->databasePath = fileName;
	bool exists = _host->mmioOpen(_context->databasePath.c_str(), kMmioExist) != 0;

	if (!exists) {
		_context->databasePath = _host->getSignonPath() + fileName;
		exists = _host->mmioOpen(_context->databasePath.c_str(), kMmioExist) != 0;
	}

	if (!exists)
		return showDatabaseError();

	uint32 file = _host->mmioOpen(_context->databasePath.c_str(), kMmioRead);
	if (file == 0)
		return showDatabaseError();

	uint32 fileSize = (uint32)_host->mmioSeek(file, 0, SEEK_END);
	_host->mmioSeek(file, 0, SEEK_SET);

	byte recordBytesField[4] = {};
	byte stringBytesField[4] = {};
	_host->mmioRead(file, recordBytesField, 4);
	_host->mmioRead(file, stringBytesField, 4);

	uint32 recordBytes = READ_LE_UINT32(recordBytesField);
	uint32 stringBytes = READ_LE_UINT32(stringBytesField);

	if ((uint64)kYdkjFileHeaderSize + recordBytes > fileSize) {
		warning("YdkjPlugin::scriptInit(): the record table of %u bytes does not fit in the file", recordBytes);
		_host->mmioClose(file);
		return showDatabaseError();
	}

	_context->records = Common::Array<byte>(recordBytes);
	_host->mmioRead(file, _context->records.data(), (int32)recordBytes);
	_context->recordCount = recordBytes / kYdkjRecordSize;

	if ((uint64)kYdkjFileHeaderSize + recordBytes + stringBytes > fileSize) {
		warning("YdkjPlugin::scriptInit(): the string block of %u bytes does not fit in the file", stringBytes);
		_host->mmioClose(file);
		return showDatabaseError();
	}

	_context->strings = Common::Array<byte>(stringBytes);
	_host->mmioRead(file, _context->strings.data(), (int32)stringBytes);

	_context->lists = Common::Array<YdkjList>(1);
	_context->initialized = true;
	_host->mmioClose(file);

	return 1;
}

int32 YdkjPlugin::scriptTerm() {
	return termDatabase() ? 1 : 0;
}

int32 YdkjPlugin::scriptCreateList(int32 category) {
	if (!_context->initialized)
		return 0;

	uint32 slot = 0;

	while (_context->listCount > slot) {
		if (slot >= _context->lists.size()) {
			warning("YdkjPlugin::scriptCreateList(): the header of the list %u lies outside the list array", slot + 1);
			_context->lists.resize(slot + 1);
		}

		if (!_context->lists[slot].used)
			break;

		slot++;
	}

	if (_context->listCount == slot) {
		_context->lists.resize(_context->listCount + 1);
		_context->listCount++;
	}

	YdkjList &list = _context->lists[slot];

	list.category = (byte)category;
	list.entries.clear();
	list.used = true;

	return (int32)(slot + 1);
}

int32 YdkjPlugin::scriptDeleteList(int32 list) {
	if (!isValidList(list))
		return 0;

	_context->lists[list - 1].entries.clear();
	_context->lists[list - 1].used = false;

	return 1;
}

int32 YdkjPlugin::scriptEmptyList(int32 list) {
	if (!isValidList(list))
		return 0;

	_context->lists[list - 1].entries.clear();

	return 1;
}

int32 YdkjPlugin::scriptRandomizeList(int32 list) {
	if (!isValidList(list))
		return 0;

	YdkjList &shuffled = _context->lists[list - 1];

	for (uint32 i = shuffled.entries.size(); i != 0; i--) {
		uint32 pick = g_system->getMillis() % i;
		SWAP(shuffled.entries[i - 1], shuffled.entries[pick]);
	}

	return (int32)shuffled.entries.size();
}

int32 YdkjPlugin::scriptQuery(int32 list) {
	if (!isValidList(list))
		return 0;

	YdkjList &destination = _context->lists[list - 1];

	for (uint32 i = 0; i < _context->recordCount; i++) {
		uint32 record = i * kYdkjRecordSize;

		if (recordMatchesList(destination, record))
			addRecordToList(destination, record);
	}

	return (int32)destination.entries.size();
}

int32 YdkjPlugin::scriptGetListEntry(int32 list, int32 index, int32 stringId) {
	if (!isValidList(list))
		return -1;

	const YdkjList &source = _context->lists[list - 1];

	if (source.entries.empty() || source.entries.size() <= (uint32)index)
		return -1;

	uint32 record = source.entries[index];
	const byte *fields = _context->records.data() + record;

	setDatabaseString(stringId, READ_LE_UINT32(fields + kYdkjRecordEntryText));

	return fields[kYdkjRecordRightAnswer];
}

int32 YdkjPlugin::scriptGetReplyEntry(int32 list, int32 index) {
	if (!isValidList(list))
		return -1;

	const YdkjList &source = _context->lists[list - 1];

	if (source.entries.empty() || source.entries.size() <= (uint32)index)
		return -1;

	return _context->records[source.entries[index] + kYdkjRecordReplyCount];
}

int32 YdkjPlugin::scriptGetListAnswer(int32 list, int32 index, int32 number, int32 stringId) {
	uint32 answer = (uint32)number - 1;

	if (!isValidList(list))
		return -1;

	const YdkjList &source = _context->lists[list - 1];

	if (source.entries.empty() || source.entries.size() <= (uint32)index)
		return -1;

	uint32 record = source.entries[index];

	if (_context->records[record + kYdkjRecordAnswerCount] < answer)
		return -1;

	uint32 slot = record + kYdkjRecordAnswerTexts + 4 * answer;

	if ((uint64)slot + 4 > _context->records.size()) {
		warning("YdkjPlugin::scriptGetListAnswer(): the answer slot %u lies outside the record table", answer);
		return -1;
	}

	setDatabaseString(stringId, READ_LE_UINT32(_context->records.data() + slot));

	return 1;
}

int32 YdkjPlugin::scriptGetReplyAnswer(int32 list, int32 index, int32 number, int32 stringId) {
	uint32 reply = (uint32)number - 1;

	if (!isValidList(list))
		return -1;

	const YdkjList &source = _context->lists[list - 1];

	if (source.entries.empty() || source.entries.size() <= (uint32)index)
		return -1;

	uint32 record = source.entries[index];

	if (_context->records[record + kYdkjRecordReplyCount] < reply)
		return -1;

	uint32 slot = record + kYdkjRecordReplyTexts + 4 * reply;

	if ((uint64)slot + 4 > _context->records.size()) {
		warning("YdkjPlugin::scriptGetReplyAnswer(): the reply slot %u lies outside the record table", reply);
		return -1;
	}

	setDatabaseString(stringId, READ_LE_UINT32(_context->records.data() + slot));

	return 1;
}

} // End of namespace Topgun
