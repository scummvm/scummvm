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

#include "gk3/Engine/Math/MathUtil.h"
#include "gk3/Engine/ObjectModel/Actor.h"
#include "gk3/Engine/Rendering/Renderer.h"
#include "gk3/Engine/Rendering/RenderTransforms.h"
#include "gk3/Engine/Rendering/Window.h"

namespace GK3 {

TYPEINFO_INIT(Camera, Component, 12) {
}

Camera::Camera(Actor *owner) : Component(owner) {
	gRenderer->SetCamera(this);
}

Camera::~Camera() {
	if (gRenderer->GetCamera() == this) {
		gRenderer->SetCamera(nullptr);
	}
}

Math::Matrix4 Camera::GetLookAtMatrix() {
	Math::Vector3d eye = GetOwner()->GetPosition();

	// World space axes directions are all a matter of perspective.
	// Here, we say that view forward equals Actor forward (mapped to Z axis).
	// And view up equals Actor up (mapped to Y axis).
	Math::Vector3d lookAt = eye + GetOwner()->GetForward();
	Math::Vector3d up = GetOwner()->GetUp();
	return RenderTransforms::MakeLookAt(eye, lookAt, up);
}

Math::Matrix4 Camera::GetLookAtMatrixNoTranslate() {
	Math::Vector3d lookAt = GetOwner()->GetForward();
	Math::Vector3d up = GetOwner()->GetUp();
	return RenderTransforms::MakeLookAt(Math::Vector3d(), lookAt, up);
}

Math::Matrix4 Camera::GetProjectionMatrix() {
	Math::Vector2d windowSize = Window::GetSize();
	return RenderTransforms::MakePerspective(mFovAngleRad, windowSize.getX() / windowSize.getY(), mNearClipPlane, mFarClipPlane);
}

Frustum Camera::GetWorldSpaceViewFrustum() {
	return Frustum(GetProjectionMatrix() * GetLookAtMatrix());
}

Math::Vector3d Camera::ScreenToWorldPoint(const Math::Vector2d &screenPoint, float distance) {
	return ScreenToWorldPoint(screenPoint, distance, GetLookAtMatrix(), GetProjectionMatrix());
}

/*static*/ Math::Vector3d Camera::ScreenToWorldPoint(const Math::Vector2d &screenPoint, float distance, const Math::Matrix4 &viewMatrix, const Math::Matrix4 &projectionMatrix) {
	// First, convert point to NDC space.
	float screenWidth = static_cast<float>(Window::GetWidth());
	float screenHeight = static_cast<float>(Window::GetHeight());
	Math::Vector4d point = RenderTransforms::ScreenPointToNDCPoint(screenPoint, distance, screenWidth, screenHeight);

	// Usually, a point is converted from world to NDC using a "worldToProjection" matrix.
	// To do the reverse, we create that matrix and then invert it.
	Math::Matrix4 projectionToWorld = projectionMatrix * viewMatrix;
	projectionToWorld.inverse();

	// Convert point to world space.
	point = projectionToWorld * point;

	// W value is likely affected by the transformation.
	// So, must divide to get back to a valid point (w == 1).
	point /= point.w();

	// Finally, return the world point.
	return Math::Vector3d(point.x(), point.y(), point.z());
}

void Camera::SetCameraFovRadians(float fovRad) {
	mFovAngleRad = CLIP(fovRad, 0.0f, MathUtil::kPi);
}

void Camera::SetCameraFovDegrees(float fovDeg) {
	mFovAngleRad = Math::deg2rad(CLIP(fovDeg, 0.0f, 180.0f));
}

} // namespace GK3
