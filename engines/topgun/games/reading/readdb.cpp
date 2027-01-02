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
#include "common/textconsole.h"
#include "common/util.h"

#include "topgun/games/reading/readdb.h"

namespace Topgun {

enum {
	kFunctionReadDbInit,
	kFunctionReadDbTerm,
	kFunctionReadDbCreateList,
	kFunctionReadDbDeleteList,
	kFunctionReadDbEmptyList,
	kFunctionReadDbRandomizeList,
	kFunctionReadDbQueryNamedColumn,
	kFunctionReadDbQueryWordsStarting,
	kFunctionReadDbQueryWordsEnding,
	kFunctionReadDbRemoveWord,
	kFunctionReadDbGetListEntry,
	kFunctionReadDbListOperation,
	kFunctionCount
};

enum {
	kReadDbMaxArguments = 4
};

static const ReadDbLayout kReadDbLayout = { "READDB.DB", 46, 0xFFE0, 1, 0, 0, 4 };

ReadDbPlugin::ReadDbPlugin(PluginHost *host, const Common::String &fileName) : ReadDatabasePlugin(host, fileName, kReadDbLayout) {
}

int ReadDbPlugin::findFunction(const Common::String &name) const {
	if (name.equalsIgnoreCase("ReadDB_Init"))
		return kFunctionReadDbInit;
	if (name.equalsIgnoreCase("ReadDB_Term"))
		return kFunctionReadDbTerm;
	if (name.equalsIgnoreCase("ReadDB_CreateList"))
		return kFunctionReadDbCreateList;
	if (name.equalsIgnoreCase("ReadDB_DeleteList"))
		return kFunctionReadDbDeleteList;
	if (name.equalsIgnoreCase("ReadDB_EmptyList"))
		return kFunctionReadDbEmptyList;
	if (name.equalsIgnoreCase("ReadDB_RandomizeList"))
		return kFunctionReadDbRandomizeList;
	if (name.equalsIgnoreCase("ReadDB_QueryNamedColumn"))
		return kFunctionReadDbQueryNamedColumn;
	if (name.equalsIgnoreCase("ReadDB_QueryWordsStarting"))
		return kFunctionReadDbQueryWordsStarting;
	if (name.equalsIgnoreCase("ReadDB_QueryWordsEnding"))
		return kFunctionReadDbQueryWordsEnding;
	if (name.equalsIgnoreCase("ReadDB_RemoveWord"))
		return kFunctionReadDbRemoveWord;
	if (name.equalsIgnoreCase("ReadDB_GetListEntry"))
		return kFunctionReadDbGetListEntry;
	if (name.equalsIgnoreCase("ReadDB_ListOperation"))
		return kFunctionReadDbListOperation;

	return -1;
}

uint16 ReadDbPlugin::callFunction(int function, const uint16 *arguments, uint16 count) {
	if (function < 0 || function >= kFunctionCount) {
		warning("ReadDbPlugin::callFunction(): invalid function %d", function);
		return 0;
	}

	uint16 expected = 0;
	switch (function) {
	case kFunctionReadDbDeleteList:
	case kFunctionReadDbEmptyList:
	case kFunctionReadDbRandomizeList:
		expected = 1;
		break;
	case kFunctionReadDbRemoveWord:
		expected = 2;
		break;
	case kFunctionReadDbQueryNamedColumn:
	case kFunctionReadDbListOperation:
		expected = 3;
		break;
	case kFunctionReadDbCreateList:
	case kFunctionReadDbQueryWordsStarting:
	case kFunctionReadDbQueryWordsEnding:
	case kFunctionReadDbGetListEntry:
		expected = kReadDbMaxArguments;
		break;
	}

	if (count < expected)
		warning("ReadDbPlugin::callFunction(): function %d expects %d arguments, got %d", function, expected, count);

	uint16 values[kReadDbMaxArguments];
	for (int i = 0; i < kReadDbMaxArguments; i++)
		values[i] = (i < count) ? arguments[i] : 0;

	switch (function) {
	case kFunctionReadDbInit:
		return databaseInit();
	case kFunctionReadDbTerm:
		return databaseTerm();
	case kFunctionReadDbCreateList:
		return createList(values);
	case kFunctionReadDbDeleteList:
		return deleteList(values[0]);
	case kFunctionReadDbEmptyList:
		return emptyList(values[0]);
	case kFunctionReadDbRandomizeList:
		return randomizeList(values[0]);
	case kFunctionReadDbQueryNamedColumn:
		return queryNamedColumn(values[0], values[1], values[2]);
	case kFunctionReadDbQueryWordsStarting:
		return queryWordsStarting(values[0], values[1], values[2], values[3]);
	case kFunctionReadDbQueryWordsEnding:
		return queryWordsEnding(values[0], values[1], values[2], values[3]);
	case kFunctionReadDbRemoveWord:
		return removeWord(values[0], values[1]);
	case kFunctionReadDbGetListEntry:
		return getWordEntry(values[0], values[1], values[2], values[3]);
	case kFunctionReadDbListOperation:
		return listOperation(values[0], values[1], values[2]);
	}

	return 0;
}

bool ReadDbPlugin::matchRecord(const ReadDbList &list, const byte *record, uint16 kind) const {
	return (list.criteria[kReadDbCriteriaMaskA] & record[kReadDbWordMaskA]) != 0 &&
			(list.criteria[kReadDbCriteriaMaskB] & record[kReadDbWordMaskB]) != 0 &&
			record[kReadDbWordLength] >= list.criteria[kReadDbCriteriaMinLength] &&
			record[kReadDbWordLength] <= list.criteria[kReadDbCriteriaMaxLength];
}

uint16 ReadDbPlugin::queryNamedColumn(uint16 list, uint16 nameString, uint16 mask) {
	if (!isValidList(list))
		return 0;

	const char *name = _host->getString(nameString);
	if (!name) {
		warning("ReadDbPlugin::queryNamedColumn(): string %d does not exist", nameString);
		return 0;
	}

	uint16 column = 0;

	for (uint16 i = 0; i < strlen(name); i++) {
		char character = name[i];

		if ((character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z'))
			column = (uint16)(column * kReadDbColumnLetters + toupper(character) - kReadDbColumnLetterBase);
	}

	column = (uint16)(column - kReadDbFirstColumnNumber);
	if (column >= kReadDbWordColumnCount)
		return 0;

	ReadDbList &destination = _lists[list - 1];

	for (uint16 i = 0; i < _recordCount; i++) {
		const byte *record = getRecord(i);

		if (matchRecord(destination, record, 0) && (record[kReadDbWordColumns + column] & mask) != 0)
			addListEntry(destination, i);
	}

	destination.cursor = 0;

	return (uint16)destination.entries.size();
}

uint16 ReadDbPlugin::queryWordsStarting(uint16 list, uint16 prefixString, uint16 exclude, uint16 nextString) {
	if (!isValidList(list))
		return 0;

	ReadDbList &destination = _lists[list - 1];

	const char *prefix = _host->getString(prefixString);
	const char *next = "";

	if (nextString != 0)
		next = _host->getString(nextString);

	if (!prefix || !next) {
		warning("ReadDbPlugin::queryWordsStarting(): string %d or %d does not exist", prefixString, nextString);
		return 0;
	}

	uint16 prefixLength = (uint16)strlen(prefix);
	uint16 nextLength = (uint16)strlen(next);

	for (uint16 i = 0; i < _recordCount; i++) {
		const byte *record = getRecord(i);

		if (!matchRecord(destination, record, 0))
			continue;

		uint16 offset = READ_LE_UINT16(record + _layout.wordOffset);
		const char *text = (const char *)_textBlocks[0].data();

		if (scumm_strnicmp(prefix, text + offset, prefixLength) != 0)
			continue;

		if (nextLength != 0) {
			bool keep = (exclude == 0);

			if (record[kReadDbWordLength] > prefixLength) {
				for (uint16 j = 0; j < nextLength; j++) {
					byte wordCharacter = text[(uint16)(offset + prefixLength)];
					byte nextCharacter = next[j];

					if (wordCharacter >= kReadDbAsciiLimit || nextCharacter >= kReadDbAsciiLimit)
						warning("ReadDbPlugin::queryWordsStarting(): the characters are not plain letters");

					if (tolower(wordCharacter) != tolower(nextCharacter)) {
						keep = (exclude != 0);
						break;
					}
				}
			}

			if (!keep)
				continue;
		}

		addListEntry(destination, i);
	}

	destination.cursor = 0;

	return (uint16)destination.entries.size();
}

uint16 ReadDbPlugin::queryWordsEnding(uint16 list, uint16 suffixString, uint16 exclude, uint16 previousString) {
	if (!isValidList(list))
		return 0;

	ReadDbList &destination = _lists[list - 1];

	const char *suffix = _host->getString(suffixString);
	const char *previous = "";

	if (previousString != 0)
		previous = _host->getString(previousString);

	if (!suffix || !previous) {
		warning("ReadDbPlugin::queryWordsEnding(): string %d or %d does not exist", suffixString, previousString);
		return 0;
	}

	uint16 suffixLength = (uint16)strlen(suffix);
	uint16 previousLength = (uint16)strlen(previous);

	for (uint16 i = 0; i < _recordCount; i++) {
		const byte *record = getRecord(i);

		if (!matchRecord(destination, record, 0))
			continue;

		uint16 length = record[kReadDbWordLength];
		if (length < suffixLength)
			continue;

		uint16 offset = READ_LE_UINT16(record + _layout.wordOffset);
		const char *text = (const char *)_textBlocks[0].data();

		if (scumm_strnicmp(suffix, text + (uint16)(offset + length - suffixLength), suffixLength) != 0)
			continue;

		if (previousLength != 0) {
			bool keep = (exclude == 0);

			if (length > suffixLength) {
				uint16 position = (uint16)(length - suffixLength - 1);

				for (uint16 j = 0; j < previousLength; j++) {
					byte wordCharacter = text[(uint16)(offset + position)];
					byte previousCharacter = previous[j];

					if (wordCharacter >= kReadDbAsciiLimit || previousCharacter >= kReadDbAsciiLimit)
						warning("ReadDbPlugin::queryWordsEnding(): the characters are not plain letters");

					if (tolower(wordCharacter) != tolower(previousCharacter)) {
						keep = (exclude != 0);
						break;
					}
				}
			}

			if (!keep)
				continue;
		}

		addListEntry(destination, i);
	}

	destination.cursor = 0;

	return (uint16)destination.entries.size();
}

} // End of namespace Topgun
