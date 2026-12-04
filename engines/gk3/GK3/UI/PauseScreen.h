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

// This screen just displays a "Paused" graphic, and pauses the underlying scene.
//
#ifndef GK3_GK3_UI_PAUSESCREEN_H
#define GK3_GK3_UI_PAUSESCREEN_H

#include "gk3/Engine/ObjectModel/Actor.h"

#include "gk3/GK3/Layers/LayerManager.h"

namespace GK3 {

class PauseScreen : public Actor
{
public:
    PauseScreen();

    void Show();
    void Hide();

protected:
    void OnUpdate(float deltaTime) override;

private:
    Layer mLayer;

    // A timer before pressing "P" will allow you to dismiss this screen.
    // This is a very short timer, just to avoid dismissing the screen on the same frame you show it.
    float mInputDelayTimer = 0.0f;
};

} // namespace GK3

#endif
