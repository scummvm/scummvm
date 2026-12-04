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

// Helpers for creating UI actors/components via code.
// These functions help cut down on boilerplate code typically required to set up a new UI actor.
//
#ifndef GK3_ENGINE_UI_UIUTIL_H
#define GK3_ENGINE_UI_UIUTIL_H

#include <string>

#include "gk3/Engine/ObjectModel/Actor.h"
#include "gk3/Engine/Rendering/Color32.h"

namespace GK3 {

class UICanvas;

namespace UI
{
    template<typename T, typename... Args>
    T* CreateWidgetActor(const std::string& name, Actor* parent, Args&&... args)
    {
        Actor* uiActor = new Actor(name, TransformType::RectTransform);
        uiActor->GetTransform()->SetParent(parent->GetTransform());
        return uiActor->AddComponent<T>(std::forward<Args>(args)...);
    }

    template<typename T, typename... Args>
    T* CreateWidgetActor(const std::string& name, Component* parent, Args&&... args)
    {
        return CreateWidgetActor<T>(name, parent->GetOwner(), std::forward<Args>(args)...);
    }

    UICanvas* AddCanvas(Actor* actor, int canvasOrder, const Color32& color = Color32::Clear);
    UICanvas* CreateCanvas(const std::string& name, Actor* parent, int canvasOrder, const Color32& color = Color32::Clear);
    UICanvas* CreateCanvas(const std::string& name, Component* parent, int canvasOrder, const Color32& color = Color32::Clear);

    float GetScaleFactor(float minimumUIScaleHeight, bool usePixelPerfectScaling, float bias = 0.0f);
}

} // namespace GK3

#endif
