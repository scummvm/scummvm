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

#include "math/vector3d.h"
#include "math/vector2d.h"
#include "gk3/Engine/Rendering/Submesh.h"

#include "gk3/Engine/Math/MathUtil.h"
#include "gk3/Engine/Primitives/Collisions.h"
#include "math/ray.h"
#include "gk3/Engine/Reports/ReportManager.h"

namespace GK3 {

Submesh::Submesh(const MeshDefinition &meshDefinition) : mIndexes(meshDefinition.indexData),
														 mVertexArray(meshDefinition) {
	// Cache pointers to mesh data needed for submesh calculations.
	if (meshDefinition.vertexDefinition.layout == VertexLayout::Packed) {
		mPositions = meshDefinition.GetVertexData<float>(VertexAttribute::Position);
		mColors = meshDefinition.GetVertexData<float>(VertexAttribute::Color);
		mNormals = meshDefinition.GetVertexData<float>(VertexAttribute::Normal);
		mUV1 = meshDefinition.GetVertexData<float>(VertexAttribute::UV1);
	}
}

void Submesh::Render() {
	switch (mRenderMode) {
	default:
	case RenderMode::Triangles:
		mVertexArray.DrawTriangles();
		break;
	case RenderMode::TriangleFan:
		mVertexArray.DrawTriangleFans();
		break;
	case RenderMode::Lines:
		mVertexArray.DrawLines();
		break;
	case RenderMode::LineLoop:
		mVertexArray.DrawLineLoop();
		break;
	case RenderMode::Points:
		mVertexArray.DrawPoints();
		break;
	}
}

void Submesh::Render(unsigned int offset, unsigned int count) {
	switch (mRenderMode) {
	default:
	case RenderMode::Triangles:
		mVertexArray.DrawTriangles(offset, count);
		break;
	case RenderMode::TriangleFan:
		mVertexArray.DrawTriangleFans(offset, count);
		break;
	case RenderMode::Lines:
		mVertexArray.DrawLines(offset, count);
		break;
	case RenderMode::LineLoop:
		mVertexArray.DrawLineLoop(offset, count);
		break;
	case RenderMode::Points:
		mVertexArray.DrawPoints(offset, count);
		break;
	}
}

Math::Vector3d Submesh::GetVertexPosition(int index) const {
	if (mPositions == nullptr) {
		return Math::Vector3d();
	}
	if (index < 0 || index >= (int)mVertexArray.GetVertexCount()) {
		return Math::Vector3d();
	}

	int offset = index * 3;
	return Math::Vector3d(mPositions[offset], mPositions[offset + 1], mPositions[offset + 2]);
}

void Submesh::SetVertexPosition(int index, const Math::Vector3d &position) {
	if (mPositions != nullptr && index >= 0 && index < (int)mVertexArray.GetVertexCount()) {
		int offset = index * 3;
		mPositions[offset] = position.x();
		mPositions[offset + 1] = position.y();
		mPositions[offset + 2] = position.z();
	}
}

Math::Vector3d Submesh::GetVertexNormal(int index) const {
	if (mNormals == nullptr) {
		return Math::Vector3d();
	}
	if (index < 0 || index >= (int)mVertexArray.GetVertexCount()) {
		return Math::Vector3d();
	}

	int offset = index * 3;
	return Math::Vector3d(mNormals[offset], mNormals[offset + 1], mNormals[offset + 2]);
}

Math::Vector2d Submesh::GetVertexUV(int index) const {
	if (mUV1 == nullptr) {
		return Math::Vector2d();
	}
	if (index < 0 || index >= (int)mVertexArray.GetVertexCount()) {
		return Math::Vector2d();
	}

	int offset = index * 2;
	return Math::Vector2d(mUV1[offset], mUV1[offset + 1]);
}

int Submesh::GetTriangleCount() const {
	if (mRenderMode == RenderMode::Triangles) {
		return mIndexes != nullptr ? (mVertexArray.GetIndexCount() / 3) : (mVertexArray.GetVertexCount() / 3);
	}
	// TODO: Add support for TriangleFan/TriangleStrip modes.

	// Can't compute triangle count!
	return 0;
}

bool Submesh::GetTriangle(int index, Math::Vector3d &p0, Math::Vector3d &p1, Math::Vector3d &p2) const {
	if (mRenderMode == RenderMode::Triangles) {
		if (mIndexes != nullptr) {
			int offset = index * 3;
			p0 = GetVertexPosition(mIndexes[offset]);
			p1 = GetVertexPosition(mIndexes[offset + 1]);
			p2 = GetVertexPosition(mIndexes[offset + 2]);
			return true;
		}
		// TODO: Add support if no indexes present
	}
	// TODO: Add support for triangle fans/strips.

	return false;
}

bool Submesh::Raycast(const Math::Ray &ray, float &outRayT, Math::Vector2d &outUV) {
	// Ensure out value is at default.
	outRayT = MathUtil::kFloatMax;

	// This function doesn't support certain submesh configurations yet.
	if (mRenderMode != RenderMode::Triangles) {
		LOG_ERROR("Submesh::Raycast only supports 'Triangles' RenderMode - aborting.");
		return false;
	}

	// Check whether the ray hits any triangles in this submesh.
	// Even if hit occurs, can't early out! Must check all triangles in case a closer one (lower t value) is found.
	uint32_t elementCount = mIndexes != nullptr ? mVertexArray.GetIndexCount() : mVertexArray.GetVertexCount();
	Math::Vector3d vert1;
	Math::Vector3d vert2;
	Math::Vector3d vert3;
	for (uint32_t i = 0; i < elementCount; i += 3) {
		if (mIndexes != nullptr) {
			vert1 = GetVertexPosition(mIndexes[i]);
			vert2 = GetVertexPosition(mIndexes[i + 1]);
			vert3 = GetVertexPosition(mIndexes[i + 2]);
		} else {
			vert1 = GetVertexPosition(i);
			vert2 = GetVertexPosition(i + 1);
			vert3 = GetVertexPosition(i + 2);
		}

		float t = MathUtil::kFloatMax;
		float u = 0.0f;
		float v = 0.0f;
		if (Intersect::TestRayTriangle(ray, vert1, vert2, vert3, t, u, v)) {
			if (t < outRayT) {
				outRayT = t;

				// The calling code sometimes needs to know the UV coordinate where the ray hit.
				// First, get the three UVs that correspond to these three triangle vertices.
				// TODO: There is similar code to this here, in skybox, and in BSP. Probably they can be consolidated!
				Math::Vector2d uv0;
				Math::Vector2d uv1;
				Math::Vector2d uv2;
				if (mIndexes != nullptr) {
					uv0 = GetVertexUV(mIndexes[i]);
					uv1 = GetVertexUV(mIndexes[i + 1]);
					uv2 = GetVertexUV(mIndexes[i + 2]);
				} else {
					uv0 = GetVertexUV(i);
					uv1 = GetVertexUV(i + 1);
					uv2 = GetVertexUV(i + 2);
				}

				// Calculate the point UV.
				// TODO: This math doesn't totally make sense to me, and I think it needs more scrutinizing.
				// TODO: Why do u/v/w not correlate to uv0/uv1/uv2 here? Why do we need to negate and flop the UVs?
				Math::Vector2d pointUV = uv1 * u + uv2 * v + uv0 * (1.0f - u - v);
				pointUV.setY(-pointUV.getY());
				pointUV.setY(1.0f - pointUV.getY());
				outUV = pointUV;
			}
		}
	}

	// Return whether we hit anything.
	return outRayT < MathUtil::kFloatMax;
}

void Submesh::SetPositions(float *positions) {
	mVertexArray.ChangeVertexData(VertexAttribute::Semantic::Position, positions);
}

void Submesh::SetNormals(float *normals) {
	mVertexArray.ChangeVertexData(VertexAttribute::Semantic::Normal, normals);
}

void Submesh::SetColors(float *colors) {
	mVertexArray.ChangeVertexData(VertexAttribute::Semantic::Color, colors);
}

void Submesh::SetUV1s(float *uvs) {
	mVertexArray.ChangeVertexData(VertexAttribute::Semantic::UV1, uvs);
}

void Submesh::SetIndexes(unsigned short *indexes) {
	mVertexArray.ChangeIndexData(indexes);
}

} // namespace GK3
