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

// Asset names may be passed without an extension, assuming that the system will "figure it out" and load the right thing.
// For example, we might say LoadAsset<Texture>("Chessboard") and the system needs to figure out it should load "Chessboard.bmp".
//
// This class helps resolve such ambiguities by providing a way to detect if an asset has a valid extension, and if not,
// providing a way to map asset types to one or more valid extensions for that asset type.
//
#ifndef GK3_ENGINE_ASSETS_ASSETNAMERESOLVER_H
#define GK3_ENGINE_ASSETS_ASSETNAMERESOLVER_H

#include "gk3/Engine/Util/Function.h"
#include "common/str.h"
#include "common/hashmap.h"

#include "gk3/Engine/Util/StringUtil.h"
#include "gk3/Engine/RTTI/TypeId.h"

namespace GK3 {

class AssetNameResolver {
public:
	void SetHasValidExtensionCallback(const Function<bool(const Common::String &)> &callback) { mHasValidExtensionOverride = callback; }
	bool HasValidExtension(const Common::String &assetName) const;

	template<typename T>
	void AddTypeExtension(const Common::String &extension, const Common::String &assetCacheId = "") {
		AddTypeExtension(T::StaticTypeId(), extension, assetCacheId);
	}
	void AddTypeExtension(TypeId typeId, const Common::String &extension, const Common::String &assetCacheId = "");

	template<typename T>
	const Common::Array<Common::String> &GetTypeExtensions(const Common::String &assetCacheId = "") {
		return GetTypeExtensions(T::StaticTypeId(), assetCacheId);
	}
	const Common::Array<Common::String> &GetTypeExtensions(TypeId typeId, const Common::String &assetCacheId = "");

private:
	// If set, defines an alternative function for deciding if an asset name already contains a valid extension or not.
	Function<bool(const Common::String &)> mHasValidExtensionOverride = nullptr;

	// Maps an asset type (and optional subtype/cacheId) to a set of expected extensions.
	// This allows us to guess valid asset names if an extension isn't provided.
	Common::HashMap<TypeId, string_map_ci<Common::Array<Common::String>>> mExpectedAssetExtensionsByType;
};

} // namespace GK3

#endif
