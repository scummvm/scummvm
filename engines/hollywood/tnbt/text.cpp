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

#include "common/algorithm.h"
#include "common/file.h"
#include "hollywood/runaway/audio.h"
#include "hollywood/tnbt/text.h"

namespace Hollywood {
namespace NextBigThing {

bool TextStore::load() {
	Common::File file;
	if (!file.open("RESOURCE.003"))
		return false;
	const uint32 count = file.readUint32LE();
	if (count > 0xffff || file.size() != 4 + (int64)count * (4 + kRecordSize))
		return false;
	_ids.resize(count);
	for (uint32 &id : _ids)
		id = file.readUint32LE();
	_records.resize(count * kRecordSize);
	return file.read(_records.data(), _records.size()) == _records.size();
}

bool TextStore::isRobot(byte speaker) {
	return (speaker >= 7 && speaker <= 9) || speaker == 17 || speaker == 18 || (speaker >= 29 && speaker <= 31) || speaker == 33;
}

int TextStore::find(uint32 id) const {
	const uint32 *found = Common::lowerBound(_ids.begin(), _ids.end(), id);
	return found == _ids.end() || *found != id ? -1 : found - _ids.begin();
}

Common::U32String TextStore::read(uint position) const {
	byte record[kTextSize];
	memcpy(record, &_records[position * kRecordSize], kTextSize);
	return decodeRunawayText(record, kTextSize, position & 0xff);
}

Common::U32String TextStore::get(uint room, uint group, uint index, uint variant) const {
	const uint32 id = textId(room, group, index) + variant;
	const int position = find(id);
	return position < 0 ? _written.getValOrDefault(id) : read(position);
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
