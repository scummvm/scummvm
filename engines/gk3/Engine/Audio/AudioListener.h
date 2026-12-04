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

// Represents the location of the "ears" in the scene.
// Often attached to the camera...but sometimes not.
//
#ifndef GK3_ENGINE_AUDIO_AUDIOLISTENER_H
#define GK3_ENGINE_AUDIO_AUDIOLISTENER_H

#include "gk3/Engine/ObjectModel/Component.h"

namespace GK3 {

class AudioListener : public Component
{
    TYPEINFO_SUB(AudioListener, Component);
public:
    AudioListener(Actor* owner);

protected:
    void OnUpdate(float deltaTime) override;
};

} // namespace GK3

#endif
