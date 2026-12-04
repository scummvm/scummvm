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

#include "gk3/Engine/ObjectModel/Actor.h"

#include "gk3/Engine/Debug.h"
#include "gk3/Engine/ObjectModel/Component.h"
#include "gk3/Engine/ObjectModel/RectTransform.h"
#include "gk3/GK3/Scene/SceneManager.h"

namespace GK3 {

TYPEINFO_INIT(Actor, NoBaseClass, 30)
{
    TYPEINFO_VAR(Actor, VariableType::String, mName);
    //TODO: Would be nice to display this as an actual Enum dropdown...
    TYPEINFO_VAR(Actor, VariableType::Int, mState);
    TYPEINFO_VAR(Actor, VariableType::Bool, mIsDestroyOnLoad);
    TYPEINFO_VAR(Actor, VariableType::Float, mTimeScale);
    TYPEINFO_VAR(Actor, VariableType::Bool, mUpdateEnabled);
}

Actor::Actor()
{
    gSceneManager.AddActor(this);

    // Add transform component.
    mTransform = AddComponent<Transform>();
}

Actor::Actor(TransformType transformType)
{
    gSceneManager.AddActor(this);

    // Add transform component.
    if(transformType == TransformType::Transform)
    {
        mTransform = AddComponent<Transform>();
    }
    else
    {
        mTransform = AddComponent<RectTransform>();
    }
}

Actor::Actor(const std::string& name) : Actor()
{
    mName = name;
}

Actor::Actor(const std::string& name, TransformType transformType) : Actor(transformType)
{
    mName = name;
}

Actor::~Actor()
{
    //NOTE: GEngine class handles calling "delete". Others should call Destroy if needed.

    // Delete all components and clear list.
    for(auto& component : mComponents)
    {
        delete component;
    }
    mComponents.clear();
}

void Actor::Update(float deltaTime)
{
    if(IsActive() && mUpdateEnabled)
    {
        // Calculate actor's local delta time, based on time scale.
        float localDeltaTime = deltaTime * mTimeScale;

        // Do my own update (subclasses can override).
        OnUpdate(localDeltaTime);

        // Update all components.
        for(Component* component : mComponents)
        {
            component->Update(localDeltaTime);
        }

        // If enabled, render axes at actor position.
        if(Debug::RenderActorTransformAxes())
        {
            Debug::DrawAxes(mTransform->GetLocalToWorldMatrix());
        }
    }
}

void Actor::LateUpdate(float deltaTime)
{
    if(IsActive() && mUpdateEnabled)
    {
        // Calculate actor's local delta time, based on time scale.
        float localDeltaTime = deltaTime * mTimeScale;

        // Do my own update (subclasses can override).
        OnLateUpdate(localDeltaTime);

        // Update all components.
        for(Component* component : mComponents)
        {
            component->LateUpdate(localDeltaTime);
        }
    }
}

void Actor::SetActive(bool active)
{
    // Don't allow setting active/inactive if destroyed.
    if(mState != State::Destroyed)
    {
        // Save old state.
        Actor::State oldState = mState;

        // Update state.
        mState = active ? State::Active : State::Inactive;

        // Handle transitions from active to inactive and vice-versa.
        if(oldState == State::Active && mState == State::Inactive)
        {
            OnInactive();

            // Enabled components become marked as disabled.
            for(auto& component : mComponents)
            {
                if(component->IsEnabled())
                {
                    component->OnDisable();
                }
            }
        }
        else if(oldState == State::Inactive && mState == State::Active)
        {
            OnActive();

            // Enabled components are back to being enabled.
            for(auto& component : mComponents)
            {
                if(component->IsEnabled())
                {
                    component->OnEnable();
                }
            }
        }
    }
}

bool Actor::IsActive() const
{
    // Easy enough...
    if(mState != State::Active) { return false; }

    // If we're active, our parent might not be active, which means we aren't active.
    Transform* parent = mTransform->GetParent();
    if(parent != nullptr)
    {
        return parent->GetOwner()->IsActive();
    }

    // We're active!
    return true;
}

void Actor::Destroy()
{
    // When destroying an object, it should go from Active -> Inactive -> Destroyed.
    // So, first make sure the object is Inactive. This calls OnInactive/OnDisable functions.
    SetActive(false);

    // Then, destroy the actor and all children.
    mState = State::Destroyed;

    // Destroying an actor also destroys its children.
    for(auto& child : mTransform->GetChildren())
    {
        child->GetOwner()->Destroy();
    }
}

bool Actor::IsDestroyOnLoad() const
{
    // For children, the parent decides "destroy on load" functionality.
    if(mTransform->GetParent() != nullptr)
    {
        return mTransform->GetParent()->GetOwner()->IsDestroyOnLoad();
    }
    return mIsDestroyOnLoad;
}

} // namespace GK3
