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

// A "Config" file is really just an INI file consisting of sections with arbitrary key/value pairs.
// The purpose is to define various "configurations" required by the game.
//
// These assets usually have a .CFG extension, but any INI-style text document can also be loaded.
//
#ifndef GK3_GK3_CONFIG_H
#define GK3_GK3_CONFIG_H

#include "gk3/Engine/Assets/Asset.h"

#include <string>
#include <unordered_map>

#include "gk3/Engine/IO/Ini/IniReader.h"

namespace GK3 {

class Config : public Asset
{
    TYPEINFO_SUB(Config, Asset);
public:
    Config(const std::string& name, AssetScope scope) : Asset(name, scope) { }
    void Load(AssetData& data);

    void Save(const std::string& path);

    bool HasKey(const std::string& key);
    bool HasKey(const std::string& section, const std::string& key);

    std::string GetString(const std::string& key, const std::string& defaultValue);
    std::string GetString(const std::string& section, const std::string& key, const std::string& defaultValue);

    int GetInt(const std::string& key, int defaultValue);
    int GetInt(const std::string& section, const std::string& key, int defaultValue);

    float GetFloat(const std::string& key, float defaultValue);
    float GetFloat(const std::string& section, const std::string& key, float defaultValue);

    bool GetBool(const std::string& key, bool defaultValue);
    bool GetBool(const std::string& section, const std::string& key, bool defaultValue);

    void Set(const std::string& section, const std::string& key, const std::string& value);
    void Set(const std::string& section, const std::string& key, int value);
    void Set(const std::string& section, const std::string& key, float value);
    void Set(const std::string& section, const std::string& key, bool value);

private:
    // A map of the contents of the INI file.
    // The first key is the section name - delimited by [ ] (e.g. [GENERAL]).
    // The second key is the key part of a key/value pair on each line.
    std::unordered_map<std::string, std::unordered_map<std::string, IniKeyValue>> mConfig;

    bool GetKeyValue(const std::string& key, IniKeyValue& outKeyValue);
    bool GetKeyValue(const std::string& sectionName, const std::string& key, IniKeyValue& outKeyValue);
};

} // namespace GK3

#endif
