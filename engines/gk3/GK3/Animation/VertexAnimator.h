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

// A component that can play vertex animations on an actor.
//
#ifndef GK3_GK3_ANIMATION_VERTEXANIMATOR_H
#define GK3_GK3_ANIMATION_VERTEXANIMATOR_H

#include "gk3/Engine/ObjectModel/Component.h"

#include <functional>

#include "gk3/GK3/Heading.h"
#include "Profiler.h" // For Stopwatch
#include "Vector3.h"

namespace GK3 {

class MeshRenderer;
class VertexAnimation;

struct VertexAnimParams
{
    // The anim to play.
    VertexAnimation* vertexAnimation = nullptr;

    // Rate to play the animation at.
    int framesPerSecond = 15;

    // Time to start the animation at.
    float startTime = 0.0f;
    //TODO: startFrame?

    // An absolute anim plays from a specific position/rotation
    // (in contrast to a "relative" anim that plays from model's last position/rotation).
    bool absolute = false;
    Vector3 absolutePosition;
    Heading absoluteHeading = Heading::None;

    // If specified, it means this anim follows a parent object's movement. Should not be set for absolute anims.
    Actor* parent = nullptr;

    // If true, animation can move associated character (kind of like "root motion").
    bool allowMove = false;

    // If true, this anim was started from an autoscript (GAS).
    bool fromAutoScript = false;

    // A callback to fire on animation stop.
    std::function<void()> stopCallback = nullptr;
};

class VertexAnimator : public Component
{
    TYPEINFO_SUB(VertexAnimator, Component);
public:
    VertexAnimator(Actor* owner);

    void Start(const VertexAnimParams& params);
    void Stop(VertexAnimation* anim = nullptr);

    void Sample(VertexAnimation* animation, int frame);

    bool IsPlaying() const { return mCurrentParams.vertexAnimation != nullptr; }
    bool IsPlayingNotAutoscript() const { return mCurrentParams.vertexAnimation != nullptr && !mCurrentParams.fromAutoScript; }

protected:
    void OnEnable() override;
    void OnDisable() override;
    void OnUpdate(float deltaTime) override;
    void OnLateUpdate(float deltaTime) override;

private:
    // The mesh renderer that will be animated.
    MeshRenderer* mMeshRenderer = nullptr;

    // Params for current animation (if any).
    // Currently running animation, FPS, stop callback, parent - all stored in here!
    VertexAnimParams mCurrentParams;

    // Timer for tracking progress on vertex animation.
    float mAnimationTimer = 0.0f;

    // Problem: GK3 assumes objects continue to animate when they are not visible. But inactive objects don't Update!
    // To work around that, we'll use this timer to track how long a VertexAnimator is disabled.
    Stopwatch mDisabledTimer;

    void TakeSample(VertexAnimation* animation, int frame);
    void TakeSample(VertexAnimation* animation, float time);
};

} // namespace GK3

#endif
