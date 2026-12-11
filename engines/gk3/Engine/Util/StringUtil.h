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

// "Add ons" to Common::String.
// A bunch of handy utility functions that you wish were just built-in!
//
#ifndef GK3_ENGINE_UTIL_STRINGUTIL_H
#define GK3_ENGINE_UTIL_STRINGUTIL_H

#include "common/hash-str.h"
#include "common/hashmap.h"
#include "common/str.h"

namespace GK3 {

namespace StringUtil {

inline void TrimComment(Common::String &str) {
	// Trims any comment from trailing part of string.
	size_t found = str.find("//");
	if (found != Common::String::npos) {
		str.erase(found);
	}
}

inline void RemoveAll(Common::String &str, char remove) {
	char *out = str.begin();
	for (const char *in = out; in != str.end(); ++in) {
		if (*in != remove) {
			*out++ = *in;
		}
	}
	uint32 newSize = static_cast<uint32>(out - str.begin());
	if (newSize < str.size()) {
		str.erase(newSize);
	}
}

inline void RemoveQuotes(Common::String &str) {
	// Remove any whitespace on left/right.
	str.trim();
	if (str.empty()) {
		return;
	}

	// Check if first char is a quote, and remove if so.
	if (str[0] == '"') {
		str.deleteChar(0);
	}
	if (str.empty()) {
		return;
	}

	// Check if last char is a quote, and remove if so.
	if (str[str.size() - 1] == '"') {
		str.deleteLastChar();
	}
}

inline void SanitizeLine(Common::String &str) {
	// Get rid of anything after a comment, then trim whitespace (including any Windows carriage return) at front or back.
	TrimComment(str);
	str.trim();
}

inline Common::String Unescape(const Common::String &str) {
	// If the text of an input file contains "Hello\n", C's getline will interpret this as "Hello\\n".
	// In other words, the text-based \n is "escaped" so that it represents the text "\n" and not the newline control character.

	// However, in some cases, such as loc text, we may INTEND for the "\n" in the text to be used as a control character!
	// In that case, we must "unescape" the control character: detect the characters '\\' and 'n' in sequence and convert to a single '\n' char.
	Common::String out;
	for (size_t i = 0; i < str.size(); ++i) {
		if (str[i] == '\\' && i + 1 < str.size() && str[i + 1] == 'n') {
			out.push_back('\n');
			++i; // skip past 'n'
		} else if (str[i] == '\\' && i + 1 < str.size() && str[i + 1] == 't') {
			out.push_back(' '); // for now, just treat a tab control character as a space.
			++i;                // skip past 't'
		} else {
			// Any other backslash is just a backslash (e.g. in a path).
			out.push_back(str[i]);
		}
	}
	return out;
}

inline bool ToBool(const Common::String &str) {
	// True is "on" or "yes" or "true".
	// Anything is false.
	return str.equalsIgnoreCase("on") || str.equalsIgnoreCase("yes") || str.equalsIgnoreCase("true");
}

inline int ToInt(const Common::String &str) {
	return atoi(str.c_str());
}

inline float ToFloat(const Common::String &str) {
	return static_cast<float>(atof(str.c_str()));
}

} // namespace StringUtil

// Case-insensitive map with string key.
template<typename T>
using string_map_ci = Common::HashMap<Common::String, T, Common::IgnoreCase_Hash, Common::IgnoreCase_EqualTo>;

// Case-insensitive string set: membership is the presence of the key.
using string_set_ci = Common::HashMap<Common::String, bool, Common::IgnoreCase_Hash, Common::IgnoreCase_EqualTo>;

} // namespace GK3

#endif
