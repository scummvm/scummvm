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

//
// RenderTransforms.h
// Logic for generating transforms related to rendering.
// Includes look-at matrix, projection matrix, unproject matrix, etc.
//
#ifndef GK3_ENGINE_RENDERING_RENDERTRANSFORMS_H
#define GK3_ENGINE_RENDERING_RENDERTRANSFORMS_H

#include "math/matrix4.h"
#include "math/vector2d.h"
#include "math/vector3d.h"
#include "math/vector4d.h"

// Defines whether view space is left-handed or right-handed.
#define VIEW_LH 0
#define VIEW_RH 1
#define VIEW_HAND VIEW_LH

namespace GK3 {

namespace RenderTransforms {
// View Matrix
// These are kept as GK3 functions (rather than Math::Matrix4::buildFromTargetDir / Math::makeLookAtMatrix / Math::makePerspectiveMatrix)
// because GK3 view space is left-handed and its matrices are applied to column vectors (M * v), unlike ScummVM's right-handed row-vector ones.
Math::Matrix4 MakeLookAt(const Math::Vector3d &eye, const Math::Vector3d &lookAt, const Math::Vector3d &up);

// Projection Matrices
Math::Matrix4 MakePerspective(float fovAngle, float aspectRatio, float near, float far);
Math::Matrix4 MakeOrthographic(float left, float right, float bottom, float top, float near, float far);
Math::Matrix4 MakeOrthoBottomLeft(float width, float height);

// Helpers
Math::Vector4d ScreenPointToNDCPoint(const Math::Vector2d &screenPoint, float distance, float screenWidth, float screenHeight);
} // namespace RenderTransforms

} // namespace GK3

#endif
