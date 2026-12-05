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

#ifndef TOPGUN_GAMES_READING_READDATABASE_H
#define TOPGUN_GAMES_READING_READDATABASE_H

#include "common/array.h"
#include "common/formats/winexe_ne.h"
#include "common/scummsys.h"
#include "common/str.h"

#include "topgun/plugin.h"

namespace Topgun {

enum {
	kReadDbRecordBlockCount = 5,
	kReadDbTextBlockCount = 5,
	kReadDbTextBlockSize = 0x10000,
	kReadDbHeaderSize = 8,
	kReadDbListCriteriaCount = 4,
	kReadDbInvalidEntry = 0xFFFF,
	kReadDbStringTitle = 0x1000,
	kReadDbStringLoadError = 0x1001,
	kReadDbTitleSize = 60,
	kReadDbMessageSize = 256
};

enum ReadDbPickMode {
	kReadDbPickRandom = 0,
	kReadDbPickNext = 1
};

enum ReadDbListOperation {
	kReadDbListAdd = 1,
	kReadDbListSubtract = 2,
	kReadDbListIntersect = 4
};

struct ReadDbLayout {
	const char *databaseName;
	uint16 recordSize;
	uint32 recordBlockSize;
	uint16 textBlockCount;
	uint16 textSizeOffset;
	uint16 wordOffset;
	uint16 wordIdOffset;
};

struct ReadDbList {
	bool used = false;
	uint16 criteria[kReadDbListCriteriaCount] = {};
	Common::Array<uint16> entries;
	uint16 cursor = 0;
};

class ReadDatabasePlugin : public Plugin {
public:
	ReadDatabasePlugin(PluginHost *host, const Common::String &fileName, const ReadDbLayout &layout);

	bool init() override;
	void free() override;

	static void showLoadError(Common::NEResources &resources, const char *databaseName);

protected:
	PluginHost *_host;
	Common::String _fileName;
	Common::NEResources _resources;
	const ReadDbLayout &_layout;

	bool _initialized = false;
	Common::Array<byte> _records;
	uint16 _recordCount = 0;
	Common::Array<byte> _textBlocks[kReadDbTextBlockCount];
	uint32 _textUsed[kReadDbTextBlockCount] = {};
	Common::Array<ReadDbList> _lists;

	// Plug-in state
	virtual void freeCurrentState();

	// Database
	virtual uint16 databaseInit();
	virtual uint16 databaseTerm();
	virtual uint16 unloadDatabase();
	const byte *getRecord(uint16 index) const;
	const char *getTextPointer(uint32 offset, uint32 *room = nullptr) const;

	// Lists
	virtual bool matchRecord(const ReadDbList &list, const byte *record, uint16 kind) const = 0;
	void addListEntry(ReadDbList &list, uint16 record);
	void removeListEntry(ReadDbList &list, uint16 index);
	bool isValidList(uint16 list) const;
	uint16 createList(const uint16 *criteria);
	uint16 deleteList(uint16 list);
	uint16 emptyList(uint16 list);
	uint16 randomizeList(uint16 list);
	uint16 query(uint16 list);
	uint16 removeWord(uint16 list, uint16 stringId);
	uint16 getWordEntry(uint16 list, uint16 mode, uint16 index, uint16 stringId);
	uint16 listOperation(uint16 firstList, uint16 secondList, uint16 operation);
};

} // End of namespace Topgun

#endif // TOPGUN_GAMES_READING_READDATABASE_H
