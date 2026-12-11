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

// Describes the game data being used for this run of the game.
// Under ScummVM, the data directory and its locale are determined by the detected game variant (language).
//
#ifndef GK3_GK3_DATAHELPER_H
#define GK3_GK3_DATAHELPER_H

#include "common/str.h"

namespace GK3 {

struct DataDirectory {
	// The SearchMan sub-path containing the game data. Empty because the game directory
	// (and its Data folder) are added to SearchMan directly by ScummVM.
	Common::String path;

	// The localization name for this data (ISO 639 code: en, fr, it, de, es, pt, ru, pl).
	Common::String localeName;

	// The localization prefix for this data (E, F, I, G, S).
	char localePrefix;
};

namespace DataHelper {
// Gets the data directory info for the language of the detected game. Always succeeds.
bool GetDataDirectoryToUse(DataDirectory &dataDirectory);
} // namespace DataHelper

} // namespace GK3

#endif
