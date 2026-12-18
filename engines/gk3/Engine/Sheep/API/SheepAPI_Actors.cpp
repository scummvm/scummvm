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

#include "gk3/Engine/Sheep/API/SheepAPI_Actors.h"

#include "gk3/GK3/Animation/Animation.h"
#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/GK3/Actors/FaceController.h"
#include "gk3/GK3/Animation/GAS.h"
#include "gk3/GK3/Actors/GKActor.h"
#include "gk3/GK3/Actors/GKProp.h"
#include "gk3/Engine/Reports/ReportManager.h"
#include "gk3/GK3/Scene/SceneInitFile.h"
#include "gk3/GK3/Scene/SceneManager.h"

namespace GK3 {

shpvoid Blink(const Common::String &actorName) {
	GKActor *actor = gSceneManager->GetScene()->GetActorByNoun(actorName);
	if (actor != nullptr) {
		actor->GetFaceController()->Blink();
	} else {
		ExecError();
	}
	return 0;
}
RegFunc1(Blink, void, string, IMMEDIATE, REL_FUNC);

shpvoid BlinkX(const Common::String &actorName, const Common::String &blinkAnim) {
	GKActor *actor = gSceneManager->GetScene()->GetActorByNoun(actorName);
	if (actor != nullptr) {
		actor->GetFaceController()->Blink(blinkAnim);
	} else {
		ExecError();
	}
	return 0;
}
RegFunc2(BlinkX, void, string, string, IMMEDIATE, REL_FUNC);

shpvoid EnableEyeJitter(const Common::String &actorName) {
	GKActor *actor = gSceneManager->GetScene()->GetActorByNoun(actorName);
	if (actor != nullptr) {
		actor->GetFaceController()->SetEyeJitterEnabled(true);
	} else {
		ExecError();
	}
	return 0;
}
RegFunc1(EnableEyeJitter, void, string, IMMEDIATE, REL_FUNC);

shpvoid DisableEyeJitter(const Common::String &actorName) {
	GKActor *actor = gSceneManager->GetScene()->GetActorByNoun(actorName);
	if (actor != nullptr) {
		actor->GetFaceController()->SetEyeJitterEnabled(false);
	} else {
		ExecError();
	}
	return 0;
}
RegFunc1(DisableEyeJitter, void, string, IMMEDIATE, REL_FUNC);

shpvoid EyeJitter(const Common::String &actorName) {
	GKActor *actor = gSceneManager->GetScene()->GetActorByNoun(actorName);
	if (actor != nullptr) {
		actor->GetFaceController()->EyeJitter();
	} else {
		ExecError();
	}
	return 0;
}
RegFunc1(EyeJitter, void, string, IMMEDIATE, REL_FUNC);

/*
shpvoid Glance(Common::String actorName, int percentX, int percentY, int durationMs)
{
	return 0;
}

shpvoid GlanceX(Common::String actorName, int leftPercentX, int leftPercentY,
				int rightPercentX, int rightPercentY, int durationMs)
{
	return 0;
}
*/

// SetEyeOffsets

shpvoid SetMood(const Common::String &actorName, const Common::String &moodName) {
	// Get actor and make sure it's valid.
	GKActor *actor = gSceneManager->GetScene()->GetActorByNoun(actorName);
	if (actor == nullptr) {
		ExecError();
		return 0;
	}

	// Apply mood.
	// TODO: What if mood is invalid?
	actor->GetFaceController()->SetMood(moodName);
	return 0;
}
RegFunc2(SetMood, void, string, string, IMMEDIATE, REL_FUNC);

shpvoid ClearMood(const Common::String &actorName) {
	// Get actor and make sure it's valid.
	GKActor *actor = gSceneManager->GetScene()->GetActorByNoun(actorName);
	if (actor == nullptr) {
		ExecError();
		return 0;
	}

	// Clear mood.
	actor->GetFaceController()->ClearMood();
	return 0;
}
RegFunc1(ClearMood, void, string, IMMEDIATE, REL_FUNC);

shpvoid Expression(const Common::String &actorName, const Common::String &expression) {
	GKActor *actor = gSceneManager->GetScene()->GetActorByNoun(actorName);
	if (actor != nullptr) {
		actor->GetFaceController()->DoExpression(expression);
	} else {
		ExecError();
	}
	return 0;
}
RegFunc2(Expression, void, string, string, IMMEDIATE, REL_FUNC);

shpvoid SetIdleGAS(const Common::String &actorName, const Common::String &gasName) {
	// Get actor and make sure it's valid.
	GKActor *actor = gSceneManager->GetScene()->GetActorByNoun(actorName);
	if (actor == nullptr) {
		ExecError();
		return 0;
	}

	// If gas is empty, that means clear out fidget (not an error).
	if (gasName.empty()) {
		actor->SetIdleFidget(nullptr);
		return 0;
	}

	// Load the fidget.
	// If the fidget doesn't exist, we still set it, but we output an error.
	GAS *fidget = gAssetManager->LoadAsset<GAS>(gasName, AssetScope::Scene);
	if (fidget == nullptr) {
		gReportManager->Log("Error", "Attempted to load an invalid fidget file: " + gasName);
	}
	actor->SetIdleFidget(fidget);
	return 0;
}
RegFunc2(SetIdleGAS, void, string, string, WAITABLE, REL_FUNC); // NOTE: function is waitable, but does nothing.

shpvoid SetListenGAS(const Common::String &actorName, const Common::String &gasName) {
	// Get actor and make sure it's valid.
	GKActor *actor = gSceneManager->GetScene()->GetActorByNoun(actorName);
	if (actor == nullptr) {
		ExecError();
		return 0;
	}

	// If gas is empty, that means clear out fidget (not an error).
	if (gasName.empty()) {
		actor->SetListenFidget(nullptr);
		return 0;
	}

	// Load the fidget.
	// If the fidget doesn't exist, we still set it, but we output an error.
	GAS *fidget = gAssetManager->LoadAsset<GAS>(gasName, AssetScope::Scene);
	if (fidget == nullptr) {
		gReportManager->Log("Error", "Attempted to load an invalid fidget file: " + gasName);
	}
	actor->SetListenFidget(fidget);
	return 0;
}
RegFunc2(SetListenGAS, void, string, string, WAITABLE, REL_FUNC); // NOTE: function is waitable, but does nothing.

shpvoid SetTalkGAS(const Common::String &actorName, const Common::String &gasName) {
	// Get actor and make sure it's valid.
	GKActor *actor = gSceneManager->GetScene()->GetActorByNoun(actorName);
	if (actor == nullptr) {
		ExecError();
		return 0;
	}

	// If gas is empty, that means clear out fidget (not an error).
	if (gasName.empty()) {
		actor->SetTalkFidget(nullptr);
		return 0;
	}

	// Load the fidget.
	// If the fidget doesn't exist, we still set it, but we output an error.
	GAS *fidget = gAssetManager->LoadAsset<GAS>(gasName, AssetScope::Scene);
	if (fidget == nullptr) {
		gReportManager->Log("Error", "Attempted to load an invalid fidget file: " + gasName);
	}
	actor->SetTalkFidget(fidget);
	return 0;
}
RegFunc2(SetTalkGAS, void, string, string, WAITABLE, REL_FUNC); // NOTE: function is waitable, but does nothing.

shpvoid StartIdleFidget(const Common::String &actorName) {
	GKActor *actor = gSceneManager->GetScene()->GetActorByNoun(actorName);
	if (actor == nullptr) {
		ExecError();
		return 0;
	}

	actor->StartFidget(GKActor::FidgetType::Idle);
	return 0;
}
RegFunc1(StartIdleFidget, void, string, WAITABLE, REL_FUNC);

shpvoid StartListenFidget(const Common::String &actorName) {
	GKActor *actor = gSceneManager->GetScene()->GetActorByNoun(actorName);
	if (actor == nullptr) {
		ExecError();
		return 0;
	}

	actor->StartFidget(GKActor::FidgetType::Listen);
	return 0;
}
RegFunc1(StartListenFidget, void, string, WAITABLE, REL_FUNC);

shpvoid StartTalkFidget(const Common::String &actorName) {
	GKActor *actor = gSceneManager->GetScene()->GetActorByNoun(actorName);
	if (actor == nullptr) {
		ExecError();
		return 0;
	}

	actor->StartFidget(GKActor::FidgetType::Talk);
	return 0;
}
RegFunc1(StartTalkFidget, void, string, WAITABLE, REL_FUNC);

shpvoid StopFidget(const Common::String &actorName) {
	GKActor *actor = gSceneManager->GetScene()->GetActorByNoun(actorName);
	if (actor == nullptr) {
		ExecError();
	} else {
		actor->StopFidget(AddWait());
	}
	return 0;
}
RegFunc1(StopFidget, void, string, WAITABLE, REL_FUNC);

shpvoid ActionWaitClearRegion(const Common::String &actorName, int regionId, float destAccuracy, const Common::String &exitPosition) {
	// Get the actor.
	GKActor *actor = gSceneManager->GetScene()->GetActorByNoun(actorName);
	if (actor == nullptr) {
		ExecError();
		return 0;
	}

	// Get the scene position.
	const ScenePosition *scenePosition = gSceneManager->GetScene()->GetPosition(exitPosition);
	if (scenePosition == nullptr) {
		ExecError();
		return 0;
	}

	// Clear the area!
	actor->GetWalker()->WalkOutOfRegion(regionId, scenePosition->position, scenePosition->heading, AddWait());
	return 0;
}
RegFunc4(ActionWaitClearRegion, void, string, int, float, string, WAITABLE, REL_FUNC);

shpvoid ClearRegion(const Common::String &actorName, int regionId, float destAccuracy, const Common::String &exitPosition) {
	// Seems identical?
	ActionWaitClearRegion(actorName, regionId, destAccuracy, exitPosition);
	return 0;
}
RegFunc4(ClearRegion, void, string, int, float, string, WAITABLE, REL_FUNC);

shpvoid SetWalkAnim(const Common::String &actorName, const Common::String &start, const Common::String &cont,
					const Common::String &startTurnLeft, const Common::String &startTurnRight) {
	// Get the Actor.
	GKActor *actor = gSceneManager->GetScene()->GetActorByNoun(actorName);
	if (actor == nullptr) {
		ExecError();
		return 0;
	}

	// Load start/loop anims. Neither is optional.
	Animation *startAnim = gAssetManager->LoadAsset<Animation>(start, AssetScope::Scene);
	Animation *loopAnim = gAssetManager->LoadAsset<Animation>(cont, AssetScope::Scene);
	if (startAnim == nullptr || loopAnim == nullptr) {
		ExecError();
		return 0;
	}

	// Turn anims are optional. We only throw errors if they are specified and not found.
	Animation *startTurnLeftAnim = nullptr;
	if (!startTurnLeft.empty()) {
		startTurnLeftAnim = gAssetManager->LoadAsset<Animation>(startTurnLeft, AssetScope::Scene);
		if (startTurnLeftAnim == nullptr) {
			ExecError();
			return 0;
		}
	}
	Animation *startTurnRightAnim = nullptr;
	if (!startTurnRight.empty()) {
		startTurnRightAnim = gAssetManager->LoadAsset<Animation>(startTurnRight, AssetScope::Scene);
		if (startTurnRightAnim == nullptr) {
			ExecError();
			return 0;
		}
	}

	actor->GetWalker()->SetWalkAnims(startAnim, loopAnim, startTurnLeftAnim, startTurnRightAnim);
	return 0;
}
RegFunc5(SetWalkAnim, void, string, string, string, string, string, IMMEDIATE, REL_FUNC);

/*
shpvoid TurnHead(Common::String actorName, int percentX, int percentY, int durationMs)
{
return 0;
}
RegFunc4(TurnHead, void, string, int, int, int, WAITABLE, REL_FUNC);

shpvoid TurnToModel(Common::String actorName, Common::String modelName)
{
return 0;
}
RegFunc2(TurnToModel, void, string, string, WAITABLE, REL_FUNC);

shpvoid LookitActor(Common::String actorName, Common::String otherActorName,
					Common::String componentsSpec, float durationSec)
{
   return 0;
}
RegFunc4(LookitActor, void, string, string, string, float, IMMEDIATE, REL_FUNC);

shpvoid LookitActorQuick(Common::String actorName, Common::String otherActorName,
						Common::String componentsSpec, float durationSec)
{
   return 0;
}
RegFunc4(LookitActorQuick, void, string, string, string, float, IMMEDIATE, REL_FUNC);

shpvoid LookitModel(Common::String actorName, Common::String modelName,
				   Common::String componentsSpec, float durationSec)
{
   return 0;
}
RegFunc4(LookitModel, void, string, string, string, float, IMMEDIATE, REL_FUNC);

shpvoid LookitModelQuick(Common::String actorName, Common::String modelName,
						Common::String componentsSpec, float durationSec)
{
   return 0;
}
RegFunc4(LookitModelQuick, void, string, string, string, float, IMMEDIATE, REL_FUNC);

shpvoid LookitModelX(Common::String actorName, Common::String modelName, int mesh,
					Common::String boxModifier, float offsetX, float offsetY, float offsetZ,
					Common::String componentsSpec, float durationSec)
{
   return 0;
}
//TODO: Need a new RegFuncX for 9 arguments!

//LookitModelQuickX

//LookitNoun

//LookitNounQuick

//LookitPoint

//LookitCameraAngle

//LookitMouse

//LookitPlayer

//LookitCancel
*/

shpvoid SetModelLighting(const Common::String &modelName, float ambientRange, int red, int green, int blue) {
	// The "ambient range" argument is possibly not needed for non-software renderers.
	// The docs say "this is only needed because the software model shader cannot shade smoothly so this prevents models from looking angular and robotic."
	gSceneManager->GetScene()->SetFixedModelLighting(modelName, Color32(red, green, blue));
	return 0;
}
RegFunc5(SetModelLighting, void, string, float, int, int, int, IMMEDIATE, REL_FUNC);

shpvoid EnableModelShadow(const Common::String &modelName) {
	GKObject *obj = gSceneManager->GetScene()->GetSceneObjectByModelName(modelName);
	if (obj == nullptr || !obj->IsA<GKActor>()) {
		ExecError();
		return 0;
	}

	GKActor *actor = static_cast<GKActor *>(obj);
	actor->SetShadowEnabled(true);
	return 0;
}
RegFunc1(EnableModelShadow, void, string, IMMEDIATE, REL_FUNC);

shpvoid DisableModelShadow(const Common::String &modelName) {
	GKObject *obj = gSceneManager->GetScene()->GetSceneObjectByModelName(modelName);
	if (obj == nullptr || !obj->IsA<GKActor>()) {
		ExecError();
		return 0;
	}

	GKActor *actor = static_cast<GKActor *>(obj);
	actor->SetShadowEnabled(false);
	return 0;
}
RegFunc1(DisableModelShadow, void, string, IMMEDIATE, REL_FUNC);

shpvoid StartPropFidget(const Common::String &modelName) {
	// Though this function is supposed to reference props by model name, there are production instances where it uses the noun instead.
	// So, we must check the noun as a backup if we don't find anything with that model name.
	GKProp *prop = gSceneManager->GetScene()->GetPropByModelName(modelName);
	if (prop == nullptr) {
		prop = gSceneManager->GetScene()->GetPropByNoun(modelName);
		if (prop == nullptr) {
			ExecError();
			return 0;
		}
	}
	prop->StartFidget();
	return 0;
}
RegFunc1(StartPropFidget, void, string, IMMEDIATE, REL_FUNC);

shpvoid StopPropFidget(const Common::String &modelName) {
	// Though this function is supposed to reference props by model name, there are production instances where it uses the noun instead.
	// So, we must check the noun as a backup if we don't find anything with that model name.
	GKProp *prop = gSceneManager->GetScene()->GetPropByModelName(modelName);
	if (prop == nullptr) {
		prop = gSceneManager->GetScene()->GetPropByNoun(modelName);
		if (prop == nullptr) {
			ExecError();
			return 0;
		}
	}
	prop->StopFidget(AddWait());
	return 0;
}
RegFunc1(StopPropFidget, void, string, WAITABLE, REL_FUNC);

void LinkSheepAPI_Actors() {
	Blink_Register();
	BlinkX_Register();
	EnableEyeJitter_Register();
	DisableEyeJitter_Register();
	EyeJitter_Register();
	SetMood_Register();
	ClearMood_Register();
	Expression_Register();
	SetIdleGAS_Register();
	SetListenGAS_Register();
	SetTalkGAS_Register();
	StartIdleFidget_Register();
	StartListenFidget_Register();
	StartTalkFidget_Register();
	StopFidget_Register();
	ActionWaitClearRegion_Register();
	ClearRegion_Register();
	SetWalkAnim_Register();
	SetModelLighting_Register();
	EnableModelShadow_Register();
	DisableModelShadow_Register();
	StartPropFidget_Register();
	StopPropFidget_Register();
}

} // namespace GK3
