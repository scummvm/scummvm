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

#include "gk3/Engine/Math/MathUtil.h"
#include "gk3/Engine/Primitives/PrimitiveUtil.h"
#include "gk3/Engine/Math/MatrixUtil.h"
#include "math/aabb.h"
#include "math/matrix4.h"
#include "math/vector3d.h"
#include "math/vector2d.h"
#include "gk3/Engine/Rendering/MeshRenderer.h"

#include "gk3/Engine/ObjectModel/Actor.h"
#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/Engine/Primitives/Collisions.h"
#include "gk3/Engine/Debug.h"
#include "gk3/Engine/Rendering/Model.h"
#include "math/ray.h"
#include "gk3/Engine/Rendering/Renderer.h"
#include "gk3/Engine/Rendering/Texture.h"

namespace GK3 {

TYPEINFO_INIT(MeshRenderer, Component, 13) {
	TYPEINFO_VAR(MeshRenderer, VariableType::Asset, mModel);
}

MeshRenderer::MeshRenderer(Actor *owner) : Component(owner) {
	gRenderer->AddMeshRenderer(this);
}

MeshRenderer::~MeshRenderer() {
	gRenderer->RemoveMeshRenderer(this);
}

void MeshRenderer::Render(bool opaque, bool translucent) {
	// Don't render if actor is inactive or component is disabled.
	if (!IsActiveAndEnabled() || mMaterials.empty()) {
		return;
	}

	// As we iterate & render each submesh, keep track of which submesh we are currently on.
	// This acts as an index into materials & visibility arrays.
	int submeshIndex = 0;

	// There can potentially be more submeshes than materials defined.
	// If so, any additional submeshes just use the last material.
	int maxMaterialIndex = static_cast<int>(mMaterials.size()) - 1;

	// Iterate meshes and render each in turn.
	Math::Matrix4 localToWorldMatrix = GetOwner()->GetTransform()->GetLocalToWorldMatrix();
	for (size_t i = 0; i < mMeshes.size(); i++) {
		// Mesh vertices are in "mesh space". Create matrix to convert to world space.
		Math::Matrix4 meshToWorldMatrix = localToWorldMatrix * mMeshes[i]->GetMeshToLocalMatrix();

		// Iterate each submesh.
		const Common::Array<Submesh *> &submeshes = mMeshes[i]->GetSubmeshes();
		for (size_t j = 0; j < submeshes.size(); j++) {
			// Some meshes can have quite a few submeshes, but it seems wasteful to store visible bits for ALL of them.
			// So, we'll assume if some mesh has a ton of submeshes, that only the first 64 can be invisible. Everything >64 is always visible.
			bool submeshVisible = submeshIndex >= kMaxSubmeshes || !(mSubmeshInvisible & (uint64_t(1) << submeshIndex));

			// Don't render anything if this submesh is invisible!
			if (submeshVisible) {
				int materialIndex = MIN(submeshIndex, maxMaterialIndex);
				Material &material = mMaterials[materialIndex];

				// If this is translucent, only render if want to render translucent stuff.
				// Or if this is opaque, only render if want to render opaque.
				if ((opaque && !material.IsTranslucent()) ||
					(translucent && material.IsTranslucent())) {
					// Activate material.
					material.Activate(meshToWorldMatrix);

					// Render the submesh!
					submeshes[j]->Render();

					// Draw debug axes if desired.
					if (Debug::RenderSubmeshLocalAxes()) {
						Debug::DrawAxes(meshToWorldMatrix);
					}

					/*
					// Uncomment to visualize normals.
					int vcount = submeshes[j]->GetVertexCount();
					for(int k = 0; k < vcount; ++k)
					{
						Math::Matrix4 worldToMeshMatrix = meshToWorldMatrix;
						worldToMeshMatrix.inverse();
						Math::Vector3d lightPos = MatrixUtil::TransformPoint(worldToMeshMatrix, gSceneManager->GetScene()->GetSceneData()->GetGlobalLightPosition());
						Math::Vector3d lightDir = MathUtil::Normalized(lightPos - submeshes[j]->GetVertexPosition(k));
						float dot = Math::Vector3d::dotProduct(submeshes[j]->GetVertexNormal(k), lightDir);
						Color32 color(static_cast<int>(dot * 255), 0, 0);

						Math::Vector3d pos = submeshes[j]->GetVertexPosition(k);
						pos = MatrixUtil::TransformPoint(meshToWorldMatrix, pos);

						Math::Vector3d normal = submeshes[j]->GetVertexNormal(k);
						normal = MatrixUtil::TransformNormal(meshToWorldMatrix, normal);

						Debug::DrawLine(pos, pos + normal, color);
						//Debug::DrawLine(pos, pos + lightDir, Color32::Yellow);
					}
					*/
				}
			}

			// Increase submesh index.
			++submeshIndex;
		}
	}

	// Optionally some AABB drawing.
	if (Debug::RenderAABBs()) {
		DebugDrawAABBs();
	}
}

void MeshRenderer::SetModel(Model *model) {
	mModel = model;

	// Clear any existing.
	mMeshes.clear();
	mMaterials.clear();

	// Add each mesh.
	if (model != nullptr) {
		for (auto &mesh : model->GetMeshes()) {
			AddMesh(mesh);
		}
	}
}

Common::String MeshRenderer::GetModelName() const {
	return mModel != nullptr ? mModel->GetNameNoExtension() : Common::String();
}

void MeshRenderer::SetMesh(Mesh *mesh) {
	mMeshes.clear();
	mMaterials.clear();
	AddMesh(mesh);
}

void MeshRenderer::AddMesh(Mesh *mesh) {
	// On rare occasions, GK3 meshes have no submeshes. No point in even considering these.
	if (mesh == nullptr || mesh->GetSubmeshCount() == 0) {
		return;
	}

	// Add mesh to array.
	mMeshes.push_back(mesh);

	// Create a material for each submesh.
	const Common::Array<Submesh *> &submeshes = mesh->GetSubmeshes();
	for (auto &submesh : submeshes) {
		// Generate materials for each mesh.
		Material m(mShader);

		// Load and set texture reference.
		if (!submesh->GetTextureName().empty()) {
			// The scope here would depend on whether this MeshRenderer is scene-specific or persists between scenes.
			Texture *tex = gRenderer->LoadSceneTexture(submesh->GetTextureName(), GetOwner()->IsDestroyOnLoad() ? AssetScope::Scene : AssetScope::Global);
			m.SetDiffuseTexture(tex);
		} else {
			m.SetDiffuseTexture(Texture::GetWhite());
		}

		// Set color.
		m.SetColor(submesh->GetColor());

		// Add to materials list.
		mMaterials.push_back(m);
	}
}

void MeshRenderer::SetMaterial(int index, const Material &material) {
	if (index >= 0 && index < (int)mMaterials.size()) {
		mMaterials[index] = material;
	}
}

Material *MeshRenderer::GetMaterial(int index) {
	if (index >= 0 && index < (int)mMaterials.size()) {
		return &mMaterials[index];
	}
	return nullptr;
}

Material *MeshRenderer::GetMaterial(int meshIndex, int submeshIndex) {
	if (meshIndex >= 0 && meshIndex < (int)mMeshes.size()) {
		return GetMaterial(GetIndexFromMeshSubmeshIndexes(meshIndex, submeshIndex));
	}
	return nullptr;
}

void MeshRenderer::SetVisibility(int meshIndex, int submeshIndex, bool visible) {
	int index = GetIndexFromMeshSubmeshIndexes(meshIndex, submeshIndex);
	if (index < kMaxSubmeshes) {
		if (visible) {
			mSubmeshInvisible &= ~(uint64_t(1) << index);
		} else {
			mSubmeshInvisible |= uint64_t(1) << index;
		}
	}
}

Mesh *MeshRenderer::GetMesh(int index) const {
	if (index >= 0 && index < (int)mMeshes.size()) {
		return mMeshes[index];
	}
	return nullptr;
}

bool MeshRenderer::Raycast(const Math::Ray &ray, RaycastHit &hitInfo) {
	// Ensure hit info has default t value.
	hitInfo.t = MathUtil::kFloatMax;

	// Get our local to world matrix.
	const Math::Matrix4 &localToWorldMatrix = GetOwner()->GetTransform()->GetLocalToWorldMatrix();

	// Go through each mesh and see if the ray has hit the mesh.
	for (Mesh *mesh : mMeshes) {
		// Calculate world->local space transform by creating object->local and inverting.
		Math::Matrix4 meshToWorldMatrix = localToWorldMatrix * mesh->GetMeshToLocalMatrix();
		Math::Matrix4 worldToMeshMatrix = meshToWorldMatrix;
		worldToMeshMatrix.inverse();

		// Transform the ray to object space.
		Math::Vector3d rayLocalPos = MatrixUtil::TransformPoint(worldToMeshMatrix, ray.getOrigin());
		Math::Vector3d rayLocalDir = MatrixUtil::TransformVector(worldToMeshMatrix, ray.getDirection());
		MathUtil::Normalize(rayLocalDir);
		Math::Ray localRay(rayLocalPos, rayLocalDir);

		// See if the local ray intersects the local space triangles of the mesh.
		float meshRayT = MathUtil::kFloatMax;
		int submeshIndex = -1;
		Math::Vector2d uvCoord;
		if (mesh->Raycast(localRay, meshRayT, submeshIndex, uvCoord)) {
			bool wasAHit = true;

			// The ray definitely hit a submesh of this mesh.
			// However, we should still ignore the hit IF it hit a transparent pixel on the submesh.
			// For example, if a mesh is a water surface with a leaf on it, the leaf blocks the ray, but other see-through pixels would not.
			Texture *texture = nullptr;
			if (!mMaterials.empty()) {
				int materialIndex = MIN(submeshIndex, static_cast<int>(mMaterials.size()) - 1);
				texture = mMaterials[materialIndex].GetDiffuseTexture();
			}
			if (texture != nullptr && texture->GetRenderType() != Texture::RenderType::Opaque) {
				Math::Vector2d pixelPos(uvCoord.getX() * texture->GetWidth(), uvCoord.getY() * texture->GetHeight());
				wasAHit = !texture->IsPixelTransparent(pixelPos.getX(), pixelPos.getY());
			}

			if (wasAHit) {
				// The "t" value calculated in Raycast is in mesh space, but caller probably needs it in world space.
				// So, convert "t" back to world space before returning.
				Math::Vector3d hitPoint = PrimitiveUtil::GetPoint(localRay, meshRayT);
				Math::Vector3d hitPointWorldPos = MatrixUtil::TransformPoint(meshToWorldMatrix, hitPoint);
				// Debug::DrawSphere(Sphere(hitPointWorldPos, 1.0f), Color32::Red, 1.0f);

				float worldT = (ray.getOrigin() - hitPointWorldPos).getMagnitude();
				if (worldT < hitInfo.t) {
					hitInfo.t = worldT;
				}
			}
		}
	}

	// Ray did not intersect with any part of the mesh renderer.
	return hitInfo.t < MathUtil::kFloatMax;
}

Math::AABB MeshRenderer::GetAABB() const {
	if (mMeshes.empty()) {
		return Math::AABB(Math::Vector3d(), Math::Vector3d());
	}

	// Calculate AABB that contains all meshes in the mesh renderer.
	Math::AABB toReturn;
	for (size_t i = 0; i < mMeshes.size(); ++i) {
		Math::Matrix4 meshToWorldMatrix = GetOwner()->GetTransform()->GetLocalToWorldMatrix() * mMeshes[i]->GetMeshToLocalMatrix();

		const Math::AABB &meshAABB = mMeshes[i]->GetAABB();

		// Transform all eight corners, since the box is no longer axis-aligned after rotation.
		const Math::Vector3d &mn = meshAABB.getMin();
		const Math::Vector3d &mx = meshAABB.getMax();
		for (int c = 0; c < 8; ++c) {
			Math::Vector3d corner((c & 1) ? mx.x() : mn.x(), (c & 2) ? mx.y() : mn.y(), (c & 4) ? mx.z() : mn.z());
			Math::Vector3d worldCorner = MatrixUtil::TransformPoint(meshToWorldMatrix, corner);
			if (i == 0 && c == 0) {
				toReturn = Math::AABB(worldCorner, worldCorner);
			} else {
				toReturn.expand(worldCorner);
			}
		}
	}
	return toReturn;
}

void MeshRenderer::DebugDrawAABBs(const Color32 &color, const Color32 &meshColor) {
	// The local-to-world matrix for this Actor is required for all meshes.
	Math::Matrix4 localToWorldMatrix = GetOwner()->GetTransform()->GetLocalToWorldMatrix();

	// Raycast against triangles in the mesh.
	for (auto &mesh : mMeshes) {
		// Calculate mesh->world matrix.
		Math::Matrix4 meshToWorldMatrix = localToWorldMatrix * mesh->GetMeshToLocalMatrix();

		// Debug draw the AABB.
		Debug::DrawAABB(mesh->GetAABB(), meshColor, 0.0f, &meshToWorldMatrix);
	}

	// Also draw the MeshRenderer's OVERALL AABB in a different color.
	Debug::DrawAABB(GetAABB(), color);
}

int MeshRenderer::GetIndexFromMeshSubmeshIndexes(int meshIndex, int submeshIndex) {
	// Some submesh data is stored in a 1-dimensional array (e.g. materials, visibility)
	// But we usually have a meshIndex/submeshIndex combo. We need to convert that to a 1-D index.
	int actualIndex = 0;
	for (int i = 0; i < meshIndex; ++i) {
		actualIndex += mMeshes[i]->GetSubmeshCount();
	}
	actualIndex += submeshIndex;
	return actualIndex;
}

} // namespace GK3
