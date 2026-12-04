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

#include "gk3/GK3/Scene/SceneLayer.h"

#include "gk3/GK3/Scene/Scene.h"
#include "gk3/GK3/Audio/SoundtrackPlayer.h"
#include "gk3/Engine/Util/StringUtil.h"

namespace GK3 {

SceneLayer::SceneLayer() : Layer("SceneLayer")
{

}

void SceneLayer::OnEnter(Layer* fromLayer)
{
    mScene->SetPaused(false);
}

void SceneLayer::OnExit(Layer* toLayer)
{
    if(mScene->IsLoaded())
    {
        mScene->SetPaused(true);

        // Ambient audio (aka music) is sometimes NOT disabled when pushing on a layer.
        // For example, when inventory is showing, scene music continues to play.
        //TODO: Probably doesn't make sense to keep this here - OnEnter, other layers should maybe disable soundtrack if desired?
        mScene->GetSoundtrackPlayer()->SetEnabled(toLayer != nullptr && StringUtil::EqualsIgnoreCase(toLayer->GetName(), "InventoryLayer"));
    }
}

} // namespace GK3
