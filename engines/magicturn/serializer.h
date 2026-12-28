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

#ifndef MAGICTURN_SERIALIZER_H
#define MAGICTURN_SERIALIZER_H

#include "common/array.h"
#include "common/serializer.h"

#include "math/vector3d.h"

namespace MagicTurn {

inline void syncVector(Common::Serializer &s, Math::Vector3d &vector) {
	s.syncArray(vector.getData(), 3, Common::Serializer::FloatLE);
}

/** Synchronize an array of any size, which is stored before its elements */
template<typename T>
void syncArray(Common::Serializer &s, Common::Array<T> &array, void (*syncElement)(Common::Serializer &, T &)) {
	uint32 size = array.size();
	s.syncAsUint32LE(size);
	array.resize(size);
	s.syncArray(array.data(), size, syncElement);
}

} // End of namespace MagicTurn

#endif // MAGICTURN_SERIALIZER_H
