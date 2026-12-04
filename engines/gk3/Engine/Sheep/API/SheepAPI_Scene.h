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

// Sheep SysFuncs related to querying or manipulating the scene or
// coordinating multiple scene objects.
//
#ifndef GK3_ENGINE_SHEEP_API_SHEEPAPI_SCENE_H
#define GK3_ENGINE_SHEEP_API_SHEEPAPI_SCENE_H

#include "gk3/Engine/Sheep/Machine/SheepSysFunc.h"

namespace GK3 {

shpvoid ReEnter();                                          // DEV, WAIT
shpvoid CallSceneFunction(const Common::String &parameter); // WAIT
shpvoid SetScene(const Common::String &sceneName);

// EGO
shpvoid SetEgo(const Common::String &actorName);
int IsCurrentEgo(const Common::String &actorName);
Common::String GetEgoName();

shpvoid InitEgoPosition(const Common::String &positionName);

shpvoid SetNextEgo(); // DEV
shpvoid SetPrevEgo(); // DEV

// POSITIONS
void AddPosition(const Common::String &positionSpec);
shpvoid DumpPosition(const Common::String &positionName); // DEV
shpvoid DumpPositions();                                  // DEV

shpvoid SetActorPosition(const Common::String &actorName, const Common::String &positionName);
shpvoid DumpActorPosition(const Common::String &actorName); // DEV

int IsActorNear(const Common::String &actorName, const Common::String &positionName, float distance);
int IsWalkingActorNear(const Common::String &actorName, const Common::String &positionName, float distance);

Common::String GetIndexedPosition(int index); // DEV
int GetPositionCount();                       // DEV

// ACTORS
void AddActor(const Common::String &actorSpec);
int DoesActorExist(const Common::String &actorName);

// MODELS
void AddModel(const Common::String &modelSpec);
int DoesModelExist(const Common::String &modelName);
shpvoid DumpModelNames(); // DEV

int IsModelVisible(const Common::String &modelName);
shpvoid ShowModel(const Common::String &modelName);
shpvoid HideModel(const Common::String &modelName);

// SCENE (BSP) MODELS
int DoesSceneModelExist(const Common::String &modelName);
shpvoid DumpSceneModelNames(); // DEV

int IsSceneModelVisible(const Common::String &modelName);
shpvoid ShowSceneModel(const Common::String &modelName);
shpvoid HideSceneModel(const Common::String &modelName);

// HIT TEST (ALSO BSP) MODELS
shpvoid EnableHitTestModel(const Common::String &modelName);
shpvoid DisableHitTestModel(const Common::String &modelName);

// MODEL GROUPS
shpvoid ShowModelGroup(const Common::String &groupName);
shpvoid HideModelGroup(const Common::String &groupName);

// WALKING
shpvoid WalkerBoundaryBlockModel(const Common::String &modelName);
shpvoid WalkerBoundaryBlockRegion(int regionIndex, int regionBoundaryIndex);
shpvoid WalkerBoundaryUnblockModel(const Common::String &modelName);
shpvoid WalkerBoundaryUnblockRegion(int regionIndex, int regionBoundaryIndex);

shpvoid WalkNear(const Common::String &actorName, const Common::String &positionName);         // WAIT
shpvoid WalkNearModel(const Common::String &actorName, const Common::String &modelName);       // WAIT
shpvoid WalkTo(const Common::String &actorName, const Common::String &positionName);           // WAIT
shpvoid WalkToAnimation(const Common::String &actorName, const Common::String &animationName); // WAIT
shpvoid WalkToSeeModel(const Common::String &actorName, const Common::String &modelName);      // WAIT
shpvoid WalkToXZ(const Common::String &actorName, float xPos, float zPos);                     // DEV, WAIT

// ACTIONS/NVCS
shpvoid AddCaseLogic(const Common::String &caseVal, const Common::String &logic);                         // DEV
shpvoid CheckCase(const Common::String &noun, const Common::String &verb, const Common::String &caseVal); // DEV
shpvoid CommitCaseLogic();                                                                                // DEV
shpvoid DumpCaseCode();                                                                                   // DEV
shpvoid ResetCaseLogic();                                                                                 // DEV

shpvoid DumpNouns(); // DEV

// LIGHTMAPS
shpvoid SetScene(const Common::String &sceneName);
shpvoid SetSceneNoPreloadTextures(const Common::String &sceneName);
shpvoid UploadSceneLightmaps(const Common::String &sceneName);

// INSETS
// (NOTE: it doesn't appear that the final game uses the "Inset" system at all, but they are defined in the SIF, so that'd be scene stuff).
shpvoid DumpInsetNames(); // DEV

shpvoid ShowInset(const Common::String &insetName);
shpvoid HideInset();

shpvoid ShowPlate(const Common::String &plateName);
shpvoid HidePlate(const Common::String &plateName);

} // namespace GK3

#endif
