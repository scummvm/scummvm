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

#ifndef TOPGUN_GAMES_READING_READDBMS_H
#define TOPGUN_GAMES_READING_READDBMS_H

#include "topgun/games/reading/readdatabase.h"

namespace Topgun {

enum {
	kReadDbMsMask = 0x00,
	kReadDbMsItemCount = 0x01,
	kReadDbMsSentence = 0x02,
	kReadDbMsId = 0x0A,
	kReadDbMsItems = 0x0C,
	kReadDbMsItemSize = 0x4E,
	kReadDbMsItemType = 0x00,
	kReadDbMsItemQuestion = 0x02,
	kReadDbMsItemAnswers = 0x06,
	kReadDbMsItemAnswerIds = 0x36,
	kReadDbMsMaxItems = 6,
	kReadDbMsAnyMask = 0x3F
};

enum ReadDbMsCriteria {
	kReadDbMsCriteriaMask = 0,
	kReadDbMsCriteriaType = 1
};

enum ReadDbMsAnswerCode {
	kReadDbMsAnswerFirst = 1,
	kReadDbMsAnswerAnyOfSecondAndThird = 2,
	kReadDbMsAnswerAnyOfSecondGroup = 3,
	kReadDbMsAnswerAnyOfThirdGroup = 4,
	kReadDbMsAnswerAnyOfFourthGroup = 5,
	kReadDbMsAnswerNumberFirst = 101,
	kReadDbMsAnswerNumberLast = 112
};

class ReadDbMsPlugin : public ReadDatabasePlugin {
public:
	ReadDbMsPlugin(PluginHost *host, const Common::String &fileName);

	int findFunction(const Common::String &name) const override;
	uint16 callFunction(int function, const uint16 *arguments, uint16 count) override;

protected:
	bool matchRecord(const ReadDbList &list, const byte *record, uint16 kind) const override;

private:
	uint16 getListEntry(uint16 list, uint16 index, uint16 sentenceString, uint16 questionString);
	uint16 getListAnswer(uint16 list, uint16 index, uint16 code, uint16 stringId);
};

} // End of namespace Topgun

#endif // TOPGUN_GAMES_READING_READDBMS_H
