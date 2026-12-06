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

#include "gk3/GK3/Scene/SceneManager.h"

#include "gk3/Engine/ObjectModel/Actor.h"
#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/Engine/Util/Loader.h"

namespace GK3 {

SceneManager *gSceneManager = nullptr;

void SceneManager::Shutdown() {
	// Unload any loaded scene.
	// This will delete all actors local to the scene.
	UnloadSceneInternal();

	// Delete all actors (even the "don't destroy on load" ones).
	for (auto &actor : mActors) {
		delete actor;
	}
	mActors.clear();
}

void SceneManager::Update(float deltaTime) {
	if (mSceneLoading) {
		return;
	}

	if (mScene != nullptr) {
		mScene->Update(deltaTime);
	}

	// Update actors, but *don't* update actors that are added when updating other actors!
	// To guard against this, get size first and only update to that point.
	size_t size = mActors.size();
	for (size_t i = 0; i < size; ++i) {
		mActors[i]->Update(deltaTime);
	}

	// Do a late update step on all actors.
	// Why is this needed? In some cases, an Actor must update after some other actor has updated.
	// An easy way to enable this is to do another update pass after the original update pass.
	for (size_t i = 0; i < size; ++i) {
		mActors[i]->LateUpdate(deltaTime);
	}

	// Delete any destroyed actors.
	DeleteDestroyedActors();
}

void SceneManager::UpdateLoading() {
	// If neither loading or unloading, we can early out.
	if (mSceneToLoad.empty() && !mUnloadScene) {
		return;
	}

	// Wait until loader is idle before unloading or loading any scene.
	if (Loader::IsLoading()) {
		return;
	}

	// FROM HERE: We want to unload the current scene and (possibly) load a new scene!
	// Requests are consumed before anything runs, since the callbacks below may make new requests.
	mUnloadScene = false;
	Common::String sceneToLoad = mSceneToLoad;
	mSceneToLoad.clear();

	// We either want to unload the scene only, or unload the current scene and load a new scene.
	// In both cases...we need to unload first!
	UnloadSceneInternal();

	// The unload callback may have requested a scene of its own, which replaces any earlier request.
	if (!mSceneToLoad.empty()) {
		sceneToLoad = mSceneToLoad;
		mSceneToLoad.clear();
	}

	// Load the new scene if needed.
	if (!sceneToLoad.empty()) {
		LoadSceneInternal(sceneToLoad);
	}
}

void SceneManager::LoadScene(const Common::String &name, const Function<void()> &callback, bool callEnterOnSceneLoad) {
	mSceneToLoad = name;
	mSceneLoadedCallback = callback;
	mCallEnterOnSceneLoad = callEnterOnSceneLoad;
}

void SceneManager::UnloadScene(const Function<void()> &callback) {
	mUnloadScene = true;
	mSceneUnloadedCallback = callback;
}

void SceneManager::LoadSceneInternal(const Common::String &name) {
	// Create the new scene.
	mScene = new Scene(name);

	// Take the settings of this load. While the scene loads and enters, a new scene can be requested (changing the members).
	Function<void()> loadedCallback = mSceneLoadedCallback;
	mSceneLoadedCallback = nullptr;
	bool callEnter = mCallEnterOnSceneLoad;

	// Initiate scene load on background thread.
	mSceneLoading = true;
	Loader::Load([this]() {
		mScene->Load();
	});

	// Wait for background loading to complete.
	Loader::DoAfterLoading([this, loadedCallback, callEnter]() {
		// Init the scene.
		// This is basically a continuation of the scene "Load", but with stuff to do on the main thread.
		mScene->Init();

		// If desired (usually yes), call the scene "Enter" function.
		// This acts like we just entered the scene from some other location. Usually the case, but not for loading save games.
		if (callEnter) {
			mScene->Enter();
		}

		// Done loading.
		mSceneLoading = false;

		// Execute scene load callback, if any.
		if (loadedCallback != nullptr) {
			loadedCallback();
		}
	});
}

void SceneManager::UnloadSceneInternal() {
	if (mScene != nullptr) {
		mScene->Unload();
		delete mScene;
		mScene = nullptr;
	}

	// Destroy any actors that are destroy on load.
	for (auto &actor : mActors) {
		if (actor->IsDestroyOnLoad()) {
			actor->Destroy();
		}
	}

	// After destroy pass, delete destroyed actors.
	DeleteDestroyedActors();

	// The global animator outlives scenes, but animations on it may be using assets that are about to be unloaded.
	Scene::StopGlobalAnimationsWithScope(AssetScope::Scene);

	// Unload any assets scoped to just the current scene.
	gAssetManager->UnloadAssets(AssetScope::Scene);

	// Do callback if any.
	if (mSceneUnloadedCallback != nullptr) {
		Function<void()> callback = mSceneUnloadedCallback;
		mSceneUnloadedCallback = nullptr;
		callback();
	}
}

void SceneManager::DeleteDestroyedActors() {
	// TODO: Maybe switch to a "swap to end then delete" strategy.

	// Use iterator so we can carefully erase and delete actors without too many headaches.
	auto it = mActors.begin();
	while (it != mActors.end()) {
		if ((*it)->IsDestroyed()) {
			Actor *actor = (*it);
			it = mActors.erase(it);
			delete actor;
		} else {
			++it;
		}
	}
}

} // namespace GK3
