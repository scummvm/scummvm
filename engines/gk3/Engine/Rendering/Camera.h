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

// Represents a virtual camera in the game world. At least one is required to render anything!
// The world will be rendered from the position/orientation of the Actor who owns the Camera component.
//
#ifndef GK3_ENGINE_RENDERING_CAMERA_H
#define GK3_ENGINE_RENDERING_CAMERA_H

#include "gk3/Engine/ObjectModel/Component.h"

#include "gk3/Engine/Primitives/Frustum.h"

#include "math/matrix4.h"
#include "math/utils.h"
#include "math/vector2d.h"
#include "math/vector3d.h"

namespace GK3 {

class Camera : public Component {
	TYPEINFO_SUB(Camera, Component);

public:
	Camera(Actor *owner);
	~Camera();

	Math::Matrix4 GetLookAtMatrix();
	Math::Matrix4 GetLookAtMatrixNoTranslate();
	Math::Matrix4 GetProjectionMatrix();

	Frustum GetWorldSpaceViewFrustum();

	Math::Vector3d ScreenToWorldPoint(const Math::Vector2d &screenPoint, float distance);
	static Math::Vector3d ScreenToWorldPoint(const Math::Vector2d &screenPoint, float distance, const Math::Matrix4 &viewMatrix, const Math::Matrix4 &projectionMatrix);

	float GetCameraFovRadians() const { return mFovAngleRad; }
	float GetCameraFovDegrees() const { return Math::rad2deg(mFovAngleRad); }

	void SetCameraFovRadians(float fovRad);
	void SetCameraFovDegrees(float fovDeg);

	float GetNearClipPlaneDistance() const { return mNearClipPlane; }
	void SetNearClipPlaneDistance(float distance) { mNearClipPlane = distance; }

	float GetFarClipPlaneDistance() const { return mFarClipPlane; }
	void SetFarClipPlaneDistance(float distance) { mFarClipPlane = distance; }

private:
	// Field of view angle, in radians, for perspective projection.
	float mFovAngleRad = 1.0472f;

	// Near and far clipping planes, for any projection type.
	// GK3 seems to use 12.0f/24000.0f, but 12.0f doesn't look great in GEngine, so going to use a smaller value.
	float mNearClipPlane = 8.0f;
	float mFarClipPlane = 24000.0f;
};

} // namespace GK3

#endif
