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

// A layer for the Scene.
// Primarily responsible for resuming/suspending scene layer behavior.
//
#ifndef GK3_GK3_SCENE_SCENELAYER_H
#define GK3_GK3_SCENE_SCENELAYER_H

#include "gk3/GK3/Layers/LayerManager.h"

namespace GK3 {

class Scene;

class SceneLayer : public Layer
{
public:
    SceneLayer();
    void SetScene(Scene* scene) { mScene = scene; }

protected:
    void OnEnter(Layer* fromLayer) override;
    void OnExit(Layer* toLayer) override;

private:
    Scene* mScene = nullptr;
};

} // namespace GK3

#endif
