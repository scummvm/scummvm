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

// Any object that exists in the game world and has position/rotation/scale.
//
#ifndef GK3_ENGINE_OBJECTMODEL_ACTOR_H
#define GK3_ENGINE_OBJECTMODEL_ACTOR_H

#include <string>
#include <vector>

#include "gk3/Engine/ObjectModel/Component.h"
#include "Quaternion.h"
#include "gk3/Engine/ObjectModel/Transform.h"
#include "Vector3.h"

namespace GK3 {

// As a rule, all all Actors must have a Transform.
// This allows specifying which type to construct with.
enum class TransformType
{
    Transform,
    RectTransform
};

class Actor
{
    TYPEINFO_BASE(Actor);
public:
    enum class State
    {
        Active,
        Inactive,
        Destroyed
    };

    Actor();
    Actor(TransformType transformType);
    Actor(const std::string& name);
    Actor(const std::string& name, TransformType transformType);
    virtual ~Actor();

    void Update(float deltaTime);
    void LateUpdate(float deltaTime);

    template<class T> T* AddComponent();
    template<class T, class... Args> T* AddComponent(Args&&... args);
    template<class T> T* GetComponent() const;
    template<class T> T* GetComponentInParents() const;
    template<class T> void GetComponents(std::vector<T*>& outComponents, bool includeChildren = false);
    const std::vector<Component*>& GetComponents() const { return mComponents; }

    const std::string& GetName() const { return mName; }
    void SetName(const std::string& name) { mName = name; }

    // STATE
    void SetActive(bool active);
    bool IsActive() const;

    void Destroy();
    bool IsDestroyed() const { return mState == State::Destroyed; }

    void SetIsDestroyOnLoad(bool destroyOnLoad) { mIsDestroyOnLoad = destroyOnLoad; }
    bool IsDestroyOnLoad() const;

    void SetTimeScale(float timeScale) { mTimeScale = timeScale; }
    void SetUpdateEnabled(bool updateEnabled) { mUpdateEnabled = updateEnabled; }

    // TRANSFORM CONVENIENCE ACCESSORS
    Actor* GetParent() const { return mTransform->GetParent() != nullptr ? mTransform->GetParent()->GetOwner() : nullptr; }
    Transform* GetTransform() const { return mTransform; }

    Vector3 GetPosition() const { return mTransform->GetPosition(); }
    void SetPosition(Vector3 position) { mTransform->SetPosition(position); }

    Quaternion GetRotation() const { return mTransform->GetRotation(); }
    void SetRotation(Quaternion rotation) { mTransform->SetRotation(rotation); }

    Vector3 GetScale() const { return mTransform->GetScale(); }
    void SetScale(Vector3 scale) { mTransform->SetScale(scale); }

    Vector3 GetForward() const { return mTransform->GetForward(); }
    Vector3 GetRight() const { return mTransform->GetRight(); }
    Vector3 GetUp() const { return mTransform->GetUp(); }

    Vector3 GetWorldPosition() const { return mTransform->GetWorldPosition(); }
    void SetWorldPosition(const Vector3& position) { mTransform->SetWorldPosition(position); }

    Quaternion GetWorldRotation() const { return mTransform->GetWorldRotation(); }
    void SetWorldRotation(const Quaternion& rotation) { mTransform->SetWorldRotation(rotation); }

    Vector3 GetWorldScale() const { return mTransform->GetWorldScale(); }

protected:
    virtual void OnActive() { }
    virtual void OnInactive() { }

    virtual void OnUpdate(float deltaTime) { }
    virtual void OnLateUpdate(float deltaTime) { }

private:
    // The actor's name - meant for debugging purposes.
    std::string mName;

    // State of the actor - used for lifetime management and whether the actor receives updates.
    State mState = State::Active;

    // By default, actors are destroyed when a new scene loads.
    bool mIsDestroyOnLoad = true;

    // This actor's time scale.
    // Can use to make actor update faster, slower.
    float mTimeScale = 1.0f;

    // Is update enabled for this actor?
    // Differs from time scale because timescale of 0.0 still calls update! This disables it entirely.
    bool mUpdateEnabled = true;

    // Transform is accessed pretty often, so seems good to cache it.
    Transform* mTransform = nullptr;

    // The components that are attached to this actor.
    std::vector<Component*> mComponents;
};

template<class T> T* Actor::AddComponent()
{
    T* component = new T(this);
    mComponents.push_back(component);
    return component;
}

template<class T, class... Args> T* Actor::AddComponent(Args&&... args)
{
    // This constructor allows passing arbitrary constructor arguments when adding a component.
    // This is an example of a "parameter pack" and "perfect forwarding" in C++.
    // The "..." define a parameter pack, which is an arbitrary list of zero or more arguments.
    // Passing args as "Args&&" and using std::forward enables perfect forwarding (an efficiency thing, cause why not).
    T* component = new T(this, std::forward<Args>(args)...);
    mComponents.push_back(component);
    return component;
}

template<class T> T* Actor::GetComponent() const
{
    for(auto& component : mComponents)
    {
        if(component->IsA<T>())
        {
            return static_cast<T*>(component);
        }
    }
    return nullptr;
}

template<class T> T* Actor::GetComponentInParents() const
{
    // If I've got the component, just return that!
    T* myT = GetComponent<T>();
    if(myT != nullptr) { return myT; }

    // Otherwise, search in parents.
    Transform* parent = mTransform->GetParent();
    if(parent != nullptr)
    {
        return parent->GetOwner()->GetComponentInParents<T>();
    }

    // If I have no parent, and I don't have it, return null.
    return nullptr;
}

template<class T> void Actor::GetComponents(std::vector<T*>& outComponents, bool includeChildren)
{
    // Iterate my components and add to list if component is of the type specified.
    for(Component* c : mComponents)
    {
        if(c->IsA<T>())
        {
            outComponents.push_back(static_cast<T*>(c));
        }
    }

    // If including children, recurse into our children and do the same.
    if(includeChildren)
    {
        for(Transform* child : mTransform->GetChildren())
        {
            child->GetOwner()->GetComponents(outComponents, includeChildren);
        }
    }
}

} // namespace GK3

#endif
