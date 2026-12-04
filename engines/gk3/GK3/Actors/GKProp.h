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

// A "prop" is a dynamic 3D object in the scene that can animate and be interacted with.
//
#ifndef GK3_GK3_ACTORS_GKPROP_H
#define GK3_GK3_ACTORS_GKPROP_H

#include "gk3/GK3/GKObject.h"

#include <functional>

namespace GK3 {

class GAS;
class GasPlayer;
class MeshRenderer;
class Model;
class PersistState;
class SceneData;
struct SceneModel;
class VertexAnimator;
struct VertexAnimParams;

class GKProp : public GKObject
{
    TYPEINFO_SUB(GKProp, GKObject);
public:
    GKProp();
    GKProp(Model* model);
    GKProp(const SceneModel& modelDef);

    void Init(const SceneData& sceneData);

    void StartFidget(GAS* gas);
    void StartFidget();
    void StopFidget(std::function<void()> callback = nullptr);

    void StartAnimation(VertexAnimParams& animParams) override;
    void SampleAnimation(VertexAnimParams& animParams, int frame) override;
    void StopAnimation(VertexAnimation* anim = nullptr) override;
    MeshRenderer* GetMeshRenderer() const override { return mMeshRenderer; }
    AABB GetAABB() const override;

private:
    // The prop's mesh renderer.
    MeshRenderer* mMeshRenderer = nullptr;

    // Props can animate.
    VertexAnimator* mVertexAnimator = nullptr;

    // Autoscripts can drive animation on "GAS Props".
    GasPlayer* mGasPlayer = nullptr;

    // If this is a "GAS Prop," the gas being used/played.
    GAS* mFidgetGas = nullptr;

    void OnVertexAnimationStop();
};

} // namespace GK3

#endif
