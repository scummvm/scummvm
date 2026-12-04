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

#include "common/str.h"
#include "common/hashmap.h"

#include "gk3/Engine/Assets/Asset.h"
#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/Engine/Reports/ReportManager.h"
#include "gk3/Engine/Util/StringUtil.h"

namespace GK3 {

class TextAsset;

class Localizer {
public:
	static void SetLocale(const Common::String &name, char prefix);
	static const Common::String &GetLocalePrefix();
	template<typename T>
	static T *LoadLocalizedAsset(const Common::String &name, AssetScope scope = AssetScope::Global, const Common::String &assetCacheId = "");

	Localizer() = default;
	explicit Localizer(const Common::String &fileName, const Common::String &sectionName = "");

	void Load(const Common::String &fileName, const Common::String &sectionName = "");

	bool HasText(const Common::String &key) const;

	// Returns the text for the key from the loaded file. If the file doesn't have it, falls back on text the original executable hard-coded.
	// If neither has it, returns the key.
	Common::String GetText(const Common::String &key) const;

private:
	// Maps a localization key to the localized text.
	string_map_ci<Common::String> mKeyToText;
};

template<typename T>
T *Localizer::LoadLocalizedAsset(const Common::String &name, AssetScope scope, const Common::String &assetCacheId) {
	T *asset = gAssetManager->LoadAsset<T>(GetLocalePrefix() + name, scope, assetCacheId);
	if (asset == nullptr) {
		LOG_WARNING("Failed to load %s%s - falling back on English (E%s).", GetLocalePrefix().c_str(), name.c_str(), name.c_str());
		asset = gAssetManager->LoadAsset<T>("E" + name, scope, assetCacheId);
		if (asset == nullptr) {
			LOG_ERROR("Failed to load localized asset %s!", name.c_str());
		}
	}
	return asset;
}

// It's possible to create many Localizer instances, but there is also one "main" localizer.
extern Localizer *gLocalizer;

} // namespace GK3

#endif
