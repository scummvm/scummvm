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

#ifndef MM_MM2_UTILS_LZW_H
#define MM_MM2_UTILS_LZW_H

#include "common/array.h"
#include "common/scummsys.h"

namespace MM {
namespace MM2 {

/**
 * Expand a raw, least-significant-bit-first MM2 LZW stream without its length prefix. Codes
 * grow from 9 to 12 bits. Invalid codes and premature end of input are fatal.
 */
Common::Array<byte> decompressLzw(const byte *src, uint32 size);

} // namespace MM2
} // namespace MM

#endif
