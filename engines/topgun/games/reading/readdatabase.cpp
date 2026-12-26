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
#include "common/file.h"
#include "common/path.h"
#include "common/system.h"
#include "common/textconsole.h"
#include "common/ustr.h"
#include "common/util.h"

#include "gui/message.h"

#include "topgun/games/reading/readdatabase.h"

namespace Topgun {

ReadDatabasePlugin::ReadDatabasePlugin(PluginHost *host, const Common::String &fileName, const ReadDbLayout &layout) : _host(host), _fileName(fileName), _layout(layout) {
}

bool ReadDatabasePlugin::init() {
	freeCurrentState();

	return _resources.loadFromEXE(Common::Path(_fileName));
}

void ReadDatabasePlugin::free() {
	freeCurrentState();
}

void ReadDatabasePlugin::freeCurrentState() {
	unloadDatabase();

	_lists.clear();
	_records.clear();
	_recordCount = 0;

	for (uint16 i = 0; i < kReadDbTextBlockCount; i++) {
		_textBlocks[i].clear();
		_textUsed[i] = 0;
	}
}

void ReadDatabasePlugin::showLoadError(Common::NEResources &resources, const char *databaseName) {
	Common::String title = resources.loadString(kReadDbStringTitle);
	if (title.size() >= kReadDbTitleSize)
		title = title.substr(0, kReadDbTitleSize - 1);

	Common::String format = resources.loadString(kReadDbStringLoadError);
	if (format.size() >= kReadDbMessageSize)
		format = format.substr(0, kReadDbMessageSize - 1);

	Common::String message = Common::String::format(format.c_str(), databaseName);
	Common::String text = title + "\n\n" + message;

	GUI::MessageDialog dialog(Common::U32String(text.c_str(), Common::kWindows1252));
	dialog.runModal();
}

uint16 ReadDatabasePlugin::databaseInit() {
	Common::File file;
	if (!file.open(Common::Path(_layout.databaseName))) {
		showLoadError(_resources, _layout.databaseName);
		return 0;
	}

	if (file.size() < kReadDbHeaderSize) {
		warning("ReadDatabasePlugin::databaseInit(): the file '%s' has no header", _layout.databaseName);
		return 0;
	}

	uint32 recordBytes = file.readUint32LE();
	uint32 textBytes = file.readUint32LE();

	uint32 recordRoom = kReadDbRecordBlockCount * _layout.recordBlockSize;
	if (recordBytes > recordRoom) {
		warning("ReadDatabasePlugin::databaseInit(): %u bytes of records do not fit", recordBytes);
		recordBytes = recordRoom;
	}

	_records.clear();
	_records.resize((recordBytes + _layout.recordBlockSize - 1) / _layout.recordBlockSize * _layout.recordBlockSize);

	if (recordBytes != 0)
		file.read(_records.data(), recordBytes);

	_recordCount = (uint16)(recordBytes / _layout.recordSize);

	_textBlocks[0].clear();
	_textBlocks[0].resize(kReadDbTextBlockSize + 1);

	if (_layout.textSizeOffset == 0) {
		if (textBytes > kReadDbTextBlockSize) {
			warning("ReadDatabasePlugin::databaseInit(): %u bytes of text do not fit", textBytes);
			textBytes = kReadDbTextBlockSize;
		}

		if (textBytes != 0)
			file.read(_textBlocks[0].data(), textBytes);
	} else if (textBytes != 0) {
		uint16 block = 0;
		uint16 record = 0;
		uint32 total = 0;

		do {
			if (record >= _recordCount) {
				warning("ReadDatabasePlugin::databaseInit(): the records do not cover the text");
				break;
			}

			uint32 size = READ_LE_UINT32(getRecord(record) + _layout.textSizeOffset);

			if (size + _textUsed[block] > kReadDbTextBlockSize) {
				block++;
				if (block >= _layout.textBlockCount) {
					warning("ReadDatabasePlugin::databaseInit(): there are too many text blocks");
					break;
				}

				_textBlocks[block].clear();
				_textBlocks[block].resize(kReadDbTextBlockSize + 1);
			}

			uint16 position = (uint16)_textUsed[block];
			if (size > (uint32)(kReadDbTextBlockSize - position)) {
				warning("ReadDatabasePlugin::databaseInit(): the text of record %d does not fit", record);
				break;
			}

			if (size != 0)
				file.read(_textBlocks[block].data() + position, size);

			_textUsed[block] += size;
			record++;
			total += size;
		} while (total < textBytes);
	}

	if (!_lists.empty()) {
		warning("ReadDatabasePlugin::databaseInit(): %u lists are left from the previous database", _lists.size());
		_lists.clear();
	}

	_initialized = true;
	return 1;
}

uint16 ReadDatabasePlugin::databaseTerm() {
	return unloadDatabase();
}

uint16 ReadDatabasePlugin::unloadDatabase() {
	if (!_initialized)
		return 0;

	for (uint16 i = 0; i < _lists.size(); i++)
		deleteList((uint16)(i + 1));

	_records.clear();

	for (uint16 i = 0; i < kReadDbTextBlockCount; i++)
		_textBlocks[i].clear();

	_initialized = false;
	return 1;
}

const byte *ReadDatabasePlugin::getRecord(uint16 index) const {
	return _records.data() + (uint32)index * _layout.recordSize;
}

const char *ReadDatabasePlugin::getTextPointer(uint32 offset, uint32 *room) const {
	uint32 total = 0;

	for (uint16 i = 0; i < _layout.textBlockCount; i++) {
		if (total + _textUsed[i] >= offset) {
			if (_textBlocks[i].empty())
				break;

			uint16 position = (uint16)(offset - total);
			if (room)
				*room = _textBlocks[i].size() - position;

			return (const char *)_textBlocks[i].data() + position;
		}

		total += _textUsed[i];
	}

	warning("ReadDatabasePlugin::getTextPointer(): there is no text at offset %u", offset);

	if (room)
		*room = 1;

	return "";
}

void ReadDatabasePlugin::addListEntry(ReadDbList &list, uint16 record) {
	for (uint16 i = 0; i < list.entries.size(); i++) {
		if (list.entries[i] == record)
			return;
	}

	list.entries.push_back(record);
}

void ReadDatabasePlugin::removeListEntry(ReadDbList &list, uint16 index) {
	list.entries.remove_at(index);
}

bool ReadDatabasePlugin::isValidList(uint16 list) const {
	return _initialized && (int16)list > 0 && list <= _lists.size() && _lists[list - 1].used;
}

uint16 ReadDatabasePlugin::createList(const uint16 *criteria) {
	if (!_initialized)
		return 0;

	uint16 slot = 0;
	while (slot < _lists.size() && _lists[slot].used)
		slot++;

	if (slot == _lists.size())
		_lists.push_back(ReadDbList());

	ReadDbList &list = _lists[slot];

	for (uint16 i = 0; i < kReadDbListCriteriaCount; i++)
		list.criteria[i] = criteria[i];

	list.entries.clear();
	list.cursor = 0;
	list.used = true;

	return (uint16)(slot + 1);
}

uint16 ReadDatabasePlugin::deleteList(uint16 list) {
	if (!isValidList(list))
		return 0;

	_lists[list - 1].entries.clear();
	_lists[list - 1].used = false;

	return 1;
}

uint16 ReadDatabasePlugin::emptyList(uint16 list) {
	if (!isValidList(list))
		return 0;

	_lists[list - 1].entries.clear();

	return 1;
}

uint16 ReadDatabasePlugin::randomizeList(uint16 list) {
	if (!isValidList(list))
		return 0;

	Common::Array<uint16> &entries = _lists[list - 1].entries;

	for (uint16 i = (uint16)entries.size(); i != 0; i--) {
		uint16 pick = (uint16)(g_system->getMillis() % i);
		SWAP(entries[i - 1], entries[pick]);
	}

	return (uint16)entries.size();
}

uint16 ReadDatabasePlugin::query(uint16 list) {
	if (!isValidList(list))
		return 0;

	ReadDbList &destination = _lists[list - 1];

	for (uint16 i = 0; i < _recordCount; i++) {
		if (matchRecord(destination, getRecord(i), 0))
			addListEntry(destination, i);
	}

	destination.cursor = 0;

	return (uint16)destination.entries.size();
}

uint16 ReadDatabasePlugin::removeWord(uint16 list, uint16 stringId) {
	if (!isValidList(list))
		return 0;

	const char *word = _host->getString(stringId);
	if (!word) {
		warning("ReadDatabasePlugin::removeWord(): string %d does not exist", stringId);
		return 0;
	}

	ReadDbList &source = _lists[list - 1];

	for (uint16 i = 0; i < source.entries.size(); i++) {
		uint16 offset = READ_LE_UINT16(getRecord(source.entries[i]) + _layout.wordOffset);

		if (_host->compareStringsIgnoreCase(word, (const char *)_textBlocks[0].data() + offset) == 0) {
			removeListEntry(source, i);
			break;
		}
	}

	source.cursor = 0;

	return (uint16)source.entries.size();
}

uint16 ReadDatabasePlugin::getWordEntry(uint16 list, uint16 mode, uint16 index, uint16 stringId) {
	if (!isValidList(list))
		return kReadDbInvalidEntry;

	ReadDbList &source = _lists[list - 1];
	uint16 count = (uint16)source.entries.size();

	if (count == 0)
		return kReadDbInvalidEntry;

	if (mode == kReadDbPickRandom) {
		index = (uint16)(g_system->getMillis() % count);
	} else if (mode == kReadDbPickNext) {
		index = (uint16)(source.cursor % count);
		source.cursor = (uint16)((uint16)(source.cursor + 1) % count);
	}

	if (count <= index)
		return kReadDbInvalidEntry;

	const byte *record = getRecord(source.entries[index]);

	_host->setString(stringId, (const char *)_textBlocks[0].data() + READ_LE_UINT16(record + _layout.wordOffset));

	return READ_LE_UINT16(record + _layout.wordIdOffset);
}

uint16 ReadDatabasePlugin::listOperation(uint16 firstList, uint16 secondList, uint16 operation) {
	if (!isValidList(firstList) || !isValidList(secondList))
		return 0;

	ReadDbList &first = _lists[firstList - 1];
	ReadDbList &second = _lists[secondList - 1];

	switch (operation) {
	case kReadDbListAdd:
		for (uint16 i = 0; i < second.entries.size(); i++)
			addListEntry(first, second.entries[i]);
		break;
	case kReadDbListSubtract:
		for (uint16 i = 0; i < second.entries.size(); i++) {
			uint16 record = second.entries[i];

			for (uint16 j = 0; j < first.entries.size(); j++) {
				if (first.entries[j] == record) {
					removeListEntry(first, j);
					break;
				}
			}
		}
		break;
	case kReadDbListIntersect:
		for (uint16 i = 0; i < first.entries.size(); i++) {
			bool found = false;

			for (uint16 j = 0; j < second.entries.size(); j++) {
				if (second.entries[j] == first.entries[i]) {
					found = true;
					break;
				}
			}

			if (!found) {
				removeListEntry(first, i);
				i--;
			}
		}
		break;
	}

	first.cursor = 0;

	return (uint16)first.entries.size();
}

} // End of namespace Topgun
