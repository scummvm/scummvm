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

// Provides some functions for debugging and visualizing constructs in 3D space.
//
#ifndef GK3_ENGINE_DEBUG_H
#define GK3_ENGINE_DEBUG_H

#include "common/list.h"

#include "gk3/Engine/Rendering/Color32.h"
#include "gk3/Engine/Util/FlagSet.h"
#include "math/aabb.h"
#include "math/matrix4.h"
#include "math/plane.h"
#include "math/vector3d.h"

namespace GK3 {

class Mesh;
class Rect;
class Shader;
class Sphere;
class Triangle;

struct DrawCommand {
	// The mesh to draw.
	Mesh *mesh = nullptr;

	// Parameters for drawing.
	Math::Matrix4 worldTransformMatrix;
	Color32 color = Color32::White;

	// Tracks how long the line remains visible.
	float timer = 0.0f;
};

class Debug {
public:
	static void Init();

	// Discards all debug draw commands, flags, and cached shader (call when the engine restarts).
	static void ResetState();
	static void Update(float deltaTime);
	static void Render();

	static void DrawLine(const Math::Vector3d &from, const Math::Vector3d &to, const Color32 &color, float duration = 0.0f);

	static void DrawAxes(const Math::Vector3d &position, float duration = 0.0f);
	static void DrawAxes(const Math::Matrix4 &worldTransform, float duration = 0.0f);

	static void DrawRect(const Rect &rect, const Color32 &color, float duration = 0.0f, const Math::Matrix4 *transformMatrix = nullptr);
	static void DrawRectXZ(const Rect &rect, float height, const Color32 &color, float duration = 0.0f, const Math::Matrix4 *transformMatrix = nullptr);
	static void DrawScreenRect(const Rect &rect, const Color32 &color);

	static void DrawAABB(const Math::AABB &aabb, const Color32 &color, float duration = 0.0f, const Math::Matrix4 *transformMatrix = nullptr);

	static void DrawPlane(const Math::Plane &plane, const Math::Vector3d &point, const Color32 &color, float duration = 0.0f, const Math::Matrix4 *transformMatrix = nullptr);

	static void DrawTriangle(const Triangle &triangle, const Color32 &color, float duration = 0.0f, const Math::Matrix4 *transformMatrix = nullptr);

	static void DrawSphere(const Sphere &sphere, const Color32 &color, float duration = 0.0f, const Math::Matrix4 *transformMatrix = nullptr);
	static void DrawSphere(const Math::Vector3d &position, float radius, const Color32 &color, float duration = 0.0f, const Math::Matrix4 *transformMatrix = nullptr);

	// Flags
	static bool GetFlag(const Common::String &flagName) { return Flags().Get(flagName); }
	static void SetFlag(const Common::String &flagName) { Flags().Set(flagName); }
	static void ClearFlag(const Common::String &flagName) { Flags().Clear(flagName); }
	static void ToggleFlag(const Common::String &flagName) { Flags().Toggle(flagName); }
	static void DumpFlags() { Flags().Dump("debug"); }

	static bool RenderActorTransformAxes() { return sRenderActorTransformAxes; }
	static bool RenderSubmeshLocalAxes() { return sRenderSubmeshLocalAxes; }
	static bool RenderRectTransformRects() { return sRenderRectTransformRects; }
	static bool RenderAABBs() { return Flags().Get("ShowBoundingBoxes"); }

private:
	// Draw commands & shader.
	// Created on first use and deleted in ResetState (no global constructors).
	static Common::List<DrawCommand> *sDrawCommands;
	static Common::List<DrawCommand> &DrawCommands();
	static Shader *sDrawShader;

	// Debug flags. Created on first use and deleted in ResetState.
	static FlagSet *sDebugFlags;
	static FlagSet &Flags();

	// Debug settings, possible to toggle in-game.
	static bool sRenderActorTransformAxes;
	static bool sRenderSubmeshLocalAxes;
	static bool sRenderRectTransformRects;
};

} // namespace GK3

#endif
