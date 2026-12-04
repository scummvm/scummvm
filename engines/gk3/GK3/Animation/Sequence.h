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

// An animation sequence specifies a list of things to play in sequence:
// 1) A list of animations (.ANM), to be played in sequence.
// 2) A list of textures (.BMP), to be played in sequence.
// 3) A single texture (.BMP) containing multiple animation frames (like cursors).
//
// GK3 doesn't have very many of these, and they aren't referenced in Sheep logic, SIFs, NVCs, etc.
// In the original game, animated cursors use these under the hood, as well as the animated text on timeblock screens.
// An "animation sequencer" was used to determine which frame to use.
//
// In G-Engine, I'll use the data in these, but otherwise they don't do much!
//
// On disk, these assets have a .SEQ extension.
//
#ifndef GK3_GK3_ANIMATION_SEQUENCE_H
#define GK3_GK3_ANIMATION_SEQUENCE_H

#include "gk3/Engine/Assets/Asset.h"

#include <vector>

namespace GK3 {

class Texture;

class Sequence : public Asset
{
    TYPEINFO_SUB(Sequence, Asset);
public:
    Sequence(const std::string& name, AssetScope scope) : Asset(name, scope) { }
    void Load(AssetData& data);

    int GetFramesPerSecond() const { return mFramesPerSecond; }

    int GetTextureCount() { return mTextures.size(); }
    Texture* GetTexture(uint32_t index) { return (index < mTextures.size()) ? mTextures[index] : nullptr; }

private:
    int mFramesPerSecond = 15;
    std::vector<Texture*> mTextures;
};

} // namespace GK3

#endif
