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

#include "gk3/GK3/GKObject.h"

#include "gk3/Engine/Rendering/MeshRenderer.h"
#include "gk3/Engine/Persistence/PersistState.h"
#include "gk3/Engine/Reports/ReportManager.h"
#include "gk3/Engine/Primitives/PrimitiveUtil.h"

namespace GK3 {

TYPEINFO_INIT(GKObject, Actor, 31) {
	TYPEINFO_VAR(GKObject, VariableType::String, mNoun);
	TYPEINFO_VAR(GKObject, VariableType::String, mVerb);
}

void GKObject::SetHeading(const Heading &heading) {
	SetRotation(heading.ToQuaternion());
}

Heading GKObject::GetHeading() const {
	return Heading::FromQuaternion(GetRotation());
}

void GKObject::DumpPosition() {
	Math::Vector3d position = GetPosition();
	gReportManager->Log("Dump", Common::String::format("actor '%s' h=%s, pos=(%f,%f,%f)", GetNoun().c_str(),
													   GetHeading().ToString().c_str(), position.x(), position.y(), position.z()));
}

void GKObject::SetFixedLightingColor(const Color32 &color) {
	for (Material &material : GetMeshRenderer()->GetMaterials()) {
		// Set ambient color to exact desired color.
		material.SetColor("uAmbientColor", color);

		// When using fixed lighting, global light color doesn't factor into lighting calculation.
		// Set to black so it's effectively ignored.
		material.SetColor("uLightColor", Color32::Black);
	}
}

Math::Vector3d GKObject::GetAudioPosition() const {
	// Models in GK3 are often authored such that the "visual" position of the model does not match the world position.
	// It's usually more accurate to find the center-point of the mesh's AABB.
	MeshRenderer *meshRenderer = GetMeshRenderer();
	if (meshRenderer != nullptr) {
		return PrimitiveUtil::GetCenter(meshRenderer->GetAABB());
	} else {
		return GetWorldPosition();
	}
}

void GKObject::OnPersist(PersistState &ps) {
	// Every GKObject needs its position/rotation/scale saved. These can change during the scene.
	// I don't want to put OnPersist functions in non-GK3 classes, so that's why I get/set the transform values here.
	Math::Vector3d position = GetTransform()->GetPosition();
	ps.Xfer(position);
	GetTransform()->SetPosition(position);

	Math::Quaternion rotation = GetTransform()->GetRotation();
	ps.Xfer(rotation);
	GetTransform()->SetRotation(rotation);

	Math::Vector3d scale = GetTransform()->GetScale();
	ps.Xfer(scale);
	GetTransform()->SetScale(scale);

	// Also, the active state is an important GKObject property.
	bool active = IsActive();
	ps.Xfer(active);
	SetActive(active);

	// Any GKObject with a MeshRenderer should save some info about mesh actor position/rotation, mesh position/rotation, and submesh vertex positions.
	// For GKProps: often needed to remember mesh changes due to animations. Opening the desk drawer in Montreaux's Office, for example. Or a dirt prop after digging it with the shovel.
	// For GKActors: animations often leave the model actor in odd poses or positions. Grace climbing the wall at Montreaux's or Gabe spying in the Cemetery are two examples.
	MeshRenderer *meshRenderer = GetMeshRenderer();
	if (meshRenderer != nullptr) {
		// Particularly for GKActor, where the model actor is separate from the GKActor, saving/loading the model actor position/rotation/scale is important.
		// This technically isn't needed for GKProp, but no harm besides a bit of wasted space.
		Math::Vector3d meshPosition = meshRenderer->GetOwner()->GetTransform()->GetPosition();
		ps.Xfer(meshPosition);
		meshRenderer->GetOwner()->GetTransform()->SetPosition(meshPosition);

		Math::Quaternion meshRotation = meshRenderer->GetOwner()->GetTransform()->GetRotation();
		ps.Xfer(meshRotation);
		meshRenderer->GetOwner()->GetTransform()->SetRotation(meshRotation);

		Math::Vector3d meshScale = meshRenderer->GetOwner()->GetTransform()->GetScale();
		ps.Xfer(meshScale);
		meshRenderer->GetOwner()->GetTransform()->SetScale(meshScale);

		// TODO: May want to serialize the 3D model and make sure it matches on load.

		// Iterate and save/load each mesh.
		// TODO: May want to have safeguards against mesh count or submesh count or vertex count changing here?
		for (Mesh *mesh : meshRenderer->GetMeshes()) {
			// Save the mesh's matrix, which tracks any local movement due to animations.
			Math::Matrix4 &matrix = mesh->GetMeshToLocalMatrix();
			ps.Xfer(matrix);

			// Some animations may actually modify vertex positions, so we need to save/load those too.
			for (Submesh *submesh : mesh->GetSubmeshes()) {
				for (uint32 i = 0; i < (uint32)submesh->GetVertexCount(); ++i) {
					Math::Vector3d vertexPosition = submesh->GetVertexPosition(i);
					ps.Xfer(vertexPosition);
					submesh->SetVertexPosition(i, vertexPosition);
				}
				submesh->SetPositions(submesh->GetPositions());
			}
		}
	}
}

} // namespace GK3
