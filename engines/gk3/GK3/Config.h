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

#include "common/hash-str.h"
#include "common/hashmap.h"
#include "common/str.h"

#include "gk3/Engine/IO/Ini/IniReader.h"

namespace GK3 {

class Config : public Asset {
	TYPEINFO_SUB(Config, Asset);

public:
	Config(const Common::String &name, AssetScope scope) : Asset(name, scope) {}
	void Load(AssetData &data);

	bool HasKey(const Common::String &key);
	bool HasKey(const Common::String &section, const Common::String &key);

	Common::String GetString(const Common::String &key, const Common::String &defaultValue);
	Common::String GetString(const Common::String &section, const Common::String &key, const Common::String &defaultValue);

	int GetInt(const Common::String &key, int defaultValue);
	int GetInt(const Common::String &section, const Common::String &key, int defaultValue);

	float GetFloat(const Common::String &key, float defaultValue);
	float GetFloat(const Common::String &section, const Common::String &key, float defaultValue);

	bool GetBool(const Common::String &key, bool defaultValue);
	bool GetBool(const Common::String &section, const Common::String &key, bool defaultValue);

private:
	// A map of the contents of the INI file.
	// The first key is the section name - delimited by [ ] (e.g. [GENERAL]).
	// The second key is the key part of a key/value pair on each line.
	Common::HashMap<Common::String, Common::HashMap<Common::String, IniKeyValue>> mConfig;

	bool GetKeyValue(const Common::String &key, IniKeyValue &outKeyValue);
	bool GetKeyValue(const Common::String &sectionName, const Common::String &key, IniKeyValue &outKeyValue);
};

} // namespace GK3

#endif
