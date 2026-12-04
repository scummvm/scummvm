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

shpvoid ReEnter();                                       // DEV, WAIT
shpvoid CallSceneFunction(const std::string &parameter); // WAIT
shpvoid SetScene(const std::string &sceneName);

// EGO
shpvoid SetEgo(const std::string &actorName);
int IsCurrentEgo(const std::string &actorName);
std::string GetEgoName();

shpvoid InitEgoPosition(const std::string &positionName);

shpvoid SetNextEgo(); // DEV
shpvoid SetPrevEgo(); // DEV

// POSITIONS
void AddPosition(const std::string &positionSpec);
shpvoid DumpPosition(const std::string &positionName); // DEV
shpvoid DumpPositions();                               // DEV

shpvoid SetActorPosition(const std::string &actorName, const std::string &positionName);
shpvoid DumpActorPosition(const std::string &actorName); // DEV

int IsActorNear(const std::string &actorName, const std::string &positionName, float distance);
int IsWalkingActorNear(const std::string &actorName, const std::string &positionName, float distance);

std::string GetIndexedPosition(int index); // DEV
int GetPositionCount();                    // DEV

// ACTORS
void AddActor(const std::string &actorSpec);
int DoesActorExist(const std::string &actorName);

// MODELS
void AddModel(const std::string &modelSpec);
int DoesModelExist(const std::string &modelName);
shpvoid DumpModelNames(); // DEV

int IsModelVisible(const std::string &modelName);
shpvoid ShowModel(const std::string &modelName);
shpvoid HideModel(const std::string &modelName);

// SCENE (BSP) MODELS
int DoesSceneModelExist(const std::string &modelName);
shpvoid DumpSceneModelNames(); // DEV

int IsSceneModelVisible(const std::string &modelName);
shpvoid ShowSceneModel(const std::string &modelName);
shpvoid HideSceneModel(const std::string &modelName);

// HIT TEST (ALSO BSP) MODELS
shpvoid EnableHitTestModel(const std::string &modelName);
shpvoid DisableHitTestModel(const std::string &modelName);

// MODEL GROUPS
shpvoid ShowModelGroup(const std::string &groupName);
shpvoid HideModelGroup(const std::string &groupName);

// WALKING
shpvoid WalkerBoundaryBlockModel(const std::string &modelName);
shpvoid WalkerBoundaryBlockRegion(int regionIndex, int regionBoundaryIndex);
shpvoid WalkerBoundaryUnblockModel(const std::string &modelName);
shpvoid WalkerBoundaryUnblockRegion(int regionIndex, int regionBoundaryIndex);

shpvoid WalkNear(const std::string &actorName, const std::string &positionName);         // WAIT
shpvoid WalkNearModel(const std::string &actorName, const std::string &modelName);       // WAIT
shpvoid WalkTo(const std::string &actorName, const std::string &positionName);           // WAIT
shpvoid WalkToAnimation(const std::string &actorName, const std::string &animationName); // WAIT
shpvoid WalkToSeeModel(const std::string &actorName, const std::string &modelName);      // WAIT
shpvoid WalkToXZ(const std::string &actorName, float xPos, float zPos);                  // DEV, WAIT

// ACTIONS/NVCS
shpvoid AddCaseLogic(const std::string &caseVal, const std::string &logic);                      // DEV
shpvoid CheckCase(const std::string &noun, const std::string &verb, const std::string &caseVal); // DEV
shpvoid CommitCaseLogic();                                                                       // DEV
shpvoid DumpCaseCode();                                                                          // DEV
shpvoid ResetCaseLogic();                                                                        // DEV

shpvoid DumpNouns(); // DEV

// LIGHTMAPS
shpvoid SetScene(const std::string &sceneName);
shpvoid SetSceneNoPreloadTextures(const std::string &sceneName);
shpvoid UploadSceneLightmaps(const std::string &sceneName);

// INSETS
// (NOTE: it doesn't appear that the final game uses the "Inset" system at all, but they are defined in the SIF, so that'd be scene stuff).
shpvoid DumpInsetNames(); // DEV

shpvoid ShowInset(const std::string &insetName);
shpvoid HideInset();

shpvoid ShowPlate(const std::string &plateName);
shpvoid HidePlate(const std::string &plateName);

} // namespace GK3

#endif
