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

// Encapsulates all the loaded actors and components for a single conceptual
// location or place in the game. A scene can represent a single level, a set
// of menus, or a particular location in a game.
//
// For GK3, a "scene" is a particular location in the game world (Lobby, Dining Room,
// Room 25, Train Station, etc). The game can only be "in" one scene at a time.
//
// From GK3 docs: "a stage is everything associated with a specific game location
// during a specific timeblock (e.g. Dining Room, Day 1, 10am)."
//
#ifndef GK3_GK3_SCENE_SCENE_H
#define GK3_GK3_SCENE_SCENE_H

#include "common/str.h"
#include "common/array.h"

#include "gk3/Engine/Assets/Asset.h"
#include "gk3/Engine/Primitives/Collisions.h"
#include "gk3/GK3/Scene/SceneConstruction.h"
#include "gk3/GK3/Scene/SceneData.h"
#include "gk3/GK3/Scene/SceneLayer.h"
#include "gk3/GK3/Timeblock.h"
#include "math/ray.h"
#include "math/vector3d.h"

namespace GK3 {

class ActionBar;
class Animator;
class BSP;
class BSPActor;
class GameCamera;
class GKActor;
class GKObject;
class GKProp;
class PersistState;
struct SceneModel;
class SIF;
class Skybox;
class SoundtrackPlayer;
class StatusOverlay;

struct SceneCastResult {
	RaycastHit hitInfo;
	GKObject *hitObject = nullptr;
};

class Scene {
public:
	static const char *GetEgoName();

	static Animator *GetGlobalAnimator();

	// Stops (without callbacks) animations on the global animator that use assets of this scope.
	// Call before unloading assets of that scope.
	static void StopGlobalAnimationsWithScope(AssetScope scope);

	// Forgets the ego name and global animator (call after all actors have been deleted).
	static void ResetState();
	static Animator *GetActiveAnimator();

	Scene(const Common::String &name);
	~Scene();

	void Load();
	void Unload();
	bool IsLoaded() const { return mSceneData != nullptr; }

	void Init();
	void Enter();
	void Update(float deltaTime);

	bool InitEgoPosition(const Common::String &positionName);
	void SetCameraPosition(const Common::String &cameraName);
	void SetCameraPositionForConversation(const Common::String &conversationName, bool isInitial);
	void GlideToCameraPosition(const Common::String &cameraName, Function<void()> finishCallback);

	SceneCastResult Raycast(const Math::Ray &ray, bool interactiveOnly, GKObject **ignore = nullptr, int ignoreCount = 1) const;
	SceneCastResult RaycastAABBs(const Math::Ray &ray, GKObject **ignore = nullptr, int ignoreCount = 1) const;
	void Interact(const Math::Ray &ray, GKObject *interactHint = nullptr);
	void SkipCurrentAction();

	GKActor *GetEgo() const { return mEgo; }
	void SetEgo(const Common::String &actorName);

	GKObject *GetSceneObjectByModelName(const Common::String &modelName) const;
	BSPActor *GetBSPActorByModelName(const Common::String &modelName) const;
	BSPActor *GetHitTestByModelName(const Common::String &modelName) const;
	GKProp *GetPropByModelName(const Common::String &modelName) const;

	GKObject *GetSceneObjectByNoun(const Common::String &noun) const;
	GKProp *GetPropByNoun(const Common::String &noun) const;
	GKActor *GetActorByNoun(const Common::String &noun) const;

	const ScenePosition *GetPosition(const Common::String &positionName) const;
	float GetFloorY(const Math::Vector3d &position) const;
	bool GetFloorInfo(const Math::Vector3d &position, float &outHeight, Texture *&outTexture);

	void ApplyTextureToSceneModel(const Common::String &modelName, Texture *texture);
	void SetSceneModelVisibility(const Common::String &modelName, bool visible);
	bool IsSceneModelVisible(const Common::String &modelName) const;
	bool DoesSceneModelExist(const Common::String &modelName) const;

	void SetFixedModelLighting(const Common::String &modelName, const Color32 &color);

	void SetPaused(bool paused);
	bool IsPaused() const { return mPaused; }

	void InspectActiveObject(const Function<void()> &finishCallback);
	void InspectObject(const Common::String &noun, const Function<void()> &finishCallback);
	void InspectObject(const Common::String &noun, const Common::String &cameraName, const Function<void()> &finishCallback);
	void InspectObject(const Common::String &noun, const SceneCamera *camera, const Function<void()> &finishCallback);
	void UninspectObject(const Function<void()> &finishCallback);

	void OverrideSceneAsset(const Common::String &sceneAssetName, const Common::String &floorModelName = "");
	void ClearSceneAssetOverride();

	void SetWalkOverride(const Function<void()> &callback) { mWalkOverrideCallback = callback; }

	SceneData *GetSceneData() const { return mSceneData; }
	Animator *GetAnimator() const { return mAnimator; }
	SoundtrackPlayer *GetSoundtrackPlayer() const { return mSoundtrackPlayer; }
	GameCamera *GetCamera() const { return mCamera; }
	StatusOverlay *GetStatusOverlay() const { return mStatusOverlay; }
	SceneConstruction &GetConstruction() { return mConstruction; }

	void OnPersist(PersistState &ps);
	void AddPersistCallback(const Function<void(PersistState &)> &callback) { mPersistCallbacks.push_back(callback); }

private:
	// Layer for the scene.
	SceneLayer mLayer;

	// Location is 3-letter code (e.g. DIN).
	Common::String mLocation;

	// Timeblock is day/time code (e.g. 110A).
	Timeblock mTimeblock;

	// Contains scene data references for the current location/timeblock.
	// If not null, means we're loaded!
	SceneData *mSceneData = nullptr;

	// On rare occasions (binocs, scene lighting changes), the scene's BSP gets overridden with another scene's BSP.
	Common::String mOverrideSceneName;
	BSP *mOverrideBSP = nullptr;

	// The animation player for the scene.
	Animator *mAnimator = nullptr;

	// The soundtrack player for the scene.
	SoundtrackPlayer *mSoundtrackPlayer = nullptr;

	// The status overlay for the scene.
	StatusOverlay *mStatusOverlay = nullptr;

	// The game camera used to move around.
	GameCamera *mCamera = nullptr;

	// Contains ALL GKObject-derived objects spawned into the current scene.
	// That includes: GKActors, GKProps, and all BSPActors (including hit tests). EVERYTHING!
	Common::Array<GKObject *> mAllGKObjects;

	// All the GKActors spawned into the scene - basically all human or animal objects.
	Common::Array<GKActor *> mActors;

	// All the GKProps spawned into the scene - usually simple objects that can animate or move.
	Common::Array<GKProp *> mProps;

	// All BSPActors (including hit tests). Similar to props, but baked into BSP geometry, so can't animate at all.
	Common::Array<BSPActor *> mBSPActors;

	// Only BSPActors that are hit tests. These are invisible, but still interactive.
	Common::Array<BSPActor *> mHitTests;

	// The skyboxes can also have hit tests, but they use a different system!
	// In this case, a palette index is mapped to a simple object with a noun.
	Common::HashMap<uint8_t, GKObject *> mSkyboxHitTests;

	// The Actor the player is controlling in this scene.
	const SceneActor *mEgoSceneActor = nullptr;
	GKActor *mEgo = nullptr;

	// The name of the last Ego the player was controlling, including the current scene.
	// This is static so we can query who was the last Ego even if a scene is not loaded (e.g. on the Map).
	static Common::String &EgoName();

	// The most recently "active" object.
	// In other words, the last object the action bar was shown for.
	GKObject *mActiveObject = nullptr;

	// If true, the scene is paused (won't update).
	bool mPaused = false;

	// Helper class for dealing with scene construction (e.g. editor/tool) support.
	SceneConstruction mConstruction;

	// If set, Ego won't walk when the floor is clicked - instead this callback will be called.
	Function<void()> mWalkOverrideCallback = nullptr;

	// During save/load, scene-specific objects can register to be included in the save/load code.
	// For example, in the Chessboard scene, the Chessboard object registers a callback so it can save/load chessboard state as part of a save.
	Common::Array<Function<void(PersistState &)>> mPersistCallbacks;

	GKObject *CreateSceneModel(const SceneModel *sceneModel);
	GKActor *CreateSceneActor(const SceneActor *sceneActor);

	void ApplyAmbientLightColorToActors();
	BSP *GetBSP() const;
	void ExecuteAction(const Action *action);
};

/*
What do we need to do to load a stage?
 1) Parse general SIF asset for the stage.
 2) Parse specific SIF asset for the current timeblock.
 3) Parse SCN asset specified in SIF.
 4) Parse BSP asset specified in SCN.
 5) Set BSP to be rendered.
 6) Load and use boundary map for walking
 7) Load and use camera bounds for the camera movement.
 8) Set global light values.
 9) Load and render skybox.
 10) Load, place, and initialize any actors in the stage.
 11) Load, place, and initialize any models in the stage.
 12) Position camera based on "default" ROOM_CAMERAS entry (or first item).
 13) Load and parse NVC files for current day.
*/

} // namespace GK3

#endif
