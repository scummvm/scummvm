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

#include "gk3/Engine/Sheep/API/SheepAPI_Scene.h"

#include "gk3/GK3/Animation/Animation.h"
#include "gk3/GK3/Animation/Animator.h"
#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/Engine/Rendering/BSPActor.h"
#include "gk3/GK3/Actors/CharacterManager.h"
#include "gk3/GK3/Actors/GKActor.h"
#include "gk3/Engine/Rendering/MeshRenderer.h"
#include "gk3/Engine/Reports/ReportManager.h"
#include "gk3/GK3/Scene/SceneManager.h"
#include "gk3/GK3/Scene/SceneData.h"
#include "gk3/GK3/Scene/SceneFunctions.h"
#include "gk3/Engine/Util/StringUtil.h"
#include "gk3/GK3/Actors/WalkerBoundary.h"

namespace GK3 {

using namespace std;

shpvoid CallSceneFunction(const std::string& parameter)
{
    SceneFunctions::Execute(parameter, AddWait());
    return 0;
}
RegFunc1(CallSceneFunction, void, string, WAITABLE, REL_FUNC);

shpvoid SetScene(const std::string& sceneName)
{
    gSceneManager.GetScene()->OverrideSceneAsset(sceneName);
    return 0;
}
RegFunc1(SetScene, void, string, IMMEDIATE, REL_FUNC);

shpvoid SetSceneNoPreloadTextures(const std::string& sceneName)
{
    // In the original game, there may have been a distinction here, but we can just do SetScene here.
    SetScene(sceneName);
    return shpvoid();
}
RegFunc1(SetSceneNoPreloadTextures, void, string, IMMEDIATE, REL_FUNC);

shpvoid UploadSceneLightmaps(const std::string& sceneName)
{
    // As far as I know, we don't actually need to do anything in this function.
    // The way lightmaps are implemented ensures they are always uploaded by default.
    return shpvoid();
}
RegFunc1(UploadSceneLightmaps, void, string, IMMEDIATE, REL_FUNC);

shpvoid SetEgo(const std::string& actorName)
{
    gSceneManager.GetScene()->SetEgo(actorName);
    return 0;
}
RegFunc1(SetEgo, void, string, IMMEDIATE, REL_FUNC);

int IsCurrentEgo(const std::string& actorName)
{
    const std::string& egoName = Scene::GetEgoName();
    return StringUtil::EqualsIgnoreCase(egoName, actorName) ? 1 : 0;
}
RegFunc1(IsCurrentEgo, int, string, IMMEDIATE, REL_FUNC);

std::string GetEgoName()
{
    return Scene::GetEgoName();
}
RegFunc0(GetEgoName, string, IMMEDIATE, REL_FUNC);

shpvoid InitEgoPosition(const std::string& positionName)
{
    if(!gSceneManager.GetScene()->InitEgoPosition(positionName))
    {
        ExecError();
    }
    return 0;
}
RegFunc1(InitEgoPosition, void, string, IMMEDIATE, REL_FUNC);

shpvoid SetActorPosition(const std::string& actorName, const std::string& positionName)
{
    // Get needed data.
    GKActor* actor = gSceneManager.GetScene()->GetActorByNoun(actorName);
    const ScenePosition* scenePosition = gSceneManager.GetScene()->GetPosition(positionName);

    // If either is null, log an error.
    if(actor == nullptr || scenePosition == nullptr)
    {
        ExecError();
        return 0;
    }

    // If the actor is walking, force-setting their position causes the walk to cancel.
    // This matches the behavior observed in the original game.
    actor->GetWalker()->StopWalk();

    // Set the position.
    actor->SetPosition(scenePosition->position);

    // Docs are unclear about this, but appears that heading is also set.
    actor->SetHeading(scenePosition->heading);

    // This also *appears* to sample the actor's walk anim, to ensure the character is in a default "standing" position.
    // If we don't do this, the characters are sometimes positioned incorrectly (e.g. 207A Poussin's Tomb).
    gSceneManager.GetScene()->GetAnimator()->Sample(actor->GetConfig()->walkStartAnim, 0);
    return 0;
}
RegFunc2(SetActorPosition, void, string, string, IMMEDIATE, REL_FUNC);

shpvoid DumpActorPosition(const std::string& actorName)
{
    GKActor* actor = gSceneManager.GetScene()->GetActorByNoun(actorName);
    if(actor != nullptr)
    {
        actor->DumpPosition();
    }
    else
    {
        ExecError();
    }
    return 0;
}
RegFunc1(DumpActorPosition, void, string, IMMEDIATE, DEV_FUNC);

int IsActorNear(const std::string& actorName, const std::string& positionName, float distance)
{
    // Make sure distance is valid.
    if(distance < 0.0f)
    {
        gReportManager.Log("Warning", StringUtil::Format("Warning: distance of %f is not valid - must be >= 0.", distance));
        ExecError();
        return 0;
    }

    // Get actor and position, or fail.
    GKActor* actor = gSceneManager.GetScene()->GetActorByNoun(actorName);
    if(actor != nullptr)
    {
        const ScenePosition* scenePosition = gSceneManager.GetScene()->GetPosition(positionName);
        if(scenePosition != nullptr)
        {
            // Distance check.
            return (actor->GetPosition() - scenePosition->position).GetLengthSq() < distance * distance;
        }
    }

    // Something was null...
    ExecError();
    return 0;
}
RegFunc3(IsActorNear, int, string, string, float, IMMEDIATE, REL_FUNC);

int IsWalkingActorNear(const std::string& actorName, const std::string& positionName, float distance)
{
    // Make sure distance is valid.
    if(distance < 0.0f)
    {
        gReportManager.Log("Warning", StringUtil::Format("Warning: distance of %f is not valid - must be >= 0.", distance));
        ExecError();
        return 0;
    }

    // Get actor and position, or fail.
    GKActor* actor = gSceneManager.GetScene()->GetActorByNoun(actorName);
    if(actor != nullptr)
    {
        const ScenePosition* scenePosition = gSceneManager.GetScene()->GetPosition(positionName);
        if(scenePosition != nullptr)
        {
            return (actor->GetWalkDestination() - scenePosition->position).GetLengthSq() < distance * distance;
        }
    }

    // Something was null...
    ExecError();
    return 0;
}
RegFunc3(IsWalkingActorNear, int, string, string, float, IMMEDIATE, REL_FUNC);

/*
std::string GetIndexedPosition(int index)
{
    return "";
}
RegFunc1(GetIndexedPosition, string, int, IMMEDIATE, DEV_FUNC);

int GetPositionCount()
{
    return 0;
}
RegFunc0(GetPositionCount, int, IMMEDIATE, DEV_FUNC);
*/

int DoesActorExist(const std::string& actorName)
{
    GKActor* actor = gSceneManager.GetScene()->GetActorByNoun(actorName);
    return actor != nullptr ? 1 : 0;
}
RegFunc1(DoesActorExist, int, string, IMMEDIATE, REL_FUNC);

int DoesModelExist(const std::string& modelName)
{
    GKObject* object = gSceneManager.GetScene()->GetSceneObjectByModelName(modelName);
    return object != nullptr ? 1 : 0;
}
RegFunc1(DoesModelExist, int, string, IMMEDIATE, REL_FUNC);

int IsModelVisible(const std::string& modelName)
{
    GKObject* object = gSceneManager.GetScene()->GetSceneObjectByModelName(modelName);
    if(object != nullptr)
    {
        return object->IsActive() ? 1 : 0;
    }
    return 0;
}
RegFunc1(IsModelVisible, int, string, IMMEDIATE, REL_FUNC);

shpvoid ShowModel(const std::string& modelName)
{
    GKObject* object = gSceneManager.GetScene()->GetSceneObjectByModelName(modelName);
    if(object != nullptr)
    {
        object->SetActive(true);
    }
    return 0;
}
RegFunc1(ShowModel, void, string, IMMEDIATE, REL_FUNC);

shpvoid HideModel(const std::string& modelName)
{
    GKObject* object = gSceneManager.GetScene()->GetSceneObjectByModelName(modelName);
    if(object != nullptr)
    {
        object->SetActive(false);
    }
    return 0;
}
RegFunc1(HideModel, void, string, IMMEDIATE, REL_FUNC);

int DoesSceneModelExist(const std::string& modelName)
{
    return gSceneManager.GetScene()->DoesSceneModelExist(modelName) ? 1 : 0;
}
RegFunc1(DoesSceneModelExist, int, string, IMMEDIATE, REL_FUNC);

int IsSceneModelVisible(const std::string& modelName)
{
    return gSceneManager.GetScene()->IsSceneModelVisible(modelName) ? 1 : 0;
}
RegFunc1(IsSceneModelVisible, int, string, IMMEDIATE, REL_FUNC);

shpvoid ShowSceneModel(const std::string& modelName)
{
    gSceneManager.GetScene()->SetSceneModelVisibility(modelName, true);
    return 0;
}
RegFunc1(ShowSceneModel, void, string, IMMEDIATE, REL_FUNC);

shpvoid HideSceneModel(const std::string& modelName)
{
    gSceneManager.GetScene()->SetSceneModelVisibility(modelName, false);
    return 0;
}
RegFunc1(HideSceneModel, void, string, IMMEDIATE, REL_FUNC);

shpvoid EnableHitTestModel(const std::string& modelName)
{
    BSPActor* hitTestActor = gSceneManager.GetScene()->GetHitTestByModelName(modelName);
    if(hitTestActor != nullptr)
    {
        hitTestActor->SetActive(true);
    }
    return 0;
}
RegFunc1(EnableHitTestModel, void, string, IMMEDIATE, REL_FUNC);

shpvoid DisableHitTestModel(const std::string& modelName)
{
    BSPActor* hitTestActor = gSceneManager.GetScene()->GetHitTestByModelName(modelName);
    if(hitTestActor != nullptr)
    {
        hitTestActor->SetActive(false);
    }
    return 0;
}
RegFunc1(DisableHitTestModel, void, string, IMMEDIATE, REL_FUNC);

/*
shpvoid ShowModelGroup(std::string groupName)
{
    return 0;
}
RegFunc1(ShowModelGroup, void, string, IMMEDIATE, REL_FUNC);

shpvoid HideModelGroup(std::string groupName)
{
    return 0;
}
RegFunc1(HideModelGroup, void, string, IMMEDIATE, REL_FUNC);
*/

shpvoid WalkerBoundaryBlockModel(const std::string& modelName)
{
    // Find the object/model or fail.
    GKObject* obj = gSceneManager.GetScene()->GetSceneObjectByModelName(modelName);
    if(obj == nullptr || obj->GetMeshRenderer() == nullptr)
    {
        ExecError();
        return 0;
    }

    // Get the AABB for the object, as this is the area that's blocked.
    AABB modelAABB = obj->GetMeshRenderer()->GetAABB();
    Vector3 min = modelAABB.GetMin();
    Vector3 max = modelAABB.GetMax();

    // We need to convert to a Rect, as the walker boundary is flat.
    // So, just get rid of the Y-component.
    Rect worldRect(Vector2(min.x, min.z), Vector2(max.x, max.z));
    gSceneManager.GetScene()->GetSceneData()->GetWalkerBoundary()->SetUnwalkableRect(modelName, worldRect);
    return 0;
}
RegFunc1(WalkerBoundaryBlockModel, void, string, IMMEDIATE, REL_FUNC);

shpvoid WalkerBoundaryUnblockModel(const std::string& modelName)
{
    gSceneManager.GetScene()->GetSceneData()->GetWalkerBoundary()->ClearUnwalkableRect(modelName);
    return 0;
}
RegFunc1(WalkerBoundaryUnblockModel, void, string, IMMEDIATE, REL_FUNC);

shpvoid WalkerBoundaryBlockRegion(int regionIndex, int regionBoundaryIndex)
{
    gSceneManager.GetScene()->GetSceneData()->GetWalkerBoundary()->SetRegionBlocked(regionIndex, regionBoundaryIndex, true);
    return 0;
}
RegFunc2(WalkerBoundaryBlockRegion, void, int, int, IMMEDIATE, REL_FUNC);

shpvoid WalkerBoundaryUnblockRegion(int regionIndex, int regionBoundaryIndex)
{
    gSceneManager.GetScene()->GetSceneData()->GetWalkerBoundary()->SetRegionBlocked(regionIndex, regionBoundaryIndex, false);
    return 0;
}
RegFunc2(WalkerBoundaryUnblockRegion, void, int, int, IMMEDIATE, REL_FUNC);

/*
shpvoid WalkNear(std::string actorName, std::string positionName)
{
    return 0;
}
RegFunc2(WalkNear, void, string, string, WAITABLE, REL_FUNC);

shpvoid WalkNearModel(std::string actorName, std::string modelName)
{
    return 0;
}
RegFunc2(WalkNearModel, void, string, string, WAITABLE, REL_FUNC);
*/

shpvoid WalkTo(const std::string& actorName, const std::string& positionName)
{
    // If not in a scene, we'll just ignore walk to request.
    Scene* scene = gSceneManager.GetScene();
    if(scene == nullptr)
    {
        return 0;
    }

    // Get actor.
    GKActor* actor = scene->GetActorByNoun(actorName);
    if(actor == nullptr)
    {
        ExecError();
        return 0;
    }

    // Get position.
    const ScenePosition* scenePosition = scene->GetPosition(positionName);
    if(scenePosition == nullptr)
    {
        ExecError();
        return 0;
    }

    // Ok, we can actually do the walk to it seems!
    actor->WalkToExact(scenePosition->position, scenePosition->heading, AddWait(), false);
    return 0;
}
RegFunc2(WalkTo, void, string, string, WAITABLE, REL_FUNC);

shpvoid WalkToAnimation(const std::string& actorName, const std::string& animationName)
{
    // If not in a scene, we'll just ignore walk to request.
    Scene* scene = gSceneManager.GetScene();
    if(scene == nullptr)
    {
        return 0;
    }

    // Get actor.
    GKActor* actor = scene->GetActorByNoun(actorName);
    if(actor == nullptr)
    {
        ExecError();
        return 0;
    }

    // Get the animation.
    Animation* anim = gAssetManager.LoadAsset<Animation>(animationName, AssetScope::Scene);
    if(anim == nullptr)
    {
        ExecError();
        return 0;
    }

    // Ok, we can actually do the walk to it seems!
    actor->WalkToAnimationStart(anim, AddWait());
    return 0;
}
RegFunc2(WalkToAnimation, void, string, string, WAITABLE, REL_FUNC);

/*
shpvoid WalkToSeeModel(std::string actorName, std::string modelName)
{
    return 0;
}
RegFunc2(WalkToSeeModel, void, string, string, WAITABLE, REL_FUNC);

//WalkToXZ
*/

} // namespace GK3
