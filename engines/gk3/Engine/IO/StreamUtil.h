/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3 of the License.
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

/*
 * Based on G-Engine (https://github.com/kromenak/gengine),
 * Copyright (C) Clark Kromenaker and the G-Engine contributors.
 */

// Helpers for reading and writing the data types that GK3's file formats and save files use,
// but that Common::ReadStream and Common::WriteStream don't provide.
//
#ifndef GK3_ENGINE_IO_STREAMUTIL_H
#define GK3_ENGINE_IO_STREAMUTIL_H

#include "common/scummsys.h"
#include "common/stream.h"
#include "common/str.h"

#include "math/vector2d.h"
#include "math/vector3d.h"

namespace GK3 {

// Reads a string stored in a fixed-size field of "size" bytes, cutting it at the first null terminator (if any).
// The size often comes straight from the file, so if the stream doesn't have that many bytes left, nothing is read and an empty string is returned.
Common::String ReadFixedString(Common::SeekableReadStream &stream, uint32 size);

// Reads a fixed-size string whose size is stored just before it as a 16-bit or 32-bit little-endian value.
Common::String ReadString16(Common::SeekableReadStream &stream);
Common::String ReadString32(Common::SeekableReadStream &stream);

// Writes a string, preceded by its size as a 32-bit little-endian value (no null terminator).
void WriteString32(Common::WriteStream &stream, const Common::String &str);

// Vectors are stored as consecutive 32-bit little-endian floats.
Math::Vector2d ReadVector2(Common::ReadStream &stream);
Math::Vector3d ReadVector3(Common::ReadStream &stream);

// Reads the next line of text, without its line terminator. Returns false if there are no more lines.
// Text assets end with a null terminator, which is not treated as the start of another line.
bool ReadTextLine(Common::SeekableReadStream &stream, Common::String &line);

} // namespace GK3

#endif
