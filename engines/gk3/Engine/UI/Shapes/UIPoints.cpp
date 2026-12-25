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

#include "gk3/Engine/UI/Shapes/UIPoints.h"

#include "gk3/Engine/ObjectModel/Actor.h"
#include "gk3/Engine/Math/MathUtil.h"
#include "gk3/Engine/Rendering/Mesh.h"
#include "gk3/Engine/Rendering/ShaderCache.h"

namespace GK3 {

TYPEINFO_INIT(UIPoints, UIShapes<Math::Vector2d>, 24) {
}

UIPoints::UIPoints(Actor *owner) : UIShapes<Math::Vector2d>(owner) {
	mMaterial.SetShader(ShaderCache::GetShader("PointsAsCircles"));
	mMaterial.SetDiffuseTexture(Texture::GetWhite());

	// Points don't need this, since they use the shader parameter for resizing.
	mRegenMeshOnUIScaleChange = false;
}

void UIPoints::Render() {
	// If the UI is scaled up, the point sizes aren't affected automatically by the world transform matrix.
	// To deal with this, we can dynamically set the point size based on this UI's scale.
	// TODO: I wonder if we can do this in the vertex shader? Maybe transform point size by the world transform somehow?
	const float kDefaultPointSize = 6.0f;
	mMaterial.SetFloat("gPointSize", kDefaultPointSize * GetUIScale());

	// Render per usual.
	UIShapes<Math::Vector2d>::Render();
}

void UIPoints::GenerateMesh(const Common::Array<Math::Vector2d> &shapes, Mesh *mesh) {
	// Populate vertex positions array.
	float *positions = new float[shapes.size() * 3];
	for (int i = 0; i < static_cast<int>(shapes.size()); ++i) {
		positions[i * 3] = shapes[i].getX();
		positions[i * 3 + 1] = shapes[i].getY();
		positions[i * 3 + 2] = 0.0f;
	}

	// Create mesh definition.
	MeshDefinition meshDefinition(MeshUsage::Static, shapes.size());
	meshDefinition.SetVertexLayout(VertexLayout::Packed);
	meshDefinition.AddVertexData(VertexAttribute::Position, positions);

	// Create submesh from definition.
	Submesh *submesh = mesh->AddSubmesh(meshDefinition);

	// Render it in "points" mode, since this is a set of points!
	submesh->SetRenderMode(RenderMode::Points);
}

} // namespace GK3
