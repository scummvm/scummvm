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

// Base class for an object of interest in a GK3 scene.
//
// Could be a piece of interactable BSP geometry, a prop model in the scene,
// or even a full-fledged humanoid actor that pathfinds, emotes, etc.
//
#ifndef GK3_GK3_GKOBJECT_H
#define GK3_GK3_GKOBJECT_H

#include "gk3/Engine/ObjectModel/Actor.h"

#include "AABB.h"
#include "gk3/GK3/Heading.h"

namespace GK3 {

class Color32;
class MeshRenderer;
class PersistState;
class VertexAnimation;
struct VertexAnimParams;

class GKObject : public Actor
{
    TYPEINFO_SUB(GKObject, Actor);
public:
    GKObject() = default;

    // GK3 rotations are often defined in terms of a heading (360 degrees about Y-axis).
    virtual void SetHeading(const Heading& heading);
    Heading GetHeading() const;

    void DumpPosition();

    void SetNoun(const std::string& noun) { mNoun = noun; }
    const std::string& GetNoun() const { return mNoun; }

    void SetVerb(const std::string& verb) { mVerb = verb; }
    const std::string& GetVerb() const { return mVerb; }

    bool CanInteract() const { return IsActive() && !mNoun.empty(); }

    //TODO (but maybe OK): feels like these shouldn't be here, BUT some subclasses need these...
    virtual void StartAnimation(VertexAnimParams& animParams) { }
    virtual void SampleAnimation(VertexAnimParams& animParams, int frame) { }
    virtual void StopAnimation(VertexAnimation* anim = nullptr) { }
    virtual MeshRenderer* GetMeshRenderer() const { return nullptr;  }
    void SetFixedLightingColor(const Color32& color);

    virtual AABB GetAABB() const { return AABB::FromCenterAndSize(GetPosition(), Vector3::One); }

    Vector3 GetAudioPosition() const;

    virtual void OnPersist(PersistState& ps);

private:
    // A noun is used to refer to the objects in NVC logic.
    // Only objects with nouns can be interacted with!
    std::string mNoun;

    // When defined, the verb indicates that interacting with this object ONLY
    // executes this verb in NVC logic. This often also changes the cursor.
    std::string mVerb;
};

} // namespace GK3

#endif
