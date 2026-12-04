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

// Sheep SysFuncs related to camera settings and behavior.
//
#ifndef GK3_ENGINE_SHEEP_API_SHEEPAPI_CAMERA_H
#define GK3_ENGINE_SHEEP_API_SHEEPAPI_CAMERA_H

#include "gk3/Engine/Sheep/Machine/SheepSysFunc.h"

// CAMERA PROPERTIES
namespace GK3 {

shpvoid SetCameraGlide(int glide);
int IsCameraGlideEnabled();

float GetCameraFOV();
shpvoid SetCameraFOV(float fov);

float GetCameraClipBack();
shpvoid SetCameraClipBack(float distance);

float GetCameraClipFront();
shpvoid SetCameraClipFront(float distance);

shpvoid DumpCamera(); // DEV

// CAMERA BOUNDARIES
shpvoid EnableCameraBoundaries();  // DEV
shpvoid DisableCameraBoundaries(); // DEV

shpvoid CameraBoundaryBlockModel(const Common::String &modelName);
shpvoid CameraBoundaryUnblockModel(const Common::String &modelName);

// CAMERA ANGLES
shpvoid GlideToCameraAngle(const Common::String &cameraName);                  // WAIT
shpvoid GlideToCameraAngleX(const Common::String &cameraName, float numSteps); // WAIT

shpvoid EnableCinematics();
shpvoid DisableCinematics();

shpvoid CutToCameraAngle(const Common::String &cameraName);
shpvoid CutToCameraAngleX(float horizAngle, float vertAngle, float x, float y, float z); // DEV
shpvoid ForceCutToCameraAngle(const Common::String &cameraName);

shpvoid SetForcedCameraCuts(int flag);
shpvoid ClearForcedCameraCuts();

shpvoid SetCameraAngleType(const Common::String &cameraName, const Common::String &type);

int GetCameraAngleCount();                       // DEV
Common::String GetIndexedCameraAngle(int index); // DEV
shpvoid DumpCameraAngles();                      // DEV

// CAMERA INSPECT
shpvoid DefaultInspect(const Common::String &noun); // WAIT

shpvoid InspectObject(); // WAIT
shpvoid Uninspect();     // WAIT

shpvoid InspectModelUsingAngle(const Common::String &modelName, const Common::String &cameraName);

} // namespace GK3

#endif
