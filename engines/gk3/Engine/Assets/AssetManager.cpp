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

#include "gk3/Engine/Assets/AssetManager.h"

#include "common/archive.h"
#include "common/file.h"
#include "common/path.h"
#include "common/ptr.h"
#include "common/str.h"

#include "gk3/Engine/Assets/BarnFile.h"
#include "gk3/Engine/Reports/ReportManager.h"
#include "gk3/Engine/Util/StringUtil.h"

namespace GK3 {

AssetManager *gAssetManager = nullptr;

namespace {
// Reads a whole stream into a new buffer. A null terminator follows the data, but isn't part of the reported size:
// this is a convenience for text assets, binary assets are unaffected.
uint8_t *ReadStreamIntoBuffer(Common::SeekableReadStream *stream, uint32_t &outBufferSize) {
	const uint32_t size = static_cast<uint32_t>(stream->size());
	Common::ScopedPtr<uint8_t, Common::ArrayDeleter<uint8_t>> buffer(new uint8_t[size + 1]);
	const uint32_t read = stream->read(buffer.get(), size);
	buffer.get()[read] = '\0';
	outBufferSize = read;
	return buffer.release();
}
} // namespace

void AssetManager::Shutdown() {
	// Unload all assets.
	UnloadAssets(AssetScope::Global);
	IAssetCache::DeleteAllCaches();

	// Unmount all loaded asset archives.
	for (const Common::String &archiveName : mArchiveNames) {
		SearchMan.remove(archiveName);
	}
	mArchiveNames.clear();
}

bool AssetManager::LoadAssetArchive(const Common::String &archiveName, int priority) {
	// Each archive is only mounted once.
	if (SearchMan.hasArchive(archiveName)) {
		return true;
	}

	// Find the archive on the disk, or fail.
	Common::ScopedPtr<BarnFile> barn(new BarnFile(Common::Path(archiveName, Path::kSeparator)));
	if (!barn->isValid()) {
		return false;
	}

	// SearchMan takes ownership and searches the archive by priority from now on.
	SearchMan.add(archiveName, barn.release(), priority);
	mArchiveNames.push_back(archiveName);
	return true;
}

void AssetManager::SetAssetExtractor(const Common::String &extension, const Function<bool(AssetExtractData &)> &extractorFunction) {
	if (extension.empty()) {
		LOG_WARNING("Empty extension passed to SetAssetExtractor.");
		return;
	}

	// Add the extractor function to the map. Make sure the extension key has a leading dot, for consistency.
	if (extension.firstChar() != '.') {
		mAssetExtractorsByExtension["." + extension] = extractorFunction;
	} else {
		mAssetExtractorsByExtension[extension] = extractorFunction;
	}
}

bool AssetManager::ExtractAsset(const Common::String &assetName, const Common::String &outputDirectory) const {
	// Extract the asset from the highest priority source it exists in.
	Common::ScopedPtr<Common::SeekableReadStream> stream(SearchMan.createReadStreamForMember(Common::Path(assetName, Path::kSeparator)));
	if (stream && ExtractAsset(assetName, stream.get(), outputDirectory)) {
		LOG_GENERIC("Extracted asset %s to \"%s\"", assetName.c_str(), (outputDirectory + assetName).c_str());
		return true;
	}

	LOG_ERROR("Could not extract asset %s", assetName.c_str());
	return false;
}

void AssetManager::ExtractAssets(const Common::String &search, const Common::String &outputDirectory) {
	// Iterate all archives and extract all assets that contain the provided search string.
	uint32_t extractCount = 0;
	for (const Common::String &archiveName : mArchiveNames) {
		Common::ArchiveMemberList members;
		SearchMan.getArchive(archiveName)->listMembers(members);
		for (const Common::ArchiveMemberPtr &member : members) {
			const Common::String assetName = member->getFileName();
			if (assetName.find(search) == Common::String::npos) {
				continue;
			}

			Common::ScopedPtr<Common::SeekableReadStream> stream(member->createReadStream());
			if (stream && ExtractAsset(assetName, stream.get(), outputDirectory)) {
				++extractCount;
			}
		}
	}
	LOG_GENERIC("Extracted %u assets matching search string %s.", extractCount, search.c_str());
}

void AssetManager::SetAssetOnLoadProcessor(const Common::String &extension, const Function<void(AssetData &)> &processorFunction) {
	if (extension.empty()) {
		LOG_WARNING("Empty extension passed to SetAssetOnLoadProcessor.");
		return;
	}

	// Add the processor function to the map. Make sure the extension key has a leading dot, for consistency.
	if (extension.firstChar() != '.') {
		mAssetOnLoadProcessorsByExtension["." + extension] = processorFunction;
	} else {
		mAssetOnLoadProcessorsByExtension[extension] = processorFunction;
	}
}

void AssetManager::UnloadAssets(AssetScope scope) {
	// Iterate all asset caches and tell them to unload assets at the given scope.
	for (auto &entry : IAssetCache::GetCachesByType()) {
		for (IAssetCache *assetCache : entry._value) {
			assetCache->UnloadAssets(scope);
		}
	}
}

bool AssetManager::ExtractAsset(const Common::String &assetName, Common::SeekableReadStream *stream, const Common::String &outputDirectory) const {
	// Create extract data struct and populate it.
	AssetExtractData extractData;
	extractData.assetName = assetName;

	// Get the raw bytes for the asset to be extracted.
	extractData.assetData.bytes.reset(ReadStreamIntoBuffer(stream, extractData.assetData.length));
	if (extractData.assetData.bytes == nullptr) {
		return false;
	}

	// Execute any "on load" processors for this asset extension.
	auto processorIt = mAssetOnLoadProcessorsByExtension.find(Path::GetExtension(assetName, true));
	if (processorIt != mAssetOnLoadProcessorsByExtension.end()) {
		processorIt->_value(extractData.assetData);
	}

	// Decide on an output path. Try to use what's provided, but fall back on the working directory.
	if (!outputDirectory.empty()) {
		extractData.outputPath = Path::Combine({outputDirectory, assetName});
	} else {
		extractData.outputPath = assetName;
	}

	// Attempt to extract the asset using a registered asset extractor.
	bool extractSucceeded = false;
	auto it = mAssetExtractorsByExtension.find(Path::GetExtension(assetName, true));
	if (it != mAssetExtractorsByExtension.end()) {
		extractSucceeded = it->_value(extractData);
	}

	// If there is no asset extractor, or if the asset extractor doesn't succeed, fall back on writing the raw bytes.
	// This works for a lot of assets - only a few need custom processing.
	if (!extractSucceeded) {
		Common::DumpFile dumpFile;
		if (dumpFile.open(Common::Path(extractData.outputPath.c_str(), '/'), true)) {
			dumpFile.write(extractData.assetData.bytes.get(), extractData.assetData.length);
			extractSucceeded = !dumpFile.err();
		}
	}
	return extractSucceeded;
}

uint8_t *AssetManager::CreateAssetBuffer(const Common::String &assetName, uint32_t &outBufferSize) const {
	// SearchMan finds the asset in loose files and archives alike, and decides which one takes precedence.
	Common::ScopedPtr<Common::SeekableReadStream> stream(SearchMan.createReadStreamForMember(Common::Path(assetName, Path::kSeparator)));
	if (!stream) {
		outBufferSize = 0;
		return nullptr;
	}
	return ReadStreamIntoBuffer(stream.get(), outBufferSize);
}

} // namespace GK3
