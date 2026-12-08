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
#include "common/endian.h"
#include "common/util.h"
#include "mm/mm2/data/string_bank.h"
#include "mm/mm2/utils/lzw.h"
#include "mm/mm2/utils/resource_file.h"

namespace MM {
namespace MM2 {
namespace Data {

bool decodeStringBank(byte *resident, uint residentSize, byte bank,
		const byte *data, uint dataSize) {
	static const uint16 starts[] = {0x0000, 0x063c, 0x0f5c, 0x1286, 0x1844};
	if (!resident || residentSize < 0x10000 || !data || bank >= ARRAYSIZE(starts) || starts[bank] >= dataSize)
		return false;
	const uint available = dataSize - starts[bank];
	const uint length = MIN<uint>(available, 0x960);
	if (length < 0x960) {
		if (bank != 4) return false;
		uint terminators = 0;
		for (uint i = 0; i < length; ++i)
			if (data[starts[bank] + i] == 1) ++terminators;
		if (terminators < 72) return false;
	}
	for (uint i = 0; i < length; ++i) {
		const byte value = byte(data[starts[bank] + i] + 0x1c);
		resident[0xa06e + i] = value == 0x1d ? 0 : value;
	}
	WRITE_LE_UINT16(resident + 0x52f2, 0);
	return true;
}

bool loadStringBank(byte *resident, uint residentSize, byte bank) {
	Common::Array<byte> compressed;
	if (!readResource("str.dat", "STR.DAT", compressed) || compressed.size() < 4) return false;
	const uint32 expectedSize = READ_LE_UINT32(compressed.data());
	const Common::Array<byte> data = decompressLzw(compressed.data() + 4, compressed.size() - 4);
	return data.size() == expectedSize && decodeStringBank(resident, residentSize, bank, data.data(), data.size());
}

} // namespace Data
} // namespace MM2
} // namespace MM
