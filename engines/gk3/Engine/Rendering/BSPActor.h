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

// An actor formed by a portion of BSP geometry.
//
#ifndef GK3_ENGINE_RENDERING_BSPACTOR_H
#define GK3_ENGINE_RENDERING_BSPACTOR_H

#include "gk3/GK3/GKObject.h"

#include <string>
#include <vector>

#include "AABB.h"
#include "gk3/Engine/Rendering/BSP.h"

namespace GK3 {

class BSPActor : public GKObject
{
    TYPEINFO_SUB(BSPActor, GKObject);
public:
    BSPActor(BSP* bsp, const std::string& name, std::vector<BSPSurface*>& surfaces, std::vector<BSPPolygon*>& polygons);

    void SetAABB(const AABB& aabb) { mAABB = aabb; }
    AABB GetAABB() const override { return mAABB; }

    void SetHitTest(bool hitTest);
    bool IsHitTest() const;
    void SetHitTestVisible(bool visible);

    bool Raycast(const Ray& ray, RaycastHit& hitInfo);

protected:
    void OnActive() override;
    void OnInactive() override;
    void OnUpdate(float deltaTime) override;

private:
    // The BSP this actor was created from.
    BSP* mBSP = nullptr;

    // An AABB around the BSP geometry that makes up the object.
    AABB mAABB;

    // BSP surfaces and polygons belonging to this actor.
    std::vector<BSPSurface*> mSurfaces;
    std::vector<BSPPolygon*> mPolygons;

    // If this is a hit test, this forces the hit test to be visible at all times.
    bool mForceHitTestVisible = false;

    void SetSurfacesVisible(bool visible);
    void SetSurfacesInteractive(bool interactive);

    bool ShouldBeVisible() const;
    bool ShouldBeInteractive() const;
};

} // namespace GK3

#endif
