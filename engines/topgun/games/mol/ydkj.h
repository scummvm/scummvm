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

#ifndef TOPGUN_GAMES_MOL_YDKJ_H
#define TOPGUN_GAMES_MOL_YDKJ_H

#include "common/array.h"
#include "common/scummsys.h"
#include "common/str.h"

#include "topgun/plugin.h"

namespace Topgun {

enum {
	kYdkjFunctionInit = 0,
	kYdkjFunctionTerm = 1,
	kYdkjFunctionCreateList = 2,
	kYdkjFunctionDeleteList = 3,
	kYdkjFunctionEmptyList = 4,
	kYdkjFunctionRandomizeList = 5,
	kYdkjFunctionQuery = 6,
	kYdkjFunctionGetListEntry = 7,
	kYdkjFunctionGetListAnswer = 8,
	kYdkjFunctionGetReplyEntry = 9,
	kYdkjFunctionGetReplyAnswer = 10,
	kYdkjFunctionCount = 11,
	kYdkjMaxArguments = 4,
	kYdkjFileHeaderSize = 8,
	kYdkjRecordSize = 56,
	kYdkjRecordAnswerCount = 1,
	kYdkjRecordRightAnswer = 2,
	kYdkjRecordReplyCount = 3,
	kYdkjRecordEntryText = 4,
	kYdkjRecordAnswerTexts = 8,
	kYdkjRecordReplyTexts = 36
};

struct YdkjList {
	byte category = 0;
	bool used = false;
	Common::Array<uint32> entries;
};

struct YdkjContext {
	bool initialized = false;
	Common::Array<byte> records;
	Common::Array<byte> strings;
	uint32 recordCount = 0;
	Common::Array<YdkjList> lists;
	uint32 listCount = 0;
	Common::String databasePath;
};

class YdkjPlugin : public Plugin32 {
public:
	YdkjPlugin(PluginServices32 *host);
	~YdkjPlugin() override;

	bool init() override;
	void free() override;
	int findFunction(const Common::String &name) const override;
	int32 callFunction(int function, const int32 *arguments, uint32 count) override;

private:
	PluginServices32 *_host;
	YdkjContext *_context = nullptr;

	// Lifecycle
	void freeContext();
	bool termDatabase();
	int32 showDatabaseError();

	// Lists
	bool isValidList(int32 list) const;
	bool recordMatchesList(const YdkjList &list, uint32 record) const;
	void addRecordToList(YdkjList &list, uint32 record);
	void setDatabaseString(int32 stringId, uint32 offset);

	// Functions called by the scripts
	int32 scriptInit();
	int32 scriptTerm();
	int32 scriptCreateList(int32 category);
	int32 scriptDeleteList(int32 list);
	int32 scriptEmptyList(int32 list);
	int32 scriptRandomizeList(int32 list);
	int32 scriptQuery(int32 list);
	int32 scriptGetListEntry(int32 list, int32 index, int32 stringId);
	int32 scriptGetReplyEntry(int32 list, int32 index);
	int32 scriptGetListAnswer(int32 list, int32 index, int32 number, int32 stringId);
	int32 scriptGetReplyAnswer(int32 list, int32 index, int32 number, int32 stringId);
};

} // End of namespace Topgun

#endif // TOPGUN_GAMES_MOL_YDKJ_H
