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
//
// Logic for generating transforms related to rendering.
// Includes look-at matrix, projection matrix, unproject matrix, etc.
//
#ifndef GK3_ENGINE_RENDERING_RENDERTRANSFORMS_H
#define GK3_ENGINE_RENDERING_RENDERTRANSFORMS_H

#include "Matrix4.h"
#include "Vector2.h"
#include "Vector3.h"

// Defines whether view space is left-handed or right-handed.
#define VIEW_LH 0
#define VIEW_RH 1
#define VIEW_HAND VIEW_LH

namespace GK3 {

namespace RenderTransforms
{
    // View Matrix
    Matrix4 MakeLookAt(const Vector3& eye, const Vector3& lookAt, const Vector3& up);

    // Projection Matrices
    Matrix4 MakePerspective(float fovAngle, float aspectRatio, float near, float far);
    Matrix4 MakeOrthographic(float left, float right, float bottom, float top, float near, float far);
    Matrix4 MakeOrthoBottomLeft(float width, float height);

    // Helpers
    Vector4 ScreenPointToNDCPoint(const Vector2& screenPoint, float distance, float screenWidth, float screenHeight);
}

} // namespace GK3

#endif
