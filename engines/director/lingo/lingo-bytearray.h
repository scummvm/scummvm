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
#ifndef DIRECTOR_LINGO_LINGO_BYTEARRAY_H
#define DIRECTOR_LINGO_LINGO_BYTEARRAY_H

#include "director/lingo/lingo-values.h"

namespace Director {

// ByteArray(), D11.5+
class ByteArrayObject : public ValueObject<ByteArrayObject> {
public:
	explicit ByteArrayObject(uint size = 0, byte value = 0) : ValueObject("byteArray"), _data(size, value) {}
	ByteArrayObject(const byte *data, uint size) : ValueObject("byteArray"), _data(data, size) {}

	Common::String asString() override;
	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;
	void setProp(const Common::String &propName, const Datum &value, bool force = false) override;

	// At the position, which moves on
	void write(const byte *data, uint size);
	// Returns nullptr after an error when there is less left
	const byte *read(uint size);

	Common::Array<byte> _data;
	uint _pos = 0;
	bool _isBigEndian = false;
};

namespace LingoByteArray {

void initMethods();
void cleanupMethods();

// Returns nullptr for values of any other type
ByteArrayObject *toByteArray(const Datum &d);

// The part of a byte array which the arguments from first on tell: byte array [, start [, size]]. Returns false after an error.
bool getPart(const Common::Array<Datum> &args, uint first, const byte *&data, uint &size);

// The byte array and the place in it for new data, from the arguments from first on: [byte array [, start]]. It ends after them.
// The result is a new one if there is none. Returns false after an error.
bool putPart(const Common::Array<Datum> &args, uint first, const byte *data, uint size, Datum &result);

void b_byteArray(int nargs);
void b_getInstalledCharSets(int nargs);
void b_getSystemCharSet(int nargs);
void b_isCharSetInstalled(int nargs);

} // End of namespace LingoByteArray

} // End of namespace Director

#endif
