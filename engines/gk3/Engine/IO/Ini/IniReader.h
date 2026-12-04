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

// Reads INI-formatted files.
// Can extract individual sections or individual key/value pairs.
// Can also support multiple key/value pairs on a single line.
//
#ifndef GK3_ENGINE_IO_INI_INIREADER_H
#define GK3_ENGINE_IO_INI_INIREADER_H

#include <cstdint>
#include <fstream>
#include <unordered_map>
#include <vector>

#include "gk3/Engine/Rendering/Color32.h"
#include "gk3/Engine/IO/Ini/Ini.h"
#include "gk3/Engine/Primitives/Rect.h"
#include "TextReader.h"
#include "Vector2.h"
#include "Vector3.h"
#include "Vector4.h"

namespace GK3 {

class IniReader
{
public:
    IniReader(const char* filePath);
    IniReader(const uint8_t* memory, uint32_t memoryLength);
    IniReader(std::istream* stream);

    // Reader Configuration
    void SetMultipleKeyValuePairsPerLine(bool areThere) { mMultipleKeyValuePairsPerLine = areThere; }

    // MODE A: Read everything into memory and then query the data.
    void ReadAll();
    std::unordered_map<std::string, IniKeyValue> ReadAllAsMap();
    std::vector<IniSection> GetSections(const std::string& name);
    IniSection GetSection(const std::string& name);

    // MODE B: Read one section at a time.
    bool ReadNextSection(IniSection& sectionOut);

    // MODE C: Read line by line.
    bool ReadLine();
    bool ReadKeyValuePair();
    const IniKeyValue& GetKeyValue() { return mCurrentKeyValue; }

private:
    // The stream object we use to read in the file contents.
    TextReader mTextReader;

    // When using "read everything" mode, holds all sections read into memory.
    std::vector<IniSection> mSections;

    // The section we are currently in. For example, if [General] in file, this might be "General".
    std::string mCurrentSectionName;
    std::string mCurrentSectionCondition;

    // Whatever the current line is. Can move to next line by calling "ReadLine".
    std::string mCurrentLine;

    // Values used when parsing a single line's key/value pairs.
    std::string mCurrentLineWorking;
    IniKeyValue mCurrentKeyValue;

    // If true, we assume that each line can have multiple key/value pairs.
    // As a result, we split based on commas. Otherwise, we assume whole line has one key/value pair.
    bool mMultipleKeyValuePairsPerLine = true;

    bool ReadNextKeyValueLine(bool stopAtSectionHeader);
    bool ParseKeyValuePairFromCurrentLine();
};

} // namespace GK3

#endif
