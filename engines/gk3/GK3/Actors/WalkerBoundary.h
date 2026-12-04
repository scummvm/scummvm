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

// Encapsulates logic related to determining where a walker can walk in a scene,
// the path it should take, and any debug/rendering helpers.
//
#ifndef GK3_GK3_ACTORS_WALKERBOUNDARY_H
#define GK3_GK3_ACTORS_WALKERBOUNDARY_H

#include <vector>
#include <unordered_set>

#include "gk3/Engine/Primitives/Rect.h"
#include "Vector2.h"
#include "Vector3.h"

namespace GK3 {

class PersistState;
class Texture;
class Walker;

class WalkerBoundary
{
public:
    bool FindPath(const Vector3& fromWorldPos, const Vector3& toWorldPos, std::vector<Vector3>& outPath);
    Vector3 FindNearestWalkablePosition(const Vector3& worldPos) const;

    void SetTexture(Texture* texture) { mTexture = texture; }
    Texture* GetTexture() const { return mTexture; }

    void SetSize(const Vector2& size) { mSize = size; }
    Vector2 GetSize() const { return mSize; }

    void SetOffset(const Vector2& offset) { mOffset = offset; }
    Vector2 GetOffset() const { return mOffset; }

    void SetRegionBlocked(int regionIndex, int regionBoundaryIndex, bool blocked);
    int GetRegionIndex(const Vector3& worldPos);

    void SetUnwalkableRect(const std::string& name, const Rect& worldRect);
    void ClearUnwalkableRect(const std::string& name);
    void DrawUnwalkableAreas();

    void AddWalker(Walker* walker);
    void RemoveWalker(Walker* walker);

    void OnPersist(PersistState& ps);

private:
    // The texture provides vital data about walkable areas.
    // Each pixel correlates to a spot in the scene.
    // The pixel color indicates whether a spot is walkable and how walkable.
    Texture* mTexture = nullptr;

    // Size specifies scale of the walker bounds relative to the 3D scene.
    Vector2 mSize;

    // An offset for the bottom-left of the walker bounds from the world origin.
    Vector2 mOffset;

    // Regions that are not walkable.
    // By default 255 (black areas) are not walkable. Also disallow 9/8 as they are very close to the edges and look weird to walk there!
    std::unordered_set<int> mUnwalkableRegions = { 255, 9, 8 };

    // Rectangular areas that are blocked and unwalkable.
    std::vector<std::pair<std::string, Rect>> mUnwalkableRects;

    // Walkers to be considerate of when calculating paths.
    // In a scene with other walkers, we want to calculate paths that don't walk through other walkers.
    std::vector<Walker*> mWalkers;

    // The pathfinding grids are quite dense, and we can save some time by skipping over some nodes in the grid.
    // This value starts higher, but is cut in half when we can't find a path.
    int mPathfindingNodeSkip = 4;

    bool IsWorldPosWalkable(const Vector3& worldPos) const;
    bool IsTexturePosWalkable(const Vector2& texturePos) const;

    Vector2 WorldPosToTexturePos(const Vector3& worldPos) const;
    Vector3 TexturePosToWorldPos(Vector2 texturePos) const;

    int GetRegionForTexturePos(const Vector2& texturePos) const;

    Vector2 FindNearestWalkableTexturePosToWorldPos(const Vector3& worldPos) const;

    bool FindPathBFS(const Vector2& start, const Vector2& goal, std::vector<Vector2>& outPath, int nodeSkipInterval = 1) const;
    bool FindPathAStar(const Vector2& start, const Vector2& goal, std::vector<Vector2>& outPath) const;
};

} // namespace GK3

#endif
