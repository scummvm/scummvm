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

#include "common/array.h"
#include "common/hashmap.h"
#include "common/queue.h"
#include "common/str.h"

#include "gk3/Engine/Primitives/Rect.h"
#include "math/vector2d.h"
#include "math/vector3d.h"

namespace GK3 {

class PersistState;
class Texture;
class Walker;

class WalkerBoundary {
public:
	WalkerBoundary();

	bool FindPath(const Math::Vector3d &fromWorldPos, const Math::Vector3d &toWorldPos, Common::Array<Math::Vector3d> &outPath);
	Math::Vector3d FindNearestWalkablePosition(const Math::Vector3d &worldPos) const;

	void SetTexture(Texture *texture) { mTexture = texture; }
	Texture *GetTexture() const { return mTexture; }

	void SetSize(const Math::Vector2d &size) { mSize = size; }
	Math::Vector2d GetSize() const { return mSize; }

	void SetOffset(const Math::Vector2d &offset) { mOffset = offset; }
	Math::Vector2d GetOffset() const { return mOffset; }

	void SetRegionBlocked(int regionIndex, int regionBoundaryIndex, bool blocked);
	int GetRegionIndex(const Math::Vector3d &worldPos);

	void SetUnwalkableRect(const Common::String &name, const Rect &worldRect);
	void ClearUnwalkableRect(const Common::String &name);
	void DrawUnwalkableAreas();

	void AddWalker(Walker *walker);
	void RemoveWalker(Walker *walker);

	void OnPersist(PersistState &ps);

private:
	// The texture provides vital data about walkable areas.
	// Each pixel correlates to a spot in the scene.
	// The pixel color indicates whether a spot is walkable and how walkable.
	Texture *mTexture = nullptr;

	// Size specifies scale of the walker bounds relative to the 3D scene.
	Math::Vector2d mSize;

	// An offset for the bottom-left of the walker bounds from the world origin.
	Math::Vector2d mOffset;

	// Regions that are not walkable.
	// By default 255 (black areas) are not walkable. Also disallow 9/8 as they are very close to the edges and look weird to walk there!
	// Membership is key presence.
	Common::HashMap<int, bool> mUnwalkableRegions;

	// Rectangular areas that are blocked and unwalkable.
	Common::Array<Common::Pair<Common::String, Rect>> mUnwalkableRects;

	// Walkers to be considerate of when calculating paths.
	// In a scene with other walkers, we want to calculate paths that don't walk through other walkers.
	Common::Array<Walker *> mWalkers;

	// The pathfinding grids are quite dense, and we can save some time by skipping over some nodes in the grid.
	// This value starts higher, but is cut in half when we can't find a path.
	int mPathfindingNodeSkip = 4;

	// Working memory for pathfinding searches. Kept between searches to avoid reallocating large buffers every time.
	// The BFS nodes track state during search.
	struct PathfindingNode {
		// Index (in nodes list) of parent of this node.
		size_t parentIndex = 0;

		// Is this node closed/explored in the current search?
		bool closed = false;
	};
	mutable Common::Array<PathfindingNode> mBFSNodes;

	// The BFS open set. Each element is an index into the nodes array.
	mutable Common::Queue<size_t> mBFSOpenSet;

	// The A* open set, a binary min-heap ordered by (priority, node index).
	typedef Common::Pair<uint32_t, size_t> CostAndIndex;
	mutable Common::Array<CostAndIndex> mAStarOpenSet;

	// Maps each A* node index to its parent.
	mutable Common::Array<size_t> mAStarParents;

	// The g(x) cost to each A* node, and the f(x) priority for each node.
	mutable Common::Array<uint32_t> mAStarG;
	mutable Common::Array<uint32_t> mAStarF;

	bool IsWorldPosWalkable(const Math::Vector3d &worldPos) const;
	bool IsTexturePosWalkable(const Math::Vector2d &texturePos) const;

	Math::Vector2d WorldPosToTexturePos(const Math::Vector3d &worldPos) const;
	Math::Vector3d TexturePosToWorldPos(Math::Vector2d texturePos) const;

	int GetRegionForTexturePos(const Math::Vector2d &texturePos) const;

	Math::Vector2d FindNearestWalkableTexturePosToWorldPos(const Math::Vector3d &worldPos) const;

	bool FindPathBFS(const Math::Vector2d &start, const Math::Vector2d &goal, Common::Array<Math::Vector2d> &outPath, int nodeSkipInterval = 1) const;
	bool FindPathAStar(const Math::Vector2d &start, const Math::Vector2d &goal, Common::Array<Math::Vector2d> &outPath) const;
};

} // namespace GK3

#endif
