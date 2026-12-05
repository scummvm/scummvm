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

#include "gk3/Engine/Sheep/API/SheepAPI_Camera.h"

#include "gk3/Engine/Rendering/Camera.h"
#include "gk3/GK3/GameCamera.h"
#include "gk3/GK3/GKObject.h"
#include "gk3/Engine/Rendering/MeshRenderer.h"
#include "gk3/Engine/Reports/ReportManager.h"
#include "gk3/Engine/Persistence/SaveManager.h"
#include "gk3/GK3/Scene/SceneManager.h"

namespace GK3 {

namespace {
Camera *GetCamera() {
	Scene *scene = gSceneManager->GetScene();
	if (scene != nullptr) {
		GameCamera *gameCamera = gSceneManager->GetScene()->GetCamera();
		if (gameCamera != nullptr) {
			return gameCamera->GetCamera();
		}
	}
	return nullptr;
}
} // namespace

float GetCameraFOV() {
	// Dig down to grab the value.
	Camera *camera = GetCamera();
	if (camera != nullptr) {
		return camera->GetCameraFovDegrees();
	}
	return 0.0f;
}
RegFunc0(GetCameraFOV, float, IMMEDIATE, REL_FUNC);

shpvoid SetCameraFOV(float fov) {
	// Clamp argument in valid range.
	if (fov < 1.0f || fov > 180.0f) {
		gReportManager->Log("Warning", "Warning: camera FOV must be between 1 and 180. Clamping to fit...");
		fov = CLIP(fov, 1.0f, 180.0f);
	}

	// Dig down to actually set it.
	Camera *camera = GetCamera();
	if (camera != nullptr) {
		camera->SetCameraFovDegrees(fov);
	}
	return 0;
}
RegFunc1(SetCameraFOV, void, float, IMMEDIATE, REL_FUNC);

float GetCameraClipBack() {
	Camera *camera = GetCamera();
	if (camera != nullptr) {
		return camera->GetFarClipPlaneDistance();
	}
	return 0.0f;
}
RegFunc0(GetCameraClipBack, float, IMMEDIATE, REL_FUNC);

shpvoid SetCameraClipBack(float distance) {
	Camera *camera = GetCamera();
	if (camera != nullptr) {
		camera->SetFarClipPlaneDistance(distance);
	}
	return 0;
}
RegFunc1(SetCameraClipBack, void, float, IMMEDIATE, REL_FUNC);

float GetCameraClipFront() {
	Camera *camera = GetCamera();
	if (camera != nullptr) {
		return camera->GetNearClipPlaneDistance();
	}
	return 0.0f;
}
RegFunc0(GetCameraClipFront, float, IMMEDIATE, REL_FUNC);

shpvoid SetCameraClipFront(float distance) {
	Camera *camera = GetCamera();
	if (camera != nullptr) {
		camera->SetNearClipPlaneDistance(distance);
	}
	return 0;
}
RegFunc1(SetCameraClipFront, void, float, IMMEDIATE, REL_FUNC);

shpvoid EnableCinematics() {
	GameCamera::SetCinematicsEnabled(true);
	return 0;
}
RegFunc0(EnableCinematics, void, IMMEDIATE, REL_FUNC);

shpvoid DisableCinematics() {
	GameCamera::SetCinematicsEnabled(false);
	return 0;
}
RegFunc0(DisableCinematics, void, IMMEDIATE, REL_FUNC);

shpvoid EnableCameraBoundaries() {
	gSceneManager->GetScene()->GetCamera()->SetBoundsEnabled(true);
	return 0;
}
RegFunc0(EnableCameraBoundaries, void, IMMEDIATE, DEV_FUNC);

shpvoid DisableCameraBoundaries() {
	// Note that this only disables camera boundaries until the next scene load.
	// This reflects the behavior in the OG game.
	gSceneManager->GetScene()->GetCamera()->SetBoundsEnabled(false);
	return 0;
}
RegFunc0(DisableCameraBoundaries, void, IMMEDIATE, DEV_FUNC);

shpvoid CameraBoundaryBlockModel(const Common::String &modelName) {
	GKObject *object = gSceneManager->GetScene()->GetSceneObjectByModelName(modelName);
	if (object != nullptr) {
		MeshRenderer *meshRenderer = object->GetMeshRenderer();
		if (meshRenderer != nullptr) {
			gSceneManager->GetScene()->GetCamera()->AddBounds(meshRenderer->GetModel());
		}
	}
	return 0;
}
RegFunc1(CameraBoundaryBlockModel, void, string, IMMEDIATE, REL_FUNC);

shpvoid CameraBoundaryUnblockModel(const Common::String &modelName) {
	GKObject *object = gSceneManager->GetScene()->GetSceneObjectByModelName(modelName);
	if (object != nullptr) {
		MeshRenderer *meshRenderer = object->GetMeshRenderer();
		if (meshRenderer != nullptr) {
			gSceneManager->GetScene()->GetCamera()->RemoveBounds(meshRenderer->GetModel());
		}
	}
	return 0;
}
RegFunc1(CameraBoundaryUnblockModel, void, string, IMMEDIATE, REL_FUNC);

shpvoid GlideToCameraAngle(const Common::String &cameraName) {
	gSceneManager->GetScene()->GlideToCameraPosition(cameraName, AddWait());
	return 0;
}
RegFunc1(GlideToCameraAngle, void, string, WAITABLE, REL_FUNC);

shpvoid CutToCameraAngle(const Common::String &cameraName) {
	// This version of the function only cuts the camera if cinematics are enabled, OR forced cinematics is temporarily enabled.
	if (GameCamera::AreCinematicsEnabled() || gSceneManager->GetScene()->GetCamera()->IsForcedCinematicMode()) {
		gSceneManager->GetScene()->SetCameraPosition(cameraName);
	}
	return 0;
}
RegFunc1(CutToCameraAngle, void, string, IMMEDIATE, REL_FUNC);

/*
shpvoid CutToCameraAngleX(float horizAngle, float vertAngle, float x, float y, float z) // DEV
{
	return 0;
}
RegFunc5(CutToCameraAngleX, void, float, float, float, float, float, IMMEDIATE, DEV_FUNC);
*/

shpvoid ForceCutToCameraAngle(const Common::String &cameraName) {
	gSceneManager->GetScene()->SetCameraPosition(cameraName);
	return 0;
}
RegFunc1(ForceCutToCameraAngle, void, string, IMMEDIATE, REL_FUNC);

shpvoid SetForcedCameraCuts(int flag) {
	gSceneManager->GetScene()->GetCamera()->SetForcedCinematicMode(flag != 0 ? true : false);
	return 0;
}
RegFunc1(SetForcedCameraCuts, void, int, IMMEDIATE, REL_FUNC);

shpvoid ClearForcedCameraCuts() {
	gSceneManager->GetScene()->GetCamera()->SetForcedCinematicMode(false);
	return 0;
}
RegFunc0(ClearForcedCameraCuts, void, IMMEDIATE, REL_FUNC);

shpvoid SetCameraAngleType(const Common::String &cameraName, const Common::String &type) {
	Logf("SetCameraAngleType(%s, %s)", cameraName.c_str(), type.c_str());
	return 0;
}
RegFunc2(SetCameraAngleType, void, string, string, IMMEDIATE, REL_FUNC);

shpvoid DefaultInspect(const Common::String &noun) {
	gSceneManager->GetScene()->InspectObject(noun, AddWait());
	return 0;
}
RegFunc1(DefaultInspect, void, string, WAITABLE, REL_FUNC);

shpvoid InspectObject() {
	gSceneManager->GetScene()->InspectActiveObject(AddWait());
	return 0;
}
RegFunc0(InspectObject, void, WAITABLE, REL_FUNC);

shpvoid Uninspect() {
	gSceneManager->GetScene()->UninspectObject(AddWait());
	return 0;
}
RegFunc0(Uninspect, void, WAITABLE, REL_FUNC);

shpvoid InspectModelUsingAngle(const Common::String &modelName, const Common::String &cameraName) {
	// Despite the argument being called "modelName" here, the docs mention this is actually supposed to be a "noun".
	gSceneManager->GetScene()->InspectObject(modelName, cameraName, AddWait());
	return 0;
}
RegFunc2(InspectModelUsingAngle, void, string, string, IMMEDIATE, REL_FUNC);

void LinkSheepAPI_Camera() {
	GetCameraFOV_Register();
	SetCameraFOV_Register();
	GetCameraClipBack_Register();
	SetCameraClipBack_Register();
	GetCameraClipFront_Register();
	SetCameraClipFront_Register();
	EnableCinematics_Register();
	DisableCinematics_Register();
	EnableCameraBoundaries_Register();
	DisableCameraBoundaries_Register();
	CameraBoundaryBlockModel_Register();
	CameraBoundaryUnblockModel_Register();
	GlideToCameraAngle_Register();
	CutToCameraAngle_Register();
	ForceCutToCameraAngle_Register();
	SetForcedCameraCuts_Register();
	ClearForcedCameraCuts_Register();
	SetCameraAngleType_Register();
	DefaultInspect_Register();
	InspectObject_Register();
	Uninspect_Register();
	InspectModelUsingAngle_Register();
}

} // namespace GK3
