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
#ifndef DIRECTOR_LINGO_XTRAS_CAST_PHYSICSVALUES_H
#define DIRECTOR_LINGO_XTRAS_CAST_PHYSICSVALUES_H

#include "math/quat.h"

#include "director/lingo/lingo-values.h"

namespace Director {

class CastMember;
class Shockwave3DXtraCastMember;

// Used by the Xtras Havok and Physics
namespace PhysicsValues {

int findName(const char *const *names, const Common::String &name);	// Up to nullptr, -1 if it is none
Symbol findMethod(const MethodProto *protos, const Common::String &name, AbstractObject *target);

Datum makeSymbol(const Common::String &name);
Datum makeVector(const Math::Vector3d &vector);
Datum makeList();
Datum makeRotation(const Math::Quaternion &rotation);	// A list of the axis and the angle

// These return false for other types
bool getVector(const Datum &value, Math::Vector3d &vector);
bool getRotation(const Datum &value, Math::Quaternion &rotation);
bool isNumber(const Datum &value);
// Also reports an error
bool checkVector(const Datum &value, Math::Vector3d &vector);

// The 3D member of an argument, which is loaded. Reports an error, and returns nullptr, if it is none.
Shockwave3DXtraCastMember *getWorldMember(const Datum &value);

} // End of namespace PhysicsValues

} // End of namespace Director

#endif
