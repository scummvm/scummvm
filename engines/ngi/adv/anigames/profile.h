/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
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

#ifndef NGI_ANIGAMES_PROFILE_H
#define NGI_ANIGAMES_PROFILE_H

#include "common/formats/ini-file.h"
#include "common/path.h"
#include "common/str.h"

namespace NGI {

namespace AniGames {

// A profile file of Windows: names in any letters, a line without a value is fine
class ProfileFile : public Common::INIFile {
public:
	ProfileFile();

	// false when the file is not there; a bad line ends the read, the sections before it stay
	bool load(const Common::Path &path);
	// the line of a key as it stands in the file: "key", or "key=value" for a key with a value
	static Common::String line(const KeyValue &keyValue);
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
