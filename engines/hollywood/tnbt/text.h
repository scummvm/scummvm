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

#ifndef HOLLYWOOD_TNBT_TEXT_H
#define HOLLYWOOD_TNBT_TEXT_H

#include "common/array.h"
#include "common/hashmap.h"
#include "common/ustr.h"

namespace Hollywood {
namespace NextBigThing {

// RESOURCE.003 stores the sorted text ids, followed by a fixed-size record for each text.
class TextStore {
public:
	// Who says a line. The others are in the texts too, but no code needs their names yet.
	enum Speaker { kNarrator = 2, kLizSpeaker, kDanSpeaker, kSpeakerCount = 40 };

	bool load();
	static uint32 textId(uint room, uint group, uint index) { return room * 100000 + group * 1000 + index * 10; }
	static bool isRobot(byte speaker);
	// The position of a text, or -1. The parts of a long line have the next ids and follow each other.
	int find(uint32 id) const;
	uint32 id(uint position) const { return position < _ids.size() ? _ids[position] : 0; }
	Common::U32String read(uint position) const;
	byte speaker(uint position) const { return _records[position * kRecordSize + kTextSize]; }
	Common::U32String get(uint room, uint group, uint index, uint variant = 0) const;
	// A scene can make a line that is not in the file.
	void write(uint32 id, const Common::U32String &text) { _written[id] = text; }

private:
	enum { kTextSize = 401, kRecordSize = 403 };

	Common::Array<uint32> _ids;
	Common::Array<byte> _records;
	Common::HashMap<uint32, Common::U32String> _written;
};

} // End of namespace NextBigThing
} // End of namespace Hollywood

#endif
