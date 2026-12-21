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

#include "common/file.h"

#include "ngi/adv/anigames/profile.h"

namespace NGI {

namespace AniGames {

ProfileFile::ProfileFile() {
	allowNonEnglishCharacters();
	suppressValuelessLineWarning();
}

bool ProfileFile::load(const Common::Path &path) {
	Common::File file;

	clear();

	if (!file.open(path))
		return false;

	loadFromStream(file);

	return true;
}

Common::String ProfileFile::line(const KeyValue &keyValue) {
	return keyValue.value.empty() ? keyValue.key : keyValue.key + "=" + keyValue.value;
}

} // End of namespace AniGames

} // End of namespace NGI
