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
#include "common/util.h"

#include "topgun/games/reading/readdbms.h"

namespace Topgun {

enum {
	kFunctionReadDbMsInit,
	kFunctionReadDbMsTerm,
	kFunctionReadDbMsCreateList,
	kFunctionReadDbMsDeleteList,
	kFunctionReadDbMsEmptyList,
	kFunctionReadDbMsRandomizeList,
	kFunctionReadDbMsQuery,
	kFunctionReadDbMsGetListEntry,
	kFunctionReadDbMsGetListAnswer,
	kFunctionCount
};

enum {
	kReadDbMsMaxArguments = 4
};

static const ReadDbLayout kReadDbMsLayout = { "READDBMS.DB", 480, 0xFF00, 3, 6, 0, 0 };

ReadDbMsPlugin::ReadDbMsPlugin(PluginHost *host, const Common::String &fileName) : ReadDatabasePlugin(host, fileName, kReadDbMsLayout) {
}

int ReadDbMsPlugin::findFunction(const Common::String &name) const {
	if (name.equalsIgnoreCase("ReadDBMS_Init"))
		return kFunctionReadDbMsInit;
	if (name.equalsIgnoreCase("ReadDBMS_Term"))
		return kFunctionReadDbMsTerm;
	if (name.equalsIgnoreCase("ReadDBMS_CreateList"))
		return kFunctionReadDbMsCreateList;
	if (name.equalsIgnoreCase("ReadDBMS_DeleteList"))
		return kFunctionReadDbMsDeleteList;
	if (name.equalsIgnoreCase("ReadDBMS_EmptyList"))
		return kFunctionReadDbMsEmptyList;
	if (name.equalsIgnoreCase("ReadDBMS_RandomizeList"))
		return kFunctionReadDbMsRandomizeList;
	if (name.equalsIgnoreCase("ReadDBMS_Query"))
		return kFunctionReadDbMsQuery;
	if (name.equalsIgnoreCase("ReadDBMS_GetListEntry"))
		return kFunctionReadDbMsGetListEntry;
	if (name.equalsIgnoreCase("ReadDBMS_GetListAnswer"))
		return kFunctionReadDbMsGetListAnswer;

	return -1;
}

uint16 ReadDbMsPlugin::callFunction(int function, const uint16 *arguments, uint16 count) {
	if (function < 0 || function >= kFunctionCount) {
		warning("ReadDbMsPlugin::callFunction(): invalid function %d", function);
		return 0;
	}

	uint16 expected = 0;
	switch (function) {
	case kFunctionReadDbMsDeleteList:
	case kFunctionReadDbMsEmptyList:
	case kFunctionReadDbMsRandomizeList:
	case kFunctionReadDbMsQuery:
		expected = 1;
		break;
	case kFunctionReadDbMsCreateList:
		expected = 2;
		break;
	case kFunctionReadDbMsGetListEntry:
	case kFunctionReadDbMsGetListAnswer:
		expected = kReadDbMsMaxArguments;
		break;
	}

	if (count < expected)
		warning("ReadDbMsPlugin::callFunction(): function %d expects %d arguments, got %d", function, expected, count);

	uint16 values[kReadDbMsMaxArguments];
	for (int i = 0; i < kReadDbMsMaxArguments; i++)
		values[i] = (i < count) ? arguments[i] : 0;

	switch (function) {
	case kFunctionReadDbMsInit:
		return databaseInit();
	case kFunctionReadDbMsTerm:
		return databaseTerm();
	case kFunctionReadDbMsCreateList:
		return createList(values);
	case kFunctionReadDbMsDeleteList:
		return deleteList(values[0]);
	case kFunctionReadDbMsEmptyList:
		return emptyList(values[0]);
	case kFunctionReadDbMsRandomizeList:
		return randomizeList(values[0]);
	case kFunctionReadDbMsQuery:
		return query(values[0]);
	case kFunctionReadDbMsGetListEntry:
		return getListEntry(values[0], values[1], values[2], values[3]);
	case kFunctionReadDbMsGetListAnswer:
		return getListAnswer(values[0], values[1], values[2], values[3]);
	}

	return 0;
}

bool ReadDbMsPlugin::matchRecord(const ReadDbList &list, const byte *record, uint16 kind) const {
	uint16 mask = list.criteria[kReadDbMsCriteriaMask];

	if ((mask & record[kReadDbMsMask]) == 0 && mask != kReadDbMsAnyMask)
		return false;

	uint16 items = record[kReadDbMsItemCount];
	if (items > kReadDbMsMaxItems) {
		warning("ReadDbMsPlugin::matchRecord(): a record has %d items", items);
		items = kReadDbMsMaxItems;
	}

	for (uint16 i = 0; i < items; i++) {
		const byte *item = record + kReadDbMsItems + i * kReadDbMsItemSize;

		if (item[kReadDbMsItemType] == (byte)list.criteria[kReadDbMsCriteriaType])
			return true;
	}

	return false;
}

uint16 ReadDbMsPlugin::getListEntry(uint16 list, uint16 index, uint16 sentenceString, uint16 questionString) {
	if (!isValidList(list))
		return kReadDbInvalidEntry;

	const ReadDbList &source = _lists[list - 1];

	if (source.entries.size() <= index)
		return kReadDbInvalidEntry;

	const byte *record = getRecord(source.entries[index]);

	_host->setString(sentenceString, getTextPointer(READ_LE_UINT32(record + kReadDbMsSentence)));

	uint16 items = record[kReadDbMsItemCount];
	if (items > kReadDbMsMaxItems) {
		warning("ReadDbMsPlugin::getListEntry(): a record has %d items", items);
		items = kReadDbMsMaxItems;
	}

	for (uint16 i = 0; i < items; i++) {
		const byte *item = record + kReadDbMsItems + i * kReadDbMsItemSize;

		if (item[kReadDbMsItemType] == (byte)source.criteria[kReadDbMsCriteriaType]) {
			_host->setString(questionString, getTextPointer(READ_LE_UINT32(item + kReadDbMsItemQuestion)));
			break;
		}
	}

	return READ_LE_UINT16(record + kReadDbMsId);
}

uint16 ReadDbMsPlugin::getListAnswer(uint16 list, uint16 index, uint16 code, uint16 stringId) {
	if (!isValidList(list))
		return kReadDbInvalidEntry;

	const ReadDbList &source = _lists[list - 1];

	if (source.entries.size() <= index)
		return kReadDbInvalidEntry;

	int16 choice = -1;

	switch (code) {
	case kReadDbMsAnswerFirst:
		choice = 0;
		break;
	case kReadDbMsAnswerAnyOfSecondAndThird:
		choice = (int16)(1 + (g_system->getMillis() & 1));
		break;
	case kReadDbMsAnswerAnyOfSecondGroup:
		choice = (int16)(3 + g_system->getMillis() % 3);
		break;
	case kReadDbMsAnswerAnyOfThirdGroup:
		choice = (int16)(6 + g_system->getMillis() % 3);
		break;
	case kReadDbMsAnswerAnyOfFourthGroup:
		choice = (int16)(9 + g_system->getMillis() % 3);
		break;
	default:
		if (code >= kReadDbMsAnswerNumberFirst && code <= kReadDbMsAnswerNumberLast)
			choice = (int16)(code - kReadDbMsAnswerNumberFirst);
		break;
	}

	if (choice < 0) {
		warning("ReadDbMsPlugin::getListAnswer(): the answer %d does not exist", code);
		return kReadDbInvalidEntry;
	}

	const byte *record = getRecord(source.entries[index]);

	uint16 items = record[kReadDbMsItemCount];
	if (items > kReadDbMsMaxItems) {
		warning("ReadDbMsPlugin::getListAnswer(): a record has %d items", items);
		items = kReadDbMsMaxItems;
	}

	uint16 found = 0;

	for (; found < items; found++) {
		const byte *item = record + kReadDbMsItems + found * kReadDbMsItemSize;

		if (item[kReadDbMsItemType] == (byte)source.criteria[kReadDbMsCriteriaType]) {
			_host->setString(stringId, getTextPointer(READ_LE_UINT32(item + kReadDbMsItemAnswers + 4 * choice)));
			break;
		}
	}

	if (found >= kReadDbMsMaxItems) {
		warning("ReadDbMsPlugin::getListAnswer(): the record has no item of the list type");
		return kReadDbInvalidEntry;
	}

	return READ_LE_UINT16(record + kReadDbMsItems + found * kReadDbMsItemSize + kReadDbMsItemAnswerIds + 2 * choice);
}

} // End of namespace Topgun
