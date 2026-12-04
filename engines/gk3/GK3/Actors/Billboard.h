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

// A component that rotates the owner to always face the camera (cylindrical billboarding).
//
// This *is not* a general purpose billboarding solution, however!
// GK3 has some nonstandard setups for Actor local spaces, so this component needs to take that weirdness into account.
//
// In a sane world, the local space origin for a billboard actor would be at the bottom-center of the 3D mesh.
// In GK3 however, this is not usually the case - most 3D model local space origins are at world space origin (0, 0, 0) with the 3D mesh offset from there.
// This complicates the logic for billboarding significantly!
//
#ifndef GK3_GK3_ACTORS_BILLBOARD_H
#define GK3_GK3_ACTORS_BILLBOARD_H

#include "gk3/Engine/ObjectModel/Component.h"

#include "Vector3.h"

namespace GK3 {

class MeshRenderer;

class Billboard : public Component
{
    TYPEINFO_SUB(Billboard, Component);
public:
    Billboard(Actor* owner);

protected:
    void OnLateUpdate(float deltaTime) override;

private:
    // The billboard needs to freqently query the mesh renderer, so cache it here.
    MeshRenderer* mMeshRenderer = nullptr;

    // When first creating the billboard actor, this is the initial world position we calculate for the billboard visuals.
    // Because the billboard visuals are not centered on the local space origin, rotating the billboard also changes it's position.
    // So we need this so we can move the billboard visuals back to the initial position.
    Vector3 mInitialPos;

    Vector3 GetRotatePosition();
};

} // namespace GK3

#endif
