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

#include "common/algorithm.h"
#include "common/array.h"
#include "mm/mm2/data/items.h"
#include "mm/mm2/utils/resource_file.h"

namespace MM {
namespace MM2 {
namespace Data {

bool loadResidentItemRecords(byte *resident, uint residentSize) {
	Common::Array<byte> items;
	if (!resident || residentSize < 0x7d60 || !readResource("items.dat", "ITEMS.DAT", items) || items.size() < 256 * 20)
		return false;
	Common::copy(items.begin(), items.begin() + 256 * 20, resident + 0x6960);
	return true;
}

} // namespace Data
} // namespace MM2
} // namespace MM
