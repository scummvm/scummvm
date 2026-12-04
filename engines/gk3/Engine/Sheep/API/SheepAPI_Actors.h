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

// EYES
namespace GK3 {

shpvoid Blink(const Common::String &actorName);
shpvoid BlinkX(const Common::String &actorName, const Common::String &blinkAnim);

shpvoid EnableEyeJitter(const Common::String &actorName);
shpvoid DisableEyeJitter(const Common::String &actorName);
shpvoid EyeJitter(const Common::String &actorName);

shpvoid Glance(const Common::String &actorName, int percentX, int percentY, int durationMs); // WAIT
shpvoid GlanceX(const Common::String &actorName, int leftPercentX, int leftPercentY,
				int rightPercentX, int rightPercentY, int durationMs); // WAIT

shpvoid SetEyeOffsets(const Common::String &actorName, float leftX, float leftY,
					  float rightX, float rightY); // DEV

// MOOD & EXPRESSION
shpvoid SetMood(const Common::String &actorName, const Common::String &moodName);
shpvoid ClearMood(const Common::String &actorName);

shpvoid Expression(const Common::String &actorName, const Common::String &expression);

// FIDGETS
shpvoid SetIdleGAS(const Common::String &actorName, const Common::String &gasName);   // WAIT
shpvoid SetListenGAS(const Common::String &actorName, const Common::String &gasName); // WAIT
shpvoid SetTalkGAS(const Common::String &actorName, const Common::String &gasName);   // WAIT

shpvoid StartIdleFidget(const Common::String &actorName);   // WAIT
shpvoid StartListenFidget(const Common::String &actorName); // WAIT
shpvoid StartTalkFidget(const Common::String &actorName);   // WAIT
shpvoid StopFidget(const Common::String &actorName);        // WAIT

// WALKING
shpvoid ActionWaitClearRegion(const Common::String &actorName, int regionId, float destAccuracy, const Common::String &exitPosition); // WAIT
shpvoid ClearRegion(const Common::String &actorName, int regionId, float destAccuracy, const Common::String &exitPosition);           // WAIT

shpvoid SetWalkAnim(const Common::String &actorName, const Common::String &start, const Common::String &cont,
					const Common::String &startTurnLeft, const Common::String &startTurnRight);

// SHOES
shpvoid ChangeShoes(const Common::String &actorName, const Common::String &shoeType);
shpvoid ClownShoes(const Common::String &actorName);
shpvoid NormalShoes(const Common::String &actorName);

// TURNS & LOOK-ATS
shpvoid TurnHead(const Common::String &actorName, int percentX, int percentY, int durationMs); // WAIT
shpvoid TurnToModel(const Common::String &actorName, const Common::String &modelName);         // WAIT

shpvoid LookitActor(const Common::String &actorName, const Common::String &otherActorName,
					const Common::String &componentsSpec, float durationSec);
shpvoid LookitActorQuick(const Common::String &actorName, const Common::String &otherActorName,
						 const Common::String &componentsSpec, float durationSec);

shpvoid LookitModel(const Common::String &actorName, const Common::String &modelName,
					const Common::String &componentsSpec, float durationSec);
shpvoid LookitModelQuick(const Common::String &actorName, const Common::String &modelName,
						 const Common::String &componentsSpec, float durationSec);
shpvoid LookitModelX(const Common::String &actorName, const Common::String &modelName, int mesh,
					 const Common::String &boxModifier, float offsetX, float offsetY, float offsetZ,
					 const Common::String &componentsSpec, float durationSec);
shpvoid LookitModelQuickX(const Common::String &actorName, const Common::String &modelName, int mesh,
						  const Common::String &boxModifier, float offsetX, float offsetY, float offsetZ,
						  const Common::String &componentsSpec, float durationSec);

shpvoid LookitNoun(const Common::String &actorName, const Common::String &nounName,
				   const Common::String &componentsSpec, float durationSec);
shpvoid LookitNounQuick(const Common::String &actorName, const Common::String &nounName,
						const Common::String &componentsSpec, float durationSec);

shpvoid LookitPoint(const Common::String &actorName, float x, float y, float z,
					const Common::String &componentsSpec, float durationSec);

shpvoid LookitCameraAngle(const Common::String &actorName, const Common::String &cameraAngleName,
						  const Common::String &componentsSpec, float durationSec);                             // DEV
shpvoid LookitMouse(const Common::String &actorName, const Common::String &componentsSpec, float durationSec);  // DEV
shpvoid LookitPlayer(const Common::String &actorName, const Common::String &componentsSpec, float durationSec); // DEV

shpvoid LookitCancel(const Common::String &actorName);

shpvoid LookitLock(const Common::String &actorName, const Common::String &componentsSpec, float durationSec);
shpvoid LookitUnlock(const Common::String &actorName, const Common::String &componentsSpec);

// MODELS
shpvoid SetModelLighting(const Common::String &modelName, float ambientRange, int red, int green, int blue);
shpvoid EnableModelShadow(const Common::String &modelName);
shpvoid DisableModelShadow(const Common::String &modelName);
shpvoid SetModelShadowTexture(const Common::String &modelName, const Common::String &textureName);
shpvoid ClearModelShadowTexture(const Common::String &modelName);
shpvoid DumpModel(const Common::String &modelName);                                                 // DEV
shpvoid BuildModelLodKeys(const Common::String &modelName, float dist, float error, int numLevels); // DEV

// PROPS
shpvoid SetPropGas(const Common::String &modelName, const Common::String &gasName);
shpvoid ClearPropGas(const Common::String &modelName);

shpvoid StartPropFidget(const Common::String &modelName);
shpvoid StopPropFidget(const Common::String &modelName);

} // namespace GK3

#endif
