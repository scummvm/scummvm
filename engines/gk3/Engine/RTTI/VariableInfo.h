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

// Stores info about individual member variables within a Type.
// For example: the type and name of the variable, its offset within the Type.
//
#ifndef GK3_ENGINE_RTTI_VARIABLEINFO_H
#define GK3_ENGINE_RTTI_VARIABLEINFO_H

#include <cassert>
#include <vector>

#include "PtrMath.h"

namespace GK3 {

class GTypeInfo;

enum class VariableType
{
    Int,
    Float,
    Bool,
    String,

    Vector2,
    Vector3,
    Quaternion,

    Asset
};

//TODO: Support for Arrays (std::vector).
//TODO: Expose variable in tool as read-only.
//TODO: Version that supports getter/setter usage.
class VariableInfo
{
public:
    VariableInfo(VariableType type, const char* name, size_t offset) :
        mType(type),
        mName(name),
        mOffset(offset)
    {

    }

    VariableType GetType() const { return mType; }
    const char* GetName() const { return mName; }

    template<typename T> T* GetPtr(void* instance) { return reinterpret_cast<T*>(PtrMath::Add(instance, mOffset)); }
    template<typename T> T& GetRef(void* instance) { return *GetPtr<T>(instance); }

private:
    // The type of the variable.
    VariableType mType = VariableType::Int;

    // The name of the variable.
    const char* mName = nullptr;

    // This variable's offset from the base address of an object instance.
    size_t mOffset = 0;
};

} // namespace GK3

#endif
