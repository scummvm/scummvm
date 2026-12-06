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

#include "gk3/Engine/IO/StreamUtil.h"

#include "common/array.h"

namespace GK3 {

Common::String ReadFixedString(Common::SeekableReadStream &stream, uint32 size) {
	int64 remaining = stream.size() - stream.pos();
	if (size == 0 || remaining < 0 || size > static_cast<uint64>(remaining)) {
		return Common::String();
	}

	// Read the bytes, then cut the string at the first null terminator (if any).
	Common::Array<char> buffer(size);
	uint32 bytesRead = stream.read(buffer.data(), size);
	uint32 length = 0;
	while (length < bytesRead && buffer[length] != '\0') {
		++length;
	}
	return Common::String(buffer.data(), length);
}

Common::String ReadString16(Common::SeekableReadStream &stream) {
	uint16 size = stream.readUint16LE();
	return ReadFixedString(stream, size);
}

Common::String ReadString32(Common::SeekableReadStream &stream) {
	uint32 size = stream.readUint32LE();
	return ReadFixedString(stream, size);
}

void WriteString32(Common::WriteStream &stream, const Common::String &str) {
	stream.writeUint32LE(str.size());
	stream.writeString(str);
}

Math::Vector2d ReadVector2(Common::ReadStream &stream) {
	float x = stream.readFloatLE();
	float y = stream.readFloatLE();
	return Math::Vector2d(x, y);
}

Math::Vector3d ReadVector3(Common::ReadStream &stream) {
	float x = stream.readFloatLE();
	float y = stream.readFloatLE();
	float z = stream.readFloatLE();
	return Math::Vector3d(x, y, z);
}

bool ReadTextLine(Common::SeekableReadStream &stream, Common::String &line) {
	if (stream.eos()) {
		return false;
	}

	// Only a trailing null terminator can leave an empty "line" behind at the end of the stream, which doesn't count.
	// A line break is only a '\n': any '\r' before it stays in the line, and is cleaned up by the caller.
	line = stream.readLine(false);
	return !(line.empty() && stream.eos());
}

} // namespace GK3
