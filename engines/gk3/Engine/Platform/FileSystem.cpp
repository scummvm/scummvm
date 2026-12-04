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

#include "common/file.h"
#include "common/path.h"

#include "gk3/Engine/Platform/FileSystem.h"

#include "gk3/Engine/Util/StringUtil.h"

namespace GK3 {

Common::String Path::Combine(std::initializer_list<Common::String> paths) {
	// Can't combine zero paths!
	if (paths.size() == 0) {
		return Common::String();
	}

	// Start the combined path with the first path piece.
	auto it = paths.begin();
	Common::String combined = *it;
	it++;

	// Append each path piece to the combined value.
	while (it != paths.end()) {
		// Skip empty pieces.
		if (it->empty()) {
			it++;
			continue;
		}

		// Place path separator ('/' or '\') between elements.
		// Empty check stops us from putting separators at beginning of path accidentally.
		if (!combined.empty()) {
			combined += kSeparator;
		}

		// Add path piece.
		combined += *it;

		// Move to next element.
		it++;
	}
	return combined;
}

bool Path::FindFullPath(const Common::String &fileName, const Common::String &relativeSearchPath, Common::String &outPath) {
	// SearchMan lookups are case-insensitive and treat '/' as the path separator.
	outPath = Path::Combine({relativeSearchPath, fileName});
	return Common::File::exists(Common::Path(outPath.c_str(), '/'));
}

bool Path::HasExtension(const Common::String &path, const Common::String &expectedExtension) {
	// If empty, no extension.
	if (path.empty()) {
		return false;
	}

	// Having an expected extension can actually make this easier.
	// Just make sure the path ends with the expected extension.
	if (!expectedExtension.empty()) {
		// If the expected extension includes the dot, just make sure the path ends with this extension.
		if (expectedExtension[0] == '.') {
			return path.hasSuffixIgnoreCase(expectedExtension);
		} else // expected extension doesn't include a dot
		{
			// We still need the path to end with the expected extension.
			// However, we also need to verify that the character before the expected extension is a dot in the path!
			return path.size() > expectedExtension.size() &&
				   path[path.size() - expectedExtension.size() - 1] == '.' &&
				   path.hasSuffixIgnoreCase(expectedExtension);
		}
	} else // No expected extension - we just need to verify ANY extension is present.
	{
		// Find last dot in path.
		size_t lastExtensionPos = path.findLastOf('.');

		// No period in the string? Guess we have no extension.
		if (lastExtensionPos == Common::String::npos) {
			return false;
		}

		// Need to make sure last '.' is in the last part of the path.
		// "Assets/Foo.proj/Blah" is not considered to have an extension, for example.
		size_t lastSeparatorPos = path.findLastOf(kSeparator);

		// We definitely have an extension period in the path to get here.
		// So, if no separator exists, an extension exists. Or, if last separator is before extension period, an extension exists.
		return (lastSeparatorPos == Common::String::npos || lastSeparatorPos < lastExtensionPos);
	}
}

Common::String Path::GetExtension(const Common::String &path, bool includeDot) {
	// Find last dot in path.
	size_t lastExtensionPos = path.findLastOf('.');

	// No period in the string? Guess we have no extension.
	if (lastExtensionPos == Common::String::npos) {
		return Common::String();
	}

	// Need to make sure last '.' is in the last part of the path.
	// "Assets/Foo.proj/Blah" is not considered to have an extension, for example.
	size_t lastSeparatorPos = path.findLastOf(kSeparator);
	if (lastSeparatorPos != Common::String::npos && lastSeparatorPos > lastExtensionPos) {
		return Common::String();
	}

	// Return the extension part of the path.
	if (includeDot) {
		return path.substr(lastExtensionPos);
	}
	return path.substr(lastExtensionPos + 1);
}

Common::String Path::SetExtension(const Common::String &path, const Common::String &extension) {
	// If an extension already exists, remove it.
	Common::String updatedPath = path;
	if (HasExtension(path)) {
		updatedPath = Common::Path(path, kSeparator).removeExtension().toString(kSeparator);
	}

	// Make sure the dot is present between before the extension.
	// If the passed in extension already has a dot, we don't need to do this.
	if (extension.empty() || extension[0] != '.') {
		updatedPath.push_back('.');
	}

	// Return path with extension added.
	return updatedPath + extension;
}

uint8_t *File::ReadIntoBuffer(const Common::String &filePath, uint32_t &outBufferSize) {
	// Open the file, or error if failed.
	Common::File file;
	if (!file.open(Common::Path(filePath.c_str(), '/'))) {
		outBufferSize = 0;
		return nullptr;
	}

	// Create buffer and read in data.
	// This may be a binary or text asset. But to be on the safe side, let's stick a null terminator on there.
	uint32_t size = static_cast<uint32_t>(file.size());
	uint8_t *buffer = new uint8_t[size + 1];
	uint32_t read = file.read(buffer, size);
	buffer[read] = '\0';

	// Pass out buffer size and return buffer.
	outBufferSize = read + 1;
	return buffer;
}

} // namespace GK3
