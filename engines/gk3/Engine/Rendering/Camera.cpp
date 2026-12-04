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

#include "gk3/Engine/Rendering/Camera.h"

#include "gk3/Engine/ObjectModel/Actor.h"
#include "gk3/Engine/Rendering/Renderer.h"
#include "gk3/Engine/Rendering/RenderTransforms.h"
#include "gk3/Engine/Rendering/Window.h"

namespace GK3 {

TYPEINFO_INIT(Camera, Component, 12)
{

}

Camera::Camera(Actor* owner) : Component(owner)
{
    gRenderer.SetCamera(this);
}

Camera::~Camera()
{
    if(gRenderer.GetCamera() == this)
    {
        gRenderer.SetCamera(nullptr);
    }
}

Matrix4 Camera::GetLookAtMatrix()
{
    Vector3 eye = GetOwner()->GetPosition();

    // World space axes directions are all a matter of perspective.
    // Here, we say that view forward equals Actor forward (mapped to Z axis).
    // And view up equals Actor up (mapped to Y axis).
    Vector3 lookAt = eye + GetOwner()->GetForward();
    Vector3 up = GetOwner()->GetUp();
    return RenderTransforms::MakeLookAt(eye, lookAt, up);
}

Matrix4 Camera::GetLookAtMatrixNoTranslate()
{
    Vector3 lookAt = GetOwner()->GetForward();
    Vector3 up = GetOwner()->GetUp();
    return RenderTransforms::MakeLookAt(Vector3::Zero, lookAt, up);
}

Matrix4 Camera::GetProjectionMatrix()
{
    Vector2 windowSize = Window::GetSize();
    return RenderTransforms::MakePerspective(mFovAngleRad, windowSize.x / windowSize.y, mNearClipPlane, mFarClipPlane);
}

Frustum Camera::GetWorldSpaceViewFrustum()
{
    return Frustum(GetProjectionMatrix() * GetLookAtMatrix());
}

Vector3 Camera::ScreenToWorldPoint(const Vector2& screenPoint, float distance)
{
    return ScreenToWorldPoint(screenPoint, distance, GetLookAtMatrix(), GetProjectionMatrix());
}

/*static*/ Vector3 Camera::ScreenToWorldPoint(const Vector2& screenPoint, float distance, const Matrix4& viewMatrix, const Matrix4& projectionMatrix)
{
    // First, convert point to NDC space.
    float screenWidth = static_cast<float>(Window::GetWidth());
    float screenHeight = static_cast<float>(Window::GetHeight());
    Vector4 point = RenderTransforms::ScreenPointToNDCPoint(screenPoint, distance, screenWidth, screenHeight);

    // Usually, a point is converted from world to NDC using a "worldToProjection" matrix.
    // To do the reverse, we create that matrix and then invert it.
    Matrix4 projectionToWorld = Matrix4::Inverse(projectionMatrix * viewMatrix);

    // Convert point to world space.
    point = projectionToWorld * point;

    // W value is likely affected by the transformation.
    // So, must divide to get back to a valid point (w == 1).
    point /= point.w;

    // Finally, return the world point.
    return Vector3(point.x, point.y, point.z);
}

void Camera::SetCameraFovRadians(float fovRad)
{
    mFovAngleRad = Math::Clamp(fovRad, 0.0f, Math::kPi);
}

void Camera::SetCameraFovDegrees(float fovDeg)
{
    mFovAngleRad = Math::ToRadians(Math::Clamp(fovDeg, 0.0f, 180.0f));
}

} // namespace GK3
