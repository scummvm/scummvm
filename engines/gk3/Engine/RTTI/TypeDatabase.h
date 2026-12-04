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

#ifndef GK3_ENGINE_RTTI_TYPEDATABASE_H
#define GK3_ENGINE_RTTI_TYPEDATABASE_H

#include <cassert>
#include <unordered_map>
#include <vector>

#include "gk3/Engine/RTTI/TypeId.h"
#include "gk3/Engine/RTTI/TypeInfo.h"

namespace GK3 {

class TypeDatabase
{
public:
    static TypeDatabase& Get()
    {
        // A global doesn't work due to order-of-initialization issues.
        // In short, static TypeInfos may try to register with TypeDatabase *before* TypeDatabase is initialized itself!

        // To fix that, use a static local variable to take control of when initialization occurs!
        static TypeDatabase database;
        return database;
    }

    void RegisterType(GTypeInfo* typeInfo)
    {
        // Not going to check for duplicates - it should naturally not happen, right?
        mTypes.push_back(typeInfo);

        // Add to map. In debug, ensure there are no duplicate type IDs.
        assert(mTypeIdToTypeInfo.find(typeInfo->GetTypeId()) == mTypeIdToTypeInfo.end());
        mTypeIdToTypeInfo[typeInfo->GetTypeId()] = typeInfo;
    }

private:
    // All Types register themselves automatically on construction.
    // So, this list is assumed to contain all Types in the game that have TypeInfo!
    std::vector<GTypeInfo*> mTypes;

    // Maps a type ID to its type info.
    std::unordered_map<TypeId, GTypeInfo*> mTypeIdToTypeInfo;
};

} // namespace GK3

#endif
