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

// Acts as a central hub for loading, caching, and managing assets.
// Provides the following key features:
//
// 1) Asset lookup through ScummVM's SearchMan: loose files (game directory, engine data archive, high-res texture pack) and
//    asset archives (Barns, mounted in SearchMan by LoadAssetArchive) are all found by name, case-insensitively.
//    SearchMan priorities decide which one wins - see the priority constants below.
//
// 2) Loading of asset archives: rather than only using loose files, assets can be bundled into archives for distribution.
//
// 3) Extracting assets from archives: if an asset exists in a loaded archive, it can be dumped to the disk by name (via Common::DumpFile).
//
// 4) Load assets to C++ class representation and cache for later retrieval.
//    When an asset is loaded, it is stored in an Asset Cache. Subsequent retrievals return the cached instance.
//
// 5) When loading assets, you can specify the full name with extension, or just the name.
//    If only the name is provided, an "asset name resolver" can be provided that maps asset types and cache IDs to expected extensions.
//    The system will then try to use the expected extensions to find and load the correct asset.
//
// 6) Asset unloading via scope: each asset stores a scope (Global, Scene, etc). Assets can be unloaded by scope at any time.
//
#ifndef GK3_ENGINE_ASSETS_ASSETMANAGER_H
#define GK3_ENGINE_ASSETS_ASSETMANAGER_H

#include "common/array.h"
#include "common/stream.h"
#include "common/str.h"

#include "gk3/Engine/Assets/Asset.h"
#include "gk3/Engine/Assets/AssetCache.h"
#include "gk3/Engine/Assets/AssetNameResolver.h"
#include "gk3/Engine/Platform/FileSystem.h"
#include "gk3/Engine/Util/StringUtil.h"

// Helper struct used when extracting an asset.
namespace GK3 {

struct AssetExtractData {
	// The name of the asset being extracted.
	Common::String assetName;

	// The byte data of the asset to be extracted.
	AssetData assetData;

	// The path to extract the asset to.
	Common::String outputPath;
};

class AssetManager {
public:
	// SearchMan priorities (higher is searched first) of the sources an asset can be loaded from:
	//   10  high-res texture pack (HiResTextures folder)
	//    5  engine data archive (gk3.dat)
	//    0  loose files in the game directory
	//   -1  override Barns (override.brn, pl.brn)
	//   -2  regular Barns
	// Loose files therefore take precedence over archived assets, and override Barns over regular ones.
	static const int kOverrideBarnPriority = -1;
	static const int kBarnPriority = -2;

	void Shutdown();

	// Asset Archives
	// Mounts a Barn found in SearchMan. Among archives with the same priority, the first loaded is searched first.
	// Returns false if the Barn can't be found or read.
	bool LoadAssetArchive(const Common::String &archiveName, int priority = kBarnPriority);

	// Asset Extraction
	void SetAssetExtractor(const Common::String &extension, const Function<bool(AssetExtractData &)> &extractorFunction);
	bool ExtractAsset(const Common::String &assetName, const Common::String &outputDirectory = "") const;
	void ExtractAssets(const Common::String &search, const Common::String &outputDirectory = "");

	// Asset Loading/Unloading
	void SetAssetNameResolver(const AssetNameResolver &resolver) { mAssetNameResolver = resolver; }
	void SetAssetOnLoadProcessor(const Common::String &extension, const Function<void(AssetData &)> &processorFunction);
	template<typename T>
	T *LoadAsset(const Common::String &name, AssetScope scope = AssetScope::Global, const Common::String &assetCacheId = "");
	template<typename T>
	T *LoadAsset(const Common::String &name, AssetScope scope, AssetCache<T> *cache);
	template<typename T>
	void TrackAsset(T *asset, AssetScope scope = AssetScope::Global, const Common::String &assetCacheId = "");
	template<typename T>
	const string_map_ci<T *> &GetAssets(const Common::String &assetCacheId = "");
	void UnloadAssets(AssetScope scope);

private:
	// Names under which asset archives are mounted in SearchMan. SearchMan owns the archives.
	Common::Array<Common::String> mArchiveNames;

	// Used to determine whether asset names have valid extensions, and to map certain asset types to particular extensions.
	// This is mostly important because assets are often provided without extensions - we need to figure out the full asset name to load from disk or archive!
	AssetNameResolver mAssetNameResolver;

	// Maps an asset extension to a custom extractor function.
	// Many assets can simply be written to disk byte-for-byte. But some can require custom processing.
	string_map_ci<Function<bool(AssetExtractData &)>> mAssetExtractorsByExtension;

	// Maps an asset extension to a custom processor function that executes when the asset is loaded.
	// Most assets can just be loaded as-is, but on rare occasion additional conditional processing is needed.
	string_map_ci<Function<void(AssetData &)>> mAssetOnLoadProcessorsByExtension;

	bool ExtractAsset(const Common::String &assetName, Common::SeekableReadStream *stream, const Common::String &outputDirectory) const;
	uint8_t *CreateAssetBuffer(const Common::String &assetName, uint32_t &outBufferSize) const;
	template<typename T>
	T *LoadAssetInternal(const Common::String &name, AssetScope scope, AssetCache<T> *cache);
};

extern AssetManager *gAssetManager;

template<typename T>
T *AssetManager::LoadAsset(const Common::String &name, AssetScope scope, const Common::String &assetCacheId) {
	// We can quickly early out if no name is provided.
	if (name.empty()) {
		return nullptr;
	}

	// Get asset cache for this asset type and provided cache ID.
	AssetCache<T> *assetCache = nullptr;
	if (scope != AssetScope::Manual) {
		assetCache = AssetCache<T>::Get(assetCacheId);
	}

	// Pass on to LoadAsset with a cache pointer.
	return LoadAsset(name, scope, assetCache);
}

template<typename T>
T *AssetManager::LoadAsset(const Common::String &name, AssetScope scope, AssetCache<T> *cache) {
	// We can quickly early out if no name is provided.
	if (name.empty()) {
		return nullptr;
	}

	// If the asset name already has a valid extension, assume the caller knows what they're doing.
	// Just load the asset with that name, as-is.
	if (mAssetNameResolver.HasValidExtension(name)) {
		return LoadAssetInternal<T>(name, scope, cache);
	} else {
		// The asset name doesn't have an extension. But one is likely needed to load the asset from disk.
		// So we need to guess the extension, based on the type extensions registered in the asset name resolver.
		for (const Common::String &extension : mAssetNameResolver.GetTypeExtensions<T>(cache != nullptr ? cache->GetId() : "")) {
			// Attempt to load the asset using this extension. If it works, the result will be non-null.
			T *asset = LoadAssetInternal<T>(name + extension, scope, cache);
			if (asset != nullptr) {
				return asset;
			}
		}

		// Worst case, this could be an asset with a non-standard extension or no extension at all.
		// Try to load just using the passed in name as-is.
		return LoadAssetInternal<T>(name, scope, cache);
	}
}

template<typename T>
void AssetManager::TrackAsset(T *asset, AssetScope scope, const Common::String &assetCacheId) {
	// Get asset cache for this asset type and provided cache ID.
	AssetCache<T> *assetCache = nullptr;
	if (scope != AssetScope::Manual) {
		assetCache = AssetCache<T>::Get(assetCacheId);
	}

	// Make sure asset matches desired scope.
	asset->SetScope(scope);

	// Add asset to the asset cache.
	assetCache->SetAsset(asset->GetName(), asset);
}

template<typename T>
const string_map_ci<T *> &AssetManager::GetAssets(const Common::String &assetCacheId) {
	return AssetCache<T>::Get(assetCacheId)->GetAssets();
}

template<typename T>
inline T *AssetManager::LoadAssetInternal(const Common::String &name, AssetScope scope, AssetCache<T> *cache) {
	// If already present in cache, return existing asset right away.
	if (cache != nullptr && scope != AssetScope::Manual) {
		T *cachedAsset = cache->GetAsset(name);
		if (cachedAsset != nullptr) {
			// One caveat: if the cached asset has a narrower scope than what's being requested, we must PROMOTE the scope.
			// For example, a cached asset with SCENE scope being requested at GLOBAL scope must convert to GLOBAL scope.
			if (cachedAsset->GetScope() == AssetScope::Scene && scope == AssetScope::Global) {
				cachedAsset->SetScope(AssetScope::Global);
			}
			return cachedAsset;
		}
	}

	// Create buffer containing this asset's data. If this fails, the asset doesn't exist, so we can't load it.
	AssetData assetData;
	assetData.bytes.reset(CreateAssetBuffer(name, assetData.length));
	if (assetData.bytes == nullptr) {
		return nullptr;
	}

	// Execute any "on load" processors for this asset extension.
	auto it = mAssetOnLoadProcessorsByExtension.find(Path::GetExtension(name, true));
	if (it != mAssetOnLoadProcessorsByExtension.end()) {
		it->_value(assetData);
	}

	// Create asset from asset buffer.
	Common::String upperName = name;
	upperName.toUppercase();
	T *asset = new T(upperName, scope);

	// Add entry in cache, if we have a cache.
	if (asset != nullptr && cache != nullptr && scope != AssetScope::Manual) {
		cache->SetAsset(name, asset);
	}

	// Load the asset.
	asset->Load(assetData);
	return asset;
}

} // namespace GK3

#endif
