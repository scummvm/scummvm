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

#include "common/str.h"
#include "common/stream.h"
#include "hollywood/runaway/video.h"

namespace Hollywood {

bool restoreRunawayBinkHeader(Common::SeekableReadStream &codebook, const char *name, byte *header, bool checkReplacement) {
	byte entry[2048];
	// Each named Bink header is XOR chained with the previous byte.
	const byte key = codebook.readUint32LE();
	const uint count = codebook.readUint32LE();
	if (count > 256 || codebook.size() != (int64)(8 + count * (15 + sizeof(entry))))
		return false;
	for (uint i = 0; i < count; ++i) {
		byte encodedName[15];
		codebook.seek(8 + i * sizeof(encodedName));
		if (codebook.read(encodedName, sizeof(encodedName)) != sizeof(encodedName))
			return false;
		char decodedName[16] = {};
		byte previous = key;
		for (uint j = 0; j < sizeof(encodedName); ++j) {
			decodedName[j] = encodedName[j] ^ previous;
			previous = encodedName[j];
		}
		if (!Common::String(decodedName).equalsIgnoreCase(name))
			continue;
		codebook.seek(8 + count * 15 + i * sizeof(entry));
		if (codebook.read(entry, sizeof(entry)) != sizeof(entry) || (checkReplacement && memcmp(entry + 1024, header, 1024)))
			return false;
		previous = key;
		for (uint j = 0; j < 1024; ++j) {
			header[j] = entry[j] ^ previous;
			previous = entry[j];
		}
		return true;
	}
	return false;
}

} // End of namespace Hollywood
