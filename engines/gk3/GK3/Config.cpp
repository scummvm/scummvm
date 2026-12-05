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

#include "gk3/GK3/Config.h"

#include "gk3/Engine/Util/StringUtil.h"

namespace GK3 {

TYPEINFO_INIT(Config, Asset, GENERATE_TYPE_ID) {
}

void Config::Load(AssetData &data) {
	// Read in each section and store it.
	IniReader parser(data.bytes.get(), data.length);
	parser.SetMultipleKeyValuePairsPerLine(false);

	IniSection section;
	while (parser.ReadNextSection(section)) {
		mConfig[section.name] = section.GetAsMap();
	}
}

bool Config::HasKey(const Common::String &key) {
	IniKeyValue keyValue;
	return GetKeyValue(key, keyValue);
}

bool Config::HasKey(const Common::String &section, const Common::String &key) {
	IniKeyValue keyValue;
	return GetKeyValue(section, key, keyValue);
}

Common::String Config::GetString(const Common::String &key, const Common::String &defaultValue) {
	IniKeyValue keyValue;
	if (GetKeyValue(key, keyValue)) {
		return keyValue.value;
	}
	return defaultValue;
}

Common::String Config::GetString(const Common::String &section, const Common::String &key, const Common::String &defaultValue) {
	IniKeyValue keyValue;
	if (GetKeyValue(section, key, keyValue)) {
		return keyValue.value;
	}
	return defaultValue;
}

int Config::GetInt(const Common::String &key, int defaultValue) {
	IniKeyValue keyValue;
	if (GetKeyValue(key, keyValue)) {
		return keyValue.GetValueAsInt();
	}
	return defaultValue;
}

int Config::GetInt(const Common::String &section, const Common::String &key, int defaultValue) {
	IniKeyValue keyValue;
	if (GetKeyValue(section, key, keyValue)) {
		return keyValue.GetValueAsInt();
	}
	return defaultValue;
}

float Config::GetFloat(const Common::String &key, float defaultValue) {
	IniKeyValue keyValue;
	if (GetKeyValue(key, keyValue)) {
		return keyValue.GetValueAsFloat();
	}
	return defaultValue;
}

float Config::GetFloat(const Common::String &section, const Common::String &key, float defaultValue) {
	IniKeyValue keyValue;
	if (GetKeyValue(section, key, keyValue)) {
		return keyValue.GetValueAsFloat();
	}
	return defaultValue;
}

bool Config::GetBool(const Common::String &key, bool defaultValue) {
	IniKeyValue keyValue;
	if (GetKeyValue(key, keyValue)) {
		return keyValue.GetValueAsBool();
	}
	return defaultValue;
}

bool Config::GetBool(const Common::String &section, const Common::String &key, bool defaultValue) {
	IniKeyValue keyValue;
	if (GetKeyValue(section, key, keyValue)) {
		return keyValue.GetValueAsBool();
	}
	return defaultValue;
}

bool Config::GetKeyValue(const Common::String &key, IniKeyValue &outKeyValue) {
	// Since no section was specified, we'll iterate each section until we find the key.
	// This means if there are identical keys in different sections, the first will be returned.
	for (auto &section : mConfig) {
		for (auto &line : section._value) {
			if (line._key.equalsIgnoreCase(key)) {
				outKeyValue = line._value;
				return true;
			}
		}
	}

	// Did not find the key in the config!
	return false;
}

bool Config::GetKeyValue(const Common::String &sectionName, const Common::String &key, IniKeyValue &outKeyValue) {
	// First, find the section.
	auto sectionIt = mConfig.find(sectionName);
	if (sectionIt == mConfig.end()) {
		return false;
	}

	// Next, find the key.
	auto keyIt = sectionIt->_value.find(key);
	if (keyIt == sectionIt->_value.end()) {
		return false;
	}

	// Found it!
	outKeyValue = keyIt->_value;
	return true;
}

} // namespace GK3
