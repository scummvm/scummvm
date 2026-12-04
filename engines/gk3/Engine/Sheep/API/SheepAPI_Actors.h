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

// Sheep SysFuncs related to controlling Actors (and Models/Props).
//
#ifndef GK3_ENGINE_SHEEP_API_SHEEPAPI_ACTORS_H
#define GK3_ENGINE_SHEEP_API_SHEEPAPI_ACTORS_H

#include "gk3/Engine/Sheep/Machine/SheepSysFunc.h"

namespace GK3 {

// EYES
shpvoid Blink(const std::string& actorName);
shpvoid BlinkX(const std::string& actorName, const std::string& blinkAnim);

shpvoid EnableEyeJitter(const std::string& actorName);
shpvoid DisableEyeJitter(const std::string& actorName);
shpvoid EyeJitter(const std::string& actorName);

shpvoid Glance(const std::string& actorName, int percentX, int percentY, int durationMs); // WAIT
shpvoid GlanceX(const std::string& actorName, int leftPercentX, int leftPercentY,
                int rightPercentX, int rightPercentY, int durationMs); // WAIT

shpvoid SetEyeOffsets(const std::string& actorName, float leftX, float leftY,
                      float rightX, float rightY); // DEV

// MOOD & EXPRESSION
shpvoid SetMood(const std::string& actorName, const std::string& moodName);
shpvoid ClearMood(const std::string& actorName);

shpvoid Expression(const std::string& actorName, const std::string& expression);

// FIDGETS
shpvoid SetIdleGAS(const std::string& actorName, const std::string& gasName); // WAIT
shpvoid SetListenGAS(const std::string& actorName, const std::string& gasName); // WAIT
shpvoid SetTalkGAS(const std::string& actorName, const std::string& gasName); // WAIT

shpvoid StartIdleFidget(const std::string& actorName); // WAIT
shpvoid StartListenFidget(const std::string& actorName); // WAIT
shpvoid StartTalkFidget(const std::string& actorName); // WAIT
shpvoid StopFidget(const std::string& actorName); // WAIT

// WALKING
shpvoid ActionWaitClearRegion(const std::string& actorName, int regionId, float destAccuracy, const std::string& exitPosition); // WAIT
shpvoid ClearRegion(const std::string& actorName, int regionId, float destAccuracy, const std::string& exitPosition); // WAIT

shpvoid SetWalkAnim(const std::string& actorName, const std::string& start, const std::string& cont,
                    const std::string& startTurnLeft, const std::string& startTurnRight);

// SHOES
shpvoid ChangeShoes(const std::string& actorName, const std::string& shoeType);
shpvoid ClownShoes(const std::string& actorName);
shpvoid NormalShoes(const std::string& actorName);

// TURNS & LOOK-ATS
shpvoid TurnHead(const std::string& actorName, int percentX, int percentY, int durationMs); // WAIT
shpvoid TurnToModel(const std::string& actorName, const std::string& modelName); // WAIT

shpvoid LookitActor(const std::string& actorName, const std::string& otherActorName,
                    const std::string& componentsSpec, float durationSec);
shpvoid LookitActorQuick(const std::string& actorName, const std::string& otherActorName,
                         const std::string& componentsSpec, float durationSec);

shpvoid LookitModel(const std::string& actorName, const std::string& modelName,
                    const std::string& componentsSpec, float durationSec);
shpvoid LookitModelQuick(const std::string& actorName, const std::string& modelName,
                         const std::string& componentsSpec, float durationSec);
shpvoid LookitModelX(const std::string& actorName, const std::string& modelName, int mesh,
                     const std::string& boxModifier, float offsetX, float offsetY, float offsetZ,
                     const std::string& componentsSpec, float durationSec);
shpvoid LookitModelQuickX(const std::string& actorName, const std::string& modelName, int mesh,
                          const std::string& boxModifier, float offsetX, float offsetY, float offsetZ,
                          const std::string& componentsSpec, float durationSec);

shpvoid LookitNoun(const std::string& actorName, const std::string& nounName,
                   const std::string& componentsSpec, float durationSec);
shpvoid LookitNounQuick(const std::string& actorName, const std::string& nounName,
                        const std::string& componentsSpec, float durationSec);

shpvoid LookitPoint(const std::string& actorName, float x, float y, float z,
                    const std::string& componentsSpec, float durationSec);

shpvoid LookitCameraAngle(const std::string& actorName, const std::string& cameraAngleName,
                          const std::string& componentsSpec, float durationSec); // DEV
shpvoid LookitMouse(const std::string& actorName, const std::string& componentsSpec, float durationSec); // DEV
shpvoid LookitPlayer(const std::string& actorName, const std::string& componentsSpec, float durationSec); // DEV

shpvoid LookitCancel(const std::string& actorName);

shpvoid LookitLock(const std::string& actorName, const std::string& componentsSpec, float durationSec);
shpvoid LookitUnlock(const std::string& actorName, const std::string& componentsSpec);

// MODELS
shpvoid SetModelLighting(const std::string& modelName, float ambientRange, int red, int green, int blue);
shpvoid EnableModelShadow(const std::string& modelName);
shpvoid DisableModelShadow(const std::string& modelName);
shpvoid SetModelShadowTexture(const std::string& modelName, const std::string& textureName);
shpvoid ClearModelShadowTexture(const std::string& modelName);
shpvoid DumpModel(const std::string& modelName); // DEV
shpvoid BuildModelLodKeys(const std::string& modelName, float dist, float error, int numLevels); // DEV

// PROPS
shpvoid SetPropGas(const std::string& modelName, const std::string& gasName);
shpvoid ClearPropGas(const std::string& modelName);

shpvoid StartPropFidget(const std::string& modelName);
shpvoid StopPropFidget(const std::string& modelName);

} // namespace GK3

#endif
