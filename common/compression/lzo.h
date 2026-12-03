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

#ifndef COMMON_LZO_H
#define COMMON_LZO_H

#include "common/scummsys.h"

namespace Common {

/**
 * @defgroup common_lzo LZO
 * @ingroup common
 *
 * @brief  LZO1X decompressor.
 *
 * @details LZO1X decompressor used in engines:
 *          - Blade Runner
 *          - GK3
 *
 * @{
 */

/**
 * Decompress an LZO1X stream.
 *
 * Never reads outside [in, in + inLen) nor writes outside [out, out + outCap),
 * so it can be used on untrusted data. Input left over after the end-of-stream
 * marker is ignored.
 *
 * @param in      The compressed data.
 * @param inLen   Size of the compressed data, in bytes.
 * @param out     Buffer receiving the decompressed data.
 * @param outCap  Size of the out buffer, in bytes.
 * @param outLen  Receives the number of bytes written to out (also on failure).
 * @return        true if the end-of-stream marker was reached, false if the
 *                stream is truncated, malformed or does not fit in outCap.
 */
bool decompressLZO1X(const byte *in, uint32 inLen, byte *out, uint32 outCap, uint32 *outLen);

/** @} */

} // End of namespace Common

#endif
