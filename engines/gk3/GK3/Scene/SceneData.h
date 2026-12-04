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

// The logic in GK3 for what scene assets should be loaded and used for
// particular timeblocks is not entirely straightforward. Each location has
// a "general" SIF, plus sometimes a "specific" SIF for current location/timeblock.
//
// Also, assets referenced by the general/specific SIFs have particular rules
// for when to load, and what overrides what, if both SIFs define the same key.
// For example, the skybox can be defined in either SIF, or in either SIF's scene model!
//
// This class takes care of sorting out the above logic, so the Scene itself
// can just worry about using the data, and not deal with loading and override intricacies.
//
#ifndef GK3_GK3_SCENE_SCENEDATA_H
#define GK3_GK3_SCENE_SCENEDATA_H

#include "common/str.h"
#include "common/array.h"

#include "gk3/GK3/Scene/SceneAsset.h"
#include "gk3/GK3/Scene/SceneGeometryData.h"
#include "gk3/GK3/Scene/SceneInitFile.h"
#include "gk3/GK3/Timeblock.h"
#include "math/vector3d.h"

namespace GK3 {

struct Action;
class BSP;
class BSPLightmap;
class GKActor;
class NVC;
class Skybox;
class Soundtrack;
class WalkerBoundary;

class SceneData {
public:
	SceneData(const Common::String &location, const Common::String &timeblock);
	~SceneData();

	// SCENE RESOLUTION
	const SceneActor *DetermineWhoEgoWillBe() const;
	void ResolveSceneData();

	// SCENE SETTINGS
	const Timeblock &GetTimeblock() const { return mTimeblock; }
	BSP *GetBSP() const { return mSceneGeometry.GetBSP(); }
	Skybox *GetSkybox() const { return mSkybox; }
	WalkerBoundary *GetWalkerBoundary() const { return mWalkerBoundary; }
	const Common::String &GetFloorModelName() const { return mGeneralSettings.floorModelName; }
	const Common::Array<Common::String> &GetCameraBoundsModelNames() const { return mGeneralSettings.cameraBoundsModelNames; }

	const Math::Vector3d &GetGlobalLightPosition() const { return mGeneralSettings.globalLightPosition; }

	// ACTORS/MODELS
	const Common::Array<const SceneActor *> &GetActors() const { return mActors; }
	const Common::Array<const SceneModel *> &GetModels() const { return mModels; }

	// POSITIONS
	const Common::Array<const ScenePosition *> &GetScenePositions() const { return mPositions; }
	const ScenePosition *GetScenePosition(const Common::String &positionName) const;

	// CAMERAS
	const SceneCamera *GetInspectCamera(const Common::String &nounOrModel) const;
	const RoomSceneCamera *GetDefaultRoomCamera() const { return mDefaultRoomCamera; }
	const RoomSceneCamera *GetRoomCamera(const Common::String &cameraName) const;
	const SceneCamera *GetCinematicCamera(const Common::String &cameraName) const;
	const DialogueSceneCamera *GetDialogueCamera(const Common::String &cameraName) const;
	const SceneCamera *GetAnyCameraWithName(const Common::String &cameraName) const;

	const DialogueSceneCamera *GetInitialDialogueCameraForConversation(const Common::String &conversationName) const;
	const DialogueSceneCamera *GetFinalDialogueCameraForConversation(const Common::String &conversationName) const;

	// REGIONS/TRIGGERS
	const Common::Array<const SceneRegionOrTrigger *> &GetTriggers() const { return mTriggers; }

	// SOUNDTRACK
	const Common::Array<Soundtrack *> &GetSoundtracks() const { return mSoundtracks; }

	// CONVERSATIONS
	Common::Array<const SceneConversation *> GetConversationSettings(const Common::String &conversationName) const;

	const SceneModel *FindSceneModelForLoad(const Common::String &modelName);
	const SceneActor *FindSceneActorForLoad(const Common::String &modelName);

private:
	Timeblock mTimeblock;

	// Every location *must* have a general SIF.
	// Specific SIFs, however, are optional.
	SceneInitFile *mGeneralSIF = nullptr;
	SceneInitFile *mSpecificSIF = nullptr;

	// The general block to be used by the scene.
	GeneralBlock mGeneralSettings;

	// The scene geometry - includes scene asset, BSP, BSP lightmap, and skybox.
	SceneGeometryData mSceneGeometry;

	// The skybox the scene should use.
	// This can be defined in serveral spots. The priority is:
	// 1) Skybox from Specific SIF's Scene Model.
	// 2) Skybox from Specific SIF.
	// 3) Skybox from General SIF's Scene Model.
	// 4) Skybox from General SIF.
	Skybox *mSkybox = nullptr;
	bool mOwnsSkybox = false;

	// Walker boundary for the scene, if any.
	WalkerBoundary *mWalkerBoundary = nullptr;

	// Models to use for camera boundaries.
	Common::Array<Model *> mCameraBoundaryModels;

	// Combined generic and specific actors to spawn.
	Common::Array<const SceneActor *> mActors;

	// Combined generic and specific models to spawn.
	Common::Array<const SceneModel *> mModels;

	// Combined generic and specific positions to use.
	Common::Array<const ScenePosition *> mPositions;

	// Combined generic and specific cameras to use.
	Common::Array<const SceneCamera *> mInspectCameras;
	Common::Array<const RoomSceneCamera *> mRoomCameras;
	const RoomSceneCamera *mDefaultRoomCamera = nullptr;
	Common::Array<const SceneCamera *> mCinematicCameras;
	Common::Array<const DialogueSceneCamera *> mDialogueCameras;

	// Combined regions & triggers to use.
	Common::Array<const SceneRegionOrTrigger *> mTriggers;

	// Combined generic and specific soundtracks to use.
	Common::Array<Soundtrack *> mSoundtracks;

	// Combined generic and specific conversation settings to use.
	Common::Array<const SceneConversation *> mConversations;

	// Combined generic and specific action sets.
	// Each set contains multiple actions.
	Common::Array<NVC *> mActionSets;

	void AddActorBlocks(const Common::Array<ConditionalBlock<SceneActor>> &actorBlocks);
	void AddModelBlocks(const Common::Array<ConditionalBlock<SceneModel>> &modelBlocks);
	void AddPositionBlocks(const Common::Array<ConditionalBlock<ScenePosition>> &positionBlocks);

	void AddInspectCameraBlocks(const Common::Array<ConditionalBlock<SceneCamera>> &cameraBlocks);
	void AddRoomCameraBlocks(const Common::Array<ConditionalBlock<RoomSceneCamera>> &cameraBlocks);
	void AddCinematicCameraBlocks(const Common::Array<ConditionalBlock<SceneCamera>> &cameraBlocks);
	void AddDialogueCameraBlocks(const Common::Array<ConditionalBlock<DialogueSceneCamera>> &cameraBlocks);

	void AddTriggerBlocks(const Common::Array<ConditionalBlock<SceneRegionOrTrigger>> &triggerBlocks);

	void AddSoundtrackBlocks(const Common::Array<ConditionalBlock<Soundtrack *>> &soundtrackBlocks);

	void AddConversationBlocks(const Common::Array<ConditionalBlock<SceneConversation>> &conversationBlocks);

	void AddActionBlocks(const Common::Array<ConditionalBlock<NVC *>> &actionSetBlocks, bool performNameCheck);
};

} // namespace GK3

#endif
