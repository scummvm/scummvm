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

#include "gk3/GK3/Layers/Layer.h"

#include "gk3/Engine/Sheep/SheepManager.h"

namespace GK3 {

Layer::Layer(const std::string& name) :
    mName(name)
{

}

void Layer::OverrideAudioState(bool override)
{
    OverrideAudioState(override, override, override);
}

void Layer::OverrideAudioState(bool overrideSFX, bool overrideVO, bool overrideAmbient)
{
    mOverrideSfxAudioState = overrideSFX;
    mOverrideVoAudioState = overrideVO;
    mOverrideAmbientAudioState = overrideAmbient;
}

void Layer::Enter(Layer* fromLayer)
{
    OnEnter(fromLayer);
}

void Layer::Exit(Layer* toLayer)
{
    OnExit(toLayer);
}

void Layer::Pushed()
{
    // Save previous layer's audio state if we are overriding anything.
    gAudioManager.SaveAudioState(mOverrideSfxAudioState, mOverrideVoAudioState, mOverrideAmbientAudioState, mAudioSaveState);
}

void Layer::Popped()
{
    // Restore previous layer's audio state on pop.
    gAudioManager.RestoreAudioState(mAudioSaveState);

    // When a layer is popped, all associated executing SheepScripts should stop immediately.
    gSheepManager.StopExecution(mName);
}

} // namespace GK3
