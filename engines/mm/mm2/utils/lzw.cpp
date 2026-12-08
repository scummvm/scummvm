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
 */

#include "common/array.h"
#include "common/textconsole.h"
#include "common/util.h"
#include "mm/mm2/utils/lzw.h"

namespace MM {
namespace MM2 {

namespace {

class BitStream {
private:
	const byte *_data;
	uint32 _size;
	uint32 _bitPos = 0;

public:
	BitStream(const byte *data, uint32 size) : _data(data), _size(size) {}

	uint16 read(uint width) {
		uint16 value = 0;
		for (uint bit = 0; bit < width; ++bit) {
			const uint32 bytePos = _bitPos >> 3;
			if (bytePos >= _size)
				error("MM2 image LZW stream ended unexpectedly");

			value |= ((_data[bytePos] >> (_bitPos & 7)) & 1) << bit;
			++_bitPos;
		}

		return value;
	}
};

} // namespace

Common::Array<byte> decompressLzw(const byte *src, uint32 size) {
	BitStream bits(src, size);
	Common::Array<byte> output;
	Common::Array<byte> table[4096];
	uint width = 9;
	uint nextLimit = 0x200;
	uint nextCode = 0x102;
	Common::Array<byte> old;

	while (true) {
		uint16 code = bits.read(width);
		if (code == 0x101)
			break;

		if (code == 0x100) {
			width = 9;
			nextLimit = 0x200;
			nextCode = 0x102;
			for (uint i = 0; i < ARRAYSIZE(table); ++i)
				table[i].clear();

			code = bits.read(width);
			output.push_back(code & 0xff);
			old.clear();
			old.push_back(code & 0xff);
			continue;
		}

		Common::Array<byte> entry;
		if (code < 0x100) {
			entry.push_back(code & 0xff);
		} else if (!table[code].empty()) {
			entry = table[code];
		} else if (!old.empty() && code == nextCode) {
			entry = old;
			entry.push_back(old[0]);
		} else {
			error("Bad MM2 image LZW code %u", code);
		}

		for (uint i = 0; i < entry.size(); ++i)
			output.push_back(entry[i]);

		if (!old.empty() && nextCode < ARRAYSIZE(table)) {
			table[nextCode] = old;
			table[nextCode].push_back(entry[0]);
			++nextCode;

			if (nextCode >= nextLimit && width != 12) {
				++width;
				nextLimit <<= 1;
			}
		}

		old = entry;
	}

	return output;
}

} // namespace MM2
} // namespace MM
