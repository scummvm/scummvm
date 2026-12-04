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

#include "gk3/GK3/Scene/SceneData.h"

#include "gk3/GK3/Actions/ActionManager.h"
#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/Engine/Rendering/BSP.h"
#include "gk3/Engine/Reports/ReportManager.h"
#include "gk3/Engine/Sheep/SheepManager.h"
#include "gk3/Engine/Rendering/Skybox.h"
#include "gk3/Engine/Util/StringUtil.h"
#include "gk3/Engine/Rendering/Texture.h"
#include "gk3/GK3/Actors/WalkerBoundary.h"

namespace GK3 {

SceneData::SceneData(const std::string& location, const std::string& timeblock) : mTimeblock(timeblock)
{
    // Load general and specific SIF assets.
    mGeneralSIF = gAssetManager.LoadAsset<SceneInitFile>(location, AssetScope::Scene);
    mSpecificSIF = gAssetManager.LoadAsset<SceneInitFile>(location + timeblock, AssetScope::Scene);
}

SceneData::~SceneData()
{
    if(mOwnsSkybox && mSkybox != nullptr)
    {
        delete mSkybox;
    }
}

const SceneActor* SceneData::DetermineWhoEgoWillBe() const
{
    // Try to ascertain who is ego from the specific timeblock SIF.
    const SceneActor* ego = nullptr;
    if(mSpecificSIF != nullptr)
    {
        ego = mSpecificSIF->FindCurrentEgo();
    }

    // If no specific timeblock SIF, or it just didn't contain any ego info, fall back to general SIF.
    if(ego == nullptr && mGeneralSIF != nullptr)
    {
        ego = mGeneralSIF->FindCurrentEgo();
    }
    return ego;
}

void SceneData::ResolveSceneData()
{
    // GENERAL
    // Take general block from general SIF to start.
    if(mGeneralSIF != nullptr)
    {
        mGeneralSettings = mGeneralSIF->FindCurrentGeneralBlock();
    }

    // If there's a specific SIF, also get that general block and merge with the other one.
    // Specific SIF settings override general SIF settings, if set.
    if(mSpecificSIF != nullptr)
    {
        GeneralBlock specificBlock = mSpecificSIF->FindCurrentGeneralBlock();
        mGeneralSettings.TakeOverridesFrom(specificBlock);
    }

    // Load scene geometry (scene asset, BSP, BSP lightmap).
    mSceneGeometry.Load(mGeneralSettings.sceneAssetName);

    // Save floor name in BSP. This enables easier querying of floor data.
    if(mSceneGeometry.GetBSP() != nullptr)
    {
        mSceneGeometry.GetBSP()->SetFloorObjectName(mGeneralSettings.floorModelName);
    }

    // Figure out if we have a skybox, and set it to be rendered.
    // The skybox can be defined in any SIF or in the SceneAsset.
    // We'll give the SceneAsset priority, since most seem to be defined there.
    mSkybox = mSceneGeometry.GetSkybox();
    if(mSkybox == nullptr)
    {
        mSkybox = mGeneralSettings.CreateSkybox();
        mOwnsSkybox = true;
    }

    // Also figure out whether we have a walker boundary - if so, create one.
    if(!mGeneralSettings.walkerBoundaryTextureName.empty())
    {
        Texture* walkerTexture = gAssetManager.LoadAsset<Texture>(mGeneralSettings.walkerBoundaryTextureName, AssetScope::Scene);

        mWalkerBoundary = new WalkerBoundary();
        mWalkerBoundary->SetTexture(walkerTexture);
        mWalkerBoundary->SetSize(mGeneralSettings.walkerBoundarySize);
        mWalkerBoundary->SetOffset(mGeneralSettings.walkerBoundaryOffset);
    }

    // Build list of actors to use in the scene based on contents of the two SIFs.
    if(mGeneralSIF != nullptr)
    {
        AddActorBlocks(mGeneralSIF->GetActorBlocks());
    }
    if(mSpecificSIF != nullptr)
    {
        AddActorBlocks(mSpecificSIF->GetActorBlocks());
    }

    // Build list of models to use in the scene based on contents of the two SIFS.
    if(mGeneralSIF != nullptr)
    {
        AddModelBlocks(mGeneralSIF->GetModelBlocks());
    }
    if(mSpecificSIF != nullptr)
    {
        AddModelBlocks(mSpecificSIF->GetModelBlocks());
    }

    // And so on...
    if(mGeneralSIF != nullptr)
    {
        AddPositionBlocks(mGeneralSIF->GetPositionBlocks());
    }
    if(mSpecificSIF != nullptr)
    {
        AddPositionBlocks(mSpecificSIF->GetPositionBlocks());
    }

    if(mGeneralSIF != nullptr)
    {
        AddInspectCameraBlocks(mGeneralSIF->GetInspectCameraBlocks());
    }
    if(mSpecificSIF != nullptr)
    {
        AddInspectCameraBlocks(mSpecificSIF->GetInspectCameraBlocks());
    }

    if(mGeneralSIF != nullptr)
    {
        AddRoomCameraBlocks(mGeneralSIF->GetRoomCameraBlocks());
    }
    if(mSpecificSIF != nullptr)
    {
        AddRoomCameraBlocks(mSpecificSIF->GetRoomCameraBlocks());
    }

    if(mGeneralSIF != nullptr)
    {
        AddCinematicCameraBlocks(mGeneralSIF->GetCinematicCameraBlocks());
    }
    if(mSpecificSIF != nullptr)
    {
        AddCinematicCameraBlocks(mSpecificSIF->GetCinematicCameraBlocks());
    }

    if(mGeneralSIF != nullptr)
    {
        AddDialogueCameraBlocks(mGeneralSIF->GetDialogueCameraBlocks());
    }
    if(mSpecificSIF != nullptr)
    {
        AddDialogueCameraBlocks(mSpecificSIF->GetDialogueCameraBlocks());
    }

    if(mGeneralSIF != nullptr)
    {
        AddTriggerBlocks(mGeneralSIF->GetTriggerBlocks());
    }
    if(mSpecificSIF != nullptr)
    {
        AddTriggerBlocks(mSpecificSIF->GetTriggerBlocks());
    }

    if(mGeneralSIF != nullptr)
    {
        AddSoundtrackBlocks(mGeneralSIF->GetSoundtrackBlocks());
    }
    if(mSpecificSIF != nullptr)
    {
        AddSoundtrackBlocks(mSpecificSIF->GetSoundtrackBlocks());
    }

    if(mGeneralSIF != nullptr)
    {
        AddConversationBlocks(mGeneralSIF->GetConversationBlocks());
    }
    if(mSpecificSIF != nullptr)
    {
        AddConversationBlocks(mSpecificSIF->GetConversationBlocks());
    }

    // Clear actions from previous scene - we're about to populate here!
    gActionManager.ClearActionSets();

    // Add inventory action sets first (global-to-specific).
    gActionManager.AddInventoryActionSets(mTimeblock);

    // Add current scene general SIF action sets conditionally (in order defined in SIF file).
    if(mGeneralSIF != nullptr)
    {
        AddActionBlocks(mGeneralSIF->GetActionBlocks(), true);
    }

    // Add current scene specific SIFs action sets unconditionally (in order defined in SIF file).
    if(mSpecificSIF != nullptr)
    {
        AddActionBlocks(mSpecificSIF->GetActionBlocks(), false);
    }

    // Add global action sets (global-to-specific).
    gActionManager.AddGlobalActionSets(mTimeblock);
}

const ScenePosition* SceneData::GetScenePosition(const std::string& positionName) const
{
    for(size_t i = 0; i < mPositions.size(); i++)
    {
        if(StringUtil::EqualsIgnoreCase(mPositions[i]->label, positionName))
        {
            return mPositions[i];
        }
    }
    return nullptr;
}

const SceneCamera* SceneData::GetInspectCamera(const std::string& nounOrModel) const
{
    for(const SceneCamera* camera : mInspectCameras)
    {
        if(StringUtil::EqualsIgnoreCase(camera->label, nounOrModel))
        {
            return camera;
        }
    }
    return nullptr;
}

const RoomSceneCamera* SceneData::GetRoomCamera(const std::string& cameraName) const
{
    for(size_t i = 0; i < mRoomCameras.size(); i++)
    {
        if(StringUtil::EqualsIgnoreCase(mRoomCameras[i]->label, cameraName))
        {
            return mRoomCameras[i];
        }
    }
    return nullptr;
}

const SceneCamera* SceneData::GetCinematicCamera(const std::string& cameraName) const
{
    for(size_t i = 0; i < mCinematicCameras.size(); i++)
    {
        if(StringUtil::EqualsIgnoreCase(mCinematicCameras[i]->label, cameraName))
        {
            return mCinematicCameras[i];
        }
    }
    return nullptr;
}

const DialogueSceneCamera* SceneData::GetDialogueCamera(const std::string& cameraName) const
{
    for(size_t i = 0; i < mDialogueCameras.size(); i++)
    {
        if(StringUtil::EqualsIgnoreCase(mDialogueCameras[i]->label, cameraName))
        {
            return mDialogueCameras[i];
        }
    }
    return nullptr;
}

const SceneCamera* SceneData::GetAnyCameraWithName(const std::string& cameraName) const
{
    // Find camera or fail. Any *named* camera type is valid (not inspect cameras, for example).
    const SceneCamera* camera = GetRoomCamera(cameraName);
    if(camera == nullptr)
    {
        camera = GetCinematicCamera(cameraName);
        if(camera == nullptr)
        {
            camera = GetDialogueCamera(cameraName);
        }
    }
    return camera;
}

const DialogueSceneCamera* SceneData::GetInitialDialogueCameraForConversation(const std::string& conversationName) const
{
    for(size_t i = 0; i < mDialogueCameras.size(); i++)
    {
        if(mDialogueCameras[i]->isInitial && StringUtil::EqualsIgnoreCase(mDialogueCameras[i]->dialogueName, conversationName))
        {
            return mDialogueCameras[i];
        }
    }
    return nullptr;
}

const DialogueSceneCamera* SceneData::GetFinalDialogueCameraForConversation(const std::string& conversationName) const
{
    for(size_t i = 0; i < mDialogueCameras.size(); i++)
    {
        if(mDialogueCameras[i]->isFinal && StringUtil::EqualsIgnoreCase(mDialogueCameras[i]->dialogueName, conversationName))
        {
            return mDialogueCameras[i];
        }
    }
    return nullptr;
}

std::vector<const SceneConversation*> SceneData::GetConversationSettings(const std::string& conversationName) const
{
    std::vector<const SceneConversation*> settings;
    for(size_t i = 0; i < mConversations.size(); i++)
    {
        if(StringUtil::EqualsIgnoreCase(mConversations[i]->name, conversationName))
        {
            settings.push_back(mConversations[i]);
        }
    }
    return settings;
}

const SceneModel* SceneData::FindSceneModelForLoad(const std::string& modelName)
{
    const SceneModel* sceneModel = nullptr;
    if(mSpecificSIF != nullptr)
    {
        sceneModel = mSpecificSIF->FindModel(modelName);
    }
    if(sceneModel == nullptr && mGeneralSIF != nullptr)
    {
        sceneModel = mGeneralSIF->FindModel(modelName);
    }
    return sceneModel;
}

const SceneActor* SceneData::FindSceneActorForLoad(const std::string& modelName)
{
    const SceneActor* sceneActor = nullptr;
    if(mSpecificSIF != nullptr)
    {
        sceneActor = mSpecificSIF->FindActor(modelName);
    }
    if(sceneActor == nullptr && mGeneralSIF != nullptr)
    {
        sceneActor = mGeneralSIF->FindActor(modelName);
    }
    return sceneActor;
}

void SceneData::AddActorBlocks(const std::vector<ConditionalBlock<SceneActor>>& actorBlocks)
{
    for(auto& block : actorBlocks)
    {
        if(gSheepManager.Evaluate(block.condition))
        {
            for(auto& actor : block.items)
            {
                mActors.push_back(&actor);
            }
        }
    }
}

void SceneData::AddModelBlocks(const std::vector<ConditionalBlock<SceneModel>>& modelBlocks)
{
    for(auto& block : modelBlocks)
    {
        if(gSheepManager.Evaluate(block.condition))
        {
            for(auto& model : block.items)
            {
                mModels.push_back(&model);
            }
        }
    }
}

void SceneData::AddPositionBlocks(const std::vector<ConditionalBlock<ScenePosition>>& positionBlocks)
{
    for(auto& block : positionBlocks)
    {
        if(gSheepManager.Evaluate(block.condition))
        {
            for(auto& position : block.items)
            {
                mPositions.push_back(&position);
            }
        }
    }
}

void SceneData::AddInspectCameraBlocks(const std::vector<ConditionalBlock<SceneCamera>>& cameraBlocks)
{
    for(auto& block : cameraBlocks)
    {
        if(gSheepManager.Evaluate(block.condition))
        {
            for(auto& camera : block.items)
            {
                mInspectCameras.push_back(&camera);
            }
        }
    }
}

void SceneData::AddRoomCameraBlocks(const std::vector<ConditionalBlock<RoomSceneCamera>>& cameraBlocks)
{
    for(auto& block : cameraBlocks)
    {
        if(gSheepManager.Evaluate(block.condition))
        {
            for(auto& camera : block.items)
            {
                // Since we're iterating cameras anyway, save the default camera if we come across it.
                // If multiple defaults are specified, the last one specified wins out.
                if(camera.isDefault || mRoomCameras.size() == 0)
                {
                    mDefaultRoomCamera = &camera;
                }
                mRoomCameras.push_back(&camera);
            }
        }
    }
}

void SceneData::AddCinematicCameraBlocks(const std::vector<ConditionalBlock<SceneCamera>>& cameraBlocks)
{
    for(auto& block : cameraBlocks)
    {
        if(gSheepManager.Evaluate(block.condition))
        {
            for(auto& camera : block.items)
            {
                mCinematicCameras.push_back(&camera);
            }
        }
    }
}

void SceneData::AddDialogueCameraBlocks(const std::vector<ConditionalBlock<DialogueSceneCamera>>& cameraBlocks)
{
    for(auto& block : cameraBlocks)
    {
        if(gSheepManager.Evaluate(block.condition))
        {
            for(auto& camera : block.items)
            {
                mDialogueCameras.push_back(&camera);
            }
        }
    }
}

void SceneData::AddTriggerBlocks(const std::vector<ConditionalBlock<SceneRegionOrTrigger>>& triggerBlocks)
{
    for(auto& block : triggerBlocks)
    {
        if(gSheepManager.Evaluate(block.condition))
        {
            for(auto& trigger : block.items)
            {
                mTriggers.push_back(&trigger);
            }
        }
    }
}

void SceneData::AddSoundtrackBlocks(const std::vector<ConditionalBlock<Soundtrack*>>& soundtrackBlocks)
{
    for(auto& block : soundtrackBlocks)
    {
        if(gSheepManager.Evaluate(block.condition))
        {
            mSoundtracks.insert(mSoundtracks.end(), block.items.begin(), block.items.end());
        }
    }
}

void SceneData::AddConversationBlocks(const std::vector<ConditionalBlock<SceneConversation>>& conversationBlocks)
{
    for(auto& block : conversationBlocks)
    {
        if(gSheepManager.Evaluate(block.condition))
        {
            for(auto& conversation : block.items)
            {
                mConversations.push_back(&conversation);
            }
        }
    }
}

void SceneData::AddActionBlocks(const std::vector<ConditionalBlock<NVC*>>& actionSetBlocks, bool performNameCheck)
{
    for(auto& block : actionSetBlocks)
    {
        if(gSheepManager.Evaluate(block.condition))
        {
            for(auto& nvc : block.items)
            {
                if(performNameCheck)
                {
                    gActionManager.AddActionSetIfForTimeblock(nvc->GetName(), mTimeblock);
                }
                else
                {
                    gActionManager.AddActionSet(nvc->GetName());
                }
            }
        }
        else
        {
            gReportManager.Log("Generic", StringUtil::Format("Skipping header `%s`.", block.conditionText.c_str()));
        }
    }
}

} // namespace GK3
