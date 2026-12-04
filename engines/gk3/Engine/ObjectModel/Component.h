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

// A component is a reusable bit of functionality that can be attached to an Actor.
//
#ifndef GK3_ENGINE_OBJECTMODEL_COMPONENT_H
#define GK3_ENGINE_OBJECTMODEL_COMPONENT_H

#include "gk3/Engine/RTTI/TypeInfo.h"

namespace GK3 {

class Actor;

class Component
{
    TYPEINFO_BASE(Component);
public:
    Component(Actor* owner);
    virtual ~Component() = default;

    void Update(float deltaTime);
    void LateUpdate(float deltaTime);

    Actor* GetOwner() const { return mOwner; }

    void SetEnabled(bool enabled);
    bool IsEnabled() const { return mEnabled; }

    bool IsActiveAndEnabled() const;

protected:
    virtual void OnEnable() { }
    virtual void OnDisable() { }
    virtual void OnUpdate(float deltaTime) { }
    virtual void OnLateUpdate(float deltaTime) { }

private:
    // The component's owner.
    friend class Actor;
    Actor* mOwner = nullptr;

    // Is the component enabled? If not, OnUpdate won't be called.
    // Components can otherwise use this as needed - for example, a disabled UIWidget may not render.
    bool mEnabled = true;
};

inline void Component::Update(float deltaTime)
{
    if(mEnabled)
    {
        OnUpdate(deltaTime);
    }
}

inline void Component::LateUpdate(float deltaTime)
{
    if(mEnabled)
    {
        OnLateUpdate(deltaTime);
    }
}

} // namespace GK3

#endif
