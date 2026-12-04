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

//
// FootstepManager.h
//
// Handles complexities of storing and retrieving appropriate
// footstep and footscuff sound effects based on a character's
// shoe type, current walking surface, and config file contents.
//
#ifndef GK3_GK3_ACTORS_FOOTSTEPMANAGER_H
#define GK3_GK3_ACTORS_FOOTSTEPMANAGER_H

#include <unordered_map>
#include <vector>

#include "gk3/Engine/Util/StringUtil.h"

namespace GK3 {

class Audio;

struct ShoeSounds
{
    std::string_map_ci<std::vector<Audio*>> floorTypeToFootsteps;
    std::string_map_ci<std::vector<Audio*>> floorTypeToFootscuffs;
};

class FootstepManager
{
public:
    void Init();

    Audio* GetFootstep(const std::string& shoeType, const std::string& floorTextureName);
    Audio* GetFootscuff(const std::string& shoeType, const std::string& floorTextureName);

private:
    // There's probably a more efficient way to store this stuff.
    // But let's do something simple for now.

    // Need to be able to determine a floor type from a texture name.
    std::string_map_ci<std::string> mTextureNameToFloorType;

    // Need to be able to get get audio lists by shoe type.
    std::string_map_ci<ShoeSounds> mShoeTypeToShoeSounds;
};

extern FootstepManager gFootstepManager;

} // namespace GK3

#endif
