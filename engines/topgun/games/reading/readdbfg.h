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

#ifndef TOPGUN_GAMES_READING_READDBFG_H
#define TOPGUN_GAMES_READING_READDBFG_H

#include "topgun/games/reading/readdatabase.h"

namespace Topgun {

enum {
	kReadDbFgWordMaskA = 0x0A,
	kReadDbFgWordMaskB = 0x0B,
	kReadDbFgWordColumns = 0x0C,
	kReadDbFgWordColumnCount = 92,
	kReadDbFgBothMasksKind = 1,
	kReadDbFgGroupCount = 5,
	kReadDbFgSetCount = 5
};

enum ReadDbFgCriteria {
	kReadDbFgCriteriaMaskA = 0,
	kReadDbFgCriteriaMaskB = 1,
	kReadDbFgCriteriaColumn = 2
};

struct ReadDbFgEntry {
	const char *text;
	uint16 column;
};

struct ReadDbFgEntrySet {
	const ReadDbFgEntry *entries;
	uint16 count;
};

class ReadDbFgPlugin : public ReadDatabasePlugin {
public:
	ReadDbFgPlugin(PluginHost *host, const Common::String &fileName);

	int findFunction(const Common::String &name) const override;
	uint16 callFunction(int function, const uint16 *arguments, uint16 count) override;

protected:
	bool matchRecord(const ReadDbList &list, const byte *record, uint16 kind) const override;

private:
	uint16 queryKind(uint16 list, uint16 kind);
	uint16 getEntry(uint16 set, uint16 group, uint16 stringId);
};

} // End of namespace Topgun

#endif // TOPGUN_GAMES_READING_READDBFG_H
