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

#include "common/array.h"
#include "common/endian.h"

#include "tesoro/core/archive.h"

namespace Tesoro {

void Archive::loadIndex(const byte *data, uint32 size) {
	_entries.clear();

	// Record: uint32 offset, uint32 (unused), flags byte, name[19].
	for (uint32 pos = 0; pos + kRecordSize <= size; pos += kRecordSize) {
		const byte *rec = data + pos;
		if ((rec[8] & 4) == 0) // skip those without the required flag
			continue;

		char name[kNameSize];
		memset(name, 0, sizeof(name));
		for (uint32 i = 0; i < kNameSize - 1 && rec[9 + i]; ++i) { // at most 18 characters
			const char c = (char)rec[9 + i];
			name[i] = (c >= 'a' && c <= 'z') ? c - 0x20 : c; // to upper case
		}
		_entries[Common::String(name)] = READ_LE_UINT32(rec) + 4;
	}
}

uint32 Archive::findEntry(const char *name) const {
	return _entries.getValOrDefault(Common::String(name), 0);
}

bool Archive::open(const Common::Path &datName, const Common::Path &treName) {
	close();

	if (!treName.empty()) {
		Common::File tre;
		if (!tre.open(treName))
			return false;
		const uint32 size = (uint32)tre.size();
		Common::Array<byte> data(size);
		const uint32 got = tre.read(data.data(), size);
		if (got != size)
			return false;
		// builds the index from the TRE file data
		loadIndex(data.data(), got);
	}

	return _dat.open(datName);
}

void Archive::close() {
	_dat.close();
}

Common::SeekableReadStream *Archive::seekEntry(uint32 offset) {
	_dat.seek(offset, SEEK_SET);
	return &_dat;
}

} // End of namespace Tesoro
