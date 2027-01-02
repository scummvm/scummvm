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

#ifndef TOPGUN_GAMES_READING_READDB_H
#define TOPGUN_GAMES_READING_READDB_H

#include "topgun/games/reading/readdatabase.h"

namespace Topgun {

enum {
	kReadDbWordLength = 6,
	kReadDbWordMaskA = 7,
	kReadDbWordMaskB = 8,
	kReadDbWordColumns = 9,
	kReadDbWordColumnCount = 36,
	kReadDbColumnLetters = 26,
	kReadDbColumnLetterBase = 'A' - 1,
	kReadDbFirstColumnNumber = 9,
	kReadDbAsciiLimit = 0x80
};

enum ReadDbCriteria {
	kReadDbCriteriaMaskA = 0,
	kReadDbCriteriaMaskB = 1,
	kReadDbCriteriaMinLength = 2,
	kReadDbCriteriaMaxLength = 3
};

class ReadDbPlugin : public ReadDatabasePlugin {
public:
	ReadDbPlugin(PluginHost *host, const Common::String &fileName);

	int findFunction(const Common::String &name) const override;
	uint16 callFunction(int function, const uint16 *arguments, uint16 count) override;

protected:
	bool matchRecord(const ReadDbList &list, const byte *record, uint16 kind) const override;

private:
	uint16 queryNamedColumn(uint16 list, uint16 nameString, uint16 mask);
	uint16 queryWordsStarting(uint16 list, uint16 prefixString, uint16 exclude, uint16 nextString);
	uint16 queryWordsEnding(uint16 list, uint16 suffixString, uint16 exclude, uint16 previousString);
};

} // End of namespace Topgun

#endif // TOPGUN_GAMES_READING_READDB_H
