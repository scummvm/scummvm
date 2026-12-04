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

// An animation that can be played against an actor or model.
// In-memory representation of a ".ANM" asset.
//
// Contains animation metadata, plus pointer to the animation data itself.
//
#ifndef GK3_GK3_ANIMATION_ANIMATION_H
#define GK3_GK3_ANIMATION_ANIMATION_H

#include "gk3/Engine/Assets/Asset.h"

#include <unordered_map>
#include <vector>

namespace GK3 {

struct AnimNode;
class VertexAnimation;
struct VertexAnimNode;

class Animation : public Asset
{
    TYPEINFO_SUB(Animation, Asset);
public:
    Animation(const std::string& name, AssetScope scope) : Asset(name, scope) { }
    ~Animation();

    void Load(AssetData& data);

    // Gets all anim nodes associated with a particular frame number. Null may be returned!
    // Mainly used by Animator to get frame data as needed and play/sample.
    //TODO: Might be better to move code from Animator that uses this into Animation directly.
    std::vector<AnimNode*>* GetFrame(int frameNumber);

    // Just returns all vertex anim nodes! Used for stopping an animation.
    //TODO: Again, might make sense to move code from Animator into this class.
    const std::vector<VertexAnimNode*>& GetVertexAnimNodes() const { return mVertexAnimNodes; }

    bool ContainsVertexAnimation(VertexAnimation* vertexAnim) const;

    // Finds a vertex animation, if any, that starts on the given frame for the given model.
    // Mainly used to support "anim" approach type - allows us to query what a model's position/facing will be when an animation starts.
    VertexAnimNode* GetVertexAnimationOnFrameForModel(int frameNumber, const std::string& modelName);
    VertexAnimNode* GetFirstVertexAnimationForModel(const std::string& modelName);

    // Length and duration.
    int GetFrameCount() const { return mFrameCount; }
    int GetFramesPerSecond() const { return mFramesPerSecond; }
    float GetFrameDuration() const { return 1.0f / mFramesPerSecond; }
    float GetDuration() const { return (float)mFrameCount / (float)mFramesPerSecond; }

private:
    // Number of frames in this animation.
    // Note that not every frame necessarily has data defined!
    int mFrameCount = 0;

    // Frames per second for this animation.
    // Default value "15" is taken from the defaults written to registry file.
    int mFramesPerSecond = 15;

    // Mapping of frame number to animation nodes. Each frame can have zero, one,
    // or many anim nodes representing animation events that should start on that frame.
    std::unordered_map<int, std::vector<AnimNode*>> mFrames;

    // All vertex anim nodes in the animation.
    // Kept separately because we sometimes need to iterate only over these.
    std::vector<VertexAnimNode*> mVertexAnimNodes;

    void ParseFromData(uint8_t* data, uint32_t dataLength);
};

} // namespace GK3

#endif
