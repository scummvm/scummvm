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

// Support & helpers for a scene's "construction mode".
// Construction mode is enabled with the TAB key.
//
#ifndef GK3_GK3_SCENE_SCENECONSTRUCTION_H
#define GK3_GK3_SCENE_SCENECONSTRUCTION_H

#include <vector>

namespace GK3 {

class Actor;
class Model;
class Scene;
class SceneData;

class SceneConstruction
{
public:
    void Init(Scene* scene, SceneData* sceneData);

    void Render();

    void SetShowCameraBounds(bool show) { mShowCameraBounds = show; }
    bool GetShowCameraBounds() const { return mShowCameraBounds; }

    void SetShowWalkerBoundary(bool show);
    bool GetShowWalkerBoundary() const;

    void SetShowRegions(bool show) { mShowRegions = show; }
    bool GetShowRegions() const { return mShowRegions; }

private:
    Scene* mScene = nullptr;
    SceneData* mSceneData = nullptr;

    // Camera bounds visualization support.
    bool mShowCameraBounds = false;
    std::vector<Model*> mCameraBoundsModels;

    // Walker boundary visualization.
    Actor* mWalkerBoundaryActor = nullptr;

    // Region visualization support.
    bool mShowRegions = false;
};

} // namespace GK3

#endif
