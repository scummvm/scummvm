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

// Provides a mapping from localization keys to localized text.
//
#ifndef GK3_ENGINE_LOCALIZER_H
#define GK3_ENGINE_LOCALIZER_H

#include <string>
#include <unordered_map>

#include "gk3/Engine/Assets/Asset.h"
#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/Engine/Reports/ReportManager.h"
#include "gk3/Engine/Util/StringUtil.h"

namespace GK3 {

class TextAsset;

class Localizer
{
public:
    static void SetLocalePrefix(const std::string& prefix);
    static const std::string& GetLocalePrefix();
    template<typename T> static T* LoadLocalizedAsset(const std::string& name, AssetScope scope = AssetScope::Global, const std::string& assetCacheId = "");

    Localizer() = default;
    explicit Localizer(const std::string& fileName, const std::string& sectionName = "");

    void Load(const std::string& fileName, const std::string& sectionName = "");

    bool HasText(const std::string& key) const;
    std::string GetText(const std::string& key) const;

private:
    // Maps a localization key to the localized text.
    std::string_map_ci<std::string> mKeyToText;
};

template <typename T>
T* Localizer::LoadLocalizedAsset(const std::string& name, AssetScope scope, const std::string& assetCacheId)
{
    T* asset = gAssetManager.LoadAsset<T>(GetLocalePrefix() + name, scope, assetCacheId);
    if(asset == nullptr)
    {
        LOG_WARNING("Failed to load %s%s - falling back on English (E%s).", GetLocalePrefix().c_str(), name.c_str(), name.c_str());
        asset = gAssetManager.LoadAsset<T>("E" + name, scope, assetCacheId);
        if(asset == nullptr)
        {
            LOG_ERROR("Failed to load localized asset %s!", name.c_str());
        }
    }
    return asset;
}

// It's possible to create many Localizer instances, but there is also one "main" localizer.
extern Localizer gLocalizer;

} // namespace GK3

#endif
