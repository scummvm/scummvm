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

#include "gk3/GK3/Actions/VerbManager.h"

#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/Engine/UI/Cursor.h"
#include "gk3/Engine/IO/Ini/IniReader.h"
#include "gk3/Engine/Util/Loader.h"
#include "gk3/Engine/Assets/TextAsset.h"
#include "gk3/Engine/Rendering/Texture.h"

namespace GK3 {

float VerbIcon::GetWidth() const {
	uint32_t width = 0;
	if (upTexture != nullptr) {
		width = upTexture->GetWidth();
	} else if (downTexture != nullptr) {
		width = downTexture->GetWidth();
	} else if (hoverTexture != nullptr) {
		width = hoverTexture->GetWidth();
	} else if (disableTexture != nullptr) {
		width = disableTexture->GetWidth();
	}
	return static_cast<float>(width);
}

VerbManager *gVerbManager = nullptr;

void VerbManager::Init() {
	Loader::Load([this]() {
		// Get VERBS text file.
		TextAsset *text = gAssetManager->LoadAsset<TextAsset>("VERBS.TXT", AssetScope::Manual);

		// Pass that along to INI parser, since it is plain text and in INI format.
		IniReader parser(text->GetText(), text->GetTextLength());
		parser.ReadAll();

		// Everything is contained within the "VERBS" section.
		// There's only one section in the whole file.
		IniSection section = parser.GetSection("VERBS");

		// Each line is a single button icon declaration.
		// Format is: KEYWORD, up=, down=, hover=, disable=, type
		for (auto &line : section.lines) {
			IniKeyValue &entry = line.entries.front();

			// These values will be filled in with remaining entry keys.
			Texture *upTexture = nullptr;
			Texture *downTexture = nullptr;
			Texture *hoverTexture = nullptr;
			Texture *disableTexture = nullptr;
			Cursor *cursor = nullptr;

			// By default, the type of each button is a verb.
			// However, if the keyword "inventory" or "topic" are used, the button is put in those maps instead.
			// This is why I bother using a pointer to a map here!
			string_map_ci<VerbIcon> *map = &mVerbs;

			// The remaining values are all optional.
			// If a value isn't present, the above defaults are used.
			for (size_t i = 1; i < line.entries.size(); ++i) {
				IniKeyValue &keyValuePair = line.entries[i];
				if (keyValuePair.key.equalsIgnoreCase("up")) {
					upTexture = gAssetManager->LoadAsset<Texture>(keyValuePair.value);
				} else if (keyValuePair.key.equalsIgnoreCase("down")) {
					downTexture = gAssetManager->LoadAsset<Texture>(keyValuePair.value);
				} else if (keyValuePair.key.equalsIgnoreCase("hover")) {
					hoverTexture = gAssetManager->LoadAsset<Texture>(keyValuePair.value);
				} else if (keyValuePair.key.equalsIgnoreCase("disable")) {
					disableTexture = gAssetManager->LoadAsset<Texture>(keyValuePair.value);
				} else if (keyValuePair.key.equalsIgnoreCase("cursor")) {
					cursor = gAssetManager->LoadAsset<Cursor>(keyValuePair.value);
				} else if (keyValuePair.key.equalsIgnoreCase("type")) {
					if (keyValuePair.value.equalsIgnoreCase("inventory")) {
						map = &mInventoryItems;
					} else if (keyValuePair.value.equalsIgnoreCase("topic") ||
							   keyValuePair.value.equalsIgnoreCase("RecurringTopic"))
					// keyValuePair.value.equalsIgnoreCase("chat"))
					{
						map = &mTopics;
					}
				}
			}

			// As long as any texture was set, we'll save this one.
			if (upTexture != nullptr || downTexture != nullptr ||
				hoverTexture != nullptr || disableTexture != nullptr || cursor != nullptr) {
				VerbIcon verbIcon;
				verbIcon.upTexture = upTexture;
				verbIcon.downTexture = downTexture;
				verbIcon.hoverTexture = hoverTexture;
				verbIcon.disableTexture = disableTexture;
				verbIcon.cursor = cursor;

				// Save one of these as the default icon.
				// "Question mark" seems like as good as any!
				if (entry.key.equalsIgnoreCase("QUESTION")) {
					mDefaultIcon = verbIcon;
				}

				// Insert mapping from keyword to the button icons.
				(*map)[entry.key] = verbIcon;
			}
		}

		// Done with this asset.
		delete text;
	});
}

VerbIcon &VerbManager::GetInventoryIcon(const Common::String &noun) {
	auto it = mInventoryItems.find(noun);
	if (it != mInventoryItems.end()) {
		return it->_value;
	} else {
		return mDefaultIcon;
	}
}

VerbIcon &VerbManager::GetVerbIcon(const Common::String &verb) {
	auto it = mVerbs.find(verb);
	if (it != mVerbs.end()) {
		return it->_value;
	} else {
		return mDefaultIcon;
	}
}

VerbIcon &VerbManager::GetTopicIcon(const Common::String &topic) {
	auto it = mTopics.find(topic);
	if (it != mTopics.end()) {
		return it->_value;
	} else {
		return mDefaultIcon;
	}
}

bool VerbManager::IsVerb(const Common::String &word) {
	return mVerbs.find(word) != mVerbs.end();
}

bool VerbManager::IsInventoryItem(const Common::String &word) {
	return mInventoryItems.find(word) != mInventoryItems.end();
}

bool VerbManager::IsTopic(const Common::String &word) {
	return mTopics.find(word) != mTopics.end();
}

} // namespace GK3
