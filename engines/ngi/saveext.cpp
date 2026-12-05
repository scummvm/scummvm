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

#include "ngi/saveext.h"

namespace NGI {

void SaveExtension::add(uint32 tag, Common::MemoryWriteStreamDynamic &stream) {
	Section section;

	section.tag = tag;
	section.data.resize(stream.size());
	if (stream.size())
		memcpy(section.data.data(), stream.getData(), stream.size());
	_sections.push_back(section);
}

const SaveExtension::Section *SaveExtension::find(uint32 tag, uint index) const {
	for (uint i = 0; i < _sections.size(); i++) {
		if (_sections[i].tag == tag && index-- == 0)
			return &_sections[i];
	}
	return nullptr;
}

void SaveExtension::write(Common::WriteStream &out) const {
	uint32 length = 0;

	for (uint i = 0; i < _sections.size(); i++)
		length += 8 + _sections[i].data.size();

	out.writeUint32BE(MKTAG('N', 'G', 'I', 'X'));
	out.writeByte(kVersion);
	out.writeUint32LE(_gameVersion);
	out.writeUint32LE(length);

	for (uint i = 0; i < _sections.size(); i++) {
		out.writeUint32LE(_sections[i].tag);
		out.writeUint32LE(_sections[i].data.size());
		if (!_sections[i].data.empty())
			out.write(_sections[i].data.data(), _sections[i].data.size());
	}
}

bool SaveExtension::read(Common::SeekableReadStream &in, uint32 available) {
	_sections.clear();

	if (available < kHeaderSize || in.readUint32BE() != MKTAG('N', 'G', 'I', 'X'))
		return false;

	const byte version = in.readByte();
	_gameVersion = in.readUint32LE();
	uint32 length = in.readUint32LE();

	// a newer block version may add fields to the header, the sections stay readable
	if (version < kVersion || length > available - kHeaderSize)
		return false;

	while (length >= 8) {
		Section section;

		section.tag = in.readUint32LE();
		const uint32 size = in.readUint32LE();
		length -= 8;
		if (size > length)
			return false;

		section.data.resize(size);
		if (size && in.read(section.data.data(), size) != size)
			return false;
		length -= size;
		_sections.push_back(section);
	}

	return true;
}

} // End of namespace NGI
