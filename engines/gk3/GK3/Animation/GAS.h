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

// A "G-Engine Auto Script". These are basic text-based logic trees
// that usually handle playing of animations.
//
// They are read into an in-memory format (this class) and used as input to
// a "player" or "executor" for the script.
//
#ifndef GK3_GK3_ANIMATION_GAS_H
#define GK3_GK3_ANIMATION_GAS_H

#include "gk3/Engine/Assets/Asset.h"

#include <string>
#include <vector>

namespace GK3 {

struct GasNode;

class GAS : public Asset
{
    TYPEINFO_SUB(GAS, Asset);
public:
    GAS(const std::string& name, AssetScope scope) : Asset(name, scope) { }
    ~GAS();

    void Load(AssetData& data);

    GasNode* GetNode(int index) { return mNodes[index]; }
    int GetNodeCount() { return (int)mNodes.size(); }

private:
    std::vector<GasNode*> mNodes;
};

} // namespace GK3

#endif
