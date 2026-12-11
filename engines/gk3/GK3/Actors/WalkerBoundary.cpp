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

#include "gk3/GK3/Actors/WalkerBoundary.h"

#include "gk3/Engine/ObjectModel/Actor.h"
#include "gk3/Engine/Debug.h"
#include "gk3/Engine/Math/MathUtil.h"
#include "gk3/Engine/Persistence/PersistState.h"
#include "gk3/Engine/Rendering/Texture.h"
#include "gk3/GK3/Actors/Walker.h"

namespace GK3 {

namespace {
void MoveToward(Math::Vector2d &current, const Math::Vector2d &end) {
	// Move current toward end, one unit at a time.
	if (current.getX() < end.getX()) {
		current.setX(current.getX() + 1);
	} else if (current.getX() > end.getX()) {
		current.setX(current.getX() - 1);
	}
	if (current.getY() < end.getY()) {
		current.setY(current.getY() + 1);
	} else if (current.getY() > end.getY()) {
		current.setY(current.getY() - 1);
	}
}
} // namespace

WalkerBoundary::WalkerBoundary() {
	// By default 255 (black areas) are not walkable. Also disallow 9/8 as they are very close to the edges and look weird to walk there!
	mUnwalkableRegions[255] = true;
	mUnwalkableRegions[9] = true;
	mUnwalkableRegions[8] = true;
}

bool WalkerBoundary::FindPath(const Math::Vector3d &fromWorldPos, const Math::Vector3d &toWorldPos, Common::Array<Math::Vector3d> &outPath) {
	// Make sure path vector is empty.
	outPath.clear();

	// Pick goal position. If "to" is walkable, we can use it directly.
	// Otherwise, find the nearest walkable position to "to".
	Math::Vector2d goal;
	if (IsWorldPosWalkable(toWorldPos)) {
		goal = WorldPosToTexturePos(toWorldPos);
	} else {
		// If "to" is not walkable, we need to find nearest walkable position as our goal.
		goal = FindNearestWalkableTexturePosToWorldPos(toWorldPos);
	}

	// Pick start position. If "from" is walkable, we can use it directly.
	Math::Vector2d start;
	if (IsWorldPosWalkable(fromWorldPos)) {
		start = WorldPosToTexturePos(fromWorldPos);
	} else {
		// If "from" is not walkable, find nearest walkable and use that instead.
		// Walker will move from current (unwalkable) position to this position when it starts walking.
		start = FindNearestWalkableTexturePosToWorldPos(fromWorldPos);
	}

	// Use BFS to find a path.
	// I have implementations of both BFS and A* below - I've consistently found BFS to have better performance and results than A*.
	// In hindsight, I think this is because: a) the graph has a ton of nodes, and b) edges between nodes _aren't really_ weighted.

	// The loop here is to try using sparser graphs (and save a lot of time) if we can.
	// In a complex scene with a large walker boundary texture, the number of grid nodes is very large (170k in one case).
	// Usually, the system can successfully find a path when skipping a lot of those nodes. But worst case, we can use all nodes.
	bool foundPath = false;
	Common::Array<Math::Vector2d> path;
	while (!foundPath) {
		foundPath = FindPathBFS(start, goal, path, mPathfindingNodeSkip);
		if (!foundPath) {
			if (mPathfindingNodeSkip > 1) {
				mPathfindingNodeSkip /= 2;
			} else {
				// If skip interval is already 1, we can't get any higher fidelity - the path just doesn't exist.
				break;
			}
		}
	}

	// If a path was generated, do some conditioning on it to make it look more intelligent.
	// Note that a path can be generated, even if "foundPath" is false. In that case, the path is a "best effort" to get close to the goal.
	if (!path.empty()) {
		// Ok, we found a path, but it's probably too close to walls and such.
		// So, let's try to condition it a little bit to fix that.
		for (int i = path.size() - 1; i >= 0; --i) {
			// We should ignore the first few nodes and last few nodes when doing conditioning.
			// This is because start/end nodes are _exact_ destinations (i.e. character starts here and wants to get there - don't mess with it).
			const int kFuzzyIgnore = 1;
			if (i >= static_cast<int>(path.size()) - kFuzzyIgnore) {
				continue;
			}
			if (i < kFuzzyIgnore) {
				break;
			}

			// Palette indexes on walker boundary textures provide some indication of how "walkable" the current position is.
			// Palette index 255 (black) is completely unwalkable, and should already have been discarded by the BFS.
			// Palette indexes 127 or less are walkable, but a lower index is preferrable if available.
			// Palette indexes 128 or greater are conditionally walkable (the game can turn them on or off). But if walkable, they should be considered walkable as-is (BFS figures that out).

			// ANYWAY, here's the idea: if the current index is less than 128, see if a neighbor is a lower palette index.
			// If so, we will want to walk there instead. If no, this is a less than ideal place to walk, but at least it is walkable.
			int index = mTexture->GetPixelPaletteIndex(path[i].getX(), path[i].getY());
			if (index < 128) {
				while (true) {
					// If any up/down/left/right has a lower palette index, go there!
					if (mTexture->GetPixelPaletteIndex(path[i].getX() + 1, path[i].getY()) < index &&
						IsTexturePosWalkable(Math::Vector2d(path[i].getX() + 1, path[i].getY()))) {
						path[i].setX(path[i].getX() + 1);
					} else if (mTexture->GetPixelPaletteIndex(path[i].getX() - 1, path[i].getY()) < index &&
							   IsTexturePosWalkable(Math::Vector2d(path[i].getX() - 1, path[i].getY()))) {
						path[i].setX(path[i].getX() - 1);
					} else if (mTexture->GetPixelPaletteIndex(path[i].getX(), path[i].getY() + 1) < index &&
							   IsTexturePosWalkable(Math::Vector2d(path[i].getX(), path[i].getY() + 1))) {
						path[i].setY(path[i].getY() + 1);
					} else if (mTexture->GetPixelPaletteIndex(path[i].getX(), path[i].getY() - 1) < index &&
							   IsTexturePosWalkable(Math::Vector2d(path[i].getX(), path[i].getY() - 1))) {
						path[i].setY(path[i].getY() - 1);
					} else if (mTexture->GetPixelPaletteIndex(path[i].getX() + 1, path[i].getY() + 1) < index &&
							   IsTexturePosWalkable(Math::Vector2d(path[i].getX() + 1, path[i].getY() + 1))) {
						path[i].setX(path[i].getX() + 1);
						path[i].setY(path[i].getY() + 1);
					} else if (mTexture->GetPixelPaletteIndex(path[i].getX() + 1, path[i].getY() - 1) < index &&
							   IsTexturePosWalkable(Math::Vector2d(path[i].getX() + 1, path[i].getY() - 1))) {
						path[i].setX(path[i].getX() + 1);
						path[i].setY(path[i].getY() - 1);
					} else if (mTexture->GetPixelPaletteIndex(path[i].getX() - 1, path[i].getY() - 1) < index &&
							   IsTexturePosWalkable(Math::Vector2d(path[i].getX() - 1, path[i].getY() - 1))) {
						path[i].setX(path[i].getX() - 1);
						path[i].setY(path[i].getY() - 1);
					} else if (mTexture->GetPixelPaletteIndex(path[i].getX() - 1, path[i].getY() + 1) < index &&
							   IsTexturePosWalkable(Math::Vector2d(path[i].getX() - 1, path[i].getY() + 1))) {
						path[i].setX(path[i].getX() - 1);
						path[i].setY(path[i].getY() + 1);
					} else {
						// No neighbor is more walkable, so break out of this loop.
						break;
					}

					// Update index being considered for next run through loop.
					index = mTexture->GetPixelPaletteIndex(path[i].getX(), path[i].getY());

					// If the palette index is below some threshold, we're in an "acceptably walkable" zone, so we can stop iterating.
					if (index < 4) {
						break;
					}
				}
			}
		}

		// This is a sort of "string pulling" algorithm:
		// Given three points, if we can walk directly between the first and third point, we can get rid of the second point.
		if (path.size() > 2) {
			int startNodeIndex = 0;
			int endNodeIndex = startNodeIndex + 2;
			int erasedNodeCount = 0;

			while (endNodeIndex < static_cast<int>(path.size())) {
				Math::Vector2d current = path[startNodeIndex];
				Math::Vector2d end = path[endNodeIndex];

				bool canWalk = true;
				while (!MathUtil::AreEqual(current, end)) {
					MoveToward(current, end);

					if (!IsTexturePosWalkable(current)) {
						canWalk = false;
						break;
					} else {
						int paletteIndex = mTexture->GetPixelPaletteIndex(current.getX(), current.getY());
						if (paletteIndex > 6 && paletteIndex < 128) {
							canWalk = false;
							break;
						}
					}
				}

				if (canWalk) {
					// In this case, we erase the intermediate node.
					// "endNodeIndex" stays the same, and we try again with the next three positions in the path.
					path.erase(path.begin() + startNodeIndex + 1);
					++erasedNodeCount;
				}

				// In this case, there wasn't a straight line between start/end, so the middle node was important for the path.
				// Move up to that middle node, and do checks from there now.
				if (!canWalk) {
					++startNodeIndex;
					endNodeIndex = startNodeIndex + 2;
				} else if (erasedNodeCount > 3) // don't erase TOO many points - set a limit before moving on
				{
					++startNodeIndex;
					endNodeIndex = startNodeIndex + 2;
					erasedNodeCount = 0;
				}
			}
		}

		// Convert texture-space path to world-space path.
		for (auto &node : path) {
			outPath.push_back(TexturePosToWorldPos(node));
		}
	}

	// Whether a path was generated or not, return whether we found a path.
	// The caller can decide if the "best effort" path is worth using at all, or if the walk should just be abandoned.
	return foundPath;
}

Math::Vector3d WalkerBoundary::FindNearestWalkablePosition(const Math::Vector3d &worldPos) const {
	// Easy case: the position provided is already walkable.
	if (IsWorldPosWalkable(worldPos)) {
		return worldPos;
	}

	// Find nearest walkable position on texture, convert to world space.
	Math::Vector2d walkableTexturePos = FindNearestWalkableTexturePosToWorldPos(worldPos);
	return TexturePosToWorldPos(walkableTexturePos);
}

void WalkerBoundary::SetRegionBlocked(int regionIndex, int regionBoundaryIndex, bool blocked) {
	if (blocked) {
		mUnwalkableRegions[regionIndex] = true;
		mUnwalkableRegions[regionBoundaryIndex] = true;
	} else {
		mUnwalkableRegions.erase(regionIndex);
		mUnwalkableRegions.erase(regionBoundaryIndex);
	}
}

int WalkerBoundary::GetRegionIndex(const Math::Vector3d &worldPos) {
	return GetRegionForTexturePos(WorldPosToTexturePos(worldPos));
}

void WalkerBoundary::SetUnwalkableRect(const Common::String &name, const Rect &worldRect) {
	// If this name already exists, we'll update instead of add.
	int index = -1;
	for (size_t i = 0; i < mUnwalkableRects.size(); ++i) {
		if (mUnwalkableRects[i].first.equalsIgnoreCase(name)) {
			index = i;
			break;
		}
	}

	// Convert rect min/max to texture space.
	// The annoying thing here is that the rect's x/y correspond to x/z in world space.
	Math::Vector2d worldMin = worldRect.GetMin();
	Math::Vector2d worldMax = worldRect.GetMax();
	Math::Vector2d textureMin = WorldPosToTexturePos(Math::Vector3d(worldMin.getX(), 0.0f, worldMin.getY()));
	Math::Vector2d textureMax = WorldPosToTexturePos(Math::Vector3d(worldMax.getX(), 0.0f, worldMax.getY()));

	// Add or replace unwalkable rect.
	if (index == -1) {
		mUnwalkableRects.push_back(Common::Pair<Common::String, Rect>(name, Rect(textureMin, textureMax)));
	} else {
		mUnwalkableRects[index].second = Rect(textureMin, textureMax);
	}
}

void WalkerBoundary::ClearUnwalkableRect(const Common::String &name) {
	// Find and erase by name.
	for (size_t i = 0; i < mUnwalkableRects.size(); ++i) {
		if (mUnwalkableRects[i].first.equalsIgnoreCase(name)) {
			mUnwalkableRects.erase(mUnwalkableRects.begin() + i);
			return;
		}
	}
}

void WalkerBoundary::DrawUnwalkableAreas() {
	// Draw visualization of rectangular areas that will be pathed around.
	for (auto &entry : mUnwalkableRects) {
		Math::Vector3d worldMin = TexturePosToWorldPos(entry.second.GetMin());
		Math::Vector3d worldMax = TexturePosToWorldPos(entry.second.GetMax());
		Debug::DrawRectXZ(Rect(Math::Vector2d(worldMin.x(), worldMin.z()), Math::Vector2d(worldMax.x(), worldMax.z())), 15.0f, Color32::Orange);
	}

	// Draw visualizations of walkers who will be pathed around.
	for (Walker *walker : mWalkers) {
		Debug::DrawSphere(walker->GetOwner()->GetPosition(), 10.0f, Color32::Orange);
	}
}

void WalkerBoundary::AddWalker(Walker *walker) {
	auto it = Common::find(mWalkers.begin(), mWalkers.end(), walker);
	if (it == mWalkers.end()) {
		mWalkers.push_back(walker);
	}
}

void WalkerBoundary::RemoveWalker(Walker *walker) {
	auto it = Common::find(mWalkers.begin(), mWalkers.end(), walker);
	if (it != mWalkers.end()) {
		mWalkers.erase(it);
	}
}

void WalkerBoundary::OnPersist(PersistState &ps) {
	// The regions are persisted as a counted list of ints.
	Common::Array<int> unwalkableRegions;
	if (ps.isSaving()) {
		for (auto &entry : mUnwalkableRegions) {
			unwalkableRegions.push_back(entry._key);
		}
	}
	ps.Xfer(unwalkableRegions);
	if (ps.isLoading()) {
		mUnwalkableRegions.clear();
		for (size_t i = 0; i < unwalkableRegions.size(); ++i) {
			mUnwalkableRegions[unwalkableRegions[i]] = true;
		}
	}
	ps.Xfer(mUnwalkableRects);
}

bool WalkerBoundary::IsWorldPosWalkable(const Math::Vector3d &worldPos) const {
	// Convert to texture position and check that.
	return IsTexturePosWalkable(WorldPosToTexturePos(worldPos));
}

bool WalkerBoundary::IsTexturePosWalkable(const Math::Vector2d &texturePos) const {
	// Unwalkable if region associated with this texture pos is in the unwalkable regions set.
	if (mUnwalkableRegions.contains(GetRegionForTexturePos(texturePos))) {
		return false;
	}

	// Also unwalkable if this position is inside an unwalkable rect.
	for (auto &unwalkableRect : mUnwalkableRects) {
		if (unwalkableRect.second.Contains(texturePos)) {
			return false;
		}
	}

	// Also unwalkable if this position is too close to a walker in the scene.
	Math::Vector3d worldPos = TexturePosToWorldPos(texturePos);
	for (Walker *walker : mWalkers) {
		// Make y-pos equal so that we only consider distance on the x/z plane.
		Math::Vector3d walkerPos = walker->GetOwner()->GetPosition();
		walkerPos.y() = worldPos.y();
		float distSq = (worldPos - walkerPos).getSquareMagnitude();

		// Each walker's radius is about 10 units. There are outliers (like Chicken or Demon), but this mostly works.
		// BUT we need to factor in the radius of this walker AND myself - so we actually use 20 here!
		// TODO: If the radius differed per walker, we'd want to query the walkers and sum the radii.
		const float kCombinedRadiiSq = 20.0f * 20.0f;
		if (distSq <= kCombinedRadiiSq) {
			return false;
		}
	}

	// Looks like it's walkable!
	return true;
}

Math::Vector2d WalkerBoundary::WorldPosToTexturePos(const Math::Vector3d &worldPos) const {
	// If no texture, the end result is going to be zero.
	if (mTexture == nullptr) {
		return Math::Vector2d();
	}

	// Add walker boundary's world position offset.
	// This causes the position to be relative to the texture's origin (lower left) instead of the world origin.
	Math::Vector2d texturePos;
	texturePos.setX(worldPos.x() + mOffset.getX());
	texturePos.setY(worldPos.z() + mOffset.getY());

	// Divide position by walkable area size to get a normalized position within that area.
	// Hopefully 0-1, but could be outside those bounds. If so, not walkable.
	texturePos.setX(texturePos.getX() / mSize.getX());
	texturePos.setY(texturePos.getY() / mSize.getY());

	// Multiply by texture width/height to determine the pixel within the texture.
	texturePos.setX(texturePos.getX() * mTexture->GetWidth());
	texturePos.setY(texturePos.getY() * mTexture->GetHeight());

	// Need to flip Y because the calculated value is from lower-left of the walkable area.
	// But texture sample X/Y are from upper-left.
	texturePos.setY(mTexture->GetHeight() - texturePos.getY());

	// Texture positions are integers.
	texturePos.setX((int)texturePos.getX());
	texturePos.setY((int)texturePos.getY());
	return texturePos;
}

Math::Vector3d WalkerBoundary::TexturePosToWorldPos(Math::Vector2d texturePos) const {
	// If no texture, the end result is going to be zero.
	if (mTexture == nullptr) {
		return Math::Vector3d();
	}

	// A texture pos actually correlates to the bottom-left corner of the pixel.
	// But we want center of pixel...so let's offset before the conversion!
	texturePos.setX(texturePos.getX() + 0.5f);
	texturePos.setY(texturePos.getY() + 0.5f);

	// Flip y because texture pos is from top-left, but we need lower-left for world pos conversion.
	texturePos.setY(mTexture->GetHeight() - texturePos.getY());

	// Divide by texture width/height to get normalized position within the texture (0-1).
	Math::Vector3d worldPos;
	worldPos.x() = texturePos.getX() / mTexture->GetWidth();
	worldPos.z() = texturePos.getY() / mTexture->GetHeight();

	// Multiply by size to get unit in world space.
	worldPos.x() = worldPos.x() * mSize.getX();
	worldPos.z() = worldPos.z() * mSize.getY();

	// Subtract offset to go from "texture space" to "world space".
	worldPos.x() = worldPos.x() - mOffset.getX();
	worldPos.z() = worldPos.z() - mOffset.getY();
	return worldPos;
}

Math::Vector2d WalkerBoundary::FindNearestWalkableTexturePosToWorldPos(const Math::Vector3d &worldPos) const {
	// We need a texture.
	if (mTexture == nullptr) {
		return Math::Vector2d();
	}

	// If the passed in position is already walkable, just return that position in texture space.
	if (IsWorldPosWalkable(worldPos)) {
		return WorldPosToTexturePos(worldPos);
	}

	// Convert target position to texture position.
	Math::Vector2d targetTexturePos = WorldPosToTexturePos(worldPos);

	// Let's just brute force this for now - search O(n^2) for the nearest walkable position.
	// This can probably be more efficient based on whether target is to left/right/above/below/inside the texture.
	// But these walker boundary textures are really small, and this doesn't get called often, so this might work fine.
	Math::Vector2d nearestWalkableTexturePos;
	float nearestDistanceSq = 9999.0f;
	for (int x = 0; x < static_cast<int>(mTexture->GetWidth()); ++x) {
		for (int y = 0; y < static_cast<int>(mTexture->GetHeight()); ++y) {
			Math::Vector2d pos(x, y);
			if (IsTexturePosWalkable(pos)) {
				float distSq = (pos - targetTexturePos).getSquareMagnitude();
				if (distSq < nearestDistanceSq) {
					nearestWalkableTexturePos = pos;
					nearestDistanceSq = distSq;
				}
			}
		}
	}
	return nearestWalkableTexturePos;
}

int WalkerBoundary::GetRegionForTexturePos(const Math::Vector2d &texturePos) const {
	// If no walker texture, return zero, which is always a walkable region.
	if (mTexture == nullptr) {
		return 0;
	}

	// It position is out of bounds, use unwalkable index 255.
	if (texturePos.getX() < 0 || texturePos.getX() >= mTexture->GetWidth()) {
		return 255;
	}
	if (texturePos.getY() < 0 || texturePos.getY() >= mTexture->GetHeight()) {
		return 255;
	}

	// The region is just the palette index.
	// Palette index 0 is walkable, with indexes 1-9 indicating less and less walkable areas.
	// Palette index 255 is "unwalkable" area.
	// Palette indexes 128-254 are for special regions.
	return mTexture->GetPixelPaletteIndex(texturePos.getX(), texturePos.getY());
}

bool WalkerBoundary::FindPathBFS(const Math::Vector2d &start, const Math::Vector2d &goal, Common::Array<Math::Vector2d> &outPath, int nodeSkipInterval) const {

	// Figure out how many mBFSNodes we need for the current walker boundary texture.
	if (mTexture == nullptr) {
		return false;
	}
	uint32_t width = mTexture->GetWidth();
	uint32_t height = mTexture->GetHeight();
	uint32_t nodeCount = width * height;
	if (nodeCount == 0) {
		return false;
	}

	// Make sure node set is the right size. When entering a new scene, a resize up or down will likely be needed.
	// Note that resizing doesn't ever reduce capacity, so this will eventually be the size of the largest texture in the current play session.
	if (mBFSNodes.size() != nodeCount) {
		mBFSNodes.resize(nodeCount);
	}

	// Regardless of whether a resize occurred, we need to reset the working variables in each node.
	memset(reinterpret_cast<void *>(mBFSNodes.data()), 0, sizeof(mBFSNodes[0]) * mBFSNodes.size());

	// Make sure open set is empty.
	mBFSOpenSet.clear();

	// Make sure out path is clear.
	outPath.clear();

	// What do we mean by "fidelity"?
	// These walker graphs are very dense (1 pixel equals one node). By skipping some pixels, we get a simpler graph, and a faster algorithm.
	// A fidelity of 2 only uses every other pixel, 3 only uses every third pixel, and so on.

	// Calculate start point index, ensuring it aligns with the desired graph fidelity.
	uint32_t startX = static_cast<uint32_t>(start.getX());
	uint32_t startY = static_cast<uint32_t>(start.getY());
	if (startX % nodeSkipInterval != 0) {
		startX = startX / nodeSkipInterval * nodeSkipInterval;
	}
	if (startY % nodeSkipInterval != 0) {
		startY = startY / nodeSkipInterval * nodeSkipInterval;
	}
	size_t startIndex = static_cast<size_t>(startY * width + startX);

	// Close start node, put it on the open set.
	mBFSNodes[startIndex].closed = true;
	mBFSOpenSet.push(startIndex);

	// Cache goal index to quickly check if we reached the goal. Same idea with the fidelity here.
	uint32_t goalX = static_cast<uint32_t>(goal.getX());
	uint32_t goalY = static_cast<uint32_t>(goal.getY());
	if (goalX % nodeSkipInterval != 0) {
		goalX = goalX / nodeSkipInterval * nodeSkipInterval;
	}
	if (goalY % nodeSkipInterval != 0) {
		goalY = goalY / nodeSkipInterval * nodeSkipInterval;
	}
	size_t goalIndex = static_cast<size_t>(goalY * width + goalX);
	Math::Vector2d goalValue(goalX, goalY);

	// If start and goal are the same point, we technically found a path.
	if (startIndex == goalIndex) {
		return true;
	}

	// As we do the BFS, keep track of which node from the open set comes closest to the goal node.
	// We'll use this as a backup for generating a path if the goal node is unreachable.
	size_t closestToGoalNodeIndex = mBFSNodes.size();
	float closestToGoalDistSq = 0.0f;

	// Iterate until we either find the goal, or the open set is empty.
	Math::Vector2d neighbors[8];
	while (!mBFSOpenSet.empty()) {
		// If we find the goal, we purposely don't pop the node off the open set.
		// This is used after the while-loop to check success/failure of the search.
		size_t currentIndex = mBFSOpenSet.front();
		if (currentIndex == goalIndex) {
			break;
		}

		// Create neighbors array - including diagonals!
		Math::Vector2d currentValue(currentIndex % width, currentIndex / width);
		neighbors[0] = currentValue + Math::Vector2d(0, nodeSkipInterval);
		neighbors[1] = currentValue + Math::Vector2d(0, -nodeSkipInterval);
		neighbors[2] = currentValue + Math::Vector2d(nodeSkipInterval, 0);
		neighbors[3] = currentValue + Math::Vector2d(-nodeSkipInterval, 0);

		neighbors[4] = currentValue + Math::Vector2d(nodeSkipInterval, nodeSkipInterval);
		neighbors[5] = currentValue + Math::Vector2d(nodeSkipInterval, -nodeSkipInterval);
		neighbors[6] = currentValue + Math::Vector2d(-nodeSkipInterval, nodeSkipInterval);
		neighbors[7] = currentValue + Math::Vector2d(-nodeSkipInterval, -nodeSkipInterval);

		// If this node is closer to the goal than any node we've yet seen, save it as the closest.
		float distToGoalSq = (goalValue - currentValue).getSquareMagnitude();
		if (closestToGoalNodeIndex >= mBFSNodes.size() || distToGoalSq < closestToGoalDistSq) {
			closestToGoalDistSq = distToGoalSq;
			closestToGoalNodeIndex = currentIndex;
		}

		// See if we should add neighbors to open set.
		for (Math::Vector2d &neighbor : neighbors) {
			// Ignore any x/y that appears to be out of bounds.
			if (neighbor.getX() < 0 || neighbor.getX() >= width || neighbor.getY() < 0 || neighbor.getY() >= height) {
				continue;
			}

			// Ignore closed/explored neighbors.
			int neighborNodeIndex = static_cast<int>(neighbor.getY() * width + neighbor.getX());
			PathfindingNode &neighborNode = mBFSNodes[neighborNodeIndex];
			if (neighborNode.closed) {
				continue;
			}

			// Ignore any neighbor that is not walkable.
			// When pathing at higher skip intervals, we still need to check in-between mBFSNodes, in case they are unwalkable.
			bool walkable = true;
			Math::Vector2d checkWalkableValue = currentValue;
			while (checkWalkableValue != neighbor) {
				MoveToward(checkWalkableValue, neighbor);
				if (!IsTexturePosWalkable(checkWalkableValue)) {
					walkable = false;
					break;
				}
			}
			if (!walkable) {
				continue;
			}

			// Add to open set.
			neighborNode.parentIndex = currentIndex;
			neighborNode.closed = true;
			mBFSOpenSet.push(neighborNodeIndex);
		}

		// Done with this node - remove from open set.
		mBFSOpenSet.pop();
	}

	// If the open set is empty, it means we didn't find a path to the goal.
	// However, we can still provide an "as close as possible" path that attempts to get as close to the goal as possible.
	if (mBFSOpenSet.empty()) {
		// If no closest to goal node was identified (unlikely), then we really did find no path.
		// Return false with an empty path.
		if (closestToGoalNodeIndex >= mBFSNodes.size()) {
			return false;
		}

		// Otherwise, generate a path from the closest node back to the start.
		size_t current = closestToGoalNodeIndex;
		while (current != startIndex) {
			outPath.push_back(Math::Vector2d(current % width, current / width));
			current = mBFSNodes[current].parentIndex;
		}
		outPath.push_back(start);

		// We still return false here (didn't find a path to the goal).
		// But the caller can choose to just use the provided "close as possible" path if it makes sense to do so.
		return false;
	} else // we found a path!
	{
		// Make sure the actual goal is the first point on the path.
		outPath.push_back(goal);

		// Iterate back to start, pushing world position of each node onto our path.
		// This leaves the path with start node at back, goal node at front - caller can traverse back-to-front.
		size_t current = mBFSNodes[mBFSOpenSet.front()].parentIndex;
		while (current != startIndex) {
			outPath.push_back(Math::Vector2d(current % width, current / width));
			current = mBFSNodes[current].parentIndex;
		}

		// Make sure the actual start is the last point on the path.
		outPath.push_back(start);

		// We found a path! Noice.
		return true;
	}
}

namespace {
// The A* open set is a binary min-heap of (priority, node index), smallest first.
typedef Common::Pair<uint32_t, size_t> CostAndIndex;

bool HeapLess(const CostAndIndex &a, const CostAndIndex &b) {
	return a.first < b.first || (a.first == b.first && a.second < b.second);
}

void HeapPush(Common::Array<CostAndIndex> &heap, const CostAndIndex &value) {
	heap.push_back(value);
	size_t child = heap.size() - 1;
	while (child > 0) {
		size_t parent = (child - 1) / 2;
		if (!HeapLess(heap[child], heap[parent])) {
			break;
		}
		SWAP(heap[child], heap[parent]);
		child = parent;
	}
}

void HeapPop(Common::Array<CostAndIndex> &heap) {
	heap[0] = heap[heap.size() - 1];
	heap.pop_back();

	size_t parent = 0;
	while (true) {
		size_t left = parent * 2 + 1;
		size_t right = left + 1;
		size_t smallest = parent;
		if (left < heap.size() && HeapLess(heap[left], heap[smallest])) {
			smallest = left;
		}
		if (right < heap.size() && HeapLess(heap[right], heap[smallest])) {
			smallest = right;
		}
		if (smallest == parent) {
			break;
		}
		SWAP(heap[parent], heap[smallest]);
		parent = smallest;
	}
}
} // namespace

bool WalkerBoundary::FindPathAStar(const Math::Vector2d &start, const Math::Vector2d &goal, Common::Array<Math::Vector2d> &outPath) const {

	// Figure out how many nodes we need for the current walker boundary texture.
	uint32_t width = mTexture->GetWidth();
	uint32_t height = mTexture->GetHeight();
	uint32_t nodeCount = width * height;
	if (nodeCount == 0) {
		return false;
	}

	// Make sure node set is the right size. When entering a new scene, a resize up or down will likely be needed.
	// Note that resizing doesn't ever reduce capacity, so this will eventually be the size of the largest texture in the current play session.
	if (mAStarParents.size() != nodeCount) {
		mAStarParents.resize(nodeCount);
		mAStarG.resize(nodeCount);
		mAStarF.resize(nodeCount);
	}

	// Regardless of whether a resize occurred, we need to reset the working variables in each node.
	memset(&mAStarParents[0], 0, sizeof(mAStarParents[0]) * mAStarParents.size());
	memset(&mAStarG[0], 0, sizeof(mAStarG[0]) * mAStarG.size());
	memset(&mAStarF[0], 0, sizeof(mAStarF[0]) * mAStarF.size());

	// Make sure open set is empty.
	mAStarOpenSet.clear();

	// Cache goal index to quickly check if we reached the goal.
	size_t goalIndex = static_cast<size_t>(goal.getY() * width + goal.getX());
	bool foundPath = false;

	// Add start node.
	size_t startIndex = static_cast<size_t>(start.getY() * width + start.getX());
	HeapPush(mAStarOpenSet, CostAndIndex(0, startIndex));

	Math::Vector2d neighbors[4];
	while (!mAStarOpenSet.empty()) {
		uint32_t topPriority = mAStarOpenSet[0].first;
		size_t currentIndex = mAStarOpenSet[0].second;
		HeapPop(mAStarOpenSet);

		// If the priority for this entry doesn't match the latest priority for that index, skip it.
		// This means we updated the priority of this node at some point, so this old entry is stale and can be ignored.
		if (topPriority != mAStarF[currentIndex]) {
			continue;
		}

		// If we find the goal, break out of the loop.
		// This leaves the goal on the open set.
		if (currentIndex == goalIndex) {
			foundPath = true;
			break;
		}

		// Create neighbors array - including diagonals!
		Math::Vector2d currentValue(currentIndex % width, currentIndex / width);
		neighbors[0] = currentValue + Math::Vector2d(0, 1);
		neighbors[1] = currentValue + Math::Vector2d(0, -1);
		neighbors[2] = currentValue + Math::Vector2d(1, 0);
		neighbors[3] = currentValue + Math::Vector2d(-1, 0);

		// See if we should add neighbors to open set.
		for (Math::Vector2d &neighbor : neighbors) {
			// Ignore any x/y that appears to be out of bounds.
			if (neighbor.getX() < 0 || neighbor.getX() >= width || neighbor.getY() < 0 || neighbor.getY() >= height) {
				continue;
			}

			// Ignore any neighbor that is not walkable.
			if (!IsTexturePosWalkable(neighbor)) {
				continue;
			}

			// The new cost for this node is current node plus one (all edges are cost 1 in this graph).
			uint32_t newCost = mAStarG[currentIndex] + 1;

			// This node is in the closed set if it's "g" value has already been calculated.
			// One notable exception is the start index, which is always zero, but is also always in the closed set.
			int neighborIndex = static_cast<int>(neighbor.getY() * width + neighbor.getX());
			bool inClosedSet = mAStarG[neighborIndex] > 0 || static_cast<size_t>(neighborIndex) == startIndex;

			// We'll process this node if it's either a node we've never seen before, OR if the new cost is less than what we previously recorded.
			if (!inClosedSet || newCost < mAStarG[neighborIndex]) {
				// Update to new cost.
				mAStarG[neighborIndex] = newCost;

				// Calculate a new f(x) - this is the nodes priority.
				uint32_t heuristic = static_cast<uint32_t>(ABS(goal.getX() - neighbor.getX()) + ABS(goal.getY() - neighbor.getY()));
				uint32_t priority = newCost + heuristic;
				mAStarF[neighborIndex] = priority;

				// Put in open set with this priority.
				// Note that duplicate entries are possible with this approach. There might be multiple open set entries for a single node with different priorities.
				// But we catch this at the top of the while loop, and ignore stale priorities.
				HeapPush(mAStarOpenSet, CostAndIndex(priority, static_cast<size_t>(neighborIndex)));

				// Update parent of this neighbor to the current node.
				mAStarParents[neighborIndex] = currentIndex;
			}
		}
	}

	// If open set is empty, we did not find the goal. No path can be generated.
	if (!foundPath) {
		return false;
	}

	// Iterate back to start, pushing world position of each node onto our path.
	// This leaves the path with start node at back, goal node at front - caller can traverse back-to-front.
	size_t currentIndex = goalIndex;
	while (currentIndex != startIndex) {
		outPath.push_back(Math::Vector2d(currentIndex % width, currentIndex / width));
		currentIndex = mAStarParents[currentIndex];
	}
	outPath.push_back(start);

	// We found a path! Noice.
	return true;
}

} // namespace GK3
