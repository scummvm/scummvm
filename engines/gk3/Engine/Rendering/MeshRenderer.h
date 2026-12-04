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

// Component for rendering meshes.
//
#ifndef GK3_ENGINE_RENDERING_MESHRENDERER_H
#define GK3_ENGINE_RENDERING_MESHRENDERER_H

#include "gk3/Engine/ObjectModel/Component.h"

#include <bitset>
#include <vector>

#include "AABB.h"
#include "gk3/Engine/Rendering/Material.h"
#include "gk3/Engine/Rendering/Mesh.h" // Including MeshRenderer.h usually means you also need Mesh.h

namespace GK3 {

class Model;
class Ray;
struct RaycastHit;
class Texture;

class MeshRenderer : public Component
{
    TYPEINFO_SUB(MeshRenderer, Component);
public:
    MeshRenderer(Actor* actor);
    ~MeshRenderer();

    void Render(bool opaque = true, bool translucent = true);

    void SetShader(Shader* shader) { mShader = shader; }

    void SetModel(Model* model);
    Model* GetModel() const { return mModel; }
    std::string GetModelName() const;

    void SetMesh(Mesh* mesh);
    void AddMesh(Mesh* mesh);
    const std::vector<Mesh*>& GetMeshes() const { return mMeshes; }
    Mesh* GetMesh(int index) const;

    void SetMaterial(int index, const Material& material);
    Material* GetMaterial(int index);
    Material* GetMaterial(int meshIndex, int submeshIndex);
    std::vector<Material>& GetMaterials() { return mMaterials; }

    void SetVisibility(int meshIndex, int submeshIndex, bool visible);

    bool Raycast(const Ray& ray, RaycastHit& hitInfo);

    AABB GetAABB() const;
    void DebugDrawAABBs(const Color32& color = Color32::White, const Color32& meshColor = Color32(255, 255, 132));

private:
    // A model, if any was specified.
    // NOT used for rendering (meshes are used directly). But can be helpful to keep around.
    Model* mModel = nullptr;

    // If defined, a shader to use when creating materials.
    // If not defined, the default shader is used (3D-Tex-Unlit).
    Shader* mShader = Material::sDefaultShader;

    // A mesh component can render one or more meshes.
    // If more than one is specified, they will be rendered in order.
    std::vector<Mesh*> mMeshes;

    // A material describes how to render a mesh.
    // Each mesh *must have* a material!
    // If a mesh has multiple submeshes, each submesh *must have* a material!
    std::vector<Material> mMaterials;

    // Visibility toggles for individual submeshes. Since bitsets are false by default, a true value means the submesh is invisible.
    // Would we ever have more than 64 total submeshes? Guess we'll find out! Should take up 8 bytes per MeshRenderer.
    static const int kMaxSubmeshes = 64;
    std::bitset<kMaxSubmeshes> mSubmeshInvisible;

    int GetIndexFromMeshSubmeshIndexes(int meshIndex, int submeshIndex);
};

} // namespace GK3

#endif
