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

// Helpers for manipulating path strings, plus read-only file access via ScummVM's SearchMan.
// All file lookups are case-insensitive and resolved relative to SearchMan (game directory, Data folder, engine data archive).
//
#ifndef GK3_ENGINE_PLATFORM_FILESYSTEM_H
#define GK3_ENGINE_PLATFORM_FILESYSTEM_H

#include "common/path.h"
#include "common/str.h"

#include "gk3/Engine/Platform/Platform.h"

namespace GK3 {

namespace Path {
// Separator used by SearchMan paths.
const char kSeparator = '/';

/**
 * Combines pieces of path together using the appropriate path separator.
 * Ex: "/Applications/GK3.app" and "Contents/Blah.png" becomes "/Applications/GK3.app/Contents/Blah.png".
 */
Common::String Combine(std::initializer_list<Common::String> paths);

/**
 * Given a filename and a relative search path, determine if a file exists in SearchMan (return value) and
 * outputs the SearchMan name (search path + file name) that can be used to open the file.
 */
bool FindFullPath(const Common::String &fileName, const Common::String &relativeSearchPath, Common::String &outPath);

/**
 * Given a file name or path, returns true if an extension is present.
 * If an expected extension is provided, only returns true if THAT SPECIFIC extension is present.
 * Any path with a "." in the last token is considered to have an extension.
 * Ex: "Assets/Data/Blah" has no extension, "Assets/Data/Blah.x" does have an extension.
 */
bool HasExtension(const Common::String &path, const Common::String &expectedExtension = "");

/**
 * Returns just the extension for the file in the path, or empty string if no extension exists.
 * If desired, can optionally include the ".", but that is excluded by default.
 * Ex: "Assets/Data/Test.png" would return "png" (or ".png" if you include the dot).
 */
Common::String GetExtension(const Common::String &path, bool includeDot = false);

/**
 * Applies an extension to the given path.
 * If an extension already exists, it is REPLACED with the desired extension.
 */
Common::String SetExtension(const Common::String &path, const Common::String &extension);

} // namespace Path

namespace File {
/**
 * Reads file contents into a buffer.
 */
uint8_t *ReadIntoBuffer(const Common::String &filePath, uint32_t &outBufferSize);
} // namespace File

} // namespace GK3

#endif
