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

#include "gk3/Engine/ObjectModel/Component.h"

#include "gk3/Engine/ObjectModel/Actor.h"

namespace GK3 {

TYPEINFO_INIT(Component, NoBaseClass, 1)
{
    TYPEINFO_VAR(Component, VariableType::Bool, mEnabled);
}

Component::Component(Actor* owner) : mOwner(owner)
{

}

void Component::SetEnabled(bool enabled)
{
    if(mEnabled != enabled)
    {
        mEnabled = enabled;
        if(mEnabled)
        {
            OnEnable();
        }
        else
        {
            OnDisable();
        }
    }
}

bool Component::IsActiveAndEnabled() const
{
    return mEnabled && mOwner != nullptr && mOwner->IsActive();
}

} // namespace GK3
