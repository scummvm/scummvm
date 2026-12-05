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

#ifndef NGI_SAVEEXT_H
#define NGI_SAVEEXT_H

#include "common/array.h"
#include "common/stream.h"
#include "common/memstream.h"

namespace NGI {

// The extension block of a savegame of an XML project, before the ScummVM footer. Readers of the
// original format find the footer by the last four bytes and never see it. A section is
// {u32 tag, u32 length, bytes}, unknown sections are skipped.
class SaveExtension {
public:
	enum {
		kVersion = 1,
		kHeaderSize = 13 // "NGIX", u8 version, u32 game version, u32 length of the sections
	};

	struct Section {
		uint32 tag;
		Common::Array<byte> data;
	};

	SaveExtension() : _gameVersion(0) {}

	void add(uint32 tag, Common::MemoryWriteStreamDynamic &stream);
	/** the index-th section of the tag, or null */
	const Section *find(uint32 tag, uint index = 0) const;
	void write(Common::WriteStream &out) const;
	/** reads the block at the position of the stream when there is one; false when there is none */
	bool read(Common::SeekableReadStream &in, uint32 available);

	uint32 _gameVersion;
	Common::Array<Section> _sections;
};

} // End of namespace NGI

#endif
