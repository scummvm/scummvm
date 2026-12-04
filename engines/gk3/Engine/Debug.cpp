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

#include "gk3/Engine/Debug.h"

#include "AABB.h"
#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/Engine/Rendering/Camera.h"
#include "gk3/GK3/Config.h"
#include "gk3/Engine/Input/InputManager.h"
#include "gk3/Engine/Rendering/Material.h"
#include "Matrix4.h"
#include "gk3/Engine/Rendering/Mesh.h"
#include "Plane.h"
#include "gk3/Engine/Primitives/Rect.h"
#include "gk3/Engine/Rendering/Renderer.h"
#include "gk3/Engine/Rendering/RenderTransforms.h"
#include "gk3/Engine/Rendering/ShaderCache.h"
#include "gk3/Engine/Primitives/Sphere.h"
#include "gk3/Engine/Primitives/Triangle.h"
#include "Vector3.h"

namespace GK3 {

extern Mesh* line;
extern Mesh* axes;

std::list<DrawCommand> Debug::sDrawCommands;
Shader* Debug::sDrawShader = nullptr;

FlagSet Debug::sDebugFlags;

// Default debug settings.
bool Debug::sRenderActorTransformAxes = false;
bool Debug::sRenderSubmeshLocalAxes = false;
bool Debug::sRenderRectTransformRects = false;

void Debug::Init()
{
    // Load any debug flags that can be set from the INI file.
    Config* config = gAssetManager.LoadAsset<Config>("GK3.ini");
    if(config != nullptr && config->GetBool("Debug", "GEngine AlwaysActive", false))
    {
        SetFlag("GEngine AlwaysActive");
    }
}

void Debug::Update(float deltaTime)
{
    // Decrement timers in all draw commands.
    for(auto& command : sDrawCommands)
    {
        command.timer -= deltaTime;
    }

    // Check for debug setting inputs.
    if(gInputManager.IsKeyLeadingEdge(SDL_SCANCODE_F1))
    {
        sRenderActorTransformAxes = !sRenderActorTransformAxes;
    }
    if(gInputManager.IsKeyLeadingEdge(SDL_SCANCODE_F2))
    {
        sRenderSubmeshLocalAxes = !sRenderSubmeshLocalAxes;
    }
    if(gInputManager.IsKeyLeadingEdge(SDL_SCANCODE_F3))
    {
        sRenderRectTransformRects = !sRenderRectTransformRects;
    }
    /*
    if(gInputManager.IsKeyLeadingEdge(SDL_SCANCODE_F5))
    {
        Debug::ToggleFlag("ShowBoundingBoxes");
    }
    */
}

void Debug::Render()
{
    if(sDrawShader == nullptr)
    {
        sDrawShader = ShaderCache::LoadShader("Color", "Uber", { });
    }

    // We can just use any old material for now (uses default shader under the hood).
    Material material(sDrawShader);
    material.SetFloat("gDiscardColorTolerance", -1.0f); // disables discard color - we want magenta to render in this case

    // Iterate over all draw commands and render them.
    auto it = sDrawCommands.begin();
    while(it != sDrawCommands.end())
    {
        DrawCommand& command = *it;

        // Set color and world transform.
        material.SetColor(command.color);
        material.Activate(command.worldTransformMatrix);

        // Draw the mesh.
        if(command.mesh != nullptr)
        {
            command.mesh->Render();
        }

        // Erase from list if time is up.
        if(command.timer <= 0.0f)
        {
            it = sDrawCommands.erase(it);
        }
        else
        {
            it++;
        }
    }
}

void Debug::DrawLine(const Vector3& from, const Vector3& to, const Color32& color, float duration)
{
    // The line "starts at" the from position.
    // Scale the line to the end point with appropriate scale matrix.
    Matrix4 translateMatrix = Matrix4::MakeTranslate(from);
    Matrix4 scaleMatrix = Matrix4::MakeScale(to - from);

    // Combine in order (Scale, Rotate, Translate) to generate world transform matrix.
    DrawCommand command;
    command.mesh = line;
    command.worldTransformMatrix = translateMatrix * scaleMatrix;
    command.color = color;
    command.timer = duration;
    sDrawCommands.push_back(command);
}

void Debug::DrawAxes(const Vector3& position, float duration)
{
    DrawAxes(Matrix4::MakeTranslate(position), duration);
}

void Debug::DrawAxes(const Matrix4& worldTransform, float duration)
{
    DrawCommand command;
    command.mesh = axes;
    command.worldTransformMatrix = worldTransform;
    command.timer = duration;
    sDrawCommands.push_back(command);
}

void Debug::DrawRect(const Rect& rect, const Color32& color, float duration, const Matrix4* transformMatrix)
{
    // Corners of the rect.
    Vector2 bottomLeft = rect.GetMin();
    Vector2 topRight = rect.GetMax();
    Vector2 topLeft = Vector2(bottomLeft.x, topRight.y);
    Vector2 bottomRight = Vector2(topRight.x, bottomLeft.y);

    // May need to transform to world space before drawing.
    if(transformMatrix != nullptr)
    {
        bottomLeft = transformMatrix->TransformPoint(bottomLeft);
        topRight = transformMatrix->TransformPoint(topRight);
        topLeft = transformMatrix->TransformPoint(topLeft);
        bottomRight = transformMatrix->TransformPoint(bottomRight);
    }

    // Draw rect sides.
    DrawLine(bottomLeft, topLeft, color, duration);
    DrawLine(topLeft, topRight, color, duration);
    DrawLine(topRight, bottomRight, color, duration);
    DrawLine(bottomRight, bottomLeft, color, duration);
}

void Debug::DrawRectXZ(const Rect& rect, float height, const Color32& color, float duration, const Matrix4* transformMatrix)
{
    Vector2 min = rect.GetMin();
    Vector2 max = rect.GetMax();

    Vector3 bottomLeft(min.x, height, min.y);
    Vector3 topRight(max.x, height, max.y);

    // May need to transform to world space before drawing.
    if(transformMatrix != nullptr)
    {
        bottomLeft = transformMatrix->TransformPoint(bottomLeft);
        topRight = transformMatrix->TransformPoint(topRight);
    }

    Vector3 bottomRight(topRight.x, height, bottomLeft.z);
    Vector3 topLeft(bottomLeft.x, height, topRight.z);

    // Draw rect.
    DrawLine(bottomLeft, topLeft, color, duration);
    DrawLine(topLeft, topRight, color, duration);
    DrawLine(topRight, bottomRight, color, duration);
    DrawLine(bottomRight, bottomLeft, color, duration);
}

void Debug::DrawScreenRect(const Rect& rect, const Color32& color)
{
    // This rect is in screen space, so we need to convert it to world space before continuing.
    Vector3 min;
    Vector3 max;
    if(gRenderer.GetCamera() != nullptr)
    {
        min = gRenderer.GetCamera()->ScreenToWorldPoint(rect.GetMin(), 0.1f);
        max = gRenderer.GetCamera()->ScreenToWorldPoint(rect.GetMax(), 0.1f);
    }
    else
    {
        Matrix4 projMatrix = RenderTransforms::MakeOrthoBottomLeft(static_cast<float>(Window::GetWidth()), static_cast<float>(Window::GetHeight()));
        min = Camera::ScreenToWorldPoint(rect.GetMin(), 0.1f, Matrix4::Identity, projMatrix);
        max = Camera::ScreenToWorldPoint(rect.GetMax(), 0.1f, Matrix4::Identity, projMatrix);
    }

    // Generate corners of the rectangular area in 3D space.
    Vector3 p0 = min;
    Vector3 p1(min.x, max.y, min.z);
    Vector3 p2 = max;
    Vector3 p3(max.x, min.y, max.z);

    // Draw lines to create rectangle.
    DrawLine(p0, p1, color);
    DrawLine(p1, p2, color);
    DrawLine(p2, p3, color);
    DrawLine(p3, p0, color);
}

void Debug::DrawAABB(const AABB& aabb, const Color32& color, float duration, const Matrix4* transformMatrix)
{
    Vector3 min = aabb.GetMin();
    Vector3 max = aabb.GetMax();

    // Left side of box.
    Vector3 p0(min.x, min.y, min.z);
    Vector3 p1(min.x, min.y, max.z);
    Vector3 p3(min.x, max.y, min.z);
    Vector3 p2(min.x, max.y, max.z);

    // Right side of box.
    Vector3 p4(max.x, min.y, min.z);
    Vector3 p5(max.x, min.y, max.z);
    Vector3 p7(max.x, max.y, min.z);
    Vector3 p6(max.x, max.y, max.z);

    // May need to transform to world space before drawing.
    if(transformMatrix != nullptr)
    {
        p0 = transformMatrix->TransformPoint(p0);
        p1 = transformMatrix->TransformPoint(p1);
        p2 = transformMatrix->TransformPoint(p2);
        p3 = transformMatrix->TransformPoint(p3);
        p4 = transformMatrix->TransformPoint(p4);
        p5 = transformMatrix->TransformPoint(p5);
        p6 = transformMatrix->TransformPoint(p6);
        p7 = transformMatrix->TransformPoint(p7);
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

void Debug::DrawPlane(const Plane& plane, const Vector3& point, const Color32& color, float duration, const Matrix4* transformMatrix)
{
    // Get closest point on plane to the given reference point.
    Vector3 pointOnPlane = plane.GetClosestPoint(point);

    // Draw a box at that point, then a short line indicating direction of the normal.
    DrawAABB(AABB::FromCenterAndExtents(pointOnPlane, Vector3::One * 2.0f), color, duration, transformMatrix);
    DrawLine(pointOnPlane, pointOnPlane + plane.normal * 10.0f, color, duration);
}

void Debug::DrawTriangle(const Triangle& triangle, const Color32& color, float duration, const Matrix4* transformMatrix)
{
    if(transformMatrix != nullptr)
    {
        Vector3 t0 = transformMatrix->TransformPoint(triangle.p0);
        Vector3 t1 = transformMatrix->TransformPoint(triangle.p1);
        Vector3 t2 = transformMatrix->TransformPoint(triangle.p2);

        Debug::DrawLine(t0, t1, color, duration);
        Debug::DrawLine(t1, t2, color, duration);
        Debug::DrawLine(t2, t0, color, duration);
    }
    else
    {
        Debug::DrawLine(triangle.p0, triangle.p1, color, duration);
        Debug::DrawLine(triangle.p1, triangle.p2, color, duration);
        Debug::DrawLine(triangle.p2, triangle.p0, color, duration);
    }
}

void Debug::DrawSphere(const Sphere& sphere, const Color32& color, float duration, const Matrix4* transformMatrix)
{
    DrawSphere(sphere.center, sphere.radius, color, duration, transformMatrix);
}

void Debug::DrawSphere(const Vector3& position, float radius, const Color32& color, float duration, const Matrix4* transformMatrix)
{
    Vector3 center = position;
    if(transformMatrix != nullptr)
    {
        center = transformMatrix->TransformPoint(position);
    }

    // The poor man's sphere, for now: a bunch of lines emitting from the center point.
    Vector3 fromX = center - Vector3::UnitX * radius;
    Vector3 toX = center + Vector3::UnitX * radius;
    Debug::DrawLine(fromX, toX, color, duration);

    Vector3 fromY = center - Vector3::UnitY * radius;
    Vector3 toY = center + Vector3::UnitY * radius;
    Debug::DrawLine(fromY, toY, color, duration);

    Vector3 fromZ = center - Vector3::UnitZ * radius;
    Vector3 toZ = center + Vector3::UnitZ * radius;
    Debug::DrawLine(fromZ, toZ, color, duration);
}

} // namespace GK3
