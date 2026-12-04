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

// Helper structs for the INI file format.
//
#ifndef GK3_ENGINE_IO_INI_INI_H
#define GK3_ENGINE_IO_INI_INI_H

#include <string>
#include <unordered_map>
#include <vector>

#include "gk3/Engine/Rendering/Color32.h"
#include "gk3/Engine/Primitives/Rect.h"
#include "Vector2.h"
#include "Vector3.h"
#include "Vector4.h"

namespace GK3 {

// A single key value pair in the INI file. Syntax is "key = value".
struct IniKeyValue
{
    std::string key;
    std::string value;

    float GetValueAsFloat() const;
    int GetValueAsInt() const;
    bool GetValueAsBool() const;
    Vector2 GetValueAsVector2() const;
    Vector3 GetValueAsVector3() const;
    Vector4 GetValueAsVector4() const;
    Color32 GetValueAsColor32() const;
    Rect GetValueAsRect() const;
};

// A line can consist of one or more key/value pairs.
// Usually there's only one per line, but there can optionally be multiple per line (separated by a delimeter char).
struct IniLine
{
    std::vector<IniKeyValue> entries;
};

// All INI lines exist within a section. Sections are identified with headers, formatted "[SectionName]".
// If an INI line exists before any section header, it's considered to be in the "default" section.
struct IniSection
{
    std::string name;
    std::string condition;
    std::vector<IniLine> lines;

    std::unordered_map<std::string, IniKeyValue> GetAsMap() const;
};

} // namespace GK3

#endif
