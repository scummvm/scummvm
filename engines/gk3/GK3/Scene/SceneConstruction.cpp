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

#include "gk3/GK3/Scene/SceneConstruction.h"

#include "gk3/Engine/ObjectModel/Actor.h"
#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/Engine/Debug.h"
#include "gk3/Engine/Rendering/Mesh.h"
#include "gk3/Engine/Rendering/MeshRenderer.h"
#include "gk3/Engine/Rendering/Model.h"
#include "gk3/GK3/Scene/Scene.h"
#include "gk3/GK3/Scene/SceneData.h"
#include "gk3/GK3/Actors/WalkerBoundary.h"

namespace GK3 {

extern Mesh* quad;

void SceneConstruction::Init(Scene* scene, SceneData* sceneData)
{
    mScene = scene;
    mSceneData = sceneData;

    // Record camera bounds models for visualization purposes.
    for(auto& modelName : sceneData->GetCameraBoundsModelNames())
    {
        Model* model = gAssetManager.LoadAsset<Model>(modelName, AssetScope::Scene);
        if(model != nullptr)
        {
            mCameraBoundsModels.push_back(model);
        }
    }

    // For debugging - render walker bounds overlay on game world.
    WalkerBoundary* walkerBoundary = sceneData->GetWalkerBoundary();
    if(walkerBoundary != nullptr)
    {
        Actor* walkerBoundaryActor = new Actor("WalkerBoundaryVisualizer");
        mWalkerBoundaryActor = walkerBoundaryActor;

        MeshRenderer* walkerBoundaryMeshRenderer = walkerBoundaryActor->AddComponent<MeshRenderer>();
        walkerBoundaryMeshRenderer->SetMesh(quad);

        // Create a material to render the walker boundary.
        // Since this texture uses magenta as a legit color, set the discard color to some random color that's unlikely to appear in this visualization.
        Material m;
        m.SetDiffuseTexture(walkerBoundary->GetTexture());
        m.SetColor("gDiscardColor", Color32(100, 0, 0, 0));
        walkerBoundaryMeshRenderer->SetMaterial(0, m);

        Vector3 size = walkerBoundary->GetSize();
        size.z = 1.0f;

        Vector3 offset = walkerBoundary->GetOffset();
        offset.x = -offset.x + size.x * 0.5f;
        offset.z = -offset.y + size.y * 0.5f;
        offset.y = scene->GetFloorY(Vector3::Zero);
        offset.y += 1.0f; // Offset slightly up to avoid z-fighting with floor (in most scenes).

        walkerBoundaryActor->SetPosition(offset);
        walkerBoundaryActor->SetRotation(Quaternion(Vector3::UnitX, Math::kPiOver2));
        walkerBoundaryActor->SetScale(size);

        // Disable by default.
        walkerBoundaryActor->SetActive(false);
    }
}

void SceneConstruction::Render()
{
    // Draw camera bounds if desired.
    if(mShowCameraBounds)
    {
        for(Model* cameraBoundsModel : mCameraBoundsModels)
        {
            for(Mesh* mesh : cameraBoundsModel->GetMeshes())
            {
                // Camera bounds meshes are assumed to have a world position of (0, 0, 0). So their "local to world " is the identity.
                // As a result, drawing at "mesh to local" directly works out.
                Debug::DrawAABB(mesh->GetAABB(), Color32::Red, 0.0f, &mesh->GetMeshToLocalMatrix());
            }
        }
    }

    // Render unwalkable rects when the walker boundary visualization is active.
    if(mWalkerBoundaryActor != nullptr && mWalkerBoundaryActor->IsActive())
    {
        mSceneData->GetWalkerBoundary()->DrawUnwalkableAreas();
    }

    // Render regions if desired.
    if(mShowRegions)
    {
        for(auto& trigger : mSceneData->GetTriggers())
        {
            // Get rect center point on xz plane.
            Vector2 center = trigger->rect.GetCenter();
            Vector3 centerXZ(center.x, 0.0f, center.y);

            // Draw rect a bit above floor height.
            Debug::DrawRectXZ(trigger->rect, mScene->GetFloorY(centerXZ) + 10.0f, Color32::Green);
        }
    }
}

void SceneConstruction::SetShowWalkerBoundary(bool show)
{
    if(mWalkerBoundaryActor != nullptr)
    {
        mWalkerBoundaryActor->SetActive(show);
    }
}

bool SceneConstruction::GetShowWalkerBoundary() const
{
    return mWalkerBoundaryActor != nullptr ? mWalkerBoundaryActor->IsActive() : false;
}

} // namespace GK3
