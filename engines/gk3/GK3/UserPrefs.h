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

// The user's preferences: a ScummVM INI file with a section per category of preferences (e.g. [Sound]).
// This only handles the in-memory contents: SaveManager decides where the text is read from and written to.
//
#ifndef GK3_GK3_USERPREFS_H
#define GK3_GK3_USERPREFS_H

#include "common/formats/ini-file.h"
#include "common/str.h"

namespace GK3 {

class UserPrefs {
public:
	UserPrefs();

	// Replaces the preferences with the contents of INI text. Invalid text results in empty preferences.
	void Load(const Common::String &text);

	// The preferences as INI text.
	Common::String Serialize();

	int GetInt(const Common::String &section, const Common::String &key, int defaultValue) const;
	float GetFloat(const Common::String &section, const Common::String &key, float defaultValue) const;
	bool GetBool(const Common::String &section, const Common::String &key, bool defaultValue) const;

	void Set(const Common::String &section, const Common::String &key, int value);
	void Set(const Common::String &section, const Common::String &key, float value);
	void Set(const Common::String &section, const Common::String &key, bool value);

private:
	Common::INIFile mIni;
};

} // namespace GK3

#endif
