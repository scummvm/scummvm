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

// GK3 stores a mapping from Noun/Verb/Topic to button icons
// in a text asset called VERBS.TXT. My guess is that it was
// initially a mapping of verbs to button icons, but eventually
// grew to also include Inventory Nouns and Conversation Topic icons.
//
// This manager just loads these assets into memory (using VERBS.TXT)
// and makes them easily accessible for other systems to access.
//
#ifndef GK3_GK3_ACTIONS_VERBMANAGER_H
#define GK3_GK3_ACTIONS_VERBMANAGER_H

#include <string>

#include "gk3/Engine/Util/StringUtil.h"

namespace GK3 {

class Texture;
class Cursor;

struct VerbIcon
{
    // Button textures for the verb.
    Texture* upTexture = nullptr;
    Texture* downTexture = nullptr;
    Texture* hoverTexture = nullptr;
    Texture* disableTexture = nullptr;

    // A cursor representing this verb.
    Cursor* cursor = nullptr;

    float GetWidth() const;
};

class VerbManager
{
public:
    void Init();

    VerbIcon& GetInventoryIcon(const std::string& noun);
    VerbIcon& GetVerbIcon(const std::string& verb);
    VerbIcon& GetTopicIcon(const std::string& topic);

    bool IsVerb(const std::string& word);
    bool IsInventoryItem(const std::string& word);
    bool IsTopic(const std::string& word);

private:
    VerbIcon mDefaultIcon;

    // Mappings from noun/verb/topic to icons.
    std::string_map_ci<VerbIcon> mInventoryItems;
    std::string_map_ci<VerbIcon> mVerbs;
    std::string_map_ci<VerbIcon> mTopics;
};

extern VerbManager gVerbManager;

} // namespace GK3

#endif
