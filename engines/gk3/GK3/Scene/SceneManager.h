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

// Manages loading and unloading scenes.
//
#ifndef GK3_GK3_SCENE_SCENEMANAGER_H
#define GK3_GK3_SCENE_SCENEMANAGER_H

#include <functional>
#include <string>
#include <vector>

#include "gk3/GK3/Scene/Scene.h"

namespace GK3 {

class Actor;

class SceneManager
{
public:
    void Shutdown();

    void Update(float deltaTime);
    void UpdateLoading();

    void LoadScene(const std::string& name, const std::function<void()>& callback = nullptr, bool callEnterOnSceneLoad = true);
    void UnloadScene(const std::function<void()>& callback = nullptr);
    bool IsSceneLoading() const { return mSceneLoading; }

    Scene* GetScene() const { return mScene; }

    void AddActor(Actor* actor) { mActors.push_back(actor); }
    const std::vector<Actor*>& GetActors() const { return mActors; }

private:
    // The active scene. Curretly, there can be only one at a time.
    Scene* mScene = nullptr;

    // A scene that's been requested to load. If empty, no pending scene change.
    // Scene loads happen at the end of a frame, to avoid a scene change mid-frame.
    std::string mSceneToLoad;

    // If set, we explicitly want to unload the current scene without loading a new scene.
    bool mUnloadScene = false;

    // If true, we are actively loading a scene.
    bool mSceneLoading = false;

    // Callbacks to execute when scene load/unload completes.
    std::function<void()> mSceneLoadedCallback = nullptr;
    std::function<void()> mSceneUnloadedCallback = nullptr;

    // If true, the scene "Enter" function will be called after load.
    // We usually want to do this, unless we are loading a save game.
    bool mCallEnterOnSceneLoad = true;

    // A list of all actors that currently exist in the game.
    std::vector<Actor*> mActors;

    void LoadSceneInternal();
    void UnloadSceneInternal();

    void DeleteDestroyedActors();
};

extern SceneManager gSceneManager;

} // namespace GK3

#endif
