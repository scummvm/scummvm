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

#include "common/util.h"
#include "common/algorithm.h"
#include "common/array.h"
#include "common/endian.h"
#include "mm/mm2/data/monsters.h"
#include "mm/mm2/utils/lzw.h"
#include "mm/mm2/utils/resource_file.h"

namespace MM {
namespace MM2 {
namespace Data {

bool loadMonsterRecords(Common::Array<byte> &records) {
	Common::Array<byte> compressed;
	records.clear();
	if (!readResource("monsters.dat", "MONSTERS.DAT", compressed) || compressed.size() < 4)
		return false;
	const uint32 expectedSize = READ_LE_UINT32(compressed.data());
	records = decompressLzw(compressed.data() + 4, compressed.size() - 4);
	return records.size() == expectedSize && records.size() >= 256 * 26;
}

bool decodeEncounterMonster(const byte *packed, uint packedSize, byte *resident, uint residentSize) {
	if (!packed || packedSize < 26 || !resident || residentSize < 0x9e46)
		return false;
	byte *out = resident + 0x9e0e;
	Common::fill(out, out + 0x38, 0);
	for (uint i = 0; i < 14; ++i)
		out[i] = packed[i] & 0x7f;
	const byte hp = packed[14], xp = packed[15];
	WRITE_LE_UINT16(out + 0x32, uint16(READ_LE_UINT16(resident + 0x4db8 + (hp >> 6) * 2) * ((hp & 0x3f) + 1)));
	uint32 experience = READ_LE_UINT16(resident + 0x4db8 + ((xp & 0x60) >> 5) * 2) * ((xp & 0x1f) + 1);
	if (xp & 0x80)
		experience *= 1000;
	WRITE_LE_UINT32(out + 0x34, experience);
	const byte *a = packed + 16;
	out[0x12] = !!(a[0] & 0x80); out[0x11] = !!(a[0] & 0x40);
	out[0x10] = !!(a[0] & 0x20); out[0x14] = !!(a[0] & 4);
	out[0x15] = a[0] & 3; out[0x13] = (a[0] >> 3) & 3;
	out[0x16] = a[1] & 0x1f; out[0x17] = resident[0x4dc0 + ((a[1] & 0xe0) >> 4)];
	out[0x25] = !!(a[2] & 0x80); out[0x24] = !!(a[2] & 0x40);
	out[0x1a] = !!(a[2] & 0x20); out[0x19] = a[2] & 0x1f;
	out[0x31] = !!(a[3] & 0x80); out[0x1b] = (a[3] & 15) + 1;
	if (a[3] & 0x10) out[0x1b] *= 10;
	out[0x1c] = (a[3] >> 5) & 3;
	out[0x20] = (a[4] & 15) + 1; out[0x18] = (a[4] >> 4) + 1;
	out[0x1d] = a[5] & 0x7f;
	out[0x26] = !!(a[6] & 0x80); out[0x27] = !!(a[6] & 0x40);
	out[0x1e] = (a[6] & 0x1f) + 1;
	if (a[6] & 0x20) out[0x1e] *= 10;
	out[0x29] = !!(a[7] & 0x80); out[0x28] = !!(a[7] & 0x40);
	out[0x1f] = (a[7] & 0x1f) + 1;
	if (a[7] & 0x20) out[0x1f] = out[0x1f] > 25 ? 250 : out[0x1f] * 10;
	out[0x2b] = !!(a[8] & 0x80); out[0x2a] = !!(a[8] & 0x40);
	out[0x21] = (a[8] & 0x1f) + 1;
	if (a[8] & 0x20) out[0x21] = out[0x21] > 25 ? 250 : out[0x21] * 10;
	out[0x2d] = !!(a[9] & 1); out[0x2c] = !!(a[9] & 2); out[0x2e] = !!(a[9] & 4);
	out[0x22] = (a[9] >> 3) & 3; out[0x23] = resident[0x4dc0 + (a[9] >> 5)];
	return true;
}

} // namespace Data
} // namespace MM2
} // namespace MM
