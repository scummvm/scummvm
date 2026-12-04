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

// An asset cache tracks assets already loaded into memory. We can reuse them instead of loading multiple copies.
// It also provides a list of loaded assets by type, which can be useful for profiling, optimizing, and debugging.
//
#ifndef GK3_ENGINE_ASSETS_ASSETCACHE_H
#define GK3_ENGINE_ASSETS_ASSETCACHE_H

#include "common/hashmap.h"
#include "common/array.h"

#include "gk3/Engine/Assets/Asset.h"    // AssetScope
#include "gk3/Engine/Util/StringUtil.h" // string_map_ci
#include "gk3/Engine/RTTI/TypeId.h"

// Problem: we want to track all the asset caches that exist in a static list, but templatized classes can't be put in a list (for different types of T).
// To get around this, we can have a base class (essentially just an interface) that CAN be stored in a list in a homogenous fashion.

// We want to track a map of all known asset caches. But since AssetCache is templated, we can't!
// To get around this, we utilize an empty base class (essentially an interface) that CAN be put in a map as a pointer.
namespace GK3 {

class IAssetCache {
public:
	// Tracks all known asset caches in existence, keyed by asset type.
	static Common::HashMap<TypeId, Common::Array<IAssetCache *>> &GetCachesByType();

	// Deletes all asset caches (and forgets about them). Assets themselves should be unloaded first.
	static void DeleteAllCaches();

	virtual ~IAssetCache() = default;
	virtual const Common::String &GetId() = 0;
	virtual void UnloadAssets(AssetScope scope) = 0;
};

template<typename T>
class AssetCache : public IAssetCache {
public:
	static AssetCache<T> *Get(const Common::String &id = "") {
		// Get all asset caches that exist for this type.
		// This creates a new list if the type is not yet in the map.
		Common::Array<IAssetCache *> &assetCachesForType = GetCachesByType()[T::StaticTypeId()];

		// If none yet exist, ensure that the first one is always a default cache with an empty ID.
		if (assetCachesForType.empty()) {
			assetCachesForType.push_back(new AssetCache<T>());
		}

		// Find the asset cache that matches the passed in ID.
		for (IAssetCache *assetCache : assetCachesForType) {
			if (assetCache->GetId().equalsIgnoreCase(id)) {
				return static_cast<AssetCache<T> *>(assetCache);
			}
		}

		// If none matches, we should create a new one with the desired ID.
		AssetCache<T> *newCache = new AssetCache<T>(id);
		assetCachesForType.push_back(newCache);
		return newCache;
	}

	explicit AssetCache(const Common::String &id = "") : mId(id) {
	}

	const Common::String &GetId() override { return mId; }

	T *GetAsset(const Common::String &name) {
		auto it = mAssets.find(name);
		return it != mAssets.end() ? it->_value : nullptr;
	}

	void SetAsset(const Common::String &name, T *asset) {
		mAssets[name] = asset;
	}

	void UnloadAssets(AssetScope scope) override {
		if (scope == AssetScope::Global) {
			// When unloading at global scope, we're really deleting everything and clearing the entire cache.
			for (auto &entry : mAssets) {
				delete entry._value;
			}
			mAssets.clear();
		} else {
			// Otherwise, we are picking and choosing what we want to get rid of.
			// (Common::HashMap can't erase while iterating, so gather the keys first.)
			Common::Array<Common::String> toRemove;
			for (auto &entry : mAssets) {
				if (entry._value->GetScope() == scope) {
					delete entry._value;
					toRemove.push_back(entry._key);
				}
			}
			for (const Common::String &key : toRemove) {
				mAssets.erase(key);
			}
		}
	}

	const string_map_ci<T *> &GetAssets() const { return mAssets; }

private:
	// An identifier for this asset cache.
	// Useful when multiple caches store the same asset type, but for different purposes.
	Common::String mId;

	// The assets themselves, keyed by name.
	string_map_ci<T *> mAssets;
};

} // namespace GK3

#endif
