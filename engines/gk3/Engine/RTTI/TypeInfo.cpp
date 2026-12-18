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

#include "gk3/Engine/RTTI/TypeInfo.h"

#include "gk3/Engine/Util/StringUtil.h"
#include "gk3/Engine/RTTI/TypeDatabase.h"

namespace GK3 {

TYPEINFO_INIT(NoBaseClass, NoBaseClass, NO_BASE_CLASS_TYPE_ID) {
}

namespace {

// Type IDs are written into save files, so this hash must never change.
// It is the DJB2 hash (XOR variant) that G-Engine has always used; on 32-bit
// arithmetic it gives the same IDs on every platform.
TypeId HashTypeName(const char *str) {
	uint32 hash = 5381;
	byte c;
	while ((c = static_cast<byte>(*str++)) != 0) {
		hash = ((hash << 5) + hash) ^ c;
	}
	return hash;
}

} // namespace

TypeId GenerateUniqueTypeId() {
	// Hand out IDs from a range that no hard-coded or hashed ID is expected to use.
	static TypeId nextTypeId = 0xF0000000;
	return nextTypeId++;
}

GTypeInfo::GTypeInfo(const char *typeName, TypeId typeId) : mTypeName(typeName),
															mTypeId(typeId) {
	// If an invalid type ID was passed in, we'll generate one.
	if (typeId == GENERATE_TYPE_ID) {
		mTypeId = HashTypeName(typeName);
	}

	// Register this type in the database.
	TypeDatabase::Get().RegisterType(this);
}

VariableInfo *GTypeInfo::GetVariableByName(const char *name) {
	// Find a variable with this name.
	for (VariableInfo &variable : mVariables) {
		if (strcmp(variable.GetName(), name) == 0) {
			return &variable;
		}
	}

	// Can't find any variable with that name on this Type!
	return nullptr;
}

} // namespace GK3
