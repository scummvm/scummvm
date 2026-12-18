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

#include "gk3/Engine/Math/MatrixUtil.h"
#include "gk3/Engine/Primitives/PrimitiveUtil.h"
#include "gk3/Engine/Math/MathUtil.h"
#include "math/vector2d.h"
#include "gk3/Engine/Debug.h"

#include "math/aabb.h"
#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/Engine/Rendering/Camera.h"
#include "gk3/GK3/Config.h"
#include "gk3/Engine/Input/InputManager.h"
#include "gk3/Engine/Rendering/Material.h"
#include "math/matrix4.h"
#include "gk3/Engine/Rendering/Mesh.h"
#include "math/plane.h"
#include "gk3/Engine/Primitives/Rect.h"
#include "gk3/Engine/Rendering/Renderer.h"
#include "gk3/Engine/Rendering/RenderTransforms.h"
#include "gk3/Engine/Rendering/ShaderCache.h"
#include "gk3/Engine/Rendering/Window.h"
#include "gk3/Engine/Primitives/Sphere.h"
#include "gk3/Engine/Primitives/Triangle.h"
#include "math/vector3d.h"
#include "gk3/Engine/Tools/Tools.h"

namespace GK3 {

extern Mesh *line;
extern Mesh *axes;

Common::List<DrawCommand> *Debug::sDrawCommands = nullptr;
Shader *Debug::sDrawShader = nullptr;

FlagSet *Debug::sDebugFlags = nullptr;

Common::List<DrawCommand> &Debug::DrawCommands() {
	if (sDrawCommands == nullptr) {
		sDrawCommands = new Common::List<DrawCommand>();
	}
	return *sDrawCommands;
}

FlagSet &Debug::Flags() {
	if (sDebugFlags == nullptr) {
		sDebugFlags = new FlagSet();
	}
	return *sDebugFlags;
}

// Default debug settings.
bool Debug::sRenderActorTransformAxes = false;
bool Debug::sRenderSubmeshLocalAxes = false;
bool Debug::sRenderRectTransformRects = false;

/*static*/ void Debug::ResetState() {
	delete sDrawCommands;
	sDrawCommands = nullptr;
	sDrawShader = nullptr;
	delete sDebugFlags;
	sDebugFlags = nullptr;
	sRenderActorTransformAxes = false;
	sRenderSubmeshLocalAxes = false;
	sRenderRectTransformRects = false;
}

void Debug::Init() {
}

void Debug::Update(float deltaTime) {
	// Decrement timers in all draw commands.
	for (Common::List<DrawCommand>::iterator it = DrawCommands().begin(); it != DrawCommands().end(); ++it) {
		it->timer -= deltaTime;
	}

	// Check for debug setting inputs.
	// These are raw key bindings (not part of the keymapper), so only developers running with the tools enabled get them.
	if (Tools::Available()) {
		if (gInputManager->IsKeyLeadingEdge(Common::KEYCODE_F1)) {
			sRenderActorTransformAxes = !sRenderActorTransformAxes;
		}
		if (gInputManager->IsKeyLeadingEdge(Common::KEYCODE_F2)) {
			sRenderSubmeshLocalAxes = !sRenderSubmeshLocalAxes;
		}
		if (gInputManager->IsKeyLeadingEdge(Common::KEYCODE_F3)) {
			sRenderRectTransformRects = !sRenderRectTransformRects;
		}
	}
}

void Debug::Render() {
	if (sDrawShader == nullptr) {
		sDrawShader = ShaderCache::LoadShader("Color", "Uber", {});
	}

	// We can just use any old material for now (uses default shader under the hood).
	Material material(sDrawShader);
	material.SetFloat("gDiscardColorTolerance", -1.0f); // disables discard color - we want magenta to render in this case

	// Iterate over all draw commands and render them.
	Common::List<DrawCommand> &drawCommands = DrawCommands();
	Common::List<DrawCommand>::iterator it = drawCommands.begin();
	while (it != drawCommands.end()) {
		DrawCommand &command = *it;

		// Set color and world transform.
		material.SetColor(command.color);
		material.Activate(command.worldTransformMatrix);

		// Draw the mesh.
		if (command.mesh != nullptr) {
			command.mesh->Render();
		}

		// Erase from list if time is up.
		if (command.timer <= 0.0f) {
			it = drawCommands.erase(it);
		} else {
			++it;
		}
	}
}

void Debug::DrawLine(const Math::Vector3d &from, const Math::Vector3d &to, const Color32 &color, float duration) {
	// The line "starts at" the from position.
	// Scale the line to the end point with appropriate scale matrix.
	Math::Matrix4 translateMatrix = MatrixUtil::MakeTranslate(from);
	Math::Matrix4 scaleMatrix = MatrixUtil::MakeScale(to - from);

	// Combine in order (Scale, Rotate, Translate) to generate world transform matrix.
	DrawCommand command;
	command.mesh = line;
	command.worldTransformMatrix = translateMatrix * scaleMatrix;
	command.color = color;
	command.timer = duration;
	DrawCommands().push_back(command);
}

void Debug::DrawAxes(const Math::Vector3d &position, float duration) {
	DrawAxes(MatrixUtil::MakeTranslate(position), duration);
}

void Debug::DrawAxes(const Math::Matrix4 &worldTransform, float duration) {
	DrawCommand command;
	command.mesh = axes;
	command.worldTransformMatrix = worldTransform;
	command.timer = duration;
	DrawCommands().push_back(command);
}

void Debug::DrawRect(const Rect &rect, const Color32 &color, float duration, const Math::Matrix4 *transformMatrix) {
	// Corners of the rect.
	Math::Vector2d bottomLeft = rect.GetMin();
	Math::Vector2d topRight = rect.GetMax();
	Math::Vector2d topLeft = Math::Vector2d(bottomLeft.getX(), topRight.getY());
	Math::Vector2d bottomRight = Math::Vector2d(topRight.getX(), bottomLeft.getY());

	// May need to transform to world space before drawing.
	if (transformMatrix != nullptr) {
		bottomLeft = MathUtil::ToVector2(MatrixUtil::TransformPoint(*transformMatrix, bottomLeft.toVector3d()));
		topRight = MathUtil::ToVector2(MatrixUtil::TransformPoint(*transformMatrix, topRight.toVector3d()));
		topLeft = MathUtil::ToVector2(MatrixUtil::TransformPoint(*transformMatrix, topLeft.toVector3d()));
		bottomRight = MathUtil::ToVector2(MatrixUtil::TransformPoint(*transformMatrix, bottomRight.toVector3d()));
	}

	// Draw rect sides.
	DrawLine(bottomLeft.toVector3d(), topLeft.toVector3d(), color, duration);
	DrawLine(topLeft.toVector3d(), topRight.toVector3d(), color, duration);
	DrawLine(topRight.toVector3d(), bottomRight.toVector3d(), color, duration);
	DrawLine(bottomRight.toVector3d(), bottomLeft.toVector3d(), color, duration);
}

void Debug::DrawRectXZ(const Rect &rect, float height, const Color32 &color, float duration, const Math::Matrix4 *transformMatrix) {
	Math::Vector2d min = rect.GetMin();
	Math::Vector2d max = rect.GetMax();

	Math::Vector3d bottomLeft(min.getX(), height, min.getY());
	Math::Vector3d topRight(max.getX(), height, max.getY());

	// May need to transform to world space before drawing.
	if (transformMatrix != nullptr) {
		bottomLeft = MatrixUtil::TransformPoint(*transformMatrix, bottomLeft);
		topRight = MatrixUtil::TransformPoint(*transformMatrix, topRight);
	}

	Math::Vector3d bottomRight(topRight.x(), height, bottomLeft.z());
	Math::Vector3d topLeft(bottomLeft.x(), height, topRight.z());

	// Draw rect.
	DrawLine(bottomLeft, topLeft, color, duration);
	DrawLine(topLeft, topRight, color, duration);
	DrawLine(topRight, bottomRight, color, duration);
	DrawLine(bottomRight, bottomLeft, color, duration);
}

void Debug::DrawScreenRect(const Rect &rect, const Color32 &color) {
	// This rect is in screen space, so we need to convert it to world space before continuing.
	Math::Vector3d min;
	Math::Vector3d max;
	if (gRenderer->GetCamera() != nullptr) {
		min = gRenderer->GetCamera()->ScreenToWorldPoint(rect.GetMin(), 0.1f);
		max = gRenderer->GetCamera()->ScreenToWorldPoint(rect.GetMax(), 0.1f);
	} else {
		Math::Matrix4 projMatrix = RenderTransforms::MakeOrthoBottomLeft(static_cast<float>(Window::GetWidth()), static_cast<float>(Window::GetHeight()));
		min = Camera::ScreenToWorldPoint(rect.GetMin(), 0.1f, Math::Matrix4(), projMatrix);
		max = Camera::ScreenToWorldPoint(rect.GetMax(), 0.1f, Math::Matrix4(), projMatrix);
	}

	// Generate corners of the rectangular area in 3D space.
	Math::Vector3d p0 = min;
	Math::Vector3d p1(min.x(), max.y(), min.z());
	Math::Vector3d p2 = max;
	Math::Vector3d p3(max.x(), min.y(), max.z());

	// Draw lines to create rectangle.
	DrawLine(p0, p1, color);
	DrawLine(p1, p2, color);
	DrawLine(p2, p3, color);
	DrawLine(p3, p0, color);
}

void Debug::DrawAABB(const Math::AABB &aabb, const Color32 &color, float duration, const Math::Matrix4 *transformMatrix) {
	Math::Vector3d min = aabb.getMin();
	Math::Vector3d max = aabb.getMax();

	// Left side of box.
	Math::Vector3d p0(min.x(), min.y(), min.z());
	Math::Vector3d p1(min.x(), min.y(), max.z());
	Math::Vector3d p3(min.x(), max.y(), min.z());
	Math::Vector3d p2(min.x(), max.y(), max.z());

	// Right side of box.
	Math::Vector3d p4(max.x(), min.y(), min.z());
	Math::Vector3d p5(max.x(), min.y(), max.z());
	Math::Vector3d p7(max.x(), max.y(), min.z());
	Math::Vector3d p6(max.x(), max.y(), max.z());

	// May need to transform to world space before drawing.
	if (transformMatrix != nullptr) {
		p0 = MatrixUtil::TransformPoint(*transformMatrix, p0);
		p1 = MatrixUtil::TransformPoint(*transformMatrix, p1);
		p2 = MatrixUtil::TransformPoint(*transformMatrix, p2);
		p3 = MatrixUtil::TransformPoint(*transformMatrix, p3);
		p4 = MatrixUtil::TransformPoint(*transformMatrix, p4);
		p5 = MatrixUtil::TransformPoint(*transformMatrix, p5);
		p6 = MatrixUtil::TransformPoint(*transformMatrix, p6);
		p7 = MatrixUtil::TransformPoint(*transformMatrix, p7);
	}

	// Draw the lines of the box.
	DrawLine(p0, p1, color, duration);
	DrawLine(p1, p2, color, duration);
	DrawLine(p2, p3, color, duration);
	DrawLine(p3, p0, color, duration);

	DrawLine(p4, p5, color, duration);
	DrawLine(p5, p6, color, duration);
	DrawLine(p6, p7, color, duration);
	DrawLine(p7, p4, color, duration);

	DrawLine(p0, p4, color, duration);
	DrawLine(p1, p5, color, duration);
	DrawLine(p2, p6, color, duration);
	DrawLine(p3, p7, color, duration);
}

void Debug::DrawPlane(const Math::Plane &plane, const Math::Vector3d &point, const Color32 &color, float duration, const Math::Matrix4 *transformMatrix) {
	// Get closest point on plane to the given reference point.
	Math::Vector3d pointOnPlane = PrimitiveUtil::GetClosestPoint(plane, point);

	// Draw a box at that point, then a short line indicating direction of the normal.
	DrawAABB(PrimitiveUtil::AABBFromCenterAndExtents(pointOnPlane, MathUtil::Vector3One() * 2.0f), color, duration, transformMatrix);
	DrawLine(pointOnPlane, pointOnPlane + plane._normal * 10.0f, color, duration);
}

void Debug::DrawTriangle(const Triangle &triangle, const Color32 &color, float duration, const Math::Matrix4 *transformMatrix) {
	if (transformMatrix != nullptr) {
		Math::Vector3d t0 = MatrixUtil::TransformPoint(*transformMatrix, triangle.p0);
		Math::Vector3d t1 = MatrixUtil::TransformPoint(*transformMatrix, triangle.p1);
		Math::Vector3d t2 = MatrixUtil::TransformPoint(*transformMatrix, triangle.p2);

		Debug::DrawLine(t0, t1, color, duration);
		Debug::DrawLine(t1, t2, color, duration);
		Debug::DrawLine(t2, t0, color, duration);
	} else {
		Debug::DrawLine(triangle.p0, triangle.p1, color, duration);
		Debug::DrawLine(triangle.p1, triangle.p2, color, duration);
		Debug::DrawLine(triangle.p2, triangle.p0, color, duration);
	}
}

void Debug::DrawSphere(const Sphere &sphere, const Color32 &color, float duration, const Math::Matrix4 *transformMatrix) {
	DrawSphere(sphere.center, sphere.radius, color, duration, transformMatrix);
}

void Debug::DrawSphere(const Math::Vector3d &position, float radius, const Color32 &color, float duration, const Math::Matrix4 *transformMatrix) {
	Math::Vector3d center = position;
	if (transformMatrix != nullptr) {
		center = MatrixUtil::TransformPoint(*transformMatrix, position);
	}

	// The poor man's sphere, for now: a bunch of lines emitting from the center point.
	Math::Vector3d fromX = center - MathUtil::Vector3UnitX() * radius;
	Math::Vector3d toX = center + MathUtil::Vector3UnitX() * radius;
	Debug::DrawLine(fromX, toX, color, duration);

	Math::Vector3d fromY = center - MathUtil::Vector3UnitY() * radius;
	Math::Vector3d toY = center + MathUtil::Vector3UnitY() * radius;
	Debug::DrawLine(fromY, toY, color, duration);

	Math::Vector3d fromZ = center - MathUtil::Vector3UnitZ() * radius;
	Math::Vector3d toZ = center + MathUtil::Vector3UnitZ() * radius;
	Debug::DrawLine(fromZ, toZ, color, duration);
}

} // namespace GK3
