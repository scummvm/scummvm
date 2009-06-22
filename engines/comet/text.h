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

#ifndef COMET_TEXT_H
#define COMET_TEXT_H

#include "common/file.h"

namespace Comet {

class TextStrings {
public:
    TextStrings(Common::File *fd, uint32 size);
    ~TextStrings();
	byte *getString(uint stringIndex);
	void loadString(uint stringIndex, byte *buffer);
protected:
	byte *_data;
	uint _stringCount;
	uint32 *_stringOffsets;
};

class TextReader {
public:
	TextReader();
	~TextReader();
	void open(const char *filename);
	void close();
	TextStrings *loadTextStrings(uint tableIndex);
	byte *getString(uint tableIndex, uint stringIndex);
	void loadString(uint tableIndex, uint stringIndex, byte *buffer);
protected:
	Common::File *_fd;
	uint _tableCount;
	uint32 *_tableOffsets;
	TextStrings *_cachedTextStrings;
	uint _cachedTextStringsTableIndex;
	TextStrings *getCachedTextStrings(uint tableIndex);
};

} // End of namespace Comet

#endif
