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

#include "common/system.h"
#include "common/textconsole.h"
#include "common/util.h"

#include "topgun/games/reading/readdbfg.h"

namespace Topgun {

enum {
	kFunctionReadDbFgInit,
	kFunctionReadDbFgTerm,
	kFunctionReadDbFgCreateList,
	kFunctionReadDbFgDeleteList,
	kFunctionReadDbFgEmptyList,
	kFunctionReadDbFgRandomizeList,
	kFunctionReadDbFgQuery,
	kFunctionReadDbFgGetEntry,
	kFunctionReadDbFgRemoveWord,
	kFunctionReadDbFgGetListEntry,
	kFunctionReadDbFgListOperation,
	kFunctionCount
};

enum {
	kReadDbFgMaxArguments = 4
};

static const ReadDbLayout kReadDbFgLayout = { "READDBFG.DB", 104, 0xFFF0, 1, 0, 4, 8 };

static const ReadDbFgEntry kReadDbFgGroup1Set1[] = {
	{ "ab", 0 }, { "ad", 1 }, { "ag", 2 }, { "am", 3 }, { "an", 4 },
	{ "ap", 5 }, { "ar", 6 }, { "at", 7 }, { "aw", 8 }, { "ay", 9 }
};

static const ReadDbFgEntry kReadDbFgGroup1Set2[] = {
	{ "ed", 10 }, { "en", 11 }, { "et", 12 }, { "ew", 13 }
};

static const ReadDbFgEntry kReadDbFgGroup1Set3[] = {
	{ "id", 14 }, { "in", 15 }, { "ip", 16 }, { "it", 17 }
};

static const ReadDbFgEntry kReadDbFgGroup1Set4[] = {
	{ "ob", 18 }, { "og", 19 }, { "op", 20 }, { "ot", 21 }, { "ow", 22 }
};

static const ReadDbFgEntry kReadDbFgGroup1Other[] = {
	{ "ub", 23 }, { "ug", 24 }, { "um", 25 }, { "un", 26 }, { "ut", 27 }
};

static const ReadDbFgEntry kReadDbFgGroup2Set1[] = {
	{ "ace", 28 }, { "ade", 33 }, { "age", 39 }, { "aid", 37 }, { "ail", 49 },
	{ "ain", 42 }, { "ake", 29 }, { "ale", 31 }, { "ate", 37 }
};

static const ReadDbFgEntry kReadDbFgGroup2Set2[] = {
	{ "ack", 32 }, { "all", 30 }, { "and", 34 }, { "ang", 38 }, { "are", 43 }, { "ash", 35 }
};

static const ReadDbFgEntry kReadDbFgGroup2Set3[] = {
	{ "eal", 50 }, { "ent", 45 }
};

static const ReadDbFgEntry kReadDbFgGroup2Set4[] = {
	{ "ick", 51 }, { "ight", 44 }, { "ing", 40 }
};

static const ReadDbFgEntry kReadDbFgGroup2Other[] = {
	{ "oat", 46 }, { "ock", 47 }, { "old", 48 }, { "ook", 41 }
};

static const ReadDbFgEntry kReadDbFgGroup4Set1[] = {
	{ "ab", 0 }, { "ace", 28 }, { "ack", 32 }, { "ade", 33 }, { "ag", 2 }, { "ain", 42 },
	{ "ake", 29 }, { "am", 3 }, { "an", 4 }, { "and", 34 }, { "ap", 5 }, { "are", 43 },
	{ "ash", 35 }, { "ate", 36 }, { "at", 7 }, { "aw", 8 }, { "ay", 9 }
};

static const ReadDbFgEntry kReadDbFgGroup4Set2[] = {
	{ "ed", 10 }, { "ess", 52 }, { "ew", 13 }
};

static const ReadDbFgEntry kReadDbFgGroup4Set3[] = {
	{ "ick", 51 }, { "im", 53 }, { "in", 15 }, { "ing", 40 }, { "ip", 16 }, { "it", 17 }
};

static const ReadDbFgEntry kReadDbFgGroup4Set4[] = {
	{ "ock", 47 }, { "ook", 41 }, { "op", 20 }, { "ot", 21 }, { "ow", 22 }, { "own", 54 }
};

static const ReadDbFgEntry kReadDbFgGroup4Other[] = {
	{ "ub", 23 }, { "ug", 24 }, { "um", 25 }
};

static const ReadDbFgEntry kReadDbFgGroup8Set1[] = {
	{ "bl", 55 }, { "gl", 56 }, { "cl", 57 }, { "pl", 58 }, { "fl", 59 }, { "sl", 60 }
};

static const ReadDbFgEntry kReadDbFgGroup8Set2[] = {
	{ "sk", 61 }, { "sp", 62 }, { "st", 63 }, { "sn", 64 }, { "sm", 65 }, { "sw", 66 }
};

static const ReadDbFgEntry kReadDbFgGroup8Set3[] = {
	{ "br", 67 }, { "fr", 68 }, { "pr", 69 }, { "gr", 70 }, { "dr", 71 }, { "cr", 72 }, { "tr", 73 }
};

static const ReadDbFgEntry kReadDbFgGroup8Set4[] = {
	{ "ch", 74 }, { "wh", 75 }, { "sh", 76 }, { "th", 77 }
};

static const ReadDbFgEntry kReadDbFgGroup8Other[] = {
	{ "str", 78 }, { "spl", 79 }, { "spr", 80 }, { "scr", 81 }, { "shr", 82 }
};

static const ReadDbFgEntry kReadDbFgOtherSet1[] = {
	{ "tle", 83 }, { "dle", 84 }
};

static const ReadDbFgEntry kReadDbFgOtherSet2[] = {
	{ "ble", 85 }
};

static const ReadDbFgEntry kReadDbFgOtherSet3[] = {
	{ "gle", 87 }, { "fle", 86 }
};

static const ReadDbFgEntry kReadDbFgOtherSet4[] = {
	{ "zle", 88 }, { "kle", 89 }
};

static const ReadDbFgEntry kReadDbFgOtherOther[] = {
	{ "tion", 90 }, { "sion", 91 }
};

static const ReadDbFgEntrySet kReadDbFgEntrySets[kReadDbFgGroupCount][kReadDbFgSetCount] = {
	{
		{ kReadDbFgGroup1Set1, ARRAYSIZE(kReadDbFgGroup1Set1) },
		{ kReadDbFgGroup1Set2, ARRAYSIZE(kReadDbFgGroup1Set2) },
		{ kReadDbFgGroup1Set3, ARRAYSIZE(kReadDbFgGroup1Set3) },
		{ kReadDbFgGroup1Set4, ARRAYSIZE(kReadDbFgGroup1Set4) },
		{ kReadDbFgGroup1Other, ARRAYSIZE(kReadDbFgGroup1Other) }
	},
	{
		{ kReadDbFgGroup2Set1, ARRAYSIZE(kReadDbFgGroup2Set1) },
		{ kReadDbFgGroup2Set2, ARRAYSIZE(kReadDbFgGroup2Set2) },
		{ kReadDbFgGroup2Set3, ARRAYSIZE(kReadDbFgGroup2Set3) },
		{ kReadDbFgGroup2Set4, ARRAYSIZE(kReadDbFgGroup2Set4) },
		{ kReadDbFgGroup2Other, ARRAYSIZE(kReadDbFgGroup2Other) }
	},
	{
		{ kReadDbFgGroup4Set1, ARRAYSIZE(kReadDbFgGroup4Set1) },
		{ kReadDbFgGroup4Set2, ARRAYSIZE(kReadDbFgGroup4Set2) },
		{ kReadDbFgGroup4Set3, ARRAYSIZE(kReadDbFgGroup4Set3) },
		{ kReadDbFgGroup4Set4, ARRAYSIZE(kReadDbFgGroup4Set4) },
		{ kReadDbFgGroup4Other, ARRAYSIZE(kReadDbFgGroup4Other) }
	},
	{
		{ kReadDbFgGroup8Set1, ARRAYSIZE(kReadDbFgGroup8Set1) },
		{ kReadDbFgGroup8Set2, ARRAYSIZE(kReadDbFgGroup8Set2) },
		{ kReadDbFgGroup8Set3, ARRAYSIZE(kReadDbFgGroup8Set3) },
		{ kReadDbFgGroup8Set4, ARRAYSIZE(kReadDbFgGroup8Set4) },
		{ kReadDbFgGroup8Other, ARRAYSIZE(kReadDbFgGroup8Other) }
	},
	{
		{ kReadDbFgOtherSet1, ARRAYSIZE(kReadDbFgOtherSet1) },
		{ kReadDbFgOtherSet2, ARRAYSIZE(kReadDbFgOtherSet2) },
		{ kReadDbFgOtherSet3, ARRAYSIZE(kReadDbFgOtherSet3) },
		{ kReadDbFgOtherSet4, ARRAYSIZE(kReadDbFgOtherSet4) },
		{ kReadDbFgOtherOther, ARRAYSIZE(kReadDbFgOtherOther) }
	}
};

ReadDbFgPlugin::ReadDbFgPlugin(PluginHost *host, const Common::String &fileName) : ReadDatabasePlugin(host, fileName, kReadDbFgLayout) {
}

int ReadDbFgPlugin::findFunction(const Common::String &name) const {
	if (name.equalsIgnoreCase("ReadDBFG_Init"))
		return kFunctionReadDbFgInit;
	if (name.equalsIgnoreCase("ReadDBFG_Term"))
		return kFunctionReadDbFgTerm;
	if (name.equalsIgnoreCase("ReadDBFG_CreateList"))
		return kFunctionReadDbFgCreateList;
	if (name.equalsIgnoreCase("ReadDBFG_DeleteList"))
		return kFunctionReadDbFgDeleteList;
	if (name.equalsIgnoreCase("ReadDBFG_EmptyList"))
		return kFunctionReadDbFgEmptyList;
	if (name.equalsIgnoreCase("ReadDBFG_RandomizeList"))
		return kFunctionReadDbFgRandomizeList;
	if (name.equalsIgnoreCase("ReadDBFG_Query"))
		return kFunctionReadDbFgQuery;
	if (name.equalsIgnoreCase("ReadDBFG_GetEntry"))
		return kFunctionReadDbFgGetEntry;
	if (name.equalsIgnoreCase("ReadDBFG_RemoveWord"))
		return kFunctionReadDbFgRemoveWord;
	if (name.equalsIgnoreCase("ReadDBFG_GetListEntry"))
		return kFunctionReadDbFgGetListEntry;
	if (name.equalsIgnoreCase("ReadDBFG_ListOperation"))
		return kFunctionReadDbFgListOperation;

	return -1;
}

uint16 ReadDbFgPlugin::callFunction(int function, const uint16 *arguments, uint16 count) {
	if (function < 0 || function >= kFunctionCount) {
		warning("ReadDbFgPlugin::callFunction(): invalid function %d", function);
		return 0;
	}

	uint16 expected = 0;
	switch (function) {
	case kFunctionReadDbFgDeleteList:
	case kFunctionReadDbFgEmptyList:
	case kFunctionReadDbFgRandomizeList:
		expected = 1;
		break;
	case kFunctionReadDbFgQuery:
	case kFunctionReadDbFgRemoveWord:
		expected = 2;
		break;
	case kFunctionReadDbFgCreateList:
	case kFunctionReadDbFgGetEntry:
	case kFunctionReadDbFgListOperation:
		expected = 3;
		break;
	case kFunctionReadDbFgGetListEntry:
		expected = kReadDbFgMaxArguments;
		break;
	}

	if (count < expected)
		warning("ReadDbFgPlugin::callFunction(): function %d expects %d arguments, got %d", function, expected, count);

	uint16 values[kReadDbFgMaxArguments];
	for (int i = 0; i < kReadDbFgMaxArguments; i++)
		values[i] = (i < count) ? arguments[i] : 0;

	switch (function) {
	case kFunctionReadDbFgInit:
		return databaseInit();
	case kFunctionReadDbFgTerm:
		return databaseTerm();
	case kFunctionReadDbFgCreateList:
		return createList(values);
	case kFunctionReadDbFgDeleteList:
		return deleteList(values[0]);
	case kFunctionReadDbFgEmptyList:
		return emptyList(values[0]);
	case kFunctionReadDbFgRandomizeList:
		return randomizeList(values[0]);
	case kFunctionReadDbFgQuery:
		return queryKind(values[0], values[1]);
	case kFunctionReadDbFgGetEntry:
		return getEntry(values[0], values[1], values[2]);
	case kFunctionReadDbFgRemoveWord:
		return removeWord(values[0], values[1]);
	case kFunctionReadDbFgGetListEntry:
		return getWordEntry(values[0], values[1], values[2], values[3]);
	case kFunctionReadDbFgListOperation:
		return listOperation(values[0], values[1], values[2]);
	}

	return 0;
}

bool ReadDbFgPlugin::matchRecord(const ReadDbList &list, const byte *record, uint16 kind) const {
	if (kind == kReadDbFgBothMasksKind)
		return (list.criteria[kReadDbFgCriteriaMaskA] & record[kReadDbFgWordMaskA]) != 0 &&
				(list.criteria[kReadDbFgCriteriaMaskB] & record[kReadDbFgWordMaskB]) != 0;

	return (list.criteria[kReadDbFgCriteriaMaskB] & record[kReadDbFgWordMaskB]) != 0;
}

uint16 ReadDbFgPlugin::queryKind(uint16 list, uint16 kind) {
	if (!isValidList(list))
		return 0;

	ReadDbList &destination = _lists[list - 1];
	uint16 column = destination.criteria[kReadDbFgCriteriaColumn];

	if (column >= kReadDbFgWordColumnCount)
		warning("ReadDbFgPlugin::queryKind(): column %d does not exist", column);

	for (uint16 i = 0; i < _recordCount; i++) {
		const byte *record = getRecord(i);

		if (matchRecord(destination, record, kind) && column < kReadDbFgWordColumnCount && record[kReadDbFgWordColumns + column] == kind)
			addListEntry(destination, i);
	}

	destination.cursor = 0;

	return (uint16)destination.entries.size();
}

uint16 ReadDbFgPlugin::getEntry(uint16 set, uint16 group, uint16 stringId) {
	if (!_initialized)
		return 0;

	uint16 groupIndex = kReadDbFgGroupCount - 1;

	switch (group) {
	case 1:
		groupIndex = 0;
		break;
	case 2:
		groupIndex = 1;
		break;
	case 4:
		groupIndex = 2;
		break;
	case 8:
		groupIndex = 3;
		break;
	}

	uint16 setIndex = kReadDbFgSetCount - 1;

	if (set >= 1 && set < kReadDbFgSetCount)
		setIndex = (uint16)(set - 1);

	const ReadDbFgEntrySet &entrySet = kReadDbFgEntrySets[groupIndex][setIndex];
	const ReadDbFgEntry &entry = entrySet.entries[g_system->getMillis() % entrySet.count];

	_host->setString(stringId, entry.text);

	return entry.column;
}

} // End of namespace Topgun
