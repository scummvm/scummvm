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

#include "gk3/Engine/Assets/AssetNameResolver.h"

#include "gk3/Engine/Platform/FileSystem.h"

namespace GK3 {

bool AssetNameResolver::HasValidExtension(const std::string& assetName) const
{
    // If an override function is provided, use that.
    if(mHasValidExtensionOverride != nullptr)
    {
        return mHasValidExtensionOverride(assetName);
    }

    // By default, consider any extension as valid.
    return Path::HasExtension(assetName);
}

void AssetNameResolver::AddTypeExtension(TypeId typeId, const std::string& extension, const std::string& assetCacheId)
{
    // The extension can't be empty.
    if(extension.empty()) { return; }

    // Make sure the extension includes the leading period.
    if(extension.front() == '.')
    {
        mExpectedAssetExtensionsByType[typeId][assetCacheId].emplace_back(extension);
    }
    else
    {
        mExpectedAssetExtensionsByType[typeId][assetCacheId].emplace_back(extension);
    }
}

const std::vector<std::string>& AssetNameResolver::GetTypeExtensions(TypeId typeId, const std::string& assetCacheId)
{
    // Get and return by type/cacheId.
    // This *can* create new empty entries if nothing existed previously. But probably OK, not going to lose much memory here.
    return mExpectedAssetExtensionsByType[typeId][assetCacheId];
}

} // namespace GK3
