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

#ifndef TESORO_CORE_SAVESERIALIZER_H
#define TESORO_CORE_SAVESERIALIZER_H

#include "common/serializer.h"

namespace Tesoro {

/** The serializer of saved games, with the few things the common one lacks. */
class SaveSerializer : public Common::Serializer {
public:
	SaveSerializer(Common::SeekableReadStream *in, Common::WriteStream *out) : Common::Serializer(in, out) {}

	static const Version kVersion = 1;

	/** Loading has tried to read past the end of the file. */
	bool pastEnd() const { return _loadStream && _loadStream->eos(); }

	void syncAsUint64LE(uint64 &value) {
		uint32 low = (uint32)value, high = (uint32)(value >> 32);
		syncAsUint32LE(low);
		syncAsUint32LE(high);
		value = ((uint64)high << 32) | low;
	}

	/** The small picture of the scene that a saved game starts with. */
	void syncPicture(uint16 *pixels, uint count) {
		for (uint i = 0; i < count; ++i)
			syncAsUint16LE(pixels[i]);
	}
};

} // End of namespace Tesoro

#endif
